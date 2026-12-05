#include "RetailEditorFrame.h"
#include "RetailModeBar.h"
#include "RetailEditorMapIO.h"
#include "ScopedTransaction.h"
#include "SurfaceIterators.h"
#include "UnTerrain.h"
#include "../Inc/RetailEditorModes.h"

namespace UE3::RetailUnrealEd
{
static_assert(sizeof(FEditorModeTools) == 0x60);
static_assert(offsetof(FEditorModeTools, Modes) == 0x04);
static_assert(offsetof(FEditorModeTools, PivotLocation) == 0x18);
static_assert(offsetof(FEditorModeTools, SnappedLocation) == 0x24);
static_assert(offsetof(FEditorModeTools, CoordSystem) == 0x3c);

namespace
{
class FEdModeCoverEdit final : public FEdMode
{
public:
	FEdModeCoverEdit()
		: FEdMode(EM_CoverEdit, TEXT("Cover Editing"))
	{
	}

	void Enter() override
	{
		FEdMode::Enter();
		for (INT Index = 0; Index < GEditor->ViewportClients.Num(); ++Index)
		{
			GEditor->ViewportClients(Index)->ShowFlags |= SHOW_Cover;
		}
	}

	void Exit() override
	{
		for (INT Index = 0; Index < GEditor->ViewportClients.Num(); ++Index)
		{
			GEditor->ViewportClients(Index)->ShowFlags &= ~SHOW_Cover;
		}
		FEdMode::Exit();
	}
};

class FEdModeTexture final : public FEdMode
{
public:
	FEdModeTexture()
		: FEdMode(EM_Texture, TEXT("Texture Alignment"))
	{
	}

	void Enter() override
	{
		FEdMode::Enter();
		PreviousCoordSystem = GEditorModeTools().CoordSystem;
		GEditorModeTools().CoordSystem = COORD_Local;
	}

	void Exit() override
	{
		if (Transaction)
		{
			EndTracking();
		}
		GEditorModeTools().CoordSystem = PreviousCoordSystem;
		FEdMode::Exit();
	}

	UBOOL StartTracking() override
	{
		if (Transaction)
		{
			EndTracking();
		}
		PreviousDrag = FVector(0.f);
		Transaction = new FScopedTransaction(*LocalizeUnrealEd("TextureManipulation"));
		for (INT LevelIndex = 0; LevelIndex < GWorld->Levels.Num(); ++LevelIndex)
		{
			GWorld->Levels(LevelIndex)->Model->ModifySelectedSurfs(TRUE);
		}
		return TRUE;
	}

	UBOOL EndTracking() override
	{
		delete Transaction;
		Transaction = NULL;
		GWorld->MarkPackageDirty();
		GCallbackEvent->Send(CALLBACK_LevelDirtied);
		return TRUE;
	}

	UBOOL InputDelta(FEditorLevelViewportClient* Viewport, FViewport*, FVector& Drag, FRotator& Rotation, FVector& Scale) override
	{
		if (CurrentWidgetAxis == AXIS_None)
		{
			return FALSE;
		}
		const FVector Delta = Viewport->IsPerspective() ? Drag - PreviousDrag : Drag;
		PreviousDrag = Drag;

		FMatrix SurfaceAxes = FMatrix::Identity;
		for (TSelectedSurfaceIterator<> It; It; ++It)
		{
			FBspSurf& Surf = **It;
			if (ABrush* Brush = Cast<ABrush>(Surf.Actor))
			{
				const FPoly& Poly = Brush->Brush->Polys->Element(Surf.iBrushPoly);
				SurfaceAxes.SetAxis(0, Poly.TextureU);
				SurfaceAxes.SetAxis(1, Poly.TextureV);
				SurfaceAxes.SetAxis(2, Poly.Normal);
				SurfaceAxes.RemoveScaling();
				break;
			}
		}

		if (!Delta.IsZero())
		{
			const FVector LocalDrag = SurfaceAxes.InverseTransformNormal(Delta);
			PanSelectedSurfaceTextures(appTrunc(LocalDrag.X), appTrunc(LocalDrag.Y), FALSE);
		}

		if (!Rotation.IsZero())
		{
			const FRotationMatrix Rotate(Rotation);
			for (TSelectedSurfaceIterator<> It; It; ++It)
			{
				FBspSurf& Surf = **It;
				UModel* Model = It.GetModel();
				const FVector U = Rotate.TransformNormal(Model->Vectors(Surf.vTextureU));
				const FVector V = Rotate.TransformNormal(Model->Vectors(Surf.vTextureV));
				Surf.vTextureU = Model->Vectors.AddItem(U);
				Surf.vTextureV = Model->Vectors.AddItem(V);
				UpdateBrushPolyFromSurface(Model, It.GetSurfaceIndex(), TRUE);
			}
		}

		if (!Scale.IsZero())
		{
			const FLOAT GridSize = GEditor->Constraints.GetGridSize();
			const FLOAT ScaleU = 1.f - (Scale.X / GridSize / 100.f);
			const FLOAT ScaleV = 1.f - (Scale.Y / GridSize / 100.f);
			ScaleSelectedSurfaceTextures(ScaleU, 0.f, 0.f, ScaleV, FALSE);
		}

		return TRUE;
	}

private:
	ECoordSystem PreviousCoordSystem = COORD_World;
	FVector PreviousDrag = FVector(0.f);
	FScopedTransaction* Transaction = NULL;
};

class FEdModeTerrainEditing final : public FEdMode
{
public:
	FEdModeTerrainEditing()
		: FEdMode(EM_TerrainEdit, TEXT("Terrain Editing"))
	{
	}

	UBOOL Select(AActor* Actor, UBOOL bSelected) override
	{
		ATerrain* Terrain = Cast<ATerrain>(Actor);
		if (Terrain)
		{
			if (bSelected)
			{
				CurrentTerrain = Terrain;
			}
			else if (Terrain == CurrentTerrain)
			{
				CurrentTerrain = NULL;
			}
		}
		return FALSE;
	}

	void ActorSelectionChangeNotify() override
	{
		CurrentTerrain = GEditor->GetSelectedActors()->GetTop<ATerrain>();
	}

	void Enter() override
	{
		FEdMode::Enter();
		ActorSelectionChangeNotify();
	}

	void Exit() override
	{
		CurrentTerrain = NULL;
		FEdMode::Exit();
	}

	void Serialize(FArchive& Ar) override
	{
		FEdMode::Serialize(Ar);
		Ar << CurrentTerrain;
	}

private:
	ATerrain* CurrentTerrain = NULL;
};
}

void FEditorModeTools::Init()
{
	GConfig->GetBool(TEXT("FEditorModeTools"), TEXT("ShowWidget"), bShowWidget, GEditorIni);
	GConfig->GetBool(TEXT("FEditorModeTools"), TEXT("MouseLock"), bMouseLock, GEditorIni);
	INT SavedCoordSystem = CoordSystem;
	GConfig->GetInt(TEXT("FEditorModeTools"), TEXT("CoordSystem"), SavedCoordSystem, GEditorIni);
	CoordSystem = static_cast<ECoordSystem>(SavedCoordSystem);

	check(Modes.Num() == 0);
	Modes.AddItem(new FEdMode(EM_Default, TEXT("Default")));
	AddGeometryMode();
	Modes.AddItem(new FEdModeTerrainEditing);
	Modes.AddItem(new FEdModeTexture);
	Modes.AddItem(new FEdModeCoverEdit);

	GCallbackEvent->Register(CALLBACK_SelectObject, this);
	GCallbackEvent->Register(CALLBACK_SelChange, this);
}

void FEditorModeTools::SetModeBar(EEditorMode Mode, WxModeBar* Bar)
{
	FEdMode* RegisteredMode = FindMode(Mode);
	check(RegisteredMode && Bar);
	RegisteredMode->ModeBar = Bar;
	Bar->Show(RegisteredMode == CurrentMode);
	if (RegisteredMode == CurrentMode)
	{
		GApp->EditorFrame->ModeBar = Bar;
		Bar->LoadData();
	}
}

FEditorModeTools::FEditorModeTools()
	: PivotShown(FALSE)
	, Snapping(FALSE)
	, CoordSystem(COORD_World)
	, CurrentMode(NULL)
	, WidgetMode(WM_Translate)
	, OverrideWidgetMode(WM_None)
	, bShowWidget(TRUE)
	, bMouseLock(FALSE)
{
}

FEditorModeTools::~FEditorModeTools()
{
	GCallbackEvent->UnregisterAll(this);
	for (INT Index = 0; Index < Modes.Num(); ++Index)
	{
		delete Modes(Index);
	}
}

FEditorModeTools& GEditorModeTools()
{
	static FEditorModeTools* Modes = new FEditorModeTools;
	return *Modes;
}

FEdMode* FEditorModeTools::FindMode(EEditorMode Mode) const
{
	for (INT Index = 0; Index < Modes.Num(); ++Index)
	{
		if (Modes(Index)->GetID() == Mode)
		{
			return Modes(Index);
		}
	}
	return NULL;
}

EEditorMode FEditorModeTools::GetCurrentModeID() const
{
	return CurrentMode ? CurrentMode->GetID() : EM_None;
}

void FEditorModeTools::SetCurrentMode(EEditorMode Mode)
{
	if (CurrentMode && CurrentMode->GetID() == Mode)
	{
		return;
	}
	if (CurrentMode)
	{
		if (CurrentMode->ModeBar)
		{
			CurrentMode->ModeBar->SaveData();
			CurrentMode->ModeBar->Hide();
		}
		CurrentMode->Exit();
	}
	CurrentMode = FindMode(Mode);
	if (!CurrentMode)
	{
		CurrentMode = Modes(0);
	}
	CurrentMode->Enter();
	WxEditorFrame* Frame = GApp->EditorFrame;
	Frame->ModeBar = CurrentMode->ModeBar;
	if (Frame->ModeBar)
	{
		Frame->ModeBar->LoadData();
		Frame->ModeBar->Show();
	}
	wxSizeEvent SizeEvent;
	Frame->OnSize(SizeEvent);
	GCallbackEvent->Send(CALLBACK_UpdateUI);
}

void FEditorModeTools::Send(ECallbackEventType Event, UObject* Object)
{
	if (Event != CALLBACK_SelectObject && Event != CALLBACK_SelChange)
	{
		return;
	}

	AActor* Actor = Cast<AActor>(Object);
	if (Actor && GEditor->GetSelectedActors()->IsSelected(Actor))
	{
		PivotLocation = SnappedLocation = Actor->Location;
	}

	const EEditorMode Mode = GetCurrentModeID();
	if (CurrentMode)
	{
		CurrentMode->ActorSelectionChangeNotify();
	}
	if (Mode == EM_InterpEdit)
	{
		return;
	}

	if (Mode == EM_CoverEdit)
	{
		for (FSelectionIterator It(*GEditor->GetSelectedActors()); It; ++It)
		{
			UObject* Selected = *It;
			ACoverLink* Link = Cast<ACoverLink>(Selected);
			ACoverGroup* Group = Cast<ACoverGroup>(Selected);
			if ((Link && Link->IsSelected()) || (Group && Group->IsSelected()))
			{
				return;
			}
		}
		SetCurrentMode(EM_Default);
	}
	else if (Actor && Actor->IsSelected() &&
		(Actor->IsA(ACoverLink::StaticClass()) || Actor->IsA(ACoverGroup::StaticClass())))
	{
		SetCurrentMode(EM_CoverEdit);
	}
}

void FEditorModeTools::Serialize(FArchive& Ar)
{
	for (INT Index = 0; Index < Modes.Num(); ++Index)
	{
		FEdMode* Mode = Modes(Index);
		Mode->Serialize(Ar);
		Ar << Mode->Component;
	}
}

void FEditorModeTools::SaveConfig()
{
	GConfig->SetBool(TEXT("FEditorModeTools"), TEXT("ShowWidget"), bShowWidget, GEditorIni);
	GConfig->SetBool(TEXT("FEditorModeTools"), TEXT("MouseLock"), bMouseLock, GEditorIni);
	GConfig->SetInt(TEXT("FEditorModeTools"), TEXT("CoordSystem"), CoordSystem, GEditorIni);
}
}
