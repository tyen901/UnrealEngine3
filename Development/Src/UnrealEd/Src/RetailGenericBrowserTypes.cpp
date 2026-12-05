#include "RetailEditorFrame.h"
#include "RetailUnrealEdEngine.h"
#include "Properties.h"
#include "RetailGenericBrowserTypes.h"
#include "RetailUISceneManager.h"
#include "UIObject.h"
#include "UIScene.h"
#include "UIPrefabScene.h"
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

IMPLEMENT_CLASS(UGenericBrowserType_UIScene);
static_assert(sizeof(UGenericBrowserType_UIScene) == 0x5c);

namespace UE3::RetailUnrealEd
{
UClass* StaticClassGenericBrowserType_UIScene() { return UGenericBrowserType_UIScene::StaticClass(); }
}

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
		GApp->ObjectPropertyWindow->Create(GApp->EditorFrame, wxID_ANY, TRUE, GUnrealEd);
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
	Window.GetPropertyWindow().SetObject(Object, TRUE, TRUE, TRUE, FALSE);
	Window.Show();
	return TRUE;
}

UBOOL UGenericBrowserType::ShowObjectProperties(const TArray<UObject*>& Objects)
{
	WxPropertyWindowFrame& Window = GetObjectPropertyWindow();
	Window.GetPropertyWindow().SetObjectArray(Objects, TRUE, TRUE, TRUE, FALSE);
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
	Window->Create(GApp->EditorFrame, wxID_ANY, FALSE);
	Window->SetAllowClose(TRUE);
	Window->GetPropertyWindow().SetObject(Object, TRUE, TRUE, TRUE, FALSE);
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

void UGenericBrowserType_UIScene::Init()
{
	SupportInfo.AddItem(FGenericBrowserTypeInfo(UUIScene::StaticClass(), FColor(30, 170, 200), this));
	SceneManager = UE3::RetailUnrealEd::GetUISceneManager();
}

UBOOL UGenericBrowserType_UIScene::ShowObjectEditor(UObject* Object)
{
	UUIScene* Scene = Cast<UUIScene>(Object);
	return Scene != NULL ? SceneManager->OpenScene(Scene) : FALSE;
}

static void GatherDeprecatedWidgets(UUIScreenObject& Root, TArray<UUIScreenObject*>& Widgets)
{
	if (Root.GetClass()->HasAnyClassFlags(CLASS_Deprecated))
	{
		Widgets.AddItem(&Root);
	}
	for (INT Index = 0; Index < Root.Children.Num(); ++Index)
	{
		GatherDeprecatedWidgets(*Root.Children(Index), Widgets);
	}
}

static UBOOL CheckDeprecatedWidgetSave(UPackage* Package, const TArray<UUIScreenObject*>& DeprecatedWidgets)
{
	if (DeprecatedWidgets.Num() == 0)
	{
		return TRUE;
	}

	GWarn->Logf(NAME_Warning, TEXT("Unable to save package '%s' because the following widgets have a deprecated class.  They must be deleted before this package can be saved:"), *Package->GetName());
	for (INT Index = 0; Index < DeprecatedWidgets.Num(); ++Index)
	{
		const UUIScreenObject& Widget = *DeprecatedWidgets(Index);
		GWarn->Logf(NAME_Warning, TEXT("%s (%s)"), *Widget.GetPathName(), *Widget.GetClass()->GetName());
	}
	return FALSE;
}

UBOOL UGenericBrowserType_UIScene::IsSavePackageAllowed(UPackage* Package, TArray<UObject*>& Objects)
{
	TArray<UUIScreenObject*> DeprecatedWidgets;
	for (INT Index = 0; Index < Objects.Num(); ++Index)
		if (UUIScene* Scene = Cast<UUIScene>(Objects(Index)))
			GatherDeprecatedWidgets(*Scene, DeprecatedWidgets);
	return CheckDeprecatedWidgetSave(Package, DeprecatedWidgets);
}

class UGenericBrowserType_UIArchetype : public UGenericBrowserType_Archetype
{
	DECLARE_CLASS(UGenericBrowserType_UIArchetype,UGenericBrowserType_Archetype,0,UnrealEd)
	UUISceneManager* SceneManager;

	void Init() override
	{
		SupportInfo.AddItem(FGenericBrowserTypeInfo(UUIPrefab::StaticClass(), FColor(30,170,200), this, RF_ArchetypeObject));
		SceneManager = UE3::RetailUnrealEd::GetUISceneManager();
	}

	UBOOL ShowObjectEditor(UObject* Object) override
	{
		UUIPrefab* Prefab = Cast<UUIPrefab>(Object);
		if (!Prefab)
			return FALSE;
		check(Prefab->HasAnyFlags(RF_ArchetypeObject));
		UUIScene* Scene = Prefab->GetScene();
		if (!Scene)
		{
			const FName SceneName(*FString::Printf(TEXT("%s_%s"), *Prefab->GetName(), *Prefab->GetOuter()->GetName()));
			Scene = ConstructObject<UUIPrefabScene>(UUIPrefabScene::StaticClass(), GetTransientPackage(),
				SceneName, RF_Transient | RF_Transactional);
			Scene->SceneTag = SceneName;
			if (Scene->InsertChild(Prefab, INDEX_NONE, TRUE) == INDEX_NONE)
				return FALSE;
		}
		return SceneManager->OpenScene(Scene);
	}

	UBOOL IsSavePackageAllowed(UPackage* Package, TArray<UObject*>& Objects) override
	{
		TArray<UUIScreenObject*> DeprecatedWidgets;
		for (INT Index = 0; Index < Objects.Num(); ++Index)
			if (UUIPrefab* Prefab = Cast<UUIPrefab>(Objects(Index)))
				GatherDeprecatedWidgets(*Prefab, DeprecatedWidgets);
		return CheckDeprecatedWidgetSave(Package, DeprecatedWidgets);
	}

	UBOOL NotifyPreDeleteObject(UObject* Object) override
	{
		if (UUIPrefab* Prefab = Cast<UUIPrefab>(Object))
			if (UUIScene* Scene = Prefab->GetScene())
				SceneManager->CloseScene(Scene);
		return TRUE;
	}
};

IMPLEMENT_CLASS(UGenericBrowserType_UIArchetype);
static_assert(sizeof(UGenericBrowserType_UIArchetype) == 0x5c);
static_assert(offsetof(UGenericBrowserType_UIArchetype, SceneManager) == 0x58);

namespace UE3::RetailUnrealEd
{
UClass* StaticClassGenericBrowserType_UIArchetype() { return UGenericBrowserType_UIArchetype::StaticClass(); }
}

UBOOL UGenericBrowserType_UIScene::NotifyPreDeleteObject(UObject* Object)
{
	if (UUIScene* Scene = Cast<UUIScene>(Object))
	{
		SceneManager->CloseScene(Scene);
	}
	return TRUE;
}


UBOOL UUnrealEdEngine::CanSavePackage(UPackage* Package)
{
	if (GetBrowserManager()->GetBrowserPane(TEXT("GenericBrowser")))
	{
		for (TObjectIterator<UGenericBrowserType_All> BrowserType; BrowserType; ++BrowserType)
		{
			if (!BrowserType->HasAnyFlags(RF_ClassDefaultObject))
			{
				return BrowserType->IsSavePackageAllowed(Package);
			}
		}
	}
	return TRUE;
}
