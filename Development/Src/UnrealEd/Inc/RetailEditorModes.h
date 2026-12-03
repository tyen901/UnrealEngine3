#pragma once

class WxModeBar;

namespace UE3::RetailUnrealEd
{
class FEdMode;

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

class FEditorModeTools : public FCallbackEventDevice
{
public:
	FEditorModeTools();

	virtual ~FEditorModeTools();
	void Send(ECallbackEventType Event, UObject* Object) override;

	void Init();
	void SetModeBar(EEditorMode Mode, WxModeBar* ModeBar);
	void AddInterpEditMode();
	EEditorMode GetCurrentModeID() const;
	void SetCurrentMode(EEditorMode Mode);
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
		WM_Scale = 2
	};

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
