#include "RetailEditorFrame.h"
#include "RetailUnrealEdEngine.h"
#include "BSPOps.h"
#include "BusyCursor.h"
#include "LevelUtils.h"
#include "RetailEditorMapIO.h"
#include "ScopedTransaction.h"
#include "SurfaceIterators.h"
#include "UnEdTran.h"

namespace
{
template <typename FOperation>
void ForEachModel(FOperation Operation)
{
	for (INT Index = 0; Index < GWorld->Levels.Num(); ++Index)
		Operation(*GWorld->Levels(Index)->Model);
}

void EnlistBspLeaves(const UModel& Model, INT Index, TArray<INT>& Fronts, TArray<INT>& Backs)
{
	const FBspNode& Node = Model.Nodes(Index);
	if (Node.iFront == INDEX_NONE)
		Fronts.AddItem(Index);
	else
		EnlistBspLeaves(Model, Node.iFront, Fronts, Backs);
	if (Node.iBack == INDEX_NONE)
		Backs.AddItem(Index);
	else
		EnlistBspLeaves(Model, Node.iBack, Fronts, Backs);
}

void RepartitionBsp(UEditorEngine& Editor, UModel* Model, INT Index, INT RebuildSimplePolys)
{
	Editor.bspBuildFPolys(Model, TRUE, Index);
	Editor.bspMergeCoplanars(Model, FALSE, FALSE);
	FBSPOps::bspBuild(Model, FBSPOps::BSP_Good, 12, 70, RebuildSimplePolys, Index);
	FBSPOps::bspRefresh(Model, TRUE);
}

UBOOL IsStaticBuildBrush(const ABrush* Brush)
{
	return Brush && Brush->IsStaticBrush() && Brush->Brush;
}

UBOOL IsDetailBrush(const ABrush& Brush)
{
	return Brush.CsgOper == CSG_Add &&
		(Brush.PolyFlags & (PF_Semisolid | PF_Portal)) == PF_Semisolid;
}

void RebuildCurrentBsp(UEditorEngine& Editor, UWorld& World)
{
	GWarn->BeginSlowTask(*LocalizeUnrealEd(TEXT("RebuildingGeometry")), FALSE);
	FBSPOps::GFastRebuild = TRUE;
	Editor.FinishAllSnaps();
	UModel* Model = World.GetModel();
	Model->EmptyModel(TRUE, TRUE);

	const TArray<AActor*>& Actors = World.CurrentLevel->Actors;
	INT BrushTotal = 0;
	for (INT Index = 0; Index < Actors.Num(); ++Index)
	{
		ABrush* Brush = Cast<ABrush>(Actors(Index));
		if (IsStaticBuildBrush(Brush) && !Brush->IsABuilderBrush())
			++BrushTotal;
	}

	// The subtractive world cube is masked out of rendering and lighting.
	constexpr FLOAT SubtractiveFaceArea = FLOAT(WORLD_MAX) * FLOAT(WORLD_MAX);
	for (INT Index = 0; Index < Actors.Num(); ++Index)
	{
		ABrush* Brush = Cast<ABrush>(Actors(Index));
		if (!IsStaticBuildBrush(Brush) || Brush->Brush->Bounds.SphereRadius <= HALF_WORLD_MAX)
			continue;
		TTransArray<FPoly>& Polys = Brush->Brush->Polys->Element;
		for (INT PolyIndex = 0; PolyIndex < Polys.Num(); ++PolyIndex)
		{
			FPoly& Poly = Polys(PolyIndex);
			const FLOAT Area = Poly.Area();
			if (Area > SubtractiveFaceArea * 0.99f && Area < SubtractiveFaceArea * 1.01f)
				Poly.Material = GEngine->RemoveSurfaceMaterial;
		}
	}

	INT BrushCount = 0;
	const auto ApplyBrushes = [&](UBOOL bDetail, const TCHAR* ProgressText)
	{
		for (INT Index = 0; Index < Actors.Num(); ++Index)
		{
			ABrush* Brush = Cast<ABrush>(Actors(Index));
			if (!IsStaticBuildBrush(Brush) || Brush->IsABuilderBrush() || IsDetailBrush(*Brush) != bDetail)
				continue;
			if (Brush->PolyFlags & PF_Portal)
				Brush->PolyFlags = (Brush->PolyFlags & ~PF_Semisolid) | PF_NotSolid;
			++BrushCount;
			GWarn->StatusUpdatef(BrushCount, BrushTotal,
				LocalizeSecure(LocalizeUnrealEd(ProgressText), BrushCount, BrushTotal));
			Editor.bspBrushCSG(Brush, Model, Brush->PolyFlags,
				static_cast<ECsgOper>(Brush->CsgOper), FALSE, TRUE, FALSE);
		}
	};
	ApplyBrushes(FALSE, TEXT("ApplyingStructuralBrushF"));
	RepartitionBsp(Editor, Model, 0, 0);
	Editor.TestVisibility(Model, 0, 0);

	TArray<INT> Fronts;
	TArray<INT> Backs;
	if (Model->Nodes.Num())
		EnlistBspLeaves(*Model, 0, Fronts, Backs);
	ApplyBrushes(TRUE, TEXT("ApplyingDetailBrushF"));

	GWarn->StatusUpdatef(0, 3, *LocalizeUnrealEd(TEXT("RebuildCSGOptimizingSubBSPs")));
	for (INT Index = 0; Index < Fronts.Num(); ++Index)
	{
		const INT Node = Model->Nodes(Fronts(Index)).iFront;
		if (Node != INDEX_NONE)
			RepartitionBsp(Editor, Model, Node, 2);
	}
	for (INT Index = 0; Index < Backs.Num(); ++Index)
	{
		const INT Node = Model->Nodes(Backs(Index)).iBack;
		if (Node != INDEX_NONE)
			RepartitionBsp(Editor, Model, Node, 2);
	}

	GWarn->StatusUpdatef(1, 3, *LocalizeUnrealEd(TEXT("RebuildCSGBuildingBoundingVolumes")));
	Editor.bspOptGeom(Model);
	FBSPOps::bspBuildBounds(Model);

	GWarn->StatusUpdatef(2, 3, *LocalizeUnrealEd(TEXT("RebuildCSGRebuildingDynamicBrushBSPs")));
	for (FActorIterator It; It; ++It)
	{
		ABrush* Brush = Cast<ABrush>(*It);
		if (Brush && Brush->Brush && !Brush->IsStaticBrush())
			FBSPOps::csgPrepMovingBrush(Brush);
	}

	FBSPOps::GFastRebuild = FALSE;
	World.CurrentLevel->MarkPackageDirty();
	GWarn->EndSlowTask();
}

void SetSurfaceFlags(UModel& Model, INT Index, DWORD Flags, UBOOL bUpdateMaster)
{
	if (Model.Surfs(Index).PolyFlags != Flags)
	{
		Model.ModifySurf(Index, bUpdateMaster);
		Model.Surfs(Index).PolyFlags = Flags;
		if (bUpdateMaster)
			UE3::RetailUnrealEd::UpdateBrushPolyFromSurface(&Model, Index, FALSE);
	}
}

void SelectMatchingBrushes(UModel& Model)
{
	TArray<ABrush*> Brushes;
	for (INT Index = 0; Index < Model.Surfs.Num(); ++Index)
	{
		const FBspSurf& Surface = Model.Surfs(Index);
		if ((Surface.PolyFlags & PF_Selected) && Surface.Actor)
			Brushes.AddUniqueItem(Surface.Actor);
	}
	for (INT Index = 0; Index < Model.Surfs.Num(); ++Index)
	{
		const FBspSurf& Surface = Model.Surfs(Index);
		ABrush* Brush = Surface.Actor;
		if (Brushes.ContainsItem(Brush) && Brush->Brush->Polys->Element.IsValidIndex(Surface.iBrushPoly))
			GUnrealEd->SelectBSPSurf(&Model, Index, TRUE, FALSE);
	}
	GUnrealEd->NoteSelectionChange();
}

void SelectMatchingMaterials()
{
	TArray<UMaterialInterface*> Materials;
	for (TSelectedSurfaceIterator<> It; It; ++It)
	{
		UMaterialInterface* Material = It->Material;
		if (!Material || Material == GEngine->DefaultMaterial)
		{
			Materials.AddUniqueItem(NULL);
			Materials.AddUniqueItem(GEngine->DefaultMaterial);
		}
		else
			Materials.AddUniqueItem(Material);
	}

	UBOOL bMatched = FALSE;
	for (TSurfaceIterator<> It; It; ++It)
	{
		if (Materials.ContainsItem(It->Material))
		{
			GUnrealEd->SelectBSPSurf(It.GetModel(), It.GetSurfaceIndex(), TRUE, FALSE);
			bMatched = TRUE;
		}
	}
	if (bMatched)
		GUnrealEd->NoteSelectionChange();
}

enum EAdjacentSurface
{
	ADJACENT_All,
	ADJACENT_Coplanar,
	ADJACENT_Walls,
	ADJACENT_Floors,
	ADJACENT_Slants
};

void TagCoplanars(UModel& Model, TArray<BYTE>& Candidates)
{
	Candidates.AddZeroed(Model.Surfs.Num());
	for (INT SelectedIndex = 0; SelectedIndex < Model.Nodes.Num(); ++SelectedIndex)
	{
		const FBspNode& SelectedNode = Model.Nodes(SelectedIndex);
		const FBspSurf& Selected = Model.Surfs(SelectedNode.iSurf);
		if ((Selected.PolyFlags & PF_Selected) == 0 || SelectedNode.NumVertices == 0)
			continue;
		const FVector& Base = Model.Points(Model.Verts(SelectedNode.iVertPool).pVertex);
		const FVector& Normal = Model.Vectors(Selected.vNormal);

		for (INT Index = 0; Index < Model.Nodes.Num(); ++Index)
		{
			const FBspNode& Node = Model.Nodes(Index);
			const FBspSurf& Surface = Model.Surfs(Node.iSurf);
			if ((Surface.PolyFlags & PF_Selected) == 0 && Node.NumVertices &&
				FCoplanar(Base, Normal, Model.Points(Model.Verts(Node.iVertPool).pVertex),
					Model.Vectors(Surface.vNormal)))
				Candidates(Node.iSurf) = TRUE;
		}
	}
}

void SelectAdjacent(EAdjacentSurface Adjacent)
{
	constexpr DOUBLE WallNormalZ = 0.10;
	constexpr DOUBLE FloorNormalZ = 0.85;
	TArray<TArray<BYTE> > Coplanars;
	if (Adjacent == ADJACENT_Coplanar)
	{
		Coplanars.Add(GWorld->Levels.Num());
		for (INT LevelIndex = 0; LevelIndex < GWorld->Levels.Num(); ++LevelIndex)
			TagCoplanars(*GWorld->Levels(LevelIndex)->Model, Coplanars(LevelIndex));
	}

	UBOOL bFound;
	do
	{
		bFound = FALSE;
		for (INT LevelIndex = 0; LevelIndex < GWorld->Levels.Num(); ++LevelIndex)
		{
			UModel& Model = *GWorld->Levels(LevelIndex)->Model;
			TArray<BYTE> Points;
			Points.AddZeroed(Model.Points.Num());

			for (INT Index = 0; Index < Model.Nodes.Num(); ++Index)
			{
				const FBspNode& Node = Model.Nodes(Index);
				if (Model.Surfs(Node.iSurf).PolyFlags & PF_Selected)
				{
					for (INT Vertex = 0; Vertex < Node.NumVertices; ++Vertex)
						Points(Model.Verts(Node.iVertPool + Vertex).pVertex) = TRUE;
				}
			}

			for (INT Index = 0; Index < Model.Nodes.Num(); ++Index)
			{
				const FBspNode& Node = Model.Nodes(Index);
				const FBspSurf& Surface = Model.Surfs(Node.iSurf);
				if (Surface.PolyFlags & PF_Selected)
					continue;
				if (Adjacent == ADJACENT_Coplanar && !Coplanars(LevelIndex)(Node.iSurf))
					continue;

				const DOUBLE Z = Abs(Model.Vectors(Surface.vNormal).Z);
				if ((Adjacent == ADJACENT_Walls && Z >= WallNormalZ) ||
					(Adjacent == ADJACENT_Floors && Z <= FloorNormalZ) ||
					(Adjacent == ADJACENT_Slants && (Z < WallNormalZ || Z > FloorNormalZ)))
					continue;

				for (INT Vertex = 0; Vertex < Node.NumVertices; ++Vertex)
				{
					if (Points(Model.Verts(Node.iVertPool + Vertex).pVertex))
					{
						GUnrealEd->SelectBSPSurf(&Model, Node.iSurf, TRUE, FALSE);
						bFound = TRUE;
						break;
					}
				}
			}
		}
		GUnrealEd->NoteSelectionChange();
	} while (bFound);
}

enum ESurfaceMemory
{
	MEMORY_Set,
	MEMORY_Recall,
	MEMORY_Union,
	MEMORY_Intersect,
	MEMORY_Xor
};

void SelectWithMemory(ESurfaceMemory Operation)
{
	ForEachModel([&](UModel& Model)
	{
		for (INT Index = 0; Index < Model.Surfs.Num(); ++Index)
		{
			const DWORD Flags = Model.Surfs(Index).PolyFlags;
			const UBOOL bSelected = (Flags & PF_Selected) != 0;
			const UBOOL bMemorized = (Flags & PF_Memorized) != 0;
			if (Operation == MEMORY_Set)
			{
				SetSurfaceFlags(Model, Index, bSelected ? Flags | PF_Memorized : Flags & ~PF_Memorized, FALSE);
				continue;
			}
			UBOOL bSelect = bMemorized;
			switch (Operation)
			{
			case MEMORY_Union: bSelect = bSelected && bMemorized; break;
			case MEMORY_Intersect: bSelect = bSelected || bMemorized; break;
			case MEMORY_Xor: bSelect = bSelected != bMemorized; break;
			default: break;
			}
			SetSurfaceFlags(Model, Index, bSelect ? Flags | PF_Selected : Flags & ~PF_Selected, FALSE);
		}
	});
}

void SelectZones(UModel& Model)
{
	TArray<BYTE> Zones;
	for (INT Index = 0; Index < Model.Nodes.Num(); ++Index)
	{
		const FBspNode& Node = Model.Nodes(Index);
		if (Model.Surfs(Node.iSurf).PolyFlags & PF_Selected)
		{
			for (INT Side = 0; Side < 2; ++Side)
			{
				if (Node.iZone[Side])
					Zones.AddUniqueItem(Node.iZone[Side]);
			}
		}
	}
	for (INT Index = 0; Index < Model.Nodes.Num(); ++Index)
	{
		const FBspNode& Node = Model.Nodes(Index);
		if (Zones.ContainsItem(Node.iZone[0]) || Zones.ContainsItem(Node.iZone[1]))
			SetSurfaceFlags(Model, Node.iSurf, Model.Surfs(Node.iSurf).PolyFlags | PF_Selected, FALSE);
	}
}

UMaterialInterface* FindMaterialFromCommand(const TCHAR* Str)
{
	DWORD Value = 0;
	if (!Parse(Str, TEXT("TEXTURE="), Value) || !Value)
		return NULL;
	for (TObjectIterator<UMaterialInterface> It; It; ++It)
	{
		if (reinterpret_cast<UPTRINT>(*It) == Value)
			return *It;
	}
	return NULL;
}

void SetSelectedMaterial(UMaterialInterface* Material, UBOOL bMarkDirty)
{
	for (TSelectedSurfaceIterator<> It; It; ++It)
	{
		UModel* Model = It.GetModel();
		It->Material = Material;
		UE3::RetailUnrealEd::UpdateBrushPolyFromSurface(Model, It.GetSurfaceIndex(), FALSE);
		if (bMarkDirty)
			Model->MarkPackageDirty();
	}
}

void ScaleSelectedTextures(const TCHAR* Str, UBOOL bAbsolute)
{
	FLOAT UU = 1.f, UV = 0.f, VU = 0.f, VV = 1.f;
	Parse(Str, TEXT("UU="), UU);
	Parse(Str, TEXT("UV="), UV);
	Parse(Str, TEXT("VU="), VU);
	Parse(Str, TEXT("VV="), VV);
	UE3::RetailUnrealEd::ScaleSelectedSurfaceTextures(UU, UV, VU, VV, bAbsolute);
}

void PanSelectedTextures(const TCHAR* Str)
{
	const UBOOL bReset = ParseCommand(&Str, TEXT("RESET"));
	INT PanU = 0, PanV = 0;
	Parse(Str, TEXT("U="), PanU);
	Parse(Str, TEXT("V="), PanV);
	UE3::RetailUnrealEd::PanSelectedSurfaceTextures(PanU, PanV, bReset);
}
}

namespace UE3::RetailUnrealEd
{
void ScaleSelectedSurfaceTextures(FLOAT UU, FLOAT UV, FLOAT VU, FLOAT VV, UBOOL bAbsolute)
{
	for (TSelectedSurfaceIterator<> It; It; ++It)
	{
		UModel* Model = It.GetModel();
		FVector OriginalU = Model->Vectors(It->vTextureU);
		FVector OriginalV = Model->Vectors(It->vTextureV);
		It->vTextureU = Model->Vectors.AddItem(OriginalU);
		It->vTextureV = Model->Vectors.AddItem(OriginalV);
		if (bAbsolute)
		{
			OriginalU *= 1.0 / OriginalU.Size();
			OriginalV *= 1.0 / OriginalV.Size();
		}

		Model->Vectors(It->vTextureU) = OriginalU * UU + OriginalV * UV;
		Model->Vectors(It->vTextureV) = OriginalU * VU + OriginalV * VV;
		UE3::RetailUnrealEd::UpdateBrushPolyFromSurface(Model, It.GetSurfaceIndex(), TRUE);
	}
}

void PanSelectedSurfaceTextures(INT PanU, INT PanV, UBOOL bReset)
{
	for (TSelectedSurfaceIterator<> It; It; ++It)
	{
		UModel* Model = It.GetModel();
		const FVector Base = bReset ? FVector(0.f, 0.f, 0.f) : Model->Points(It->pBase);
		const FVector U = Model->Vectors(It->vTextureU);
		const FVector V = Model->Vectors(It->vTextureV);
		const FVector PannedBase = Base + PanU * (U / U.SizeSquared()) + PanV * (V / V.SizeSquared());
		It->pBase = Model->Points.AddItem(PannedBase);
		UE3::RetailUnrealEd::UpdateBrushPolyFromSurface(Model, It.GetSurfaceIndex(), TRUE);
	}
}
}

UBOOL UEditorEngine::Map_Rebuild(const TCHAR* Str, FOutputDevice&)
{
	const UBOOL bAllVisible = ParseCommand(&Str, TEXT("ALLVISIBLE"));
	const FScopedBusyCursor BusyCursor;
	FlushRenderingCommands();
	ResetTransaction(*LocalizeUnrealEd(TEXT("RebuildingMap")));
	GWarn->BeginSlowTask(*LocalizeUnrealEd(TEXT("RebuildingGeometry")), FALSE);

	UWorld& World = *GWorld;
	AWorldInfo* Info = World.GetWorldInfo();
	Info->bPathsRebuilt = FALSE;
	const auto RebuildLevel = [&](ULevel* Level)
	{
		World.CurrentLevel = Level;
		RebuildCurrentBsp(*this, World);
		World.InvalidateModelGeometry(TRUE);
	};
	if (bAllVisible)
	{
		ULevel* PreviousLevel = World.CurrentLevel;
		RebuildLevel(World.PersistentLevel);
		for (INT Index = 0; Index < Info->StreamingLevels.Num(); ++Index)
		{
			ULevelStreaming* Stream = Info->StreamingLevels(Index);
			if (Stream && Stream->LoadedLevel && FLevelUtils::IsLevelVisible(Stream))
				RebuildLevel(Stream->LoadedLevel);
		}
		World.CurrentLevel = PreviousLevel;
	}
	else
		RebuildLevel(World.CurrentLevel);

	GWarn->StatusUpdatef(0, 0, *LocalizeUnrealEd(TEXT("CleaningUpE")));
	RedrawLevelEditingViewports();
	constexpr DWORD RebuiltMapFlag = 1;
	GCallbackEvent->Send(CALLBACK_MapChange, RebuiltMapFlag);
	GWarn->EndSlowTask();
	return TRUE;
}

UBOOL UEditorEngine::Exec_Poly(const TCHAR* Str, FOutputDevice& Ar)
{
	if (ParseCommand(&Str, TEXT("SELECT")))
	{
		const FString Label = FString::Printf(TEXT("POLY SELECT %s"), Str);
		if (ParseCommand(&Str, TEXT("NONE")))
			return Exec(TEXT("SELECT NONE"), Ar);
		if (ParseCommand(&Str, TEXT("ALL")))
		{
			const FScopedTransaction Transaction(*Label);
			GetSelectedActors()->Modify(FALSE);
			GUnrealEd->SelectNone(FALSE, TRUE);
			ForEachModel([](UModel& Model)
			{
				for (INT Index = 0; Index < Model.Surfs.Num(); ++Index)
					SetSurfaceFlags(Model, Index, Model.Surfs(Index).PolyFlags | PF_Selected, FALSE);
			});
			GUnrealEd->NoteSelectionChange();
			return TRUE;
		}

		if (ParseCommand(&Str, TEXT("REVERSE")))
		{
			const FScopedTransaction Transaction(*Label);
			ForEachModel([](UModel& Model)
			{
				for (INT Index = 0; Index < Model.Surfs.Num(); ++Index)
					SetSurfaceFlags(Model, Index, Model.Surfs(Index).PolyFlags ^ PF_Selected, FALSE);
			});
		}
		else if (ParseCommand(&Str, TEXT("MATCHING")))
		{
			const FScopedTransaction Transaction(*Label);
			// Retail retains the GROUPS and ITEMS tokens, but their virtuals do not alter selection.
			if (!ParseCommand(&Str, TEXT("GROUPS")) && !ParseCommand(&Str, TEXT("ITEMS")))
			{
				if (ParseCommand(&Str, TEXT("BRUSH")))
					ForEachModel(SelectMatchingBrushes);
				else if (ParseCommand(&Str, TEXT("TEXTURE")))
					SelectMatchingMaterials();
			}
		}
		else if (ParseCommand(&Str, TEXT("ADJACENT")))
		{
			const FScopedTransaction Transaction(*Label);
			if (ParseCommand(&Str, TEXT("ALL")))
				SelectAdjacent(ADJACENT_All);
			else if (ParseCommand(&Str, TEXT("COPLANARS")))
				SelectAdjacent(ADJACENT_Coplanar);
			else if (ParseCommand(&Str, TEXT("WALLS")))
				SelectAdjacent(ADJACENT_Walls);
			else if (ParseCommand(&Str, TEXT("FLOORS")) || ParseCommand(&Str, TEXT("CEILINGS")))
				SelectAdjacent(ADJACENT_Floors);
			else if (ParseCommand(&Str, TEXT("SLANTS")))
				SelectAdjacent(ADJACENT_Slants);
		}
		else if (ParseCommand(&Str, TEXT("MEMORY")))
		{
			const FScopedTransaction Transaction(*Label);
			if (ParseCommand(&Str, TEXT("SET")))
				SelectWithMemory(MEMORY_Set);
			else if (ParseCommand(&Str, TEXT("RECALL")))
				SelectWithMemory(MEMORY_Recall);
			else if (ParseCommand(&Str, TEXT("UNION")))
				SelectWithMemory(MEMORY_Union);
			else if (ParseCommand(&Str, TEXT("INTERSECT")))
				SelectWithMemory(MEMORY_Intersect);
			else if (ParseCommand(&Str, TEXT("XOR")))
				SelectWithMemory(MEMORY_Xor);
		}
		else if (ParseCommand(&Str, TEXT("ZONE")))
		{
			const FScopedTransaction Transaction(*Label);
			ForEachModel(SelectZones);
		}
		else
		{
			RedrawLevelEditingViewports();
			return FALSE;
		}
		GCallbackEvent->Send(CALLBACK_SelChange);
		return TRUE;
	}

	if (ParseCommand(&Str, TEXT("DEFAULT")))
		return TRUE;

	UBOOL bModelDirtied = TRUE;
	if (ParseCommand(&Str, TEXT("SETMATERIAL")))
	{
		const FScopedTransaction Transaction(TEXT("Poly SetMaterial"));
		ForEachModel([](UModel& Model) { Model.ModifySelectedSurfs(TRUE); });
		TSelectedSurfaceIterator<> Selected;
		bModelDirtied = Selected;
		SetSelectedMaterial(GetSelectedObjects()->GetTop<UMaterialInterface>(), TRUE);
	}
	else if (ParseCommand(&Str, TEXT("SET")))
	{
		const FScopedTransaction Transaction(TEXT("Poly Set"));
		ForEachModel([](UModel& Model) { Model.ModifySelectedSurfs(TRUE); });
		if (UMaterialInterface* Material = FindMaterialFromCommand(Str))
			SetSelectedMaterial(Material, FALSE);
		DWORD SetBits = 0, ClearBits = 0;
		Parse(Str, TEXT("SETFLAGS="), SetBits);
		Parse(Str, TEXT("CLEARFLAGS="), ClearBits);
		if (SetBits || ClearBits)
		{
			for (TSelectedSurfaceIterator<> It; It; ++It)
				SetSurfaceFlags(*It.GetModel(), It.GetSurfaceIndex(), (It->PolyFlags & ~ClearBits) | SetBits, TRUE);
		}
	}
	else if (ParseCommand(&Str, TEXT("TEXSCALE")))
	{
		const FScopedTransaction Transaction(TEXT("Poly Texscale"));
		ForEachModel([](UModel& Model) { Model.ModifySelectedSurfs(TRUE); });
		ScaleSelectedTextures(Str, !ParseCommand(&Str, TEXT("RELATIVE")));
	}
	else if (ParseCommand(&Str, TEXT("TEXMULT")))
	{
		const FScopedTransaction Transaction(TEXT("Poly Texmult"));
		ForEachModel([](UModel& Model) { Model.ModifySelectedSurfs(TRUE); });
		ScaleSelectedTextures(Str, FALSE);
	}
	else if (ParseCommand(&Str, TEXT("TEXPAN")))
	{
		const FScopedTransaction Transaction(TEXT("Poly Texpan"));
		ForEachModel([](UModel& Model) { Model.ModifySelectedSurfs(TRUE); });
		PanSelectedTextures(Str);
	}
	else
		return FALSE;

	RedrawLevelEditingViewports();
	if (bModelDirtied)
		GCallbackEvent->Send(CALLBACK_LevelDirtied);
	return TRUE;
}
