#include "RetailEditorFrame.h"
#include "Properties.h"
#include "RetailAssetEditorLaunch.h"
#include "RetailGenericBrowserTypes.h"
#include "../../Editor/Inc/MaterialFactoryNew.h"
#include "EngineMaterialClasses.h"
#include "FSerializableObject.h"
#include "UnEdTextureImport.h"

namespace
{
enum ETextureBrowserCommand
{
	ReimportTexture = 0x392d,
	CreateTextureMaterial = 0x392e,
	CreateStaticTexture = 0x3937
};

void SetTexturePixels(UTexture2D& Texture, INT Width, INT Height, const TArray<FColor>& Pixels, UBOOL bSRGB)
{
	Texture.Init(Width, Height, PF_A8R8G8B8);
	Texture.SRGB = bSRGB;
	FTexture2DMipMap& Mip = Texture.Mips(0);
	void* Data = Mip.Data.Lock(LOCK_READ_WRITE);
	appMemcpy(Data, Pixels.GetData(), Pixels.Num() * sizeof(FColor));
	Mip.Data.Unlock();
}

class WxTexturePropertiesFrame : public WxTrackableFrame, public FViewportClient,
	public FSerializableObject, public FNotifyHook
{
public:
	explicit WxTexturePropertiesFrame(UTexture* InTexture)
		: WxTrackableFrame(GApp->EditorFrame, wxID_ANY, *InTexture->GetPathName(),
			wxDefaultPosition, wxSize(700, 520))
		, Texture(InTexture)
		, Viewport(NULL)
	{
		wxSplitterWindow* Layout = new wxSplitterWindow(this, wxID_ANY);
		Holder = new WxViewportHolder(Layout, wxID_ANY, 0);
		PropertyWindow = new WxPropertyWindow;
		PropertyWindow->Create(Layout, this);
		PropertyWindow->SetObject(Texture, TRUE, TRUE, TRUE, FALSE);
		Layout->SetMinimumPaneSize(1);
		Layout->SplitVertically(Holder, PropertyWindow, 420);
		wxBoxSizer* Sizer = new wxBoxSizer(wxVERTICAL);
		Sizer->Add(Layout, 1, wxEXPAND);
		SetSizer(Sizer);
		FWindowUtil::LoadPosSize(TEXT("DlgTextureProperties"), this);
	}

	~WxTexturePropertiesFrame() override
	{
		PropertyWindow->NotifyHook = NULL;
		FWindowUtil::SavePosSize(TEXT("DlgTextureProperties"), this);
		if (Viewport)
		{
			Holder->SetViewport(NULL);
			GEngine->Client->CloseViewport(Viewport);
		}
	}

	UBOOL Attach()
	{
		Viewport = GEngine->Client->CreateWindowChildViewport(this, static_cast<HWND>(Holder->GetHandle()));
		if (!Viewport)
		{
			return FALSE;
		}
		Holder->SetViewport(Viewport);
		Viewport->CaptureJoystickInput(FALSE);
		if (UTexture2D* Image = Cast<UTexture2D>(Texture))
		{
			Image->SetForceMipLevelsToBeResident(30.f);
			Image->WaitForStreaming();
		}
		CaptureRenderTargetCube();
		Viewport->Invalidate();
		return TRUE;
	}

	void Serialize(FArchive& Ar) override
	{
		Ar << Texture;
		for (INT Face = 0; Face < CubeFace_MAX; ++Face)
		{
			Ar << PreviewCubeFaces[Face];
		}
	}

	void Draw(FViewport* InViewport, FCanvas* Canvas) override
	{
		Clear(Canvas, FLinearColor(0.12f, 0.12f, 0.12f));
		const UTextureCube* Cube = Cast<UTextureCube>(Texture);
		const UBOOL bCube = Cube || Cast<UTextureRenderTargetCube>(Texture);
		const FLOAT Columns = bCube ? 4.f : 1.f;
		const FLOAT Rows = bCube ? 3.f : 1.f;
		FLOAT Width = Texture->GetSurfaceWidth();
		FLOAT Height = Texture->GetSurfaceHeight();
		if (Width <= 0 || Height <= 0)
		{
			return;
		}

		const FLOAT ViewWidth = InViewport->GetSizeX();
		const FLOAT ViewHeight = InViewport->GetSizeY();
		const FLOAT Scale = Min(1.f, Min(ViewWidth / (Columns * Width), ViewHeight / (Rows * Height)));
		Width *= Scale;
		Height *= Scale;
		const FLOAT X = (ViewWidth - Columns * Width) * 0.5f;
		const FLOAT Y = (ViewHeight - Rows * Height) * 0.5f;
		if (bCube)
		{
			static const INT XOffset[CubeFace_MAX] = { 2, 0, 1, 1, 1, 3 };
			static const INT YOffset[CubeFace_MAX] = { 1, 1, 0, 2, 1, 1 };
			for (INT Face = 0; Face < CubeFace_MAX; ++Face)
			{
				const UTexture2D* Image = Cube ? Cube->GetFace(Face) : PreviewCubeFaces[Face];
				if (Image && Image->Resource)
				{
					DrawTile(Canvas, X + XOffset[Face] * Width, Y + YOffset[Face] * Height,
						Width, Height, 0, 0, 1, 1, FLinearColor::White, Image->Resource);
				}
			}
		}
		else if (Texture->Resource)
		{
			DrawTile(Canvas, X, Y, Width, Height, 0, 0, 1, 1, FLinearColor::White, Texture->Resource);
		}
	}

	void NotifyPostChange(void*, UProperty*) override
	{
		Texture->MarkPackageDirty();
		if (Viewport)
		{
			CaptureRenderTargetCube();
			Viewport->Invalidate();
		}
	}

private:
	void CaptureRenderTargetCube()
	{
		UTextureRenderTargetCube* Cube = Cast<UTextureRenderTargetCube>(Texture);
		if (!Cube)
		{
			return;
		}
		FRenderTarget* Resource = Cube->GameThread_GetRenderTargetResource();
		const INT Size = Cube->SizeX;
		for (INT Face = 0; Face < CubeFace_MAX; ++Face)
		{
			PreviewCubeFaces[Face] = NULL;
			TArray<FColor> Pixels;
			if (Resource && Size > 0 && Resource->ReadPixels(Pixels,
				FReadSurfaceDataFlags(RCM_UNorm, static_cast<ECubeFace>(Face))) && Pixels.Num() == Size * Size)
			{
				UTexture2D* Image = ConstructObject<UTexture2D>(UTexture2D::StaticClass(),
					UObject::GetTransientPackage(), NAME_None, RF_Transient);
				SetTexturePixels(*Image, Size, Size, Pixels, Abs(Resource->GetDisplayGamma() - 1.f) >= KINDA_SMALL_NUMBER);
				Image->UpdateResource();
				PreviewCubeFaces[Face] = Image;
			}
		}
	}

	UTexture2D* PreviewCubeFaces[CubeFace_MAX] = {};
	UTexture* Texture;
	FViewport* Viewport;
	WxViewportHolder* Holder;
	WxPropertyWindow* PropertyWindow;
};

UBOOL ShowTextureProperties(UObject* Object)
{
	UTexture* Texture = Cast<UTexture>(Object);
	if (!Texture || !GEngine->Client)
	{
		return FALSE;
	}

	WxTexturePropertiesFrame* Frame = new WxTexturePropertiesFrame(Texture);
	if (!Frame->Attach())
	{
		Frame->Destroy();
		return FALSE;
	}
	Frame->Show();
	return TRUE;
}

UBOOL SelectAssetDestination(UObject* Source, const TCHAR* Caption, const TCHAR* Suffix,
	UPackage*& OutPackage, FName& OutName)
{
	wxDialog Dialog(GApp->EditorFrame, wxID_ANY, *LocalizeUnrealEd(Caption), wxDefaultPosition);
	wxBoxSizer* Layout = new wxBoxSizer(wxVERTICAL);
	WxPkgGrpNameCtrl* Location = new WxPkgGrpNameCtrl(&Dialog, wxID_ANY, NULL);
	Location->PkgCombo->SetValue(*Source->GetOutermost()->GetName());
	Location->GrpEdit->SetValue(Source->GetOuter() != Source->GetOutermost() ? *Source->GetFullGroupName(1) : TEXT(""));
	Location->NameEdit->SetValue(*FString::Printf(TEXT("%s%s"), *Source->GetName(), Suffix));
	Layout->Add(Location, 1, wxEXPAND | wxALL, 5);
	Layout->Add(Dialog.CreateStdDialogButtonSizer(wxOK | wxCANCEL), 0, wxEXPAND | wxALL, 5);
	Dialog.SetSizerAndFit(Layout);

	while (Dialog.ShowModal() == wxID_OK)
	{
		const FString Package = Location->PkgCombo->GetValue().c_str();
		const FString Group = Location->GrpEdit->GetValue().c_str();
		const FString Name = Location->NameEdit->GetValue().c_str();
		FString Reason;
		if (!Package.Len() || !Name.Len())
		{
			appMsgf(AMT_OK, TEXT("%s"), *LocalizeUnrealEd(TEXT("Error_InvalidInput")));
			continue;
		}
		if (!FIsValidObjectName(FName(*Name), Reason))
		{
			appMsgf(AMT_OK, TEXT("%s"), *Reason);
			continue;
		}
		const FString Destination = Group.Len() ? Package + TEXT(".") + Group : Package;
		UPackage* Existing = UObject::FindPackage(NULL, *Destination);
		const FName ObjectName(*Name);
		if (Existing && !FIsUniqueObjectName(ObjectName, Existing, Reason))
		{
			appMsgf(AMT_OK, TEXT("%s"), *Reason);
			continue;
		}
		OutPackage = UObject::CreatePackage(NULL, *Destination);
		OutName = ObjectName;
		return OutPackage != NULL;
	}
	return FALSE;
}

UBOOL ShowInTextureBrowser(UObject* Object)
{
	return !(Cast<UTexture>(Object) && Cast<UFont>(Object->GetOuter()));
}

UBOOL ShowInTextureAlphaBrowser(UObject* Object)
{
	const UTexture2D* Texture = Cast<UTexture2D>(Object);
	return Texture && (Texture->Format == PF_DXT3 || Texture->Format == PF_DXT5) && ShowInTextureBrowser(Object);
}

wxMenu* CreateTextureMenu()
{
	wxMenu* Menu = UE3::RetailUnrealEd::CreateAssetEditorMenu(*LocalizeUnrealEd(TEXT("TextureViewer")));
	Menu->Insert(1, ReimportTexture, *LocalizeUnrealEd(TEXT("ReimportTexture")));
	Menu->Insert(2, CreateTextureMaterial, *LocalizeUnrealEd(TEXT("CreateNewMaterial")));
	return Menu;
}

static const EObjectFlags AssetCreationFlags = RF_Public | RF_Standalone | RF_Transactional;

void ReimportSelectedTexture(UTexture* Texture)
{
	if (!Texture->SourceFilePath.Len())
	{
		GWarn->Logf(NAME_Warning, TEXT("%s has no texture source filename"), *Texture->GetPathName());
		return;
	}
	UTextureFactory* Factory = new UTextureFactory;
	UTextureFactory::SuppressImportOverwriteDialog();
	UObject* Imported = UFactory::StaticImportObject(Texture->GetClass(), Texture->GetOuter(),
		Texture->GetFName(), Texture->GetMaskedFlags(AssetCreationFlags), *Texture->SourceFilePath, NULL, Factory);
	if (Imported)
	{
		Imported->MarkPackageDirty();
		GCallbackEvent->Send(CALLBACK_TextureModified, Imported);
	}
}

void CreateMaterialForTexture(UTexture* Texture)
{
	FName MaterialName;
	UPackage* Package = NULL;
	if (!SelectAssetDestination(Texture, TEXT("CreateNewMaterial"), TEXT("_Mat"), Package, MaterialName))
	{
		return;
	}

	UMaterialFactoryNew* Factory = new UMaterialFactoryNew;
	UMaterial* Material = CastChecked<UMaterial>(Factory->FactoryCreateNew(
		UMaterial::StaticClass(), Package, MaterialName, AssetCreationFlags, NULL, GWarn));
	UMaterialExpressionTextureSample* Sample = ConstructObject<UMaterialExpressionTextureSample>(
		UMaterialExpressionTextureSample::StaticClass(), Material);
	Sample->Texture = Texture;
	Material->Expressions.AddItem(Sample);
	Sample->PostEditChange();
	Material->MarkPackageDirty();
	GCallbackEvent->Send(CALLBACK_RefreshEditor_AllBrowsers);
}

void InvokeTextureCommand(INT Command, TArray<UObject*>& Objects)
{
	for (INT Index = 0; Index < Objects.Num(); ++Index)
	{
		if (UTexture* Texture = Cast<UTexture>(Objects(Index)))
		{
			if (Command == ReimportTexture)
			{
				ReimportSelectedTexture(Texture);
			}
			else if (Command == CreateTextureMaterial)
			{
				CreateMaterialForTexture(Texture);
			}
		}
	}
}

UTexture2D* CreateTextureFromPixels(UPackage* Package, FName Name, INT Width, INT Height,
	const TArray<FColor>& Pixels, UBOOL bSRGB, UBOOL bNoAlpha)
{
	UTexture2D* Texture = ConstructObject<UTexture2D>(UTexture2D::StaticClass(), Package, Name, AssetCreationFlags);
	SetTexturePixels(*Texture, Width, Height, Pixels, bSRGB);
	Texture->SetUncompressedSourceArt(Pixels.GetData(), Pixels.Num() * sizeof(FColor));
	Texture->CompressSourceArt();
	Texture->CompressionNoAlpha = bNoAlpha;
	Texture->PostEditChange();
	return Texture;
}

void CreateTextureForRenderTarget(UTextureRenderTarget* Target)
{
	const UTextureRenderTarget2D* Target2D = Cast<UTextureRenderTarget2D>(Target);
	const UTextureRenderTargetCube* TargetCube = Cast<UTextureRenderTargetCube>(Target);
	if ((!Target2D && !TargetCube) || !Target->Resource)
	{
		return;
	}
	const INT Width = appTrunc(Target->GetSurfaceWidth());
	const INT Height = appTrunc(Target->GetSurfaceHeight());
	if (Width <= 0 || Height <= 0 || !appIsPowerOfTwo(Width) || !appIsPowerOfTwo(Height) ||
		(Target2D ? Target2D->Format : TargetCube->Format) != PF_A8R8G8B8)
	{
		return;
	}
	FName Name;
	UPackage* Package = NULL;
	if (!SelectAssetDestination(Target, TEXT("CreateStaticTextureE"), TEXT("_Tex"), Package, Name))
	{
		return;
	}

	FRenderTarget* Resource = Target->GameThread_GetRenderTargetResource();
	if (!Resource)
	{
		return;
	}
	const UBOOL bSRGB = Abs(Resource->GetDisplayGamma() - 1.f) >= KINDA_SMALL_NUMBER;
	TArray<FColor> Faces[CubeFace_MAX];
	const INT FaceCount = Target2D ? 1 : CubeFace_MAX;
	for (INT Face = 0; Face < FaceCount; ++Face)
	{
		const FReadSurfaceDataFlags Flags = Target2D ? FReadSurfaceDataFlags()
			: FReadSurfaceDataFlags(RCM_UNorm, static_cast<ECubeFace>(Face));
		if (!Resource->ReadPixels(Faces[Face], Flags) || Faces[Face].Num() != Width * Height)
		{
			return;
		}
	}
	UObject* Created = NULL;
	if (Target2D)
	{
		Created = CreateTextureFromPixels(Package, Name, Width, Height, Faces[0], bSRGB, FALSE);
	}
	else
	{
		static const TCHAR* const Names[CubeFace_MAX] =
			{ TEXT("PosX"), TEXT("NegX"), TEXT("PosY"), TEXT("NegY"), TEXT("PosZ"), TEXT("NegZ") };
		UTextureCube* Cube = ConstructObject<UTextureCube>(UTextureCube::StaticClass(), Package, Name, AssetCreationFlags);
		UTexture2D** FaceAssets[CubeFace_MAX] =
			{ &Cube->FacePosX, &Cube->FaceNegX, &Cube->FacePosY, &Cube->FaceNegY, &Cube->FacePosZ, &Cube->FaceNegZ };
		for (INT Face = 0; Face < CubeFace_MAX; ++Face)
		{
			const FName FaceName(*(Name.ToString() + Names[Face]));
			*FaceAssets[Face] = CreateTextureFromPixels(Package, FaceName, Width, Height, Faces[Face], bSRGB, TRUE);
		}
		Cube->SRGB = bSRGB;
		Cube->PostEditChange();
		Created = Cube;
	}
	Created->MarkPackageDirty();
	GCallbackEvent->Send(CALLBACK_RefreshEditor_AllBrowsers);
}
}

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class UGenericBrowserType_Texture : public UGenericBrowserType
{
	DECLARE_CLASS(UGenericBrowserType_Texture, UGenericBrowserType, 0, UnrealEd)
	void Init() override
	{
		SupportInfo.AddItem(FGenericBrowserTypeInfo(UTexture::StaticClass(), FColor(255, 0, 0),
			this, 0, CreateTextureMenu(), ShowInTextureBrowser));
	}
	UBOOL ShowObjectEditor(UObject* Object) override { return ShowTextureProperties(Object); }
	void InvokeCustomCommand(INT Command, TArray<UObject*>& Objects) override
	{
		InvokeTextureCommand(Command, Objects);
	}
};

class UGenericBrowserType_TextureWithAlpha : public UGenericBrowserType
{
	DECLARE_CLASS(UGenericBrowserType_TextureWithAlpha, UGenericBrowserType, 0, UnrealEd)
	void Init() override
	{
		SupportInfo.AddItem(FGenericBrowserTypeInfo(UTexture::StaticClass(), FColor(255, 0, 0),
			this, 0, CreateTextureMenu(), ShowInTextureAlphaBrowser));
	}
	UBOOL ShowObjectEditor(UObject* Object) override { return ShowTextureProperties(Object); }
	void InvokeCustomCommand(INT Command, TArray<UObject*>& Objects) override
	{
		InvokeTextureCommand(Command, Objects);
	}
};

class UGenericBrowserType_RenderTexture : public UGenericBrowserType
{
	DECLARE_CLASS(UGenericBrowserType_RenderTexture, UGenericBrowserType, 0, UnrealEd)
	void Init() override
	{
		wxMenu* Render2DMenu = UE3::RetailUnrealEd::CreateAssetEditorMenu(*LocalizeUnrealEd(TEXT("TextureViewer")));
		Render2DMenu->Insert(1, CreateStaticTexture, *LocalizeUnrealEd(TEXT("CreateStaticTextureE")));
		wxMenu* RenderCubeMenu = UE3::RetailUnrealEd::CreateAssetEditorMenu(*LocalizeUnrealEd(TEXT("TextureViewer")));
		RenderCubeMenu->Insert(1, CreateStaticTexture, *LocalizeUnrealEd(TEXT("CreateStaticTextureE")));
		SupportInfo.AddItem(FGenericBrowserTypeInfo(UTextureRenderTarget2D::StaticClass(), FColor(255, 0, 0), this, 0, Render2DMenu));
		SupportInfo.AddItem(FGenericBrowserTypeInfo(UTextureRenderTargetCube::StaticClass(), FColor(255, 0, 0), this, 0, RenderCubeMenu));
	}
	UBOOL ShowObjectEditor(UObject* Object) override { return ShowTextureProperties(Object); }
	void InvokeCustomCommand(INT Command, TArray<UObject*>& Objects) override
	{
		if (Command == CreateStaticTexture && Objects.Num())
		{
			if (UTextureRenderTarget* Target = Cast<UTextureRenderTarget>(Objects(0)))
			{
				CreateTextureForRenderTarget(Target);
			}
		}
	}
};

IMPLEMENT_CLASS(UGenericBrowserType_Texture)
IMPLEMENT_CLASS(UGenericBrowserType_TextureWithAlpha)
IMPLEMENT_CLASS(UGenericBrowserType_RenderTexture)

static_assert(sizeof(UGenericBrowserType_Texture) == 0x58);
static_assert(sizeof(UGenericBrowserType_TextureWithAlpha) == 0x58);
static_assert(sizeof(UGenericBrowserType_RenderTexture) == 0x58);

namespace UE3::RetailUnrealEd
{
UClass* StaticClassGenericBrowserType_Texture() { return UGenericBrowserType_Texture::StaticClass(); }
UClass* StaticClassGenericBrowserType_TextureWithAlpha() { return UGenericBrowserType_TextureWithAlpha::StaticClass(); }
UClass* StaticClassGenericBrowserType_RenderTexture() { return UGenericBrowserType_RenderTexture::StaticClass(); }
}
