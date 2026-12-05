#include "RetailEditorFrame.h"
#include "Cascade.h"
#include "RetailAssetEditorLaunch.h"
#include "RetailGenericBrowserTypes.h"
#include "Properties.h"

IMPLEMENT_CLASS(UCascadePreviewComponent);
IMPLEMENT_CLASS(UCascadeParticleSystemComponent);

static_assert(sizeof(UCascadePreviewComponent) == 0x1c0);
static_assert(offsetof(UCascadePreviewComponent, CascadePtr) == 0x1bc);
static_assert(sizeof(UCascadeParticleSystemComponent) == 0x240);
static_assert(offsetof(UCascadeParticleSystemComponent, CascadePreviewViewportPtr) == 0x23c);

UBOOL UCascadeParticleSystemComponent::SingleLineCheck(FCheckResult& Hit, AActor*, const FVector& End,
	const FVector& Start, DWORD TraceFlags, const FVector& Extent)
{
	UStaticMeshComponent* Floor = CascadePreviewViewportPtr ? CascadePreviewViewportPtr->FloorComponent : NULL;
	if (!Floor || Floor->HiddenEditor)
	{
		return TRUE;
	}
	Hit = FCheckResult(1.f);
	return Floor->LineCheck(Hit, End, Start, Extent, TraceFlags);
}

namespace UE3::RetailUnrealEd
{
UClass* StaticClassCascadePreviewComponent() { return UCascadePreviewComponent::StaticClass(); }
UClass* StaticClassCascadeParticleSystemComponent() { return UCascadeParticleSystemComponent::StaticClass(); }

void OpenParticleSystemEditor(UParticleSystem* ParticleSystem)
{
	(new WxCascade(GApp->EditorFrame, wxID_ANY, ParticleSystem))->Show(TRUE);
}
}

BEGIN_EVENT_TABLE(WxCascadeViewport, wxWindow)
	EVT_SIZE(WxCascadeViewport::OnSize)
END_EVENT_TABLE()

WxCascadeViewport::WxCascadeViewport(wxWindow* Parent, FViewportClient* InClient)
	: wxWindow(Parent, wxID_ANY)
	, Viewport(GEngine->Client->CreateWindowChildViewport(InClient, GetHandle()))
{
	Viewport->CaptureJoystickInput(FALSE);
}

WxCascadeViewport::~WxCascadeViewport()
{
	Close();
}

void WxCascadeViewport::Close()
{
	if (Viewport)
	{
		GEngine->Client->CloseViewport(Viewport);
		Viewport = NULL;
	}
}

void WxCascadeViewport::OnSize(wxSizeEvent& Event)
{
	if (Viewport)
	{
		const wxSize NewSize = Event.GetSize();
		::MoveWindow(static_cast<HWND>(Viewport->GetWindow()), 0, 0, NewSize.x, NewSize.y, TRUE);
	}
	Event.Skip();
}

WxCascade::WxCascade(wxWindow* InParent, wxWindowID InID, UParticleSystem* InPartSys)
	: WxTrackableFrame(InParent, InID, *LocalizeUnrealEd(TEXT("Cascade")), wxDefaultPosition, wxDefaultSize,
		wxDEFAULT_FRAME_STYLE | wxFRAME_FLOAT_ON_PARENT | wxFRAME_NO_TASKBAR, *InPartSys->GetPathName())
	, FDockingParent(this)
	, PartSys(InPartSys)
	, EditorOptions(ConstructObject<UCascadeOptions>(UCascadeOptions::StaticClass()))
	, PreviewVC(NULL)
{
	PartSys->EditorLODSetting = 0;
	PartSys->SetupLODValidity();
	PartSys->SetFlags(RF_Transactional);

	PropertyWindow = new WxPropertyWindow;
	PropertyWindow->Create(this, this);
	Select(NULL, NULL);

	PreviewVC = new FCascadePreviewViewportClient(this);
	PreviewWindow = new WxCascadeViewport(this, PreviewVC);
	PreviewVC->Viewport = PreviewWindow->Viewport;

	EmitterVC = new FCascadeEmitterEdViewportClient(this);
	EmitterWindow = new WxCascadeViewport(this, EmitterVC);

	FWindowUtil::LoadPosSize(TEXT("CascadeEditor"), this, 256, 256, 1024, 768);
	PreviewVC->PreviewScene.LoadSettings(TEXT("CascadeEditor"));
	AddDockingWindow(PreviewWindow, FDockingParent::DH_Left, *LocalizeUnrealEd(TEXT("Preview")));
	AddDockingWindow(PropertyWindow, FDockingParent::DH_Bottom, *LocalizeUnrealEd(TEXT("Properties")));
	AddDockingWindow(EmitterWindow, FDockingParent::DH_None, NULL);
	SetDockHostSize(FDockingParent::DH_Left, 500);
	LoadDockingLayout();

	SetTitle(*FString::Printf(LocalizeSecure(LocalizeUnrealEd(TEXT("CascadeCaption_F")), *PartSys->GetName())));
}

WxCascade::~WxCascade()
{
	SaveDockingLayout();
	FWindowUtil::SavePosSize(TEXT("CascadeEditor"), this);
	PreviewVC->PreviewScene.SaveSettings(TEXT("CascadeEditor"));

	EmitterWindow->Close();
	PreviewWindow->Close();
	PreviewVC->Viewport = NULL;
	delete EmitterVC;
	delete PreviewVC;
}

void WxCascade::Serialize(FArchive& Ar)
{
	Ar << EditorOptions << PartSys << SelectedEmitter << SelectedModule;
	if (PreviewVC)
	{
		Ar << PreviewVC->PreviewScene;
	}
}

void WxCascade::Tick(FLOAT DeltaTime)
{
	if (!GIsPlayInEditorWorld && PreviewVC)
	{
		PreviewVC->TickPreview(DeltaTime);
		PreviewWindow->Viewport->Invalidate();
	}
}

void WxCascade::Select(UParticleEmitter* Emitter, UParticleModule* Module)
{
	SelectedEmitter = Emitter;
	SelectedModule = Module;
	UObject* Selection = Module ? static_cast<UObject*>(Module)
		: Emitter ? static_cast<UObject*>(Emitter) : static_cast<UObject*>(PartSys);

	Selection->SetFlags(RF_Transactional);
	PropertyWindow->SetObject(Selection, TRUE, TRUE, TRUE, FALSE);
	if (EmitterWindow)
	{
		EmitterWindow->Viewport->Invalidate();
	}
}

void WxCascade::NotifyPreChange(void*, UProperty*)
{
	GEditor->BeginTransaction(*LocalizeUnrealEd(TEXT("Properties")));
	for (INT Index = 0; Index < PropertyWindow->GetObjects().Num(); ++Index)
	{
		PropertyWindow->GetObjects()(Index)->Modify();
	}
}

void WxCascade::NotifyPostChange(void*, UProperty*)
{
	GEditor->EndTransaction();
	PartSys->MarkPackageDirty();
	PreviewVC->Restart();
	EmitterWindow->Viewport->Invalidate();
}

namespace
{
enum { BrowserProperties = 0x205c, BrowserCopyParticleParameters = 0x3936 };
}

class UGenericBrowserType_ParticleSystem : public UGenericBrowserType
{
	DECLARE_BASE_CLASS(UGenericBrowserType_ParticleSystem,UGenericBrowserType,0,CASTCLASS_None,UnrealEd)
	DECLARE_SERIALIZER_AND_DTOR(UGenericBrowserType_ParticleSystem)
	enum { IsIntrinsic = 0 };
	DECLARE_INTRINSIC_CONSTRUCTOR(UGenericBrowserType_ParticleSystem)

	void Init() override;
	UBOOL ShowObjectEditor(UObject* Object) override;
	void InvokeCustomCommand(INT Command, TArray<UObject*>& Objects) override;
};

IMPLEMENT_CLASS(UGenericBrowserType_ParticleSystem);
static_assert(sizeof(UGenericBrowserType_ParticleSystem) == 0x58);

void UGenericBrowserType_ParticleSystem::Init()
{
	static wxMenu* Menu = []
	{
		wxMenu* Items = UE3::RetailUnrealEd::CreateAssetEditorMenu(*LocalizeUnrealEd(TEXT("ObjectContext_EditUsingCascade")));
		Items->InsertSeparator(1);
		Items->Insert(2, BrowserProperties, *LocalizeUnrealEd(TEXT("ObjectContext_EditProperties")));
		Items->InsertSeparator(3);
		Items->Insert(4, BrowserCopyParticleParameters, *LocalizeUnrealEd(TEXT("ObjectContext_CopyParticleParameters")));
		return Items;
	}();
	SupportInfo.AddItem(FGenericBrowserTypeInfo(UParticleSystem::StaticClass(), FColor(255, 255, 255), this, 0, Menu));
}

UBOOL UGenericBrowserType_ParticleSystem::ShowObjectEditor(UObject* Object)
{
	UParticleSystem* System = Cast<UParticleSystem>(Object);
	if (!System)
	{
		return FALSE;
	}
	const FString Name = System->GetPathName();
	const wxWindowList& Windows = GApp->EditorFrame->GetChildren();
	for (wxWindowList::compatibility_iterator Child = Windows.GetFirst(); Child; Child = Child->GetNext())
	{
		wxWindow* Window = Child->GetData();
		if (Window->IsKindOf(CLASSINFO(wxFrame)) && appStricmp(Window->GetName().c_str(), *Name) == 0)
		{
			Window->Show(TRUE);
			Window->Raise();
			return FALSE;
		}
	}
	UE3::RetailUnrealEd::OpenParticleSystemEditor(System);
	return TRUE;
}

void UGenericBrowserType_ParticleSystem::InvokeCustomCommand(INT Command, TArray<UObject*>& Objects)
{
	if (Command != BrowserCopyParticleParameters)
	{
		return;
	}
	for (INT Index = 0; Index < Objects.Num(); ++Index)
	{
		UParticleSystem* System = Cast<UParticleSystem>(Objects(Index));
		if (!System)
		{
			continue;
		}
		const FString Name = System->GetPathName();
		debugf(TEXT("Copy particle parameters - %s"), *Name);

		TArray<TArray<FString> > SystemParameters;
		TArray<TArray<FString> > ParticleParameters;
		System->GetParametersUtilized(SystemParameters, ParticleParameters);
		FString Clipboard = FString::Printf(TEXT("ParticleSystem parameters for %s\n"), *Name);
		for (INT EmitterIndex = 0; EmitterIndex < System->Emitters.Num(); ++EmitterIndex)
		{
			UParticleEmitter* Emitter = System->Emitters(EmitterIndex);
			Clipboard += FString::Printf(TEXT("\tEmitter %2d - %s\n"), EmitterIndex,
				Emitter ? *Emitter->GetEmitterName().ToString() : TEXT("* EMPTY *"));
			const auto AppendParameters = [&](const TCHAR* Heading, const TArray<FString>& Parameters)
			{
				if (Parameters.Num())
				{
					Clipboard += Heading;
					for (INT Parameter = 0; Parameter < Parameters.Num(); ++Parameter)
					{
						Clipboard += FString::Printf(TEXT("\t\t\t%s"), *Parameters(Parameter));
					}
				}
			};
			AppendParameters(TEXT("\t\tParticleSysParam List\n"), SystemParameters(EmitterIndex));
			AppendParameters(TEXT("\t\tParticleParameter List\n"), ParticleParameters(EmitterIndex));
		}
		appClipboardCopy(*Clipboard);
	}
}

namespace UE3::RetailUnrealEd
{
UClass* StaticClassGenericBrowserType_ParticleSystem() { return UGenericBrowserType_ParticleSystem::StaticClass(); }
}
