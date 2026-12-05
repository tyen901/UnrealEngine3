#include "RetailEditorFrame.h"
#include "RetailUnrealEdEngine.h"
#include "RetailEditorModes.h"
#include "../../Editor/Inc/RetailGeometryMode.h"
#include "BSPOps.h"
#include "../../Editor/Inc/CubeBuilder.h"
#include "Properties.h"
#include "BusyCursor.h"
#include "DlgGenericComboEntry.h"
#include "EnginePrefabClasses.h"
#include "ScopedTransaction.h"
#include "UnSelection.h"

namespace UE3::RetailEditor
{
UClass* StaticClassLevelFactory();
}

namespace
{
namespace Retail = UE3::RetailUnrealEd;

void FinishActorChanges(UUnrealEdEngine& Editor)
{
	Editor.RedrawLevelEditingViewports();
	GCallbackEvent->Send(CALLBACK_LevelDirtied);
}

TArray<AActor*> SelectedActors(UUnrealEdEngine& Editor)
{
	TArray<AActor*> Actors;
	for (FSelectionIterator It(*Editor.GetSelectedActors()); It; ++It)
		Actors.AddItem(static_cast<AActor*>(*It));
	return Actors;
}

UStaticMesh* ActorStaticMesh(AActor* Actor)
{
	if (AStaticMeshActor* Static = Cast<AStaticMeshActor>(Actor))
		return Static->StaticMeshComponent ? Static->StaticMeshComponent->StaticMesh : NULL;
	if (ADynamicSMActor* Dynamic = Cast<ADynamicSMActor>(Actor))
		return Dynamic->StaticMeshComponent ? Dynamic->StaticMeshComponent->StaticMesh : NULL;
	return NULL;
}

void SelectMatchingStaticMeshes(UUnrealEdEngine& Editor, UBOOL bAllClasses)
{
	TMap<UStaticMesh*, TArray<UClass*> > MeshClasses;
	for (FSelectionIterator It(*Editor.GetSelectedActors()); It; ++It)
	{
		AActor* Actor = static_cast<AActor*>(*It);
		if (UStaticMesh* Mesh = ActorStaticMesh(Actor))
		{
			TArray<UClass*>* Classes = MeshClasses.Find(Mesh);
			if (!Classes)
				Classes = &MeshClasses.Set(Mesh, TArray<UClass*>());
			Classes->AddUniqueItem(Actor->GetClass());
		}
	}
	Editor.GetSelectedActors()->Modify();
	for (FActorIterator It; It; ++It)
	{
		AActor* Actor = *It;
		const TArray<UClass*>* Classes = MeshClasses.Find(ActorStaticMesh(Actor));
		if (Classes && (bAllClasses || Classes->ContainsItem(Actor->GetClass())))
			Editor.SelectActor(Actor, TRUE, NULL, FALSE);
	}
	Editor.NoteSelectionChange();
}

void SelectVisibleActors(UUnrealEdEngine& Editor, UBOOL bInvert)
{
	Editor.GetSelectedActors()->Modify();
	for (FActorIterator It; It; ++It)
	{
		AActor* Actor = *It;
		if (!Actor->IsABuilderBrush() && !Actor->IsHiddenEd())
			Editor.SelectActor(Actor, !bInvert || !Actor->IsSelected(), NULL, FALSE);
	}
	Editor.NoteSelectionChange();
}

void SelectActorClass(UUnrealEdEngine& Editor, UClass* Class, UBOOL bAllowSubclasses)
{
	Editor.GetSelectedActors()->Modify();
	for (FActorIterator It; It; ++It)
	{
		AActor* Actor = *It;
		const UBOOL bClassMatches = bAllowSubclasses ? Actor->IsA(Class) : Actor->GetClass() == Class;
		if (bClassMatches && !Actor->IsSelected() && !Actor->IsHiddenEd() && !Actor->IsABuilderBrush() &&
			!Actor->FindOwningPrefabInstance())
			Editor.SelectActor(Actor, TRUE, NULL, FALSE);
	}
	Editor.NoteSelectionChange();
}

enum EActorVisibilityChange
{
	HideSelectedActors,
	HideUnselectedActors,
	UnhideAllActors
};

void ChangeActorVisibility(UUnrealEdEngine& Editor, EActorVisibilityChange Change)
{
	USelection* Selection = Editor.GetSelectedActors();
	const UBOOL bHide = Change != UnhideAllActors;
	if (Change == HideSelectedActors)
		Selection->Modify(FALSE);

	for (FActorIterator It; It; ++It)
	{
		AActor* Actor = *It;
		if (Actor->IsABuilderBrush())
			continue;

		const UBOOL bSelected = Actor->IsSelected();
		const UBOOL bApply = bHide ? (!Actor->IsHiddenEd() && bSelected == (Change == HideSelectedActors)) : Actor->bHiddenEd;
		if (!bApply)
			continue;

		Actor->Modify(FALSE);
		Actor->bHiddenEd = bHide;
		Actor->ForceUpdateComponents(FALSE, FALSE);
		if (Change == HideSelectedActors)
			Selection->Deselect(Actor);
		Actor->MarkPackageDirty();
	}
	if (bHide)
		Editor.SelectNone(TRUE, TRUE);
	Editor.RedrawLevelEditingViewports();
}

class FActorClipboardContext : public FExportObjectInnerContext
{
public:
	FActorClipboardContext() : FExportObjectInnerContext(FALSE)
	{
		for (TObjectIterator<UObject> It; It; ++It)
		{
			UObject* Object = *It;
			UObject* Outer = Object->GetOuter();
			for (UObject* Parent = Outer; Parent; Parent = Parent->GetOuter())
			{
				if (AActor* Actor = Cast<AActor>(Parent))
				{
					if (Actor->IsSelected())
					{
						InnerList* Inners = ObjectToInnerMap.Find(Outer);
						if (!Inners)
							Inners = &ObjectToInnerMap.Set(Outer, InnerList());
						Inners->AddItem(Object);
					}
					break;
				}
			}
		}
	}
};

void SaveClipboardToClipPad(const FString& Text)
{
	AWorldInfo* Info = GWorld->GetWorldInfo();
	TArray<FString> Titles;
	for (INT Index = 0; Index < Info->ClipPadEntries.Num(); ++Index)
		Titles.AddItem(Info->ClipPadEntries(Index)->Title);

	WxDlgGenericComboEntry Dialog(FALSE, FALSE);
	if (Dialog.ShowModal(TEXT("ClipPadSaveAs"), TEXT("SaveAs"), Titles, 0, TRUE) != wxID_OK)
		return;

	const FString Title = Dialog.GetComboBoxString();
	UClipPadEntry* Entry = NULL;
	for (INT Index = 0; Index < Info->ClipPadEntries.Num(); ++Index)
		if (Info->ClipPadEntries(Index)->Title == Title)
		{
			Entry = Info->ClipPadEntries(Index);
			break;
		}

	if (!Entry)
	{
		Entry = ConstructObject<UClipPadEntry>(UClipPadEntry::StaticClass(), Info);
		Info->ClipPadEntries.AddItem(Entry);
	}
	Entry->Title = Title;
	Entry->Text = Text;
}

UBOOL PasteSource(FString& Result)
{
	if (GetAsyncKeyState(VK_SHIFT) < 0)
	{
		AWorldInfo* Info = GWorld->GetWorldInfo();
		TArray<FString> Titles;
		for (INT Index = 0; Index < Info->ClipPadEntries.Num(); ++Index)
			Titles.AddItem(Info->ClipPadEntries(Index)->Title);

		WxDlgGenericComboEntry Dialog(FALSE, TRUE);
		if (Dialog.ShowModal(TEXT("ClipPadSelect"), TEXT("PasteFrom:"), Titles, 0, TRUE) != wxID_OK)
			return FALSE;

		const FString Title = Dialog.GetComboBoxString();
		for (INT Index = 0; Index < Info->ClipPadEntries.Num(); ++Index)
			if (Info->ClipPadEntries(Index)->Title == Title)
				appClipboardCopy(*Info->ClipPadEntries(Index)->Text);
	}
	Result = appClipboardPaste();
	return TRUE;
}

FString ExportActorSelection(ULevel* Level)
{
	TGuardValue<ULevel*> CurrentLevel(GWorld->CurrentLevel, Level);
	const FActorClipboardContext Context;
	FStringOutputDevice Archive;
	UExporter::ExportToOutputDevice(&Context, GWorld, NULL, Archive, TEXT("copy"), 0,
		PPF_DeepCompareInstances | PPF_ExportsNotFullyQualified);
	return *Archive;
}

FString CopyActorSelection(UUnrealEdEngine& Editor, TArray<AActor*>& Exported,
	UBOOL bUseClipPad, UBOOL bCurrentLevelOnly)
{
	const FScopedBusyCursor BusyCursor;
	USelection* Selection = Editor.GetSelectedActors();
	TArray<AActor*> Excluded;
	TArray<ULevel*> Levels;
	UBOOL bOtherLevel = FALSE;
	for (FSelectionIterator It(*Selection); It; ++It)
	{
		AActor* Actor = static_cast<AActor*>(*It);
		if (bCurrentLevelOnly && Actor->GetLevel() != GWorld->CurrentLevel)
			bOtherLevel = TRUE;
		else if (Actor->IsABuilderBrush() || Actor == Actor->GetLevel()->GetWorldInfo() || Actor->FindOwningPrefabInstance())
			Excluded.AddItem(Actor);
		else
		{
			Exported.AddItem(Actor);
			Levels.AddUniqueItem(Actor->GetLevel());
		}
	}

	if (bOtherLevel)
		appMsgf(AMT_OK, TEXT("%s"), *LocalizeUnrealEd("CopySelectedActorsInNonCurrentLevel"));
	for (INT Index = 0; Index < Excluded.Num(); ++Index)
		Selection->Deselect(Excluded(Index));

	FString Clipboard;
	if (!Levels.Num())
		Levels.AddItem(GWorld->CurrentLevel);
	for (INT Index = 0; Index < Levels.Num(); ++Index)
		Clipboard += ExportActorSelection(Levels(Index));

	for (INT Index = 0; Index < Excluded.Num(); ++Index)
		Selection->Select(Excluded(Index));

	if (bUseClipPad)
	{
		appClipboardCopy(*Clipboard);
		if (GetAsyncKeyState(VK_SHIFT) < 0)
			SaveClipboardToClipPad(Clipboard);
	}
	return Clipboard;
}

UBOOL DeleteActors(UUnrealEdEngine& Editor, TArray<AActor*> Actors, UBOOL bPrompt)
{
	if (bPrompt)
	{
		for (INT Index = 0; Index < Actors.Num(); ++Index)
			if (Actors(Index)->IsReferencedByKismet())
			{
				if (!appMsgf(AMT_YesNo, TEXT("%s"), *LocalizeUnrealEd("Prompt_30")))
					return FALSE;
				break;
			}
	}

	USelection* Selection = Editor.GetSelectedActors();
	Selection->Modify();
	UBOOL bChanged = FALSE;
	for (INT Index = 0; Index < Actors.Num(); ++Index)
	{
		AActor* Actor = Actors(Index);
		if (Actor->IsPendingKill())
			continue;
		if (!Actor->HasAllFlags(RF_Transactional) || Actor->IsABuilderBrush() ||
			Actor == Actor->GetLevel()->GetWorldInfo())
		{
			debugf(LocalizeSecure(LocalizeUnrealEd("CannotDeleteSpecialActor"), *Actor->GetFullName()));
			continue;
		}

		if (APrefabInstance* Prefab = Cast<APrefabInstance>(Actor))
		{
			TArray<AActor*> Members;
			Prefab->GetActorsInPrefabInstance(Members);
			for (INT Member = 0; Member < Members.Num(); ++Member)
				if (!Actors.ContainsItem(Members(Member)))
				{
					if (appMsgf(AMT_YesNo, LocalizeSecure(
						LocalizeUnrealEd("Prefab_DeletePrefabMembersPrompt"), *Prefab->GetPathName())))
						for (INT Add = 0; Add < Members.Num(); ++Add)
							Actors.AddUniqueItem(Members(Add));
					break;
				}
			Prefab->DestroyKismetSequence();
		}

		Selection->Deselect(Actor);
		Actor->Modify();
		Actor->MarkPackageDirty();
		bChanged |= GWorld->EditorDestroyActor(Actor, TRUE);
	}
	if (bChanged)
	{
		Editor.NoteSelectionChange();
		FinishActorChanges(Editor);
		GCallbackEvent->Send(CALLBACK_RefreshEditor_LevelBrowser);
	}
	return TRUE;
}

void PasteActors(UUnrealEdEngine& Editor, const FString& Source, const FVector* Destination)
{
	const FScopedBusyCursor BusyCursor;
	USelection* Selection = Editor.GetSelectedActors();
	Selection->Modify();
	UFactory* Factory = ConstructObject<UFactory>(UE3::RetailEditor::StaticClassLevelFactory());
	const TCHAR* Buffer = *Source;
	ULevel* Level = GWorld->CurrentLevel;
	Factory->FactoryCreateText(UWorld::StaticClass(), Level->GetOuter(), GWorld->GetFName(), RF_Transactional,
		NULL, TEXT("paste"), Buffer, Buffer + Source.Len(), GWarn);

	AWorldInfo* Info = GWorld->GetWorldInfo();
	TArray<FString> Groups;
	Info->VisibleGroups.ParseIntoArray(&Groups, TEXT(","), FALSE);
	FBox Bounds(0);
	AActor* LastActor = NULL;
	for (FSelectionIterator It(*Selection); It; ++It)
	{
		AActor* Actor = static_cast<AActor*>(*It);
		TArray<FString> ActorGroups;
		Actor->Group.ToString().ParseIntoArray(&ActorGroups, TEXT(","), FALSE);
		for (INT Index = 0; Index < ActorGroups.Num(); ++Index)
			Groups.AddUniqueItem(ActorGroups(Index));
		Actor->PostEditMove(TRUE);
		Actor->PostDuplicate();
		Actor->MarkPackageDirty();
		Bounds += Actor->Location;
		LastActor = Actor;
	}

	FString VisibleGroups;
	for (INT Index = 0; Index < Groups.Num(); ++Index)
	{
		if (Index)
			VisibleGroups += TEXT(",");
		VisibleGroups += Groups(Index);
	}
	Info->VisibleGroups = VisibleGroups;
	Editor.NoteSelectionChange();
	if (LastActor)
	{
		GCallbackEvent->Send(CALLBACK_LevelDirtied);
		GCallbackEvent->Send(CALLBACK_RefreshEditor_LevelBrowser);
	}

	if (Destination && LastActor)
	{
		const FVector Delta = *Destination - Bounds.GetCenter();
		for (FSelectionIterator It(*Selection); It; ++It)
		{
			AActor* Actor = static_cast<AActor*>(*It);
			Actor->Location += Delta;
			Actor->PostEditMove(TRUE);
			Actor->ForceUpdateComponents();
		}
		Editor.SetPivot(LastActor->Location, FALSE, TRUE, FALSE);
	}
}

void AddEditorActor(UUnrealEdEngine& Editor, UClass* Class, const FVector& Location)
{
	if (!Class->IsChildOf(AActor::StaticClass()) || (Class->ClassFlags & (CLASS_Abstract | CLASS_Transient)) ||
		!(Class->ClassFlags & CLASS_Placeable))
	{
		warnf(TEXT("Class %s cannot be placed in the world"), *Class->GetName());
		return;
	}
	const FScopedTransaction Transaction(TEXT("Add Actor"));
	Editor.GetSelectedActors()->Modify();
	Editor.SelectNone(FALSE, TRUE);
	GWorld->CurrentLevel->Modify();
	AActor* Actor = GWorld->SpawnActor(Class, NAME_None, Location, Class->GetDefaultActor()->Rotation);
	if (Actor)
	{
		Actor->SetFlags(RF_Transactional);
		Actor->bDeleteMe = TRUE;
		Actor->Modify();
		Actor->bDeleteMe = FALSE;
		Editor.SelectActor(Actor, TRUE, NULL, FALSE);
		if (Actor->IsABrush() && !Actor->IsA(AVolume::StaticClass()))
			FBSPOps::csgCopyBrush(static_cast<ABrush*>(Actor), static_cast<ABrush*>(Class->GetDefaultActor()),
				0, RF_Transactional, TRUE, TRUE);
		Actor->PostEditMove(TRUE);
		Actor->MarkPackageDirty();
		GCallbackEvent->Send(CALLBACK_LevelDirtied);
	}
	Editor.NoteSelectionChange();
}

void MirrorSelection(UUnrealEdEngine& Editor, const FVector& Scale)
{
	const FScopedTransaction Transaction(*LocalizeUnrealEd("MirroringActors"));
	const FVector Pivot = Retail::GEditorModeTools().PivotLocation;
	for (FSelectionIterator It(*Editor.GetSelectedActors()); It; ++It)
	{
		AActor* Actor = static_cast<AActor*>(*It);
		Actor->Modify();
		if (Actor->IsABrush())
		{
			ABrush* Brush = static_cast<ABrush*>(Actor);
			Brush->Brush->Modify();
			Brush->Brush->Polys->Element.ModifyAllItems();
			Brush->Location = Pivot + (Brush->Location - Pivot) * Scale;
			Brush->PrePivot *= Scale;
			for (INT Index = 0; Index < Brush->Brush->Polys->Element.Num(); ++Index)
			{
				FPoly& Poly = Brush->Brush->Polys->Element(Index);
				Poly.TextureU *= Scale;
				Poly.TextureV *= Scale;
				Poly.Base *= Scale;
				for (INT Vertex = 0; Vertex < Poly.Vertices.Num(); ++Vertex)
					Poly.Vertices(Vertex) *= Scale;
				Poly.Reverse();
				Poly.CalcNormal();
			}
			FBSPOps::FinalizeTransformedBrush(Brush);
		}
		else
		{
			const FRotationMatrix Rotation(Actor->Rotation);
			Actor->Rotation = FMatrix(
				-(Rotation.GetAxis(0) * Scale), Rotation.GetAxis(1) * Scale,
				Rotation.GetAxis(2) * Scale, FVector(0.f, 0.f, 0.f)).Rotator();
			Actor->DrawScale3D.X = -Actor->DrawScale3D.X;
			const FVector Origin = Pivot - Actor->PrePivot;
			Actor->Location = Origin + (Actor->Location - Origin) * Scale;
		}
		Actor->InvalidateLightingCache();
		Actor->PostEditMove(TRUE);
		Actor->MarkPackageDirty();
	}
	if (Retail::FEdModeGeometry* Geometry = Retail::GetActiveGeometryMode())
		Geometry->GetFromSource();
	FinishActorChanges(Editor);
}

void SelectFromActorTypes(UUnrealEdEngine& Editor)
{
	TArray<UClass*> Classes;
	UBOOL bHasStaticMesh = FALSE;
	for (FSelectionIterator It(*Editor.GetSelectedActors()); It; ++It)
	{
		AActor* Actor = static_cast<AActor*>(*It);
		if (Actor->IsA(AStaticMeshActor::StaticClass()) || Actor->IsA(ADynamicSMActor::StaticClass()))
			bHasStaticMesh = TRUE;
		else
			Classes.AddUniqueItem(Actor->GetClass());
	}
	if (bHasStaticMesh)
		SelectMatchingStaticMeshes(Editor, FALSE);
	for (INT Index = 0; Index < Classes.Num(); ++Index)
		SelectActorClass(Editor, Classes(Index), FALSE);
}

void ReplaceSelectedActors(UUnrealEdEngine& Editor, UClass* Class)
{
	const UBOOL bBrushes = !Class;
	ABrush* BuilderBrush = GWorld->GetBrush();
	const TArray<AActor*> Actors = SelectedActors(Editor);
	Editor.GetSelectedActors()->Modify();
	for (INT Index = 0; Index < Actors.Num(); ++Index)
	{
		AActor* Original = Actors(Index);
		if (Original->IsABuilderBrush() || Original->IsABrush() != bBrushes ||
			Original == Original->GetLevel()->GetWorldInfo())
			continue;
		TGuardValue<ULevel*> Level(GWorld->CurrentLevel, Original->GetLevel());
		AActor* Replacement = GWorld->SpawnActor(bBrushes ? Original->GetClass() : Class,
			NAME_None, Original->Location, Original->Rotation);
		if (!Replacement)
			continue;

		Original->Modify();
		Replacement->SetFlags(RF_Transactional);
		Replacement->Modify();
		Replacement->DrawScale = Original->DrawScale;
		Replacement->DrawScale3D = Original->DrawScale3D;
		Replacement->Group = Original->Group;
		if (bBrushes)
		{
			ABrush* Brush = static_cast<ABrush*>(Replacement);
			ABrush* PreviousBrush = static_cast<ABrush*>(Original);
			Brush->CsgOper = PreviousBrush->CsgOper;
			Brush->PolyFlags = PreviousBrush->PolyFlags;
			FBSPOps::csgCopyBrush(Brush, BuilderBrush, Brush->PolyFlags, RF_Transactional, TRUE, FALSE);
		}
		Editor.GetSelectedActors()->Deselect(Original);
		Original->MarkPackageDirty();
		GWorld->EditorDestroyActor(Original, TRUE);
		Replacement->PostEditMove(TRUE);
		Replacement->MarkPackageDirty();
		Editor.SelectActor(Replacement, TRUE, NULL, FALSE);
	}
	Editor.NoteSelectionChange();
	FinishActorChanges(Editor);
}

void SnapActorToFloor(AActor* Actor, UBOOL bAlign)
{
	FVector Start = Actor->Location;
	FVector Extent(1.0f, 1.0f, 1.0f);
	if (Actor->CollisionComponent && Actor->CollisionComponent->IsValidComponent())
	{
		Start = Actor->CollisionComponent->Bounds.Origin;
		Extent = Actor->CollisionComponent->Bounds.BoxExtent;
	}
	FCheckResult Hit(1.0f);
	if (!GWorld->SingleLineCheck(Hit, Actor, Start - FVector(0, 0, WORLD_MAX), Start, TRACE_World, Extent))
	{
		GWorld->FarMoveActor(Actor, Hit.Location - (Start - Actor->Location), FALSE, FALSE, TRUE);
		if (bAlign)
		{
			FRotator Orientation = Hit.Normal.Rotation();
			Orientation.Pitch -= 16384;
			if (Actor->IsABrush())
				FBSPOps::RotateBrushVerts(static_cast<ABrush*>(Actor), Orientation, FALSE);
			else
				Actor->Rotation = Orientation;
		}
		Actor->PostEditMove(TRUE);
	}
}

void AlignActorSelection(UUnrealEdEngine& Editor, const TCHAR* Str)
{
	enum EAlignment { Floor, Grid, Vertices };
	const EAlignment Alignment = ParseCommand(&Str, TEXT("SNAPTOFLOOR")) ? Floor :
		(ParseCommand(&Str, TEXT("MOVETOGRID")) ? Grid : Vertices);
	const ANSICHAR* Title = Alignment == Floor ? "SnapActorsToFloor" :
		(Alignment == Grid ? "MoveActorToGrid" : "AlignBrushVertices");
	const FScopedTransaction Transaction(*LocalizeUnrealEd(Title));

	UBOOL bAlign = FALSE;
	FVector Delta(0, 0, 0);
	const FLOAT GridSize = Editor.Constraints.GetGridSize();
	if (Alignment == Floor)
		ParseUBOOL(Str, TEXT("ALIGN="), bAlign);
	else if (Alignment == Grid)
	{
		const FVector OldPivot = Retail::GEditorModeTools().PivotLocation;
		const FVector SnappedPivot = OldPivot.GridSnap(GridSize);
		Delta = SnappedPivot - OldPivot;
		Editor.SetPivot(SnappedPivot, FALSE, TRUE, FALSE);
	}

	AActor* LastActor = NULL;
	for (FSelectionIterator It(*Editor.GetSelectedActors()); It; ++It)
	{
		AActor* Actor = static_cast<AActor*>(*It);
		Actor->Modify();
		if (Alignment == Floor)
			SnapActorToFloor(Actor, bAlign);
		else if (Alignment == Grid)
			GWorld->FarMoveActor(Actor, Actor->Location + Delta, FALSE, FALSE, TRUE);
		else if (Actor->IsABrush())
		{
			ABrush* Brush = static_cast<ABrush*>(Actor);
			Brush->Brush->Polys->Element.ModifyAllItems();
			const FMatrix ToWorld = Brush->LocalToWorld();
			const FMatrix ToLocal = Brush->WorldToLocal();
			for (INT Index = 0; Index < Brush->Brush->Polys->Element.Num(); ++Index)
			{
				FPoly& Poly = Brush->Brush->Polys->Element(Index);
				Poly.Base = ToLocal.TransformFVector(FVector(ToWorld.TransformFVector(Poly.Base)).GridSnap(GridSize));
				for (INT Vertex = 0; Vertex < Poly.Vertices.Num(); ++Vertex)
					Poly.Vertices(Vertex) = ToLocal.TransformFVector(FVector(ToWorld.TransformFVector(Poly.Vertices(Vertex))).GridSnap(GridSize));
				Poly.CalcNormal();
			}
			FBSPOps::FinalizeTransformedBrush(Brush);
		}
		Actor->InvalidateLightingCache();
		Actor->ForceUpdateComponents(FALSE, FALSE);
		Actor->MarkPackageDirty();
		LastActor = Actor;
	}
	if (Alignment == Floor && LastActor)
		Editor.SetPivot(LastActor->Location, FALSE, TRUE, FALSE);
	FinishActorChanges(Editor);
}

void ResetActorSelection(UUnrealEdEngine& Editor, const TCHAR* Str)
{
	const FScopedTransaction Transaction(*LocalizeUnrealEd("ResetActors"));
	const UBOOL bLocation = ParseCommand(&Str, TEXT("LOCATION"));
	const UBOOL bPivot = !bLocation && ParseCommand(&Str, TEXT("PIVOT"));
	const UBOOL bRotation = !bLocation && !bPivot && ParseCommand(&Str, TEXT("ROTATION"));
	const UBOOL bScale = !bLocation && !bPivot && !bRotation && ParseCommand(&Str, TEXT("SCALE"));
	const UBOOL bAll = !bLocation && !bPivot && !bRotation && !bScale && ParseCommand(&Str, TEXT("ALL"));
	if (bLocation || bPivot || bAll)
		Editor.ResetPivot();

	for (FSelectionIterator It(*Editor.GetSelectedActors()); It; ++It)
	{
		AActor* Actor = static_cast<AActor*>(*It);
		Actor->PreEditChange(NULL);
		Actor->Modify();
		if (bLocation || bAll)
		{
			Actor->Location = FVector(0, 0, 0);
			Actor->PrePivot = FVector(0, 0, 0);
		}
		if (bPivot && Actor->IsABrush())
		{
			Actor->Location -= Actor->PrePivot;
			Actor->PrePivot = FVector(0, 0, 0);
			Actor->PostEditChange();
		}
		if (bScale || bAll)
			Actor->DrawScale = 1.0f;
		Actor->MarkPackageDirty();
	}
	FinishActorChanges(Editor);
}

void CreateBlockingVolume(UUnrealEdEngine& Editor, const TCHAR* Str, FOutputDevice& Ar, UBOOL bConvex)
{
	const FScopedTransaction Transaction(bConvex ? TEXT("Create Convex Blocking Volume") :
		TEXT("Create Bounding Box Blocking Volume"));
	ABrush* BuilderBrush = GWorld->GetBrush();
	BuilderBrush->Modify();
	UBOOL bSnap = FALSE;
	ParseUBOOL(Str, TEXT("SNAPTOGRID="), bSnap);
	const FLOAT Grid = Editor.Constraints.GetGridSize();

	FBox Bounds(0);
	TArray<FPoly> Triangles;
	for (FSelectionIterator It(*Editor.GetSelectedActors()); It; ++It)
	{
		AActor* Actor = static_cast<AActor*>(*It);
		const FMatrix ToWorld = Actor->LocalToWorld();
		for (INT ComponentIndex = 0; ComponentIndex < Actor->AllComponents.Num(); ++ComponentIndex)
		{
			UStaticMeshComponent* Component = Cast<UStaticMeshComponent>(Actor->AllComponents(ComponentIndex));
			if (!Component || !Component->StaticMesh || !Component->StaticMesh->LODModels.Num())
				continue;
			FStaticMeshTriangleBulkData& Raw = Component->StaticMesh->LODModels(0).RawTriangles;
			const FStaticMeshTriangle* Data = static_cast<const FStaticMeshTriangle*>(Raw.Lock(LOCK_READ_ONLY));
			for (INT Index = 0; Index < Raw.GetElementCount(); ++Index)
			{
				FPoly Triangle;
				Triangle.Init();
				for (INT Vertex = 2; Vertex >= 0; --Vertex)
					Triangle.Vertices.AddItem(ToWorld.TransformFVector(Data[Index].Vertices[Vertex]));
				Triangle.CalcNormal(TRUE);
				Triangle.Fix();
				if (Triangle.Vertices.Num() > 2 && !Triangle.Finalize(NULL, TRUE))
				{
					for (INT Vertex = 0; Vertex < Triangle.Vertices.Num(); ++Vertex)
						Bounds += bSnap ? Triangle.Vertices(Vertex).GridSnap(Grid) : Triangle.Vertices(Vertex);
					if (bConvex)
					{
						Triangles.AddItem(Triangle);
						Triangle.Reverse();
						Triangle.CalcNormal();
						Triangles.AddItem(Triangle);
					}
				}
			}
			Raw.Unlock();
		}
	}
	if (!Bounds.IsValid)
		return;

	const FVector Extent = Bounds.GetExtent();
	UE3::RetailEditor::UCubeBuilder* Cube = ConstructObject<UE3::RetailEditor::UCubeBuilder>(
		UE3::RetailEditor::UCubeBuilder::StaticClass());
	Cube->X = Extent.X * 2.0f;
	Cube->Y = Extent.Y * 2.0f;
	Cube->Z = Extent.Z * 2.0f;
	Cube->eventBuild();
	BuilderBrush->Location = Bounds.GetCenter();
	BuilderBrush->ClearComponents();
	BuilderBrush->ConditionalUpdateComponents();

	if (bConvex)
	{
		FLOAT Tolerance = 0.25f;
		Parse(Str, TEXT("NORMALTOLERANCE="), Tolerance);
		FVector Limits(1, 1, 1);
		Parse(Str, TEXT("NLIMITX="), Limits.X);
		Parse(Str, TEXT("NLIMITY="), Limits.Y);
		Parse(Str, TEXT("NLIMITZ="), Limits.Z);

		TArray<FPlane> Planes;
		for (INT Index = 0; Index < Triangles.Num(); ++Index)
		{
			FPoly& Triangle = Triangles(Index);
			const FPlane WorldPlane(Triangle.Vertices(0), Triangle.Normal);
			UBOOL bSupporting = TRUE;
			for (INT Other = 0; Other < Triangles.Num() && bSupporting; ++Other)
			{
				FPoly& Test = Triangles(Other);
				if (Other != Index && !(Triangle.Normal - Test.Normal).IsNearlyZero())
				{
					const INT Side = Test.SplitWithPlaneFast(WorldPlane, NULL, NULL);
					bSupporting = Side != SP_Front && Side != SP_Split;
				}
			}
			if (!bSupporting)
				continue;

			const FPlane Plane = WorldPlane.TransformBy(BuilderBrush->WorldToLocal());
			const FVector Normal = Plane.SafeNormal();
			if (Abs(Normal.X) > Limits.X || Abs(Normal.Y) > Limits.Y || Abs(Normal.Z) > Limits.Z)
				continue;
			for (INT Existing = 0; Existing < Planes.Num() && bSupporting; ++Existing)
				bSupporting = !Planes(Existing).SafeNormal().Equals(Normal, Tolerance);
			if (bSupporting)
				Planes.AddItem(Plane);
		}

		TArray<FPoly> Polys(BuilderBrush->Brush->Polys->Element);
		for (INT Index = 0; Index < Planes.Num(); ++Index)
		{
			const FPlane& Plane = Planes(Index);
			const FVector Normal = Plane.SafeNormal();
			const FVector Base = FVector(Plane) * Plane.W;
			TArray<FPoly> Kept;
			for (INT Face = 0; Face < Polys.Num(); ++Face)
			{
				FPoly Front, Back;
				const INT Side = Polys(Face).SplitWithPlane(Base, Normal, &Front, &Back, TRUE);
				if (Side == SP_Back)
					Kept.AddItem(Polys(Face));
				else if (Side == SP_Split)
					Kept.AddItem(Back);
			}

			FVector Tangent, Bitangent;
			Normal.FindBestAxisVectors(Tangent, Bitangent);
			const FLOAT Span = WORLD_MAX;
			FPoly Cap;
			Cap.Init();
			Cap.PolyFlags = PF_DefaultFlags;
			Cap.Vertices.AddItem(Base + Tangent * Span);
			Cap.Vertices.AddItem(Base - (Tangent + Bitangent) * (Span * 0.5f));
			Cap.Vertices.AddItem(Base + Bitangent * Span);
			Cap.CalcNormal(TRUE);
			Cap.Fix();
			if (Cap.Vertices.Num() < 3 || Cap.Finalize(NULL, TRUE))
				continue;
			for (INT Face = 0; Face < Kept.Num() && Cap.Vertices.Num(); ++Face)
			{
				FPoly Front, Back;
				const INT Side = Cap.SplitWithPlane(Kept(Face).Base, Kept(Face).Normal, &Front, &Back, TRUE);
				if (Side == SP_Split)
					Cap = Back;
				else if (Side == SP_Front)
					Cap.Vertices.Empty();
			}
			if (Cap.Vertices.Num() > 2 && !Cap.Finalize(NULL, TRUE))
				Kept.AddItem(Cap);
			Polys = Kept;
		}
		BuilderBrush->Brush->Polys->Element.Empty();
		for (INT Index = 0; Index < Polys.Num(); ++Index)
			BuilderBrush->Brush->Polys->Element.AddItem(Polys(Index));
		BuilderBrush->ClearComponents();
		BuilderBrush->ConditionalUpdateComponents();
	}

	Editor.Exec(TEXT("BRUSH ADDVOLUME CLASS=BlockingVolume"), Ar);
	for (FSelectionIterator It(*Editor.GetSelectedActors()); It; ++It)
		if (AStaticMeshActor* Actor = Cast<AStaticMeshActor>(*It))
		{
			Actor->Modify();
			Actor->CollisionType = COLLIDE_BlockWeapons;
			Actor->SetCollisionFromCollisionType();
		}
	Editor.RedrawLevelEditingViewports();
}
}

UBOOL UUnrealEdEngine::Exec_Edit(const TCHAR* Cmd, FOutputDevice&)
{
	const UBOOL bCut = ParseCommand(&Cmd, TEXT("CUT"));
	if (bCut || ParseCommand(&Cmd, TEXT("COPY")))
	{
		TArray<AActor*> Actors;
		if (bCut)
		{
			const FScopedTransaction Transaction(*LocalizeUnrealEd("Cut"));
			CopyActorSelection(*this, Actors, TRUE, TRUE);
			if (!DeleteActors(*this, Actors, TRUE))
				return FALSE;
		}
		else
			CopyActorSelection(*this, Actors, TRUE, TRUE);
		return FALSE;
	}
	if (!ParseCommand(&Cmd, TEXT("PASTE")))
		return FALSE;

	const FVector Cursor = ClickLocation;
	const FVector Origin(0, 0, 0);
	const FVector* Destination = NULL;
	const ANSICHAR* TransactionName = "Paste";
	TCHAR Target[15];
	if (Parse(Cmd, TEXT("TO="), Target, ARRAY_COUNT(Target)))
	{
		if (!appStrcmp(Target, TEXT("HERE")))
		{
			TransactionName = "PasteHere";
			Destination = &Cursor;
		}
		else if (!appStrcmp(Target, TEXT("ORIGIN")))
		{
			TransactionName = "PasteToWorldOrigin";
			Destination = &Origin;
		}
	}

	const FScopedTransaction Transaction(*LocalizeUnrealEd(TransactionName));
	SelectNone(TRUE, FALSE);
	FString Source;
	if (PasteSource(Source))
		PasteActors(*this, Source, Destination);
	RedrawLevelEditingViewports();
	return FALSE;
}

UBOOL UUnrealEdEngine::Exec_Actor(const TCHAR* Cmd, FOutputDevice& Ar)
{
	const TCHAR* Original = Cmd;
	if (ParseCommand(&Cmd, TEXT("ADD")))
	{
		UClass* Class = NULL;
		if (!ParseObject<UClass>(Cmd, TEXT("CLASS="), Class, ANY_PACKAGE) ||
			!Class->IsChildOf(AActor::StaticClass()))
			return FALSE;
		INT bSnap = TRUE;
		Parse(Cmd, TEXT("SNAP="), bSnap);
		const FVector Origin(0, 0, 0);
		if (bSnap)
			Constraints.Snap(ClickLocation, Origin);
		const FVector Normal(ClickPlane);
		const FVector Extent = Class->GetDefaultActor()->GetCylinderExtent();
		FVector Placement = ClickLocation + Normal * (FBoxPushOut(Normal, Extent) + 0.1f);
		if (bSnap)
			Constraints.Snap(Placement, Origin);
		AddEditorActor(*this, Class, Placement);
		RedrawLevelEditingViewports();
		return TRUE;
	}
	if (ParseCommand(&Cmd, TEXT("CREATE_BV_BOUNDINGBOX")))
	{
		CreateBlockingVolume(*this, Cmd, Ar, FALSE);
		return TRUE;
	}
	if (ParseCommand(&Cmd, TEXT("CREATE_BV_CONVEXVOLUME")))
	{
		CreateBlockingVolume(*this, Cmd, Ar, TRUE);
		return TRUE;
	}
	if (ParseCommand(&Cmd, TEXT("MIRROR")))
	{
		FVector Scale(1, 1, 1);
		GetFVECTOR(Cmd, Scale);
		for (INT Axis = 0; Axis < 3; ++Axis)
			if (!Scale[Axis])
				Scale[Axis] = 1.0f;
		MirrorSelection(*this, Scale);
		return TRUE;
	}
	if (ParseCommand(&Cmd, TEXT("APPLYTRANSFORM")))
	{
		appMsgf(AMT_OK, LocalizeSecure(LocalizeUnrealEd("Error_TriedToExecDeprecatedCmd"), Original));
		return FALSE;
	}
	if (ParseCommand(&Cmd, TEXT("REPLACE")))
	{
		if (ParseCommand(&Cmd, TEXT("BRUSH")))
		{
			const FScopedTransaction Transaction(*LocalizeUnrealEd("ReplaceSelectedBrushActors"));
			ReplaceSelectedActors(*this, NULL);
			return TRUE;
		}
		UClass* Class = NULL;
		if (ParseObject<UClass>(Cmd, TEXT("CLASS="), Class, ANY_PACKAGE) && Class->IsChildOf(AActor::StaticClass()))
		{
			const FScopedTransaction Transaction(*LocalizeUnrealEd("ReplaceSelectedNonBrushActors"));
			ReplaceSelectedActors(*this, Class);
			return TRUE;
		}
		return FALSE;
	}
	if (ParseCommand(&Cmd, TEXT("HIDE")))
	{
		if (ParseCommand(&Cmd, TEXT("SELECTED")))
		{
			const FScopedTransaction Transaction(*LocalizeUnrealEd("HideSelectedActors"));
			ChangeActorVisibility(*this, HideSelectedActors);
			return TRUE;
		}
		if (ParseCommand(&Cmd, TEXT("UNSELECTED")))
		{
			const FScopedTransaction Transaction(*LocalizeUnrealEd("HideUnselected"));
			ChangeActorVisibility(*this, HideUnselectedActors);
			return TRUE;
		}
		return FALSE;
	}
	if (ParseCommand(&Cmd, TEXT("UNHIDE")))
	{
		const FScopedTransaction Transaction(*LocalizeUnrealEd("UnHideAll"));
		ChangeActorVisibility(*this, UnhideAllActors);
		return TRUE;
	}
	if (ParseCommand(&Cmd, TEXT("SELECT")))
	{
		if (ParseCommand(&Cmd, TEXT("NONE")))
			return Exec(TEXT("SELECT NONE"), Ar);
		if (ParseCommand(&Cmd, TEXT("ALL")))
		{
			const FScopedTransaction Transaction(*LocalizeUnrealEd("SelectAll"));
			if (ParseCommand(&Cmd, TEXT("FROMOBJ")))
				SelectFromActorTypes(*this);
			else
				SelectVisibleActors(*this, FALSE);
			return TRUE;
		}
		if (ParseCommand(&Cmd, TEXT("INSIDE")))
		{
			appMsgf(AMT_OK, LocalizeSecure(LocalizeUnrealEd("Error_TriedToExecDeprecatedCmd"), Original));
			return FALSE;
		}
		if (ParseCommand(&Cmd, TEXT("INVERT")))
		{
			const FScopedTransaction Transaction(*LocalizeUnrealEd("SelectInvert"));
			SelectVisibleActors(*this, TRUE);
			return TRUE;
		}

		const UBOOL bExactClass = ParseCommand(&Cmd, TEXT("OFCLASS"));
		if (bExactClass || ParseCommand(&Cmd, TEXT("OFSUBCLASS")))
		{
			UClass* Class = NULL;
			if (!ParseObject<UClass>(Cmd, TEXT("CLASS="), Class, ANY_PACKAGE))
				Ar.Log(NAME_ExecWarning, TEXT("Missing class"));
			else
			{
				const FString Description = bExactClass ? LocalizeUnrealEd("SelectOfClass") : LocalizeUnrealEd("SelectSubclassOfClass");
				const FScopedTransaction Transaction(*Description);
				SelectActorClass(*this, Class, !bExactClass);
			}
			return TRUE;
		}

		if (ParseCommand(&Cmd, TEXT("DELETED")))
		{
			const FScopedTransaction Transaction(*LocalizeUnrealEd("SelectDeleted"));
			GetSelectedActors()->Modify();
			for (FActorIterator It; It; ++It)
				if (It->bDeleteMe && !It->IsHiddenEd())
					SelectActor(*It, TRUE, NULL, FALSE);
			NoteSelectionChange();
			return TRUE;
		}
		if (ParseCommand(&Cmd, TEXT("MATCHINGSTATICMESH")))
		{
			const FScopedTransaction Transaction(*LocalizeUnrealEd("SelectMatchingStaticMesh"));
			SelectMatchingStaticMeshes(*this, ParseCommand(&Cmd, TEXT("ALLCLASSES")));
			return TRUE;
		}
		if (ParseCommand(&Cmd, TEXT("KISMETREF")))
		{
			const FScopedTransaction Transaction(*LocalizeUnrealEd("SelectKismetReferencedActors"));
			const UBOOL bReferenced = ParseCommand(&Cmd, TEXT("1"));
			GetSelectedActors()->Modify();
			SelectNone(FALSE, TRUE);
			for (FActorIterator It; It; ++It)
				if (It->IsReferencedByKismet() == bReferenced)
					SelectActor(*It, TRUE, NULL, FALSE);
			NoteSelectionChange();
			return TRUE;
		}
		FString Name;
		if (Parse(Cmd, TEXT("NAME="), Name))
		{
			AActor* Actor = FindObject<AActor>(GWorld->CurrentLevel, *Name);
			if (!Actor)
				return TRUE;
			const FScopedTransaction Transaction(*LocalizeUnrealEd("SelectToggleSingleActor"));
			GetSelectedActors()->Modify();
			SelectActor(Actor, !Actor->IsSelected(), NULL, TRUE);
			return TRUE;
		}
		return FALSE;
	}
	if (ParseCommand(&Cmd, TEXT("DELETE")))
	{
		const FScopedTransaction Transaction(*LocalizeUnrealEd("DeleteActors"));
		DeleteActors(*this, SelectedActors(*this), TRUE);
		return TRUE;
	}
	if (ParseCommand(&Cmd, TEXT("UPDATE")))
	{
		for (FSelectionIterator It(*GetSelectedActors()); It; ++It)
		{
			AActor* Actor = static_cast<AActor*>(*It);
			Actor->PreEditChange(NULL);
			Actor->PostEditChange();
		}
		return TRUE;
	}
	if (ParseCommand(&Cmd, TEXT("SET")))
	{
		RedrawLevelEditingViewports();
		GCallbackEvent->Send(CALLBACK_RefreshEditor_LevelBrowser);
		return TRUE;
	}
	if (ParseCommand(&Cmd, TEXT("RESET")))
	{
		ResetActorSelection(*this, Cmd);
		return TRUE;
	}
	if (ParseCommand(&Cmd, TEXT("DUPLICATE")))
	{
		const FScopedTransaction Transaction(*LocalizeUnrealEd("DuplicateActors"));
		TArray<AActor*> Actors;
		const FString Data = CopyActorSelection(*this, Actors, FALSE, FALSE);
		if (Actors.Num())
		{
			FBox Bounds(0);
			for (INT Index = 0; Index < Actors.Num(); ++Index)
				Bounds += Actors(Index)->Location;
			const FLOAT Offset = Constraints.GetGridSize();
			const FVector Destination = Bounds.GetCenter() + FVector(Offset, Offset, 0);
			SelectNone(FALSE, TRUE);
			PasteActors(*this, Data, &Destination);
		}
		RedrawLevelEditingViewports();
		return TRUE;
	}
	if (ParseCommand(&Cmd, TEXT("ALIGN")))
	{
		AlignActorSelection(*this, Cmd);
		return TRUE;
	}
	if (ParseCommand(&Cmd, TEXT("LEVELCURRENT")))
	{
		const TArray<AActor*> Actors = SelectedActors(*this);
		if (Actors.Num())
		{
			ULevel* Level = Actors(0)->GetLevel();
			for (INT Index = 1; Index < Actors.Num(); ++Index)
				if (Actors(Index)->GetLevel() != Level)
					return TRUE;
			GWorld->CurrentLevel = Level;
			GCallbackEvent->Send(CALLBACK_RefreshEditor_LevelBrowser);
		}
		return TRUE;
	}
	if (ParseCommand(&Cmd, TEXT("MOVETOCURRENT")))
	{
		const FScopedTransaction Transaction(*LocalizeUnrealEd("MoveSelectedActorsToCurrentLevel"));
		USelection* Selection = GetSelectedActors();
		Selection->Modify();
		const TArray<AActor*> OriginalSelection = SelectedActors(*this);
		for (INT Index = 0; Index < OriginalSelection.Num(); ++Index)
			if (OriginalSelection(Index)->GetLevel() == GWorld->CurrentLevel)
				Selection->Deselect(OriginalSelection(Index));

		TArray<AActor*> Moved;
		const FString Data = CopyActorSelection(*this, Moved, FALSE, FALSE);
		if (Moved.Num())
		{
			SelectNone(FALSE, TRUE);
			PasteActors(*this, Data, NULL);
			const TArray<AActor*> Imported = SelectedActors(*this);
			if (Imported.Num() == Moved.Num() && DeleteActors(*this, Moved, TRUE))
			{
				for (INT Index = 0; Index < OriginalSelection.Num(); ++Index)
					if (OriginalSelection(Index)->GetLevel() == GWorld->CurrentLevel)
						SelectActor(OriginalSelection(Index), TRUE, NULL, FALSE);
				NoteSelectionChange();
				return TRUE;
			}
			DeleteActors(*this, Imported, FALSE);
		}

		for (INT Index = 0; Index < OriginalSelection.Num(); ++Index)
			SelectActor(OriginalSelection(Index), TRUE, NULL, FALSE);
		NoteSelectionChange();
		return TRUE;
	}
	if (ParseCommand(&Cmd, TEXT("DESELECT")))
	{
		const FScopedTransaction Transaction(TEXT("Deselect Actor(s)"));
		GetSelectedActors()->Modify();
		SelectNone(TRUE, TRUE);
		for (INT Index = 0; Index < ActorProperties.Num(); ++Index)
			ActorProperties(Index)->Destroy();
		ActorProperties.Empty();
		return TRUE;
	}
	if (ParseCommand(&Cmd, TEXT("TOGGLE")))
	{
		if (ParseCommand(&Cmd, TEXT("LOCKMOVEMENT")))
		{
			UBOOL bChanged = FALSE;
			for (FSelectionIterator It(*GetSelectedActors()); It; ++It)
			{
				AActor* Actor = static_cast<AActor*>(*It);
				Actor->Modify();
				Actor->bLockLocation = !Actor->bLockLocation;
				Actor->MarkPackageDirty();
				bChanged = TRUE;
			}
			if (bChanged)
				GCallbackEvent->Send(CALLBACK_LevelDirtied);
		}
		RedrawLevelEditingViewports();
		return TRUE;
	}
	return FALSE;
}
