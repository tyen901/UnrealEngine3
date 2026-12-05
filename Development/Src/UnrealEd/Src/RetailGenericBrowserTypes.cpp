#include "RetailEditorFrame.h"
#include "RetailUnrealEdEngine.h"
class WxPropertyWindowHost;
#include "PropertyWindow.h"
#include "RetailGenericBrowserTypes.h"
#include "EngineAnimClasses.h"
#include "EngineMaterialClasses.h"
#include "EnginePrefabClasses.h"
#include "EngineSequenceClassesProfile.h"
#include "UISequence.h"
#include "UnSelection.h"
#include "UnTerrain.h"

#define IMPLEMENT_BROWSER_TYPE(Name) \
	IMPLEMENT_CLASS(U##Name); \
	static_assert(sizeof(U##Name) == 0x58); \
	namespace UE3::RetailUnrealEd { UClass* StaticClass##Name() { return U##Name::StaticClass(); } }

IMPLEMENT_BROWSER_TYPE(GenericBrowserType)
IMPLEMENT_BROWSER_TYPE(GenericBrowserType_Custom)
IMPLEMENT_BROWSER_TYPE(GenericBrowserType_All)
IMPLEMENT_BROWSER_TYPE(GenericBrowserType_CurveEdPresetCurve)
IMPLEMENT_BROWSER_TYPE(GenericBrowserType_MaterialLackingPhysMat)
IMPLEMENT_BROWSER_TYPE(GenericBrowserType_Sequence)
IMPLEMENT_BROWSER_TYPE(GenericBrowserType_TerrainLayer)
IMPLEMENT_BROWSER_TYPE(GenericBrowserType_TerrainMaterial)
IMPLEMENT_BROWSER_TYPE(GenericBrowserType_SpeedTree)
IMPLEMENT_BROWSER_TYPE(GenericBrowserType_MorphWeightSequence)
IMPLEMENT_BROWSER_TYPE(GenericBrowserType_PhysicalMaterial)
IMPLEMENT_BROWSER_TYPE(GenericBrowserType_Prefab)
#undef IMPLEMENT_BROWSER_TYPE

static_assert(sizeof(FGenericBrowserTypeInfo) == 0x1c);
static_assert(offsetof(FGenericBrowserTypeInfo, ContextMenu) == 0x10);
static_assert(offsetof(FGenericBrowserTypeInfo, BrowserType) == 0x14);
static_assert(offsetof(FGenericBrowserTypeInfo, IsSupportedCallback) == 0x18);
static_assert(offsetof(UGenericBrowserType, Description) == 0x3c);
static_assert(offsetof(UGenericBrowserType, SupportInfo) == 0x48);
static_assert(offsetof(UGenericBrowserType, BorderColor) == 0x54);

UBOOL FGenericBrowserTypeInfo::Supports(UObject* Object) const
{
	return Object->IsA(Class) && Object->HasAllFlags(RequiredFlags) &&
		(!IsSupportedCallback || IsSupportedCallback(Object));
}

UBOOL UGenericBrowserType::Supports(UObject* Object) const
{
	check(Object);
	for (INT Index = 0; Index < SupportInfo.Num(); ++Index)
	{
		if (SupportInfo(Index).Supports(Object))
			return TRUE;
	}
	return FALSE;
}

FColor UGenericBrowserType::GetBorderColor(UObject* Object) const
{
	check(Object);
	for (INT Index = 0; Index < SupportInfo.Num(); ++Index)
	{
		if (SupportInfo(Index).Supports(Object))
			return SupportInfo(Index).BorderColor;
	}
	return FColor(255,255,255);
}

static WxPropertyWindowFrame& GetObjectPropertyWindow()
{
	if (!GApp->ObjectPropertyWindow)
	{
		GApp->ObjectPropertyWindow = new WxPropertyWindowFrame;
		GApp->ObjectPropertyWindow->Create(GApp->EditorFrame, wxID_ANY, GUnrealEd);
		GApp->ObjectPropertyWindow->SetSize(64, 64, 350, 600);
	}
	return *GApp->ObjectPropertyWindow;
}

UBOOL UGenericBrowserType::ShowObjectEditor()
{
	UBOOL bOpened = FALSE;
	for (USelection::TObjectIterator It(GEditor->GetSelectedObjects()->ObjectItor()); It; ++It)
	{
		UObject* Object = *It;
		for (INT Index = 0; Index < SupportInfo.Num(); ++Index)
		{
			if (Object && SupportInfo(Index).Supports(Object) && ShowObjectEditor(Object))
			{
				bOpened = TRUE;
				break;
			}
		}
	}
	return bOpened;
}

UBOOL UGenericBrowserType::ShowObjectEditor(UObject* Object)
{
	return ShowObjectProperties(Object);
}

UBOOL UGenericBrowserType::ShowObjectProperties(UObject* Object)
{
	WxPropertyWindowFrame& Window = GetObjectPropertyWindow();
	Window.SetObject(Object, EPropertyWindowFlags::Sorted | EPropertyWindowFlags::ShouldShowCategories);
	Window.Show();
	return TRUE;
}

UBOOL UGenericBrowserType::ShowObjectProperties(const TArray<UObject*>& Objects)
{
	WxPropertyWindowFrame& Window = GetObjectPropertyWindow();
	Window.SetObjectArray(Objects, EPropertyWindowFlags::Sorted | EPropertyWindowFlags::ShouldShowCategories);
	Window.Show();
	return TRUE;
}

void UGenericBrowserType::InvokeCustomCommand(INT Command)
{
	for (INT Index = 0; Index < SupportInfo.Num(); ++Index)
	{
		TArray<UObject*> Objects;
		for (USelection::TObjectIterator It(GEditor->GetSelectedObjects()->ObjectItor()); It; ++It)
		{
			if (*It && SupportInfo(Index).Supports(*It))
				Objects.AddItem(*It);
		}
		if (Objects.Num())
			InvokeCustomCommand(Command, Objects);
	}
}

void UGenericBrowserType::DoubleClick(UObject* Object)
{
	if (Supports(Object))
		ShowObjectEditor(Object);
}

void UGenericBrowserType::DoubleClick()
{
	for (INT Index = 0; Index < SupportInfo.Num(); ++Index)
	{
		for (USelection::TObjectIterator It(GEditor->GetSelectedObjects()->ObjectItor()); It; ++It)
		{
			if (*It && SupportInfo(Index).Supports(*It))
				DoubleClick(*It);
		}
	}
}

UBOOL UGenericBrowserType::IsSavePackageAllowed(UPackage* Package)
{
	if (!Package)
		return TRUE;

	TArray<UObject*> Standalone;
	for (TObjectIterator<UObject> It; It; ++It)
	{
		if (It->IsIn(Package) && It->HasAnyFlags(RF_Standalone) && It->GetClass() != UObjectRedirector::StaticClass())
			Standalone.AddItem(*It);
	}
	for (INT Index = 0; Index < SupportInfo.Num(); ++Index)
	{
		UGenericBrowserType* Browser = SupportInfo(Index).BrowserType;
		if (Browser && !Browser->IsSavePackageAllowed(Package, Standalone))
			return FALSE;
	}
	return TRUE;
}

UGenericBrowserType* UGenericBrowserType_Custom::FindBrowserType(UObject* Object) const
{
	check(Object);
	for (INT Index = 0; Index < SupportInfo.Num(); ++Index)
	{
		const FGenericBrowserTypeInfo& Info = SupportInfo(Index);
		if (!Info.Supports(Object))
			continue;

		if (Info.BrowserType)
		{
			return !Info.BrowserType->IsA(StaticClass()) && Info.BrowserType->Supports(Object)
				? Info.BrowserType : NULL;
		}
		for (TObjectIterator<UGenericBrowserType> It; It; ++It)
		{
			if (!It->IsA(StaticClass()) && It->Supports(Object))
				return *It;
		}
		break;
	}
	return NULL;
}

UBOOL UGenericBrowserType_Custom::ShowObjectEditor()
{
	UBOOL bOpened = FALSE;
	for (USelection::TObjectIterator It(GEditor->GetSelectedObjects()->ObjectItor()); It; ++It)
	{
		if (UGenericBrowserType* Browser = FindBrowserType(*It))
			bOpened = Browser->ShowObjectEditor(*It);
	}
	return bOpened;
}

UBOOL UGenericBrowserType_Custom::ShowObjectEditor(UObject* Object)
{
	UGenericBrowserType* Browser = FindBrowserType(Object);
	return Browser && Browser->ShowObjectEditor(Object);
}

UBOOL UGenericBrowserType_Custom::ShowObjectProperties(const TArray<UObject*>& Objects)
{
	UBOOL bOpened = FALSE;
	for (TObjectIterator<UGenericBrowserType> It; It; ++It)
	{
		if (It->IsA(StaticClass()))
			continue;
		TArray<UObject*> Matches;
		for (INT Index = 0; Index < Objects.Num(); ++Index)
		{
			UObject* Object = Objects(Index);
			if (Object && Supports(Object) && It->Supports(Object))
				Matches.AddUniqueItem(Object);
		}
		if (Matches.Num() && It->ShowObjectProperties(Matches))
			bOpened = TRUE;
	}
	return bOpened;
}

void UGenericBrowserType_Custom::InvokeCustomCommand(INT Command)
{
	for (USelection::TObjectIterator It(GEditor->GetSelectedObjects()->ObjectItor()); It; ++It)
	{
		if (UGenericBrowserType* Browser = FindBrowserType(*It))
		{
			TArray<UObject*> Objects;
			Objects.AddItem(*It);
			Browser->InvokeCustomCommand(Command, Objects);
		}
	}
}

void UGenericBrowserType_Custom::DoubleClick()
{
	for (USelection::TObjectIterator It(GEditor->GetSelectedObjects()->ObjectItor()); It; ++It)
	{
		if (UGenericBrowserType* Browser = FindBrowserType(*It))
			Browser->DoubleClick(*It);
	}
}

void UGenericBrowserType_All::Init()
{
	for (TObjectIterator<UGenericBrowserType> It; It; ++It)
	{
		if (It->IsA(UGenericBrowserType_Custom::StaticClass()))
			continue;
		for (INT Src = 0; Src < It->SupportInfo.Num(); ++Src)
		{
			const FGenericBrowserTypeInfo& Info = It->SupportInfo(Src);
			INT Dest = 0;
			for (; Dest < SupportInfo.Num(); ++Dest)
			{
				UClass* Existing = SupportInfo(Dest).Class;
				if (Info.Class == Existing || Info.Class->IsChildOf(Existing))
					break;
			}
			if (Dest == SupportInfo.Num())
				SupportInfo.AddItem(Info);
			else if (Info.Class != SupportInfo(Dest).Class)
				SupportInfo.InsertItem(Info, Dest);
		}
	}
}

void UGenericBrowserType_CurveEdPresetCurve::Init()
{
	SupportInfo.AddItem(FGenericBrowserTypeInfo(UCurveEdPresetCurve::StaticClass(), FColor(200,128,128), this));
}

static UBOOL LacksPhysicalMaterial(UObject* Object)
{
	UMaterial* Material = Cast<UMaterial>(Object);
	return Material && !Material->PhysMaterial;
}

void UGenericBrowserType_MaterialLackingPhysMat::Init()
{
	SupportInfo.AddItem(FGenericBrowserTypeInfo(UMaterial::StaticClass(), FColor(128,128,200), this, 0, NULL, LacksPhysicalMaterial));
}

static UBOOL SupportsLevelSequence(UObject* Object)
{
	return Cast<USequence>(Object) && !Object->IsA(UUISequence::StaticClass());
}

void UGenericBrowserType_Sequence::Init()
{
	SupportInfo.AddItem(FGenericBrowserTypeInfo(USequence::StaticClass(), FColor(255,255,255), this, 0, NULL, SupportsLevelSequence));
}

void UGenericBrowserType_TerrainLayer::Init()
{
	SupportInfo.AddItem(FGenericBrowserTypeInfo(UTerrainLayerSetup::StaticClass(), FColor(128,192,255), this));
}

void UGenericBrowserType_TerrainMaterial::Init()
{
	SupportInfo.AddItem(FGenericBrowserTypeInfo(UTerrainMaterial::StaticClass(), FColor(192,255,192), this));
}

void UGenericBrowserType_MorphWeightSequence::Init()
{
	SupportInfo.AddItem(FGenericBrowserTypeInfo(UMorphWeightSequence::StaticClass(), FColor(128,192,0), this));
}

UBOOL UGenericBrowserType_MorphWeightSequence::ShowObjectEditor(UObject*)
{
	return TRUE;
}

void UGenericBrowserType_PhysicalMaterial::Init()
{
	SupportInfo.AddItem(FGenericBrowserTypeInfo(UPhysicalMaterial::StaticClass(), FColor(200,192,128), this));
}

UBOOL UGenericBrowserType_PhysicalMaterial::ShowObjectEditor(UObject* Object)
{
	WxPropertyWindowFrame* Window = new WxPropertyWindowFrame;
	Window->Create(GApp->EditorFrame, wxID_ANY);
	Window->AllowClose();
	Window->SetObject(Object, EPropertyWindowFlags::Sorted | EPropertyWindowFlags::ShouldShowCategories);
	Window->SetTitle(*FString::Printf(LocalizeSecure(LocalizeUnrealEd(TEXT("PhysicalMaterial_F")), *Object->GetPathName())));
	Window->Show();
	return TRUE;
}

void UGenericBrowserType_Prefab::Init()
{
	SupportInfo.AddItem(FGenericBrowserTypeInfo(UPrefab::StaticClass(), FColor(255,128,128), this));
}

UBOOL UGenericBrowserType_Prefab::ShowObjectEditor(UObject*)
{
	return TRUE;
}

void UGenericBrowserType_SpeedTree::Init() {}
UBOOL UGenericBrowserType_SpeedTree::ShowObjectEditor(UObject*) { return FALSE; }
