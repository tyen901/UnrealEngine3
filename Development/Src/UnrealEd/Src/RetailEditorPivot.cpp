#include "RetailEditorFrame.h"
#include "RetailEditorModes.h"
#include "RetailUnrealEdEngine.h"
#include "RetailEditorMapIO.h"
#include "ScopedTransaction.h"
#include "EnginePrefabClasses.h"

namespace
{
constexpr INT MoveActorClickFlag = 1;
}

void UUnrealEdEngine::NoteActorMovement()
{
	if (GUndo || (GEditor->ClickFlags & MoveActorClickFlag)) return;
	GEditor->ClickFlags |= MoveActorClickFlag;
	const FScopedTransaction Transaction(*LocalizeUnrealEd("ActorMovement"));
	UE3::RetailUnrealEd::FEditorModeTools& Mode = UE3::RetailUnrealEd::GEditorModeTools();
	Mode.Snapping = FALSE;

	USelection* Actors = GetSelectedActors();
	if (!FSelectionIterator(*Actors))
	{
		Actors->Modify(FALSE);
		SelectActor(GWorld->GetBrush(), TRUE, NULL, TRUE);
	}
	for (FSelectionIterator It(*Actors); It; ++It)
	{
		if (static_cast<AActor*>(*It)->bEdShouldSnap)
		{
			Mode.Snapping = TRUE;
			break;
		}
	}
	for (FSelectionIterator It(*Actors); It; ++It)
	{
		AActor* Actor = static_cast<AActor*>(*It);
		Actor->Modify(FALSE);
		if (Actor->IsABrush())
		{
			ABrush* Brush = static_cast<ABrush*>(Actor);
			if (Brush->Brush) Brush->Brush->Polys->Element.ModifyAllItems();
		}
	}
}

void UUnrealEdEngine::SetPivot(FVector Pivot, UBOOL bSnap, UBOOL bAssign, UBOOL bIgnoreAxis)
{
	UE3::RetailUnrealEd::FEditorModeTools& Mode = UE3::RetailUnrealEd::GEditorModeTools();
	if (!bIgnoreAxis)
	{
		for (INT Axis = 0; Axis < 3; ++Axis)
			if (Pivot[Axis] == 0.f) Pivot[Axis] = Mode.PivotLocation[Axis];
	}
	Mode.GridBase = FVector(0,0,0);
	Mode.PivotLocation = Mode.SnappedLocation = Pivot;
	if (bSnap)
	{
		FRotator Rotation(0,0,0);
		Constraints.Snap(Mode.SnappedLocation, Mode.GridBase, Rotation);
		Mode.PivotLocation = Mode.SnappedLocation;
	}
	INT Count = 0, SnapCount = 0;
	for (FSelectionIterator It(*GetSelectedActors()); It; ++It)
	{
		AActor* Actor = static_cast<AActor*>(*It);
		++Count;
		SnapCount += Actor->bEdShouldSnap;
		if (bAssign)
		{
			if (Actor->IsABrush() && !Actor->IsAVolume())
			{
				Actor->Modify(FALSE);
				const FVector Delta = Mode.SnappedLocation - Actor->Location;
				Actor->Location += Delta;
				Actor->PrePivot += Delta;
			}
			Actor->PostEditMove(TRUE);
		}
	}
	Mode.PivotShown = SnapCount > 0 || Count > 1;
}

void UUnrealEdEngine::FinishAllSnaps()
{
	if (!(ClickFlags & MoveActorClickFlag)) return;
	ClickFlags &= ~MoveActorClickFlag;
	for (FSelectionIterator It(*GetSelectedActors()); It; ++It)
	{
		AActor* Actor = static_cast<AActor*>(*It);
		Actor->Modify(FALSE);
		Actor->InvalidateLightingCache();
		Actor->PostEditMove(TRUE);
	}
}

void UUnrealEdEngine::RedrawLevelEditingViewports(UBOOL bInvalidateHitProxies)
{
	if (!GApp || !GApp->EditorFrame || !GApp->EditorFrame->ViewportConfigData) return;
	FViewportConfig_Data* Config = GApp->EditorFrame->ViewportConfigData;
	for (INT Index = 0; Index < Config->GetViewportCount(); ++Index)
	{
		FVCD_Viewport& View = Config->AccessViewport(Index);
		if (!View.bEnabled || !View.ViewportWindow) continue;
		if (bInvalidateHitProxies)
			View.ViewportWindow->Viewport->Invalidate();
		else
			View.ViewportWindow->Viewport->InvalidateDisplay();
	}
}

UBOOL UUnrealEdEngine::Exec_Pivot(const TCHAR* Str, FOutputDevice&)
{
	const UBOOL bHere = ParseCommand(&Str, TEXT("HERE"));
	const UBOOL bSnapped = !bHere && ParseCommand(&Str, TEXT("SNAPPED"));
	if (bHere || bSnapped)
	{
		const UBOOL bAssign = ParseCommand(&Str, TEXT("ASSIGN"));
		NoteActorMovement();
		SetPivot(ClickLocation, bSnapped, bAssign, FALSE);
		FinishAllSnaps();
		RedrawLevelEditingViewports();
	}
	else if (ParseCommand(&Str, TEXT("CENTERSELECTION")))
	{
		NoteActorMovement();
		FVector Center(0,0,0);
		INT Count = 0;
		for (FSelectionIterator It(*GetSelectedActors()); It; ++It)
		{
			Center += static_cast<AActor*>(*It)->Location;
			++Count;
		}
		if (Count)
		{
			ClickLocation = Center / Count;
			SetPivot(ClickLocation, FALSE, FALSE, FALSE);
			FinishAllSnaps();
		}
		RedrawLevelEditingViewports();
	}
	return FALSE;
}

void UUnrealEdEngine::ResetPivot()
{
	UE3::RetailUnrealEd::FEditorModeTools& Mode = UE3::RetailUnrealEd::GEditorModeTools();
	Mode.PivotShown = FALSE;
	Mode.Snapping = FALSE;
}

void UUnrealEdEngine::NoteSelectionChange()
{
	GCallbackEvent->Send(CALLBACK_SelChange);
	AActor* Last = NULL;
	for (FSelectionIterator It(*GetSelectedActors()); It; ++It)
		Last = static_cast<AActor*>(*It);
	if (Last)
		SetPivot(Last->Location, FALSE, FALSE, TRUE);
	else
		ResetPivot();
	UE3::RetailUnrealEd::GEditorModeTools().GetCurrentMode()->ActorSelectionChangeNotify();
	UpdatePropertyWindows();
	RedrawLevelEditingViewports();
}

static void DeselectSurfaces(ULevel* Level)
{
	if (!Level)
		return;

	UModel* Model = Level->Model;
	for (INT Index = 0; Index < Model->Surfs.Num(); ++Index)
	{
		FBspSurf& Surf = Model->Surfs(Index);
		if (Surf.PolyFlags & PF_Selected)
		{
			Model->ModifySurf(Index, FALSE);
			Surf.PolyFlags &= ~PF_Selected;
		}
	}
}

void UUnrealEdEngine::SelectBSPSurf(UModel* Model, INT SurfaceIndex, UBOOL bSelect, UBOOL bNotify)
{
	if (GEdSelectionLock)
	{
		return;
	}

	Model->ModifySurf(SurfaceIndex, FALSE);
	FBspSurf& Surface = Model->Surfs(SurfaceIndex);
	if (bSelect)
	{
		Surface.PolyFlags |= PF_Selected;
	}
	else
	{
		Surface.PolyFlags &= ~PF_Selected;
	}

	if (bNotify)
	{
		NoteSelectionChange();
	}
}

void UUnrealEdEngine::SelectNone(UBOOL bNotify, UBOOL bDeselectBSPSurfs, UBOOL)
{
	if (GEdSelectionLock)
		return;

	USelection* Selection = GetSelectedActors();
	Selection->Modify(FALSE);
	TArray<AActor*> Selected;
	for (FSelectionIterator It(*Selection); It; ++It)
		Selected.AddItem(static_cast<AActor*>(*It));

	for (INT Index = 0; Index < Selected.Num(); ++Index)
		SelectActor(Selected(Index), FALSE, NULL, FALSE);

	if (bDeselectBSPSurfs)
	{
		DeselectSurfaces(GWorld->PersistentLevel);
		const AWorldInfo* WorldInfo = GWorld->GetWorldInfo();
		for (INT Index = 0; Index < WorldInfo->StreamingLevels.Num(); ++Index)
		{
			if (ULevelStreaming* StreamingLevel = WorldInfo->StreamingLevels(Index))
				DeselectSurfaces(StreamingLevel->LoadedLevel);
		}
	}

	Selection->DeselectAll();
	if (bNotify)
		NoteSelectionChange();
}

void UUnrealEdEngine::SelectActor(AActor* Actor, UBOOL bSelect, FViewportClient* Viewport, UBOOL bNotify, UBOOL bSelectEvenIfHidden)
{
	static UBOOL bIteratingPrefab = FALSE;
	if (GEdSelectionLock || (bSelect && !bSelectEvenIfHidden && (!Actor || Actor->IsHiddenEd()))) return;
	if (!UE3::RetailUnrealEd::GEditorModeTools().GetCurrentMode()->Select(Actor, bSelect))
	{
		if (!bIteratingPrefab && (bPrefabsLocked || Cast<APrefabInstance>(Actor)))
		{
			if (APrefabInstance* Prefab = Actor->FindOwningPrefabInstance())
			{
				bIteratingPrefab = TRUE;
				if (Prefab != Actor) SelectActor(Prefab, bSelect, Viewport, FALSE, TRUE);
				TArray<AActor*> Parts;
				Prefab->GetActorsInPrefabInstance(Parts);
				for (INT Index = 0; Index < Parts.Num(); ++Index)
					SelectActor(Parts(Index), bSelect, Viewport, FALSE, TRUE);
				bIteratingPrefab = FALSE;
			}
		}
		const UBOOL bWasSelected = Actor->IsSelected();
		if (!bWasSelected && !bSelect) return;
		if (!!bWasSelected != !!bSelect)
		{
			GetSelectedActors()->Select(Actor, bSelect);
			Actor->ForceUpdateComponents(FALSE, FALSE);
			if (bNotify) NoteSelectionChange();
		}
	}
	if (bSelect && GCurrentLevelEditingViewportClient && GCurrentLevelEditingViewportClient->bLockSelectedToCamera)
	{
		GCurrentLevelEditingViewportClient->ViewLocation = Actor->Location;
		GCurrentLevelEditingViewportClient->ViewRotation = Actor->Rotation;
	}
}

void UE3::RetailUnrealEd::ClearEditorSelection()
{
	if (GUnrealEd)
	{
		GUnrealEd->SelectNone(FALSE, FALSE, FALSE);
	}
}

void UE3::RetailUnrealEd::SelectImportedActor(AActor* Actor)
{
	if (GUnrealEd)
	{
		GUnrealEd->SelectActor(Actor, TRUE, NULL, FALSE);
	}
}
