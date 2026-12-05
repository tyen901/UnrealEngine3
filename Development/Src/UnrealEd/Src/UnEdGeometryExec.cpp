#include "RetailEditorFrame.h"
#include "RetailUnrealEdEngine.h"
#include "RetailEditorModes.h"
#include "BusyCursor.h"
#include "ScopedTransaction.h"
#include "UnEdTran.h"
#include "UnStaticMesh.h"
#include "BSPOps.h"
#include "EnginePhysicsClasses.h"
#include "UnEdBrushFactories.h"
#include "../../Editor/Inc/EditorViewportInput.h"

extern FEditorLevelViewportClient* GCurrentLevelEditingViewportClient;

namespace
{
void NotifyBrushChange()
{
	GCallbackEvent->Send(CALLBACK_LevelDirtied);
	GCallbackEvent->Send(CALLBACK_RefreshEditor_LevelBrowser);
}
}

namespace
{
void ScaleBrushPolygons(ABrush& Brush, const FVector& Scale)
{
	TTransArray<FPoly>& Polys = Brush.Brush->Polys->Element;
	Polys.ModifyAllItems();
	const FVector InverseScale(1.f / Scale.X, 1.f / Scale.Y, 1.f / Scale.Z);
	const FVector Pivot = Brush.PrePivot;
	for (INT Index = 0; Index < Polys.Num(); ++Index)
	{
		FPoly& Poly = Polys(Index);
		Poly.TextureU *= InverseScale;
		Poly.TextureV *= InverseScale;
		Poly.Base = (Poly.Base - Pivot) * Scale + Pivot;
		for (INT Vertex = 0; Vertex < Poly.Vertices.Num(); ++Vertex)
			Poly.Vertices(Vertex) = (Poly.Vertices(Vertex) - Pivot) * Scale + Pivot;
		Poly.CalcNormal();
	}
	Brush.Brush->BuildBound();
}

void FitEditorViewport(FEditorLevelViewportClient& View, const FBox& Bounds, UBOOL bZoomOrtho)
{
	if (View.bAllowAlignViewport)
	{
		const FVector Center = Bounds.GetCenter();
		FLOAT Radius = Bounds.GetExtent().Size();
		if (View.IsOrtho())
		{
			View.ViewLocation = Center;
			if (bZoomOrtho && !View.Input->IsPressed(KEY_LeftControl) && !View.Input->IsPressed(KEY_RightControl))
			{
				const UINT Width = View.Viewport->GetSizeX();
				const UINT ShortAxis = View.AspectRatio > 1.f ? View.Viewport->GetSizeY() : Width;
				if (ShortAxis > 1)
					View.OrthoZoom = Clamp<FLOAT>(Radius / (ShortAxis / 2) * (Width * 15.f), MIN_ORTHOZOOM, MAX_ORTHOZOOM);
			}
		}
		else
		{
			if (View.AspectRatio > 1.f)
				Radius *= View.AspectRatio;
			const FLOAT Distance = Radius / appTan(View.ViewFOV * 0.5f * PI / 180.0f);
			View.ViewLocation = Center - View.ViewRotation.Vector() * Distance;
		}
	}
	View.Invalidate();
}

void AddCameraActorBounds(FBox& Bounds, const AActor& Actor)
{
	const UBOOL bBrush = Actor.IsBrush();
	if (!bBrush)
	{
		const FVector DefaultExtent(64.f, 64.f, 64.f);
		Bounds += FBox(Actor.Location - DefaultExtent, Actor.Location + DefaultExtent);
	}

	for (INT Index = 0; Index < Actor.Components.Num(); ++Index)
	{
		const UPrimitiveComponent* Component = Cast<UPrimitiveComponent>(Actor.Components(Index));
		if (Component && Component->IsAttached() &&
			(bBrush || (Component->AlwaysLoadOnClient && Component->AlwaysLoadOnServer)))
		{
			Bounds += Component->Bounds.GetBox();
		}
	}
}
}

UBOOL UEditorEngine::Map_Scale(const TCHAR* Str, FOutputDevice& Ar)
{
	FLOAT Factor = 1.f;
	if (!Parse(Str, TEXT("FACTOR="), Factor))
	{
		Ar.Log(NAME_ExecWarning, *LocalizeUnrealEd(TEXT("MissingScaleFactor")));
		return TRUE;
	}

	UBOOL bAdjustLights = FALSE;
	UBOOL bScaleSprites = FALSE;
	UBOOL bScaleLocations = FALSE;
	UBOOL bScaleCollision = FALSE;
	ParseUBOOL(Str, TEXT("ADJUSTLIGHTS="), bAdjustLights);
	ParseUBOOL(Str, TEXT("SCALESPRITES="), bScaleSprites);
	ParseUBOOL(Str, TEXT("SCALELOCATIONS="), bScaleLocations);
	ParseUBOOL(Str, TEXT("SCALECOLLISION="), bScaleCollision);

	const FScopedBusyCursor Wait;
	const FScopedTransaction Transaction(*LocalizeUnrealEd(TEXT("MapScaling")));
	const FString Scaling = LocalizeUnrealEd(TEXT("Scaling"));
	GWarn->BeginSlowTask(*Scaling, TRUE);
	GUnrealEd->NoteActorMovement();
	UBOOL bChanged = FALSE;
	USelection* Selected = GetSelectedActors();
	for (FSelectionIterator It(*Selected); It; ++It)
	{
		AActor* Actor = CastChecked<AActor>(*It);
		GWarn->StatusUpdatef(It->GetIndex(), Selected->Num(), *Scaling);
		Actor->PreEditChange(NULL);
		Actor->Modify();
		bChanged = TRUE;

		if (Actor->IsABrush())
			ScaleBrushPolygons(*static_cast<ABrush*>(Actor), FVector(Factor, Factor, Factor));
		else
			Actor->DrawScale *= Factor;

		if (bScaleLocations)
			Actor->Location *= Factor;
		Actor->PostEditChange();
	}
	GWarn->EndSlowTask();
	if (bChanged)
	{
		GCallbackEvent->Send(CALLBACK_LevelDirtied);
		GCallbackEvent->Send(CALLBACK_RefreshEditor_LevelBrowser);
	}
	return TRUE;
}

UBOOL UEditorEngine::Exec_Camera(const TCHAR* Str, FOutputDevice& Ar)
{
	if (ParseCommand(&Str, TEXT("ALIGN")))
	{
		AActor* NamedActor = NULL;
		TCHAR Name[NAME_SIZE];
		if (Parse(Str, TEXT("NAME="), Name, ARRAY_COUNT(Name)))
		{
			NamedActor = FindObject<AActor>(ANY_PACKAGE, Name, FALSE);
			if (NamedActor && NamedActor->IsA(AWorldInfo::StaticClass()))
				NamedActor = NULL;
			if (NamedActor)
			{
				GUnrealEd->SelectActor(NamedActor, TRUE, NULL, TRUE);
				GUnrealEd->NoteSelectionChange();
			}
		}

		const UBOOL bActiveOnly = ParseCommand(&Str, TEXT("ACTIVEVIEWPORTONLY"));
		TArray<AActor*> Targets;
		if (NamedActor)
			Targets.AddItem(NamedActor);
		else
			for (FSelectionIterator It(*GetSelectedActors()); It; ++It)
				Targets.AddItem(CastChecked<AActor>(*It));

		if (!Targets.Num())
		{
			Ar.Log(TEXT("Can't find target actor."));
			return FALSE;
		}

		FBox Bounds(0);
		for (INT Index = 0; Index < Targets.Num(); ++Index)
			AddCameraActorBounds(Bounds, *Targets(Index));

		if (bActiveOnly)
		{
			if (GCurrentLevelEditingViewportClient)
				FitEditorViewport(*GCurrentLevelEditingViewportClient, Bounds, Targets.Num() > 1);
		}
		else
		{
			for (INT Index = 0; Index < ViewportClients.Num(); ++Index)
			{
				FEditorLevelViewportClient* View = ViewportClients(Index);
				if (!View->bViewportLocked)
					FitEditorViewport(*View, Bounds, Targets.Num() > 1);
			}
		}

		Ar.Log(NamedActor ? TEXT("Aligned camera to the specified actor.") :
			TEXT("Aligned camera to fit all selected actors."));
		return TRUE;
	}
	if (ParseCommand(&Str, TEXT("SNAP")))
	{
		if (AActor* Actor = GetSelectedActors()->GetTop<AActor>())
		{
			for (INT Index = 0; Index < ViewportClients.Num(); ++Index)
			{
				FEditorLevelViewportClient* View = ViewportClients(Index);
				if (View->ViewportType == LVT_Perspective && !View->bViewportLocked)
				{
					View->ViewLocation = Actor->Location;
					View->ViewRotation = Actor->Rotation;
					View->Invalidate();
				}
			}
			Ar.Log(TEXT("Snapped camera to the first selected actor."));
		}
		return TRUE;
	}
	return FALSE;
}

UBOOL UEditorEngine::Exec_Brush(const TCHAR* Str, FOutputDevice& Ar, const TCHAR* Stream)
{
	ABrush* Brush = GWorld->GetBrush();
	if (ParseCommand(&Str, TEXT("SET")))
	{
		{
			const FScopedTransaction Transaction(TEXT("Brush Set"));
			Brush->Brush->Modify();
			FRotator Rotation(0, 0, 0);
			Constraints.Snap(Brush->Location, FVector(0, 0, 0), Rotation);
			Brush->Location -= Brush->PrePivot;
			Brush->PrePivot = FVector(0, 0, 0);
			UPolys* Polys = Brush->Brush->Polys;
			Polys->Element.Empty();
			UPolysFactory* Factory = new UPolysFactory;
			Factory->FactoryCreateText(UPolys::StaticClass(), Polys->GetOuter(), Polys->GetFName(),
				0, Polys, TEXT("t3d"), Stream, Stream + appStrlen(Stream), GWarn);
			FBSPOps::bspValidateBrush(Brush->Brush, FALSE, TRUE);
			Brush->Brush->BuildBound();
		}
		GUnrealEd->NoteSelectionChange();
		return TRUE;
	}
	if (ParseCommand(&Str, TEXT("RESET")))
	{
		const FScopedTransaction Transaction(TEXT("Brush Reset"));
		Brush->Modify();
		Brush->InitPosRotScale();
		RedrawLevelEditingViewports();
		return TRUE;
	}
	if (ParseCommand(&Str, TEXT("SCALE")))
	{
		const FScopedTransaction Transaction(TEXT("Brush Scale"));
		FVector Scale(0, 0, 0);
		GetFVECTOR(Str, Scale);
		for (INT Axis = 0; Axis < 3; ++Axis)
			if (Scale[Axis] == 0.f)
				Scale[Axis] = 1.f;
		UBOOL bChanged = FALSE;
		for (FSelectionIterator It(*GetSelectedActors()); It; ++It)
		{
			if (ABrush* SelectedBrush = Cast<ABrush>(*It))
			{
				if (SelectedBrush->Brush)
				{
					SelectedBrush->Brush->Modify();
					ScaleBrushPolygons(*SelectedBrush, Scale);
					SelectedBrush->MarkPackageDirty();
					bChanged = TRUE;
				}
			}
		}
		RedrawLevelEditingViewports();
		if (bChanged)
			NotifyBrushChange();
		return TRUE;
	}
	const UBOOL bMoveTo = ParseCommand(&Str, TEXT("MOVETO"));
	if (bMoveTo || ParseCommand(&Str, TEXT("MOVEREL")))
	{
		const FScopedTransaction Transaction(bMoveTo ? TEXT("Brush MoveTo") : TEXT("Brush MoveRel"));
		Brush->Modify();
		if (bMoveTo)
			GetFVECTOR(Str, Brush->Location);
		else
		{
			FVector Offset(0, 0, 0);
			GetFVECTOR(Str, Offset);
			Brush->Location.AddBounded(Offset, HALF_WORLD_MAX1);
		}
		RedrawLevelEditingViewports();
		return TRUE;
	}

	const UBOOL bAdd = ParseCommand(&Str, TEXT("ADD"));
	if (bAdd || ParseCommand(&Str, TEXT("SUBTRACT")))
	{
		ABrush* NewBrush;
		{
			const FScopedTransaction Transaction(bAdd ? TEXT("Brush Add") : TEXT("Brush Subtract"));
			FinishAllSnaps();
			INT Flags = 0;
			if (bAdd)
				Parse(Str, TEXT("FLAGS="), Flags);
			const ECsgOper Operation = bAdd ? CSG_Add : CSG_Subtract;
			NewBrush = FBSPOps::csgAddOperation(Brush, Flags, Operation);
			if (NewBrush)
			{
				bspBrushCSG(NewBrush, GWorld->GetModel(), Flags, Operation, TRUE, TRUE, TRUE);
				NewBrush->MarkPackageDirty();
			}
			GWorld->InvalidateModelGeometry(TRUE);
		}
		GWorld->UpdateComponents(TRUE);
		RedrawLevelEditingViewports();
		if (NewBrush)
			NotifyBrushChange();
		return TRUE;
	}
	if (ParseCommand(&Str, TEXT("ADDVOLUME")))
	{
		AVolume* Volume;
		{
			const FScopedTransaction Transaction(TEXT("Brush AddVolume"));
			FinishAllSnaps();
			UClass* Class = NULL;
			ParseObject<UClass>(Str, TEXT("CLASS="), Class, ANY_PACKAGE);
			if (!Class || !Class->IsChildOf(AVolume::StaticClass()))
				Class = AVolume::StaticClass();
			Volume = Cast<AVolume>(GWorld->SpawnActor(Class, NAME_None, Brush->Location));
			if (Volume)
			{
				Volume->PreEditChange(NULL);
				FBSPOps::csgCopyBrush(Volume, Brush, 0, RF_Transactional, TRUE, TRUE);
				if (Volume->Brush)
					for (INT Index = 0; Index < Volume->Brush->Polys->Element.Num(); ++Index)
						Volume->Brush->Polys->Element(Index).Material = NULL;
				Volume->PostEditChange();
			}
		}
		RedrawLevelEditingViewports();
		if (Volume)
			NotifyBrushChange();
		return TRUE;
	}
	if (ParseCommand(&Str, TEXT("FROM")))
	{
		const UBOOL bIntersect = ParseCommand(&Str, TEXT("INTERSECTION"));
		if (!bIntersect && !ParseCommand(&Str, TEXT("DEINTERSECTION")))
			return FALSE;

		Ar.Log(bIntersect ? TEXT("Brush from intersection") : TEXT("Brush from deintersection"));
		{
			const FScopedTransaction Transaction(bIntersect ? TEXT("Brush From Intersection") : TEXT("Brush From Deintersection"));
			Brush->Brush->Modify();
			FinishAllSnaps();
			bspBrushCSG(Brush, GWorld->GetModel(), 0, bIntersect ? CSG_Intersect : CSG_Deintersect, FALSE, TRUE, TRUE);
		}
		Brush->ClearComponents();
		Brush->ConditionalUpdateComponents();
		GCallbackEvent->Send(CALLBACK_MapChange, MapChangeEventFlags::Default);
		RedrawLevelEditingViewports();
		return TRUE;
	}
	if (ParseCommand(&Str, TEXT("NEW")))
	{
		const FScopedTransaction Transaction(TEXT("Brush New"));
		Brush->Brush->Modify();
		Brush->Brush->Polys->Element.Empty();
		RedrawLevelEditingViewports();
		return TRUE;
	}

	TCHAR Filename[256];
	if (ParseCommand(&Str, TEXT("LOAD")))
	{
		if (!Parse(Str, TEXT("FILE="), Filename, ARRAY_COUNT(Filename)))
			return FALSE;

		const FScopedBusyCursor Wait;
		Trans->Reset(TEXT("loading brush"));
		const FVector Location = Brush->Location;
		LoadPackage(GWorld->GetOutermost(), Filename, LOAD_None);
		Brush = GWorld->GetBrush();
		Brush->Location = Location;
		FBSPOps::bspValidateBrush(Brush->Brush, FALSE, TRUE);
		UObject::CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS);
		RedrawLevelEditingViewports();
		Trans->Reset(TEXT("loading brush"));
		return TRUE;
	}
	if (ParseCommand(&Str, TEXT("SAVE")))
	{
		if (!Parse(Str, TEXT("FILE="), Filename, ARRAY_COUNT(Filename)))
			Ar.Log(NAME_ExecWarning, *LocalizeUnrealEd(TEXT("MissingFilename")));
		else
		{
			Ar.Logf(TEXT("Saving %s"), Filename);
			SavePackage(Brush->Brush->GetOutermost(), Brush->Brush, 0, Filename, GWarn);
		}
		return TRUE;
	}
	if (ParseCommand(&Str, TEXT("IMPORT")))
	{
		if (!Parse(Str, TEXT("FILE="), Filename, ARRAY_COUNT(Filename)))
		{
			Ar.Log(NAME_ExecWarning, *LocalizeUnrealEd(TEXT("MissingFilename")));
			return TRUE;
		}

		const FScopedBusyCursor Wait;
		const FScopedTransaction Transaction(TEXT("Brush Import"));
		GWarn->BeginSlowTask(*LocalizeUnrealEd(TEXT("ImportingBrush")), TRUE);
		UPolys* Polys = Brush->Brush->Polys;
		Polys->Modify();
		Polys->Element.Empty();
		Brush->Brush->Linked = FALSE;
		INT Flags = 0;
		UBOOL bMerge = FALSE;
		ParseUBOOL(Str, TEXT("MERGE="), bMerge);
		Parse(Str, TEXT("FLAGS="), Flags);
		ImportObject<UPolys>(Polys->GetOuter(), Polys->GetFName(), 0, Filename);
		for (INT Index = 0; Index < Polys->Element.Num(); ++Index)
		{
			FPoly& Poly = Polys->Element(Index);
			Poly.PolyFlags |= Flags;
			Poly.iLink = Index;
		}
		if (bMerge)
		{
			bspMergeCoplanars(Brush->Brush, FALSE, TRUE);
			FBSPOps::bspValidateBrush(Brush->Brush, FALSE, TRUE);
		}
		Brush->ClearComponents();
		Brush->ConditionalUpdateComponents();
		GWarn->EndSlowTask();
		return TRUE;
	}
	if (ParseCommand(&Str, TEXT("EXPORT")))
	{
		if (!Parse(Str, TEXT("FILE="), Filename, ARRAY_COUNT(Filename)))
			Ar.Log(NAME_ExecWarning, *LocalizeUnrealEd(TEXT("MissingFilename")));
		else
		{
			const FScopedBusyCursor Wait;
			GWarn->BeginSlowTask(*LocalizeUnrealEd(TEXT("ExportingBrush")), TRUE);
			UExporter::ExportToFile(Brush->Brush->Polys, NULL, Filename, 0);
			GWarn->EndSlowTask();
		}
		return TRUE;
	}

	const UBOOL bMerge = ParseCommand(&Str, TEXT("MERGEPOLYS"));
	if (bMerge || ParseCommand(&Str, TEXT("SEPARATEPOLYS")))
	{
		const FScopedBusyCursor Wait;
		GWarn->BeginSlowTask(*LocalizeUnrealEd(bMerge ? TEXT("MergePolys") : TEXT("SeparatePolys")), TRUE);
		UBOOL bChanged = FALSE;
		for (FSelectionIterator It(*GetSelectedActors()); It; ++It)
		{
			if (ABrush* SelectedBrush = Cast<ABrush>(*It))
			{
				if (bMerge)
					FBSPOps::bspValidateBrush(SelectedBrush->Brush, TRUE, TRUE);
				else
					FBSPOps::bspUnlinkPolys(SelectedBrush->Brush);
				SelectedBrush->MarkPackageDirty();
				bChanged = TRUE;
			}
		}
		RedrawLevelEditingViewports();
		GWarn->EndSlowTask();
		if (bChanged)
			NotifyBrushChange();
	}
	return FALSE;
}

UBOOL UEditorEngine::Exec_StaticMesh(const TCHAR* Str, FOutputDevice& Ar)
{
	if (ParseCommand(&Str, TEXT("FROM")))
	{
		if (!ParseCommand(&Str, TEXT("SELECTION")))
			return FALSE;

		FinishAllSnaps();
		FName PackageName = NAME_None;
		FName ObjectName = NAME_None;
		Parse(Str, TEXT("PACKAGE="), PackageName);
		Parse(Str, TEXT("NAME="), ObjectName);
		if (PackageName != NAME_None)
		{
			UPackage* Package = CreatePackage(NULL, *PackageName.ToString());
			FName GroupName = NAME_None;
			if (Parse(Str, TEXT("GROUP="), GroupName) && GroupName != NAME_None)
				Package = CreatePackage(Package, *GroupName.ToString());
			TArray<FStaticMeshTriangle> Triangles;
			TArray<FStaticMeshElement> Materials;
			const FVector Pivot = UE3::RetailUnrealEd::GEditorModeTools().PivotLocation;

			for (FSelectionIterator It(*GetSelectedActors()); It; ++It)
			{
				ABrush* Brush = Cast<ABrush>(*It);
				if (!Brush || !Brush->IsABrush() || !Brush->Brush)
					continue;

				TArray<FStaticMeshTriangle> BrushTriangles;
				GetBrushTriangles(BrushTriangles, Materials, Brush, Brush->Brush);
				const FMatrix LocalToWorld = Brush->LocalToWorld();
				for (INT Index = 0; Index < BrushTriangles.Num(); ++Index)
					for (FVector& Vertex : BrushTriangles(Index).Vertices)
						Vertex = LocalToWorld.TransformFVector(Vertex) - (Pivot - Brush->PrePivot);
				Triangles += BrushTriangles;
			}
			if (Triangles.Num())
				CreateStaticMesh(Triangles, Materials, Package, ObjectName);
		}
		RedrawLevelEditingViewports();
		return TRUE;
	}

	if (!ParseCommand(&Str, TEXT("SAVEBRUSHASCOLLISION")))
		return FALSE;

	UStaticMesh* Mesh = NULL;
	FMatrix MeshToWorld;
	for (FSelectionIterator It(*GetSelectedActors()); It; ++It)
	{
		UStaticMeshComponent* Component = NULL;
		if (AStaticMeshActor* Actor = Cast<AStaticMeshActor>(*It))
			Component = Actor->StaticMeshComponent;
		else if (ADynamicSMActor* Actor = Cast<ADynamicSMActor>(*It))
			Component = Actor->StaticMeshComponent;

		if (Component && Component->StaticMesh)
		{
			if (Mesh)
			{
				appMsgf(AMT_OK, *LocalizeUnrealEd(TEXT("Error_SelectOneActor")));
				return TRUE;
			}
			Mesh = Component->StaticMesh;
			MeshToWorld = Component->LocalToWorld;
		}
	}
	if (!Mesh)
	{
		appMsgf(AMT_OK, *LocalizeUnrealEd(TEXT("Error_NoActorWithStaticMesh")));
		return TRUE;
	}
	if (Mesh->BodySetup && !appMsgf(AMT_YesNo, *LocalizeUnrealEd(TEXT("Prompt_24"))))
		return TRUE;

	ABrush* Brush = GWorld->GetBrush();
	const FMatrix ToMesh = Brush->LocalToWorld() * MeshToWorld.Inverse();
	const FMatrix NormalToMesh = ToMesh.TransposeAdjoint();
	UModel* Collision = new UModel(NULL, TRUE);
	Collision->Polys->Element = Brush->Brush->Polys->Element;
	for (INT Index = 0; Index < Collision->Polys->Element.Num(); ++Index)
	{
		FPoly& Poly = Collision->Polys->Element(Index);
		for (INT Vertex = 0; Vertex < Poly.Vertices.Num(); ++Vertex)
			Poly.Vertices(Vertex) = ToMesh.TransformFVector(Poly.Vertices(Vertex));
		Poly.Normal = NormalToMesh.TransformNormal(Poly.Normal);
		Poly.Normal.Normalize();
	}
	Collision->BuildBound();
	FBSPOps::bspBuild(Collision, FBSPOps::BSP_Good, 15, 70, TRUE, 0);
	FBSPOps::bspRefresh(Collision, TRUE);
	FBSPOps::bspBuildBounds(Collision);
	FlushRenderingCommands();
	if (Mesh->BodySetup)
	{
		Mesh->BodySetup->AggGeom.EmptyElements();
		Mesh->BodySetup->ClearShapeCache();
	}
	else
		Mesh->BodySetup = ConstructObject<URB_BodySetup>(URB_BodySetup::StaticClass(), Mesh);

	KModelToHulls(&Mesh->BodySetup->AggGeom, Collision);
	Mesh->MarkPackageDirty();
	Ar.Logf(TEXT("Added collision model to StaticMesh %s."), *Mesh->GetName());
	return FALSE;
}

namespace UE3::RetailUnrealEd
{
void FEditorModeTools::CycleWidgetMode()
{
	if (!bShowWidget || !CurrentMode)
		return;

	const INT Next = GetWidgetMode() + 1;
	WidgetMode = Next > WM_Scale ? WM_Translate : static_cast<EWidgetMode>(Next);
	GCallbackEvent->Send(CALLBACK_RedrawAllViewports);
}
}

UBOOL UUnrealEdEngine::Exec_Mode(const TCHAR* Str, FOutputDevice&)
{
	UE3::RetailUnrealEd::FEditorModeTools& Modes = UE3::RetailUnrealEd::GEditorModeTools();
	if (ParseCommand(&Str, TEXT("WIDGETCOORDSYSTEMCYCLE")))
	{
		const INT Next = Modes.CoordSystem + 1;
		Modes.CoordSystem = Next == COORD_Max ? COORD_World : static_cast<ECoordSystem>(Next);
		GCallbackEvent->Send(CALLBACK_RedrawAllViewports);
		GCallbackEvent->Send(CALLBACK_UpdateUI);
	}
	if (ParseCommand(&Str, TEXT("WIDGETMODECYCLE")))
		Modes.CycleWidgetMode();

	UBOOL bValue;
	if (ParseUBOOL(Str, TEXT("GRID="), bValue))
	{
		FinishAllSnaps();
		Constraints.GridEnabled = bValue;
		GCallbackEvent->Send(CALLBACK_UpdateUI);
	}
	if (ParseUBOOL(Str, TEXT("ROTGRID="), bValue))
	{
		FinishAllSnaps();
		Constraints.RotGridEnabled = bValue;
		GCallbackEvent->Send(CALLBACK_UpdateUI);
	}
	if (ParseUBOOL(Str, TEXT("SNAPVERTEX="), bValue))
	{
		FinishAllSnaps();
		Constraints.SnapVertices = bValue;
		GCallbackEvent->Send(CALLBACK_UpdateUI);
	}
	if (ParseUBOOL(Str, TEXT("ALWAYSSHOWTERRAIN="), bValue))
	{
		FinishAllSnaps();
		AlwaysShowTerrain = bValue;
	}
	if (ParseUBOOL(Str, TEXT("USEACTORROTATIONGIZMO="), bValue))
	{
		FinishAllSnaps();
		UseActorRotationGizmo = bValue;
	}
	if (ParseUBOOL(Str, TEXT("SHOWBRUSHMARKERPOLYS="), bValue))
	{
		FinishAllSnaps();
		bShowBrushMarkerPolys = bValue;
	}
	if (ParseUBOOL(Str, TEXT("SELECTIONLOCK="), bValue))
	{
		FinishAllSnaps();
		GEdSelectionLock = bValue == static_cast<UBOOL>(-1) ? !GEdSelectionLock : bValue;
	}
	Parse(Str, TEXT("MAPEXT="), GApp->DefaultMapExt);
	if (ParseUBOOL(Str, TEXT("USESIZINGBOX="), bValue))
	{
		FinishAllSnaps();
		UseSizingBox = bValue == static_cast<UBOOL>(-1) ? !UseSizingBox : bValue;
	}
	if (GCurrentLevelEditingViewportClient)
		Parse(Str, TEXT("SPEED="), GCurrentLevelEditingViewportClient->CameraSpeed);
	Parse(Str, TEXT("SNAPDIST="), Constraints.SnapDistance);

	UE3::RetailUnrealEd::EEditorMode NewMode = UE3::RetailUnrealEd::EM_None;
	if (ParseCommand(&Str, TEXT("CAMERAMOVE")))
		NewMode = UE3::RetailUnrealEd::EM_Default;
	else if (ParseCommand(&Str, TEXT("TERRAINEDIT")))
		NewMode = UE3::RetailUnrealEd::EM_TerrainEdit;
	else if (ParseCommand(&Str, TEXT("GEOMETRY")))
		NewMode = UE3::RetailUnrealEd::EM_Geometry;
	else if (ParseCommand(&Str, TEXT("TEXTURE")))
		NewMode = UE3::RetailUnrealEd::EM_Texture;
	else if (ParseCommand(&Str, TEXT("COVEREDIT")))
		NewMode = UE3::RetailUnrealEd::EM_CoverEdit;
	if (NewMode != UE3::RetailUnrealEd::EM_None)
		GCallbackEvent->Send(CALLBACK_ChangeEditorMode, NewMode);

	for (INT Index = 0; Index < ViewportClients.Num(); ++Index)
		if (ViewportClients(Index)->ViewportType == LVT_Perspective)
			ViewportClients(Index)->ViewRotation.Roll = 0;

	GCallbackEvent->Send(CALLBACK_RedrawAllViewports);
	return TRUE;
}
