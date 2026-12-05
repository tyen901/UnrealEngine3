#pragma once

class WxModeBar;
class UEdModeComponent;

namespace UE3::RetailUnrealEd
{
enum EEditorMode
{
	EM_None,
	EM_Default,
	EM_TerrainEdit,
	EM_Geometry,
	EM_InterpEdit,
	EM_Texture,
	EM_CoverEdit
};

class FModeTool;
class FToolSettings
{
public:
	virtual ~FToolSettings() = default;
};

class FEdMode : public FSerializableObject
{
public:
	FEdMode(EEditorMode InID, const TCHAR* InDescription);
	~FEdMode() override;
	EEditorMode GetID() const { return ID; }

	virtual void Enter();
	virtual void Exit();
	virtual UBOOL Select(AActor*, UBOOL) { return FALSE; }
	virtual UBOOL InputKey(FEditorLevelViewportClient*, FViewport*, FName, EInputEvent) { return FALSE; }
	virtual UBOOL InputDelta(FEditorLevelViewportClient*, FViewport*, FVector&, FRotator&, FVector&) { return FALSE; }
	virtual UBOOL StartTracking() { return FALSE; }
	virtual UBOOL EndTracking() { return FALSE; }
	UBOOL BoxSelect(const FBox& Box, UBOOL bSelect);
	void SelectNone();
	virtual void ActorMoveNotify() {}
	virtual void ActorSelectionChangeNotify() {}
	void Serialize(FArchive& Ar) override;

	FToolSettings* Settings;
	FString Description;
	void* BitmapOn;
	void* BitmapOff;
	UEdModeComponent* Component;
	WxModeBar* ModeBar;
	EAxis CurrentWidgetAxis;
	TArray<FModeTool*> Tools;
	FModeTool* CurrentTool;

private:
	EEditorMode ID;
};

class FEditorModeTools : public FCallbackEventDevice
{
public:
	FEditorModeTools();

	virtual ~FEditorModeTools();
	void Send(ECallbackEventType Event, UObject* Object) override;

	void Init();
	void SetModeBar(EEditorMode Mode, WxModeBar* ModeBar);
	void AddInterpEditMode();
	void AddGeometryMode();
	EEditorMode GetCurrentModeID() const;
	FEdMode* GetCurrentMode() const { return CurrentMode; }
	FEdMode* FindMode(EEditorMode Mode) const;
	void SetCurrentMode(EEditorMode Mode);
	void Serialize(FArchive& Ar);
	void SaveConfig();

	TArray<FEdMode*> Modes;
	UBOOL PivotShown;
	UBOOL Snapping;
	FVector PivotLocation;
	FVector SnappedLocation;
	FVector GridBase;
	ECoordSystem CoordSystem;
	FString InfoString;

	enum EWidgetMode
	{
		WM_None = -1,
		WM_Translate,
		WM_Rotate,
		WM_Scale,
		WM_ScaleNonUniform
	};

	void CycleWidgetMode();
	UBOOL GetShowWidget() const { return bShowWidget; }
	EWidgetMode GetWidgetMode() const
	{
		return OverrideWidgetMode == WM_None ? WidgetMode : OverrideWidgetMode;
	}

private:
	FEdMode* CurrentMode;
	EWidgetMode WidgetMode;
	EWidgetMode OverrideWidgetMode;
	UBOOL bShowWidget;
	UBOOL bMouseLock;
};

FEditorModeTools& GEditorModeTools();
}
