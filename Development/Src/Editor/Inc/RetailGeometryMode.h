#pragma once

#include "GeomModifiers.h"
#include "UnGeom.h"
#include "../../UnrealEd/Inc/RetailEditorModes.h"

namespace UE3::RetailUnrealEd
{
enum EGeometrySelectionType
{
	GST_Object, GST_Poly, GST_Edge, GST_Vertex
};

struct FGeometryToolSettings : FToolSettings
{
	EGeometrySelectionType SelectionType = GST_Vertex;
	UBOOL bShowNormals = FALSE;
	UBOOL bAffectWidgetOnly = FALSE;
	UBOOL bUseSoftSelection = FALSE;
	INT SoftSelectionRadius = 500;
	UBOOL bShowModifierWindow = FALSE;
};

class FModeTool
{
public:
	virtual ~FModeTool() = default;
	virtual UBOOL BoxSelect(const FBox&, UBOOL) { return FALSE; }
	virtual void SelectNone() {}
	INT ID = INDEX_NONE;
	UBOOL bUseWidget = TRUE;
	FToolSettings* Settings = NULL;
};

class FModeTool_GeometryModify final : public FModeTool
{
public:
	FModeTool_GeometryModify();
	UBOOL BoxSelect(const FBox& Box, UBOOL bSelect) override;
	void SelectNone() override;
	TArray<UGeomModifier*> Modifiers;
	UGeomModifier* CurrentModifier = NULL;
};

class FEdModeGeometry final : public FEdMode
{
public:
	FEdModeGeometry();
	~FEdModeGeometry() override;
	void Enter() override;
	void Exit() override;
	void ActorSelectionChangeNotify() override { GetFromSource(); }
	void Serialize(FArchive& Ar) override;

	FGeometryToolSettings* GetSettings() { return static_cast<FGeometryToolSettings*>(Settings); }
	bool SelectModifier(UGeomModifier& Modifier);
	void SelectNone();
	UBOOL InputKey(FEditorLevelViewportClient* ViewportClient, FViewport* Viewport, FName Key, EInputEvent Event) override;
	UBOOL InputDelta(FEditorLevelViewportClient* ViewportClient, FViewport* Viewport, FVector& Drag, FRotator& Rotation, FVector& Scale) override;
	UBOOL StartTracking() override;
	UBOOL EndTracking() override;
	UBOOL ApplyModifier();

	void GetFromSource();
	void SendToSource();
	UBOOL FinalizeSourceData();
	void ApplyToVertex(FGeomVertex* Vertex, FVector& Drag, FRotator& Rotation, FVector& Scale);
	void SoftSelect();

	TArray<FGeomObject> GeomObjects;
	class WxGeomModifiers* ModifierWindow = NULL;

private:
	FModeTool_GeometryModify& GetTool() { return *static_cast<FModeTool_GeometryModify*>(CurrentTool); }
};

FEdModeGeometry* GetActiveGeometryMode();
}
