#include "EnginePrivate.h"
#include "UIPrefabInstance.h"
#include "UIPrefabScene.h"
#include "UnCoreNative.h"
#include "UnPrefab.h"

#if UE3_RETAIL_TD
IMPLEMENT_CLASS(UUIPrefabInstance)
IMPLEMENT_CLASS(UUIPrefabScene)

static_assert(sizeof(UUIPrefabInstance) == 0x4a0);
static_assert(sizeof(UUIPrefabScene) == 0x24c);

namespace
{
const Native* FindPrefabInstanceNative(const TCHAR* Name)
{
	static const Native Detach = static_cast<Native>(&UUIPrefabInstance::execDetachFromSourcePrefab);
	return appStrcmp(Name, TEXT("intUUIPrefabInstanceexecDetachFromSourcePrefab")) == 0 ? &Detach : NULL;
}
}

void InitializeRetailUIPrefabInstanceRegistrant(INT& Lookup)
{
	UUIPrefabInstance::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindPrefabInstanceNative);
}

namespace UE3::RetailEngine
{
UClass* StaticClassUIPrefabScene()
{
	return UUIPrefabScene::StaticClass();
}
}

void UUIPrefabInstance::Serialize(FArchive& Ar)
{
	Super::Serialize(Ar);
	if (Ar.GetArchiveName() == TEXT("ReplaceObjectRef"))
	{
		const UObject* Root = static_cast<FArchiveReplaceObjectRef<UObject>&>(Ar).GetSearchObject();
		if (Root && (Root->HasAnyFlags(RF_ArchetypeObject)
			? Root == SourcePrefab || Root->IsIn(SourcePrefab)
			: Root == this || Root->IsIn(this)))
		{
			return;
		}
	}
	Ar << ArchetypeToInstanceMap << PI_ObjectMap;
}

void UUIPrefabInstance::AddReferencedObjects(TArray<UObject*>& Objects)
{
	Super::AddReferencedObjects(Objects);
	for (TMap<UObject*, UObject*>::TIterator Pair(ArchetypeToInstanceMap); Pair; ++Pair)
	{
		AddReferencedObject(Objects, Pair.Key());
		AddReferencedObject(Objects, Pair.Value());
	}
	for (TMap<UObject*, INT>::TIterator Pair(PI_ObjectMap); Pair; ++Pair)
	{
		AddReferencedObject(Objects, Pair.Key());
	}
}

void UUIPrefab::GetArchetypeInstances(TArray<UObject*>& Instances)
{
	for (TObjectIterator<UUIPrefabInstance> It; It; ++It)
	{
		if (It->SourcePrefab == this)
		{
			Instances.AddItem(*It);
		}
	}
}

void UUIPrefab::SaveInstancesIntoPropagationArchive(TArray<UObject*>&)
{
	Modify(FALSE);
	if (ModificationCounter++ == 0)
	{
		TArray<UObject*> Instances;
		GetArchetypeInstances(Instances);
		for (INT Index = 0; Index < Instances.Num(); ++Index)
		{
			CastChecked<UUIPrefabInstance>(Instances(Index))->SavePrefabDifferences();
		}
	}
}

void UUIPrefab::LoadInstancesFromPropagationArchive(TArray<UObject*>&)
{
	Modify(FALSE);
	if (--ModificationCounter == 0)
	{
		TArray<UObject*> Instances;
		GetArchetypeInstances(Instances);
		for (INT Index = 0; Index < Instances.Num(); ++Index)
		{
			CastChecked<UUIPrefabInstance>(Instances(Index))->UpdatePrefabInstance();
		}
	}
}

void UUIPrefabInstance::SavePrefabDifferences()
{
	if (!SourcePrefab)
	{
		return;
	}

	ArchetypeToInstanceMap.Set(SourcePrefab, this);
	TMap<UObject*, UObject*> InstanceToArchetype;
	for (TMap<UObject*, UObject*>::TIterator Pair(ArchetypeToInstanceMap); Pair; ++Pair)
	{
		if (Pair.Value())
		{
			InstanceToArchetype.Set(Pair.Value(), Pair.Key());
		}
	}
	InstanceToArchetype.Set(this, SourcePrefab);

	FPrefabUpdateArc Ar;
	Ar.SetPortFlags(PPF_DeepCompareInstances);
	Ar.SetPersistant(TRUE);
	Ar.ActivateWriter();
	const TArray<UUIObject*> Widgets = GetChildren(TRUE, NULL);
	for (INT Index = 0; Index < Widgets.Num(); ++Index)
	{
		UUIObject* Widget = Widgets(Index);
		if (InstanceToArchetype.Find(Widget) && !Ar.SavedObjects.HasKey(Widget))
		{
			FArchiveReplaceObjectRef<UObject>(Widget, InstanceToArchetype, FALSE, TRUE, TRUE);
			Ar.ObjectMap.Set(Widget, Ar.Tell());
			Ar.SerializeObject(Widget);
			FArchiveReplaceObjectRef<UObject>(Widget, ArchetypeToInstanceMap, FALSE, TRUE, TRUE);
		}
	}

	PI_PackageVersion = GPackageFileVersion;
	PI_LicenseePackageVersion = GPackageFileLicenseeVersion;
	PI_DataOffset = Ar.Tell();
	PI_Bytes = Ar.Bytes;
	PI_SavedNames = Ar.SavedNames;
	PI_ObjectMap = Ar.ObjectMap;
	Ar.CompleteObjects.GenerateKeyArray(PI_CompleteObjects);
	Ar.ReferencedObjects.GenerateKeyArray(PI_ReferencedObjects);
}

void UUIPrefabInstance::UpdatePrefabInstance()
{
	if (!SourcePrefab)
	{
		return;
	}

	Modify(FALSE);
	FPrefabUpdateArc Ar;
	Ar.SetVer(PI_PackageVersion == INDEX_NONE ? GetLinkerVersion() : PI_PackageVersion);
	Ar.SetLicenseeVer(PI_LicenseePackageVersion == INDEX_NONE ? GetLinkerLicenseeVersion() : PI_LicenseePackageVersion);
	Ar.SetPersistant(TRUE);
	Ar.Bytes = PI_Bytes;
	Ar.SavedNames = PI_SavedNames;
	Ar.ObjectMap = PI_ObjectMap;
	Ar.CompleteObjects = PI_CompleteObjects;
	Ar.ReferencedObjects = PI_ReferencedObjects;
	Ar.ActivateReader();

	const TArray<UUIObject*> ArchetypeWidgets = SourcePrefab->GetChildren(TRUE, NULL);
	const TArray<UUIObject*> InstanceWidgets = GetChildren(TRUE, NULL);
	ArchetypeToInstanceMap.Set(SourcePrefab, this);
	for (INT Index = InstanceWidgets.Num() - 1; Index >= 0; --Index)
	{
		UUIObject* Widget = InstanceWidgets(Index);
		UUIObject* Archetype = Widget->GetArchetype<UUIObject>();
		if (!Archetype || !ArchetypeToInstanceMap.Find(Archetype))
		{
			continue;
		}
		if (!ArchetypeWidgets.ContainsItem(Archetype))
		{
			if (UUIScreenObject* Parent = Widget->GetParent())
			{
				Parent->RemoveChild(Widget);
			}
			ArchetypeToInstanceMap.Remove(Archetype);
			continue;
		}
		if (const INT* Offset = PI_ObjectMap.Find(Widget))
		{
			Widget->Modify(FALSE);
			Widget->PreEditChange(NULL);
			Ar.Seek(*Offset);
			Ar.SerializeObject(Widget);
			FArchiveReplaceObjectRef<UObject>(Widget, ArchetypeToInstanceMap, FALSE, TRUE, TRUE);
			Widget->PostEditChange();
		}
	}

	for (INT Index = 0; Index < ArchetypeWidgets.Num(); ++Index)
	{
		UUIObject* Archetype = ArchetypeWidgets(Index);
		if (ArchetypeToInstanceMap.Find(Archetype))
		{
			continue;
		}
		UObject* ParentObject = ArchetypeToInstanceMap.FindRef(Archetype->GetParent());
		if (UUIObject* Parent = Cast<UUIObject>(ParentObject))
		{
			TMap<UObject*, UObject*> DuplicatedObjects;
			FObjectDuplicationParameters Duplicate(Archetype, Parent);
			Duplicate.FlagMask = Parent->GetMaskedFlags(RF_ArchetypeObject | RF_Public);
			Duplicate.ApplyFlags = RF_Transactional;
			Duplicate.bMigrateArchetypes = TRUE;
			Duplicate.CreatedObjects = &DuplicatedObjects;
			for (TMap<UObject*, UObject*>::TIterator Pair(ArchetypeToInstanceMap); Pair; ++Pair)
			{
				if (Pair.Value())
				{
					Duplicate.DuplicationSeed.Set(Pair.Key(), Pair.Value());
				}
			}
			UUIObject* Widget = CastChecked<UUIObject>(StaticDuplicateObjectEx(Duplicate));
			Widget->Owner = NULL;
			Widget->OwnerScene = NULL;
			Widget->Created(Parent);
			if (Parent->InsertChild(Widget, INDEX_NONE, TRUE) != INDEX_NONE)
			{
				for (TMap<UObject*, UObject*>::TIterator Pair(DuplicatedObjects); Pair; ++Pair)
				{
					ArchetypeToInstanceMap.Set(Pair.Key(), Pair.Value());
				}
			}
		}
	}

	for (TMap<UObject*, UObject*>::TIterator Pair(ArchetypeToInstanceMap); Pair; ++Pair)
	{
		if (Pair.Value() && Pair.Value() != this)
		{
			FArchiveReplaceObjectRef<UObject>(Pair.Value(), ArchetypeToInstanceMap, FALSE, TRUE, TRUE);
		}
	}
	PrefabInstanceVersion = SourcePrefab->PrefabVersion;
	RequestSceneUpdate(TRUE, TRUE, TRUE, TRUE);
	RequestFormattingUpdate();
}

void UUIPrefabInstance::NotifyRemovedChild(UUIScreenObject* WidgetOwner, UUIObject* OldChild,
	const TArray<UUIObject*>* ExclusionSet)
{
	if (GIsEditor && !GIsGame && OldChild)
	{
		UObject* ChildArchetype = OldChild->GetArchetype();
		if (!ChildArchetype->HasAnyFlags(RF_ClassDefaultObject) && ArchetypeToInstanceMap.Find(ChildArchetype))
		{
			TArray<UObject*> RemovedObjects;
			TArchiveObjectReferenceCollector<UObject> Collector(&RemovedObjects, OldChild, FALSE, TRUE, TRUE);
			Serialize(Collector);
			RemovedObjects.AddUniqueItem(OldChild);
			for (INT Index = 0; Index < RemovedObjects.Num(); ++Index)
			{
				UObject* Removed = RemovedObjects(Index);
				UObject* Archetype = Removed->GetArchetype();
				if (ArchetypeToInstanceMap.Find(Archetype))
				{
					ArchetypeToInstanceMap.Set(Archetype, NULL);
					PI_CompleteObjects.RemoveItem(Removed);
					PI_ReferencedObjects.RemoveItem(Removed);
					PI_ObjectMap.Remove(Removed);
				}
			}
			ArchetypeToInstanceMap.Set(ChildArchetype, NULL);
		}
	}
	Super::NotifyRemovedChild(WidgetOwner, OldChild, ExclusionSet);
}

void UUIPrefabInstance::DetachFromSourcePrefab()
{
	UUIScreenObject* Parent = GetParent();
	if (!Parent)
	{
		return;
	}

	const TArray<UUIObject*> Widgets = GetChildren(FALSE, NULL);
	struct FWidgetBounds
	{
		UUIObject* Widget;
		FLOAT FacePosition[UIFACE_MAX];
	};
	TArray<FWidgetBounds> Bounds;
	for (INT Index = 0; Index < Widgets.Num(); ++Index)
	{
		FWidgetBounds& Saved = Bounds(Bounds.Add());
		Saved.Widget = Widgets(Index);
		for (INT FaceIndex = 0; FaceIndex < UIFACE_MAX; ++FaceIndex)
		{
			const EUIWidgetFace Face = static_cast<EUIWidgetFace>(FaceIndex);
			Saved.FacePosition[Face] = Saved.Widget->GetPosition(Face, EVALPOS_PixelViewport, TRUE, FALSE);
		}
	}

	TArray<UUIObject*> ExclusionSet = GetChildren(TRUE, NULL);
	Parent->RemoveChild(this, &ExclusionSet);
	RemoveChildren(Widgets);
	for (INT Index = 0; Index < Widgets.Num(); ++Index)
	{
		Parent->InsertChild(Widgets(Index), INDEX_NONE, TRUE);
	}
	for (INT Index = 0; Index < Bounds.Num(); ++Index)
	{
		const FWidgetBounds& Saved = Bounds(Index);
		for (INT FaceIndex = 0; FaceIndex < UIFACE_MAX; ++FaceIndex)
		{
			const EUIWidgetFace Face = static_cast<EUIWidgetFace>(FaceIndex);
			Saved.Widget->SetPositionFromScale(Face, Saved.FacePosition[Face], EVALPOS_PixelViewport, TRUE);
		}
	}

	ArchetypeToInstanceMap.Empty();
	PI_Bytes.Empty();
	PI_CompleteObjects.Empty();
	PI_ReferencedObjects.Empty();
	PI_SavedNames.Empty();
	PI_ObjectMap.Empty();
	SourcePrefab = NULL;
}

DECLARE_FUNCTION(UUIPrefabInstance::execDetachFromSourcePrefab)
{
	P_FINISH;
	DetachFromSourcePrefab();
}

INT UUIPrefabScene::InsertChild(UUIObject* NewChild, INT InsertIndex, UBOOL bRenameExisting)
{
	if (!NewChild || NewChild->GetParent())
	{
		return INDEX_NONE;
	}
	if (InsertIndex == INDEX_NONE)
	{
		InsertIndex = Children.Num();
	}
	if (NewChild->IsA(UUIPrefab::StaticClass()))
	{
		return Children.Num() == 0 ? Super::InsertChild(NewChild, InsertIndex, bRenameExisting) : INDEX_NONE;
	}
	UUIPrefab* Prefab = Children.Num() == 1 ? Cast<UUIPrefab>(Children(0)) : NULL;
	return Prefab ? Prefab->InsertChild(NewChild, InsertIndex, bRenameExisting) : INDEX_NONE;
}
void UUIPrefabScene::ActivateScene(UBOOL bInitialActivation)
{
	Super::ActivateScene(bInitialActivation);
	if (GCallbackEvent)
	{
		GCallbackEvent->Unregister(CALLBACK_Undo, this);
		GCallbackEvent->Register(CALLBACK_Undo, this);
	}
}

void UUIPrefabScene::DeactivateScene()
{
	if (GCallbackEvent)
	{
		GCallbackEvent->UnregisterAll(this);
	}
	Super::DeactivateScene();
}

void UUIPrefabScene::Send(ECallbackEventType Event)
{
	if (Event == CALLBACK_Undo && Children.Num() && !Children(0)->OwnerScene)
	{
		Children.Empty();
		RequestSceneUpdate(TRUE, TRUE, TRUE, TRUE);
		RequestFormattingUpdate();
	}
}
#endif
