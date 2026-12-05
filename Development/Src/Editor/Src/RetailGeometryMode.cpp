#include "EnginePrivate.h"
#include "../../UnrealEd/Inc/Editor.h"
#include "BSPOps.h"
#include "../Inc/RetailGeometryMode.h"

namespace UE3::RetailUnrealEd
{
static_assert(sizeof(FEdMode) == 0x3c);
static_assert(sizeof(FEdModeGeometry) == 0x4c);
static_assert(offsetof(FEdModeGeometry, GeomObjects) == 0x3c);
static_assert(offsetof(FEdModeGeometry, ModifierWindow) == 0x48);
static_assert(sizeof(FGeometryToolSettings) == 0x1c);
static_assert(sizeof(FModeTool_GeometryModify) == 0x20);

FEdMode::FEdMode(EEditorMode InID, const TCHAR* InDescription)
	: Settings(NULL)
	, Description(InDescription)
	, BitmapOn(NULL)
	, BitmapOff(NULL)
	, Component(ConstructObject<UEdModeComponent>(UEdModeComponent::StaticClass()))
	, ModeBar(NULL)
	, CurrentWidgetAxis(AXIS_None)
	, CurrentTool(NULL)
	, ID(InID)
{
	Component->SetParentToWorld(FMatrix::Identity);
}

FEdMode::~FEdMode()
{
	for (INT Index = 0; Index < Tools.Num(); ++Index)
	{
		delete Tools(Index);
	}
	delete Settings;
}

void FEdMode::Serialize(FArchive& Ar)
{
	Ar << Component;
}

void FEdMode::Enter()
{
	Component->ConditionalAttach(GWorld->Scene, NULL, FMatrix::Identity);
}

void FEdMode::Exit()
{
	Component->ConditionalDetach();
}

FModeTool_GeometryModify::FModeTool_GeometryModify()
{
	ID = 12;
	UClass* const Classes[] = {
		UGeomModifier_Edit::StaticClass(),
		UGeomModifier_Extrude::StaticClass(),
		UGeomModifier_Clip::StaticClass(),
		UGeomModifier_Create::StaticClass(),
		UGeomModifier_Delete::StaticClass(),
		UGeomModifier_Flip::StaticClass(),
		UGeomModifier_Split::StaticClass(),
		UGeomModifier_Triangulate::StaticClass(),
		UGeomModifier_Turn::StaticClass(),
		UGeomModifier_Weld::StaticClass(),
	};
	for (UClass* Class : Classes)
	{
		UGeomModifier* Modifier = ConstructObject<UGeomModifier>(Class);
		Modifiers.AddItem(Modifier);
	}
}

FEdModeGeometry::FEdModeGeometry()
	: FEdMode(EM_Geometry, TEXT("Geometry Editing"))
{
	Settings = new FGeometryToolSettings;
	CurrentTool = new FModeTool_GeometryModify;
	Tools.AddItem(CurrentTool);
}

FEdModeGeometry::~FEdModeGeometry() = default;

FEdModeGeometry* GetActiveGeometryMode()
{
	FEdMode* Mode = GEditorModeTools().GetCurrentMode();
	return Mode && Mode->GetID() == EM_Geometry ? static_cast<FEdModeGeometry*>(Mode) : NULL;
}

void FEditorModeTools::AddGeometryMode()
{
	check(!FindMode(EM_Geometry));
	Modes.AddItem(new FEdModeGeometry);
}

bool FEdModeGeometry::SelectModifier(UGeomModifier& Modifier)
{
	check(GetTool().Modifiers.ContainsItem(&Modifier));
	if (!Modifier.Supports(GetSettings()->SelectionType))
	{
		return false;
	}
	GetTool().CurrentModifier = &Modifier;
	return true;
}

void FEdModeGeometry::Enter()
{
	FEdMode::Enter();
	GetFromSource();
	GetTool().CurrentModifier = GetTool().Modifiers(0);
}

void FEdModeGeometry::Exit()
{
	FEdMode::Exit();
	GetTool().CurrentModifier = NULL;
	GeomObjects.Empty();
}

void FEdModeGeometry::Serialize(FArchive& Ar)
{
	FEdMode::Serialize(Ar);
	Ar << GetTool().Modifiers;
	Ar << GetTool().CurrentModifier;
	for (INT Index = 0; Index < GeomObjects.Num(); ++Index)
	{
		Ar << GeomObjects(Index).ActualBrush;
	}
}

UBOOL FEdModeGeometry::InputKey(FEditorLevelViewportClient* ViewportClient, FViewport* Viewport, FName Key, EInputEvent Event)
{
	return GetTool().CurrentModifier->InputKey(ViewportClient, Viewport, Key, Event);
}

UBOOL FEdModeGeometry::InputDelta(FEditorLevelViewportClient* ViewportClient, FViewport* Viewport, FVector& Drag, FRotator& Rotation, FVector& Scale)
{
	return GetTool().CurrentModifier->InputDelta(ViewportClient, Viewport, Drag, Rotation, Scale);
}

UBOOL FEdModeGeometry::StartTracking()
{
	GetTool().CurrentModifier->StartTrans();
	return GetTool().CurrentModifier->StartModify();
}

UBOOL FEdModeGeometry::EndTracking()
{
	SendToSource();
	if (FinalizeSourceData())
	{
		GetFromSource();
	}

	GetTool().CurrentModifier->EndTrans();
	GetTool().CurrentModifier->EndModify();
	for (INT Index = 0; Index < GeomObjects.Num(); ++Index)
	{
		FGeomObject& Object = GeomObjects(Index);
		Object.ComputeData();
		FBSPOps::bspUnlinkPolys(Object.GetActualBrush()->Brush);
	}
	return TRUE;
}

UBOOL FEdModeGeometry::ApplyModifier()
{
	return GetTool().CurrentModifier->Apply();
}

void FEdModeGeometry::GetFromSource()
{
	GeomObjects.Empty();
	for (FSelectionIterator It(*GEditor->GetSelectedActors()); It; ++It)
	{
		if (ABrush* Brush = Cast<ABrush>(*It))
		{
			FGeomObject& Object = *new(GeomObjects) FGeomObject;
			Object.ParentObjectIndex = GeomObjects.Num() - 1;
			Object.ActualBrush = Brush;
			Object.GetFromSource();
		}
	}
}

void FEdModeGeometry::SendToSource()
{
	for (INT Index = 0; Index < GeomObjects.Num(); ++Index)
	{
		GeomObjects(Index).SendToSource();
	}
}

UBOOL FEdModeGeometry::FinalizeSourceData()
{
	UBOOL bChanged = FALSE;
	for (INT Index = 0; Index < GeomObjects.Num(); ++Index)
	{
		bChanged |= GeomObjects(Index).FinalizeSourceData();
	}
	return bChanged;
}

UBOOL FEdMode::BoxSelect(const FBox& Box, UBOOL bSelect)
{
	return CurrentTool && CurrentTool->BoxSelect(Box, bSelect);
}

void FEdMode::SelectNone()
{
	if (CurrentTool)
	{
		CurrentTool->SelectNone();
	}
}

UBOOL FModeTool_GeometryModify::BoxSelect(const FBox& Box, UBOOL bSelect)
{
	FEdModeGeometry* Mode = GetActiveGeometryMode();
	if (!Mode)
	{
		return FALSE;
	}

	UBOOL bHandled = FALSE;
	for (INT ObjectIndex = 0; ObjectIndex < Mode->GeomObjects.Num(); ++ObjectIndex)
	{
		FGeomObject& Object = Mode->GeomObjects(ObjectIndex);
		const FMatrix LocalToWorld = Object.GetActualBrush()->LocalToWorld();
		const auto SelectInBox = [&](auto& Pool)
		{
			for (INT ElementIndex = 0; ElementIndex < Pool.Num(); ++ElementIndex)
			{
				auto& Element = Pool(ElementIndex);
				if (FPointBoxIntersection(LocalToWorld.TransformFVector(Element.Mid), Box))
				{
					Element.Select(bSelect);
					bHandled = TRUE;
				}
			}
		};
		switch (Mode->GetSettings()->SelectionType)
		{
		case GST_Poly: SelectInBox(Object.PolyPool); break;
		case GST_Edge: SelectInBox(Object.EdgePool); break;
		case GST_Vertex: SelectInBox(Object.VertexPool); break;
		default: break;
		}
	}
	return bHandled;
}

void FModeTool_GeometryModify::SelectNone()
{
	if (FEdModeGeometry* Mode = GetActiveGeometryMode())
	{
		Mode->SelectNone();
	}
}

void FEdModeGeometry::SelectNone()
{
	for (INT Index = 0; Index < GeomObjects.Num(); ++Index)
	{
		GeomObjects(Index).SelectNone();
	}
}

void FEdModeGeometry::SoftSelect()
{
	for (INT Index = 0; Index < GeomObjects.Num(); ++Index)
	{
		GeomObjects(Index).SoftSelect();
	}
}

void FEdModeGeometry::ApplyToVertex(FGeomVertex* Vertex, FVector& Drag, FRotator& Rotation, FVector& Scale)
{
	if (GetSettings()->bAffectWidgetOnly)
	{
		return;
	}

	const FLOAT Strength = GetSettings()->bUseSoftSelection ? Vertex->SelStrength : 1.0f;
	*Vertex += Drag * Strength;

	if (!Rotation.IsZero() || !Scale.IsZero())
	{
		const ABrush* Brush = Vertex->GetParentObject()->GetActualBrush();
		const FVector Pivot = GEditorModeTools().PivotLocation;
		FVector Relative = Brush->LocalToWorld().TransformFVector(*Vertex) - Pivot;
		if (!Rotation.IsZero())
		{
			Relative = FRotationMatrix(Rotation * Strength).TransformFVector(Relative);
		}
		if (!Scale.IsZero())
		{
			Relative += Relative * Scale * (Strength / (GEditor->Constraints.GetGridSize() * 100.0f));
		}
		*Vertex = Brush->WorldToLocal().TransformFVector(Relative + Pivot);
	}
}
}
