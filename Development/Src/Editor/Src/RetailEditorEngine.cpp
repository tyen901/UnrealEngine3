#include "../../UnrealEd/Inc/Editor.h"
#include "BSPOps.h"
#include "../Inc/CubeBuilder.h"
#include "../../UnrealEd/Inc/UnEdTran.h"
#include "../../UnrealEd/Inc/UnEdViewport.h"
#include "../../UnrealEd/Inc/RetailEditorModes.h"
#include "EditorTransactions.inl"

UEditorEngine* GEditor;

static USelection* GSelectedActors;
static USelection* GSelectedObjects;

IMPLEMENT_CLASS(UEditorEngine);

static_assert(sizeof(UEngine) == 0x3ac);
static_assert(offsetof(UEngine, GamePlayers) == 0x2bc);
static_assert(offsetof(UEngine, DeferredCommands) == 0x2cc);
static_assert(offsetof(UEngine, DebugManager) == 0x2e4);
static_assert(sizeof(FEditorConstraints) == 0x50);
static_assert(sizeof(UEditorEngine) == 0x55c);
static_assert(offsetof(UEditorEngine, TempModel) == 0x3b0);
static_assert(offsetof(UEditorEngine, Trans) == 0x3b4);
static_assert(offsetof(UEditorEngine, ParentContext) == 0x408);
static_assert(offsetof(UEditorEngine, ClickPlane) == 0x418);
static_assert(offsetof(UEditorEngine, ViewportClients) == 0x434);
static_assert(offsetof(UEditorEngine, Constraints) == 0x448);
static_assert(offsetof(UEditorEngine, EditPackages) == 0x4c0);
static_assert(offsetof(UEditorEngine, EditPackagesInPath) == 0x4cc);
static_assert(offsetof(UEditorEngine, EditPackagesOutPath) == 0x4d8);
static_assert(offsetof(UEditorEngine, FRScriptOutputPath) == 0x4e4);
static_assert(offsetof(UEditorEngine, StreamingBoundsTexture) == 0x558);

void UEditorEngine::StaticConstructor()
{
}

namespace UE3::EngineStartup
{
void InitializeBase(UEngine& Engine);
}

namespace UE3::RetailEditor
{
void CreateAssetOnlyEngine()
{
	UClass* Class = UObject::StaticLoadClass(UEditorEngine::StaticClass(), NULL,
		TEXT("engine-ini:Engine.Engine.EditorEngine"), NULL, LOAD_None, NULL);
	if (!Class)
	{
		appErrorf(TEXT("No editor engine is configured for asset authoring"));
	}
	Class->GetDefaultObject(TRUE);
	Class->ConditionalLink();
	GEngine = GEditor = ConstructObject<UEditorEngine>(Class);
	// Source factories need the editor and core services, not a rendered world.
	EngineStartup::InitializeBase(*GEditor);
}
}

void UEditorEngine::InitEditor()
{
	UEngine::Init();

	if (!GIsUCCMake)
	{
		GSelectedActors = new(GetTransientPackage(), TEXT("SelectedActors"), RF_Transactional) USelection;
		GSelectedActors->AddToRoot();

		GSelectedObjects = new(GetTransientPackage(), TEXT("SelectedObjects"), RF_Transactional) USelection;
		GSelectedObjects->AddToRoot();
	}

	VERIFY_CLASS_OFFSET(AActor, Actor, Owner);

	TempModel = new UModel(NULL, TRUE);
	FBSPOps::GFastRebuild = FALSE;
	Bootstrapping = FALSE;
}

void UEditorEngine::InitBuilderBrush()
{
	const UBOOL bWasDirty = GWorld->CurrentLevel->GetOutermost()->IsDirty();
	UE3::RetailEditor::UCubeBuilder* Builder = ConstructObject<UE3::RetailEditor::UCubeBuilder>(
		UE3::RetailEditor::UCubeBuilder::StaticClass());
	const FLOAT DefaultCubeSize = 256.0f;
	Builder->X = DefaultCubeSize;
	Builder->Y = DefaultCubeSize;
	Builder->Z = DefaultCubeSize;
	Builder->eventBuild();
	GWorld->CurrentLevel->MarkPackageDirty(bWasDirty);
}

void UEditorEngine::FinishDestroy()
{
	if (!HasAnyFlags(RF_ClassDefaultObject))
	{
		GCallbackEvent->Unregister(CALLBACK_MapChange, this);
		GCallbackEvent->Unregister(CALLBACK_PreEngineShutdown, this);
		delete InEditorPropagator;
		delete RemotePropagator;

		if (!GIsUCCMake && GWorld)
		{
			if (UE3::RetailUnrealEd::FEdMode* Mode = UE3::RetailUnrealEd::GEditorModeTools().GetCurrentMode())
			{
				Mode->Component->ConditionalDetach();
			}
			GWorld->ClearComponents();
			GWorld->CleanupWorld(TRUE);
		}
		if (Trans)
		{
			Trans->Reset(TEXT("shutdown"));
		}
	}
	Super::FinishDestroy();
}

void UEditorEngine::Serialize(FArchive& Ar)
{
	Super::Serialize(Ar);
	if (!Ar.IsLoading() && !Ar.IsSaving())
	{
		for (INT Index = 0; Index < ViewportClients.Num(); ++Index)
		{
			Ar << *ViewportClients(Index);
		}
		Ar << ActorFactories;
		UE3::RetailUnrealEd::GEditorModeTools().Serialize(Ar);
	}
}

// Only the desktop derived class owns pivot updates in the retail vtable.
void UEditorEngine::SetPivot(FVector, UBOOL, UBOOL, UBOOL)
{
}

void UEditorEngine::SetClientTravel(const TCHAR* NextURL, ETravelType TravelType)
{
}

void UEditorEngine::FinishAllSnaps()
{
	check(0);
}

void UEditorEngine::RedrawLevelEditingViewports(UBOOL bInvalidateHitProxies)
{
}

USelection* UEditorEngine::GetSelectedActors() const
{
	return GSelectedActors;
}

USelection* UEditorEngine::GetSelectedObjects() const
{
	return GSelectedObjects;
}

namespace UE3::RetailEditor
{
UClass* StaticClassEditorEngine()
{
	return UEditorEngine::StaticClass();
}
}
