#pragma once

#if UE3_RETAIL_TD

#include "UIButton.h"
#include "UIStyleData.h"
#include "UIScreenValueExtent.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class UUIComp_DrawImage;

class UUIScrollbarButton : public UUIButton
{
public:
	DECLARE_CLASS(UUIScrollbarButton, UUIButton, 0, Engine)
	DECLARE_WITHIN(UUIScrollbar)
};

class UUIScrollbarMarkerButton : public UUIScrollbarButton
{
public:
	FScriptDelegate __OnButtonDragged__Delegate;
	UBOOL ProcessInputAxis(const FSubscribedInputEventParameters& EventParms) override;

	DECLARE_CLASS(UUIScrollbarMarkerButton, UUIScrollbarButton, 0, Engine)
};

class UUIScrollbar : public UUIObject
{
public:
	UUIComp_DrawImage* BackgroundImageComponent;
	UUIScrollbarButton* IncrementButton;
	UUIScrollbarButton* DecrementButton;
	UUIScrollbarMarkerButton* MarkerButton;
	FUIStyleReference IncrementStyle;
	FUIStyleReference DecrementStyle;
	FUIStyleReference MarkerStyle;
	FLOAT NudgeValue;
	FLOAT NudgeMultiplier;
	FLOAT NudgePercent;
	FLOAT MarkerPosPercent;
	FLOAT MarkerSizePercent;
	FUIScreenValue_Extent BarWidth;
	FUIScreenValue_Extent MinimumMarkerSize;
	FUIScreenValue_Extent ButtonsExtent;
	EUIOrientation ScrollbarOrientation;

	BITFIELD bAddCornerPadding:1;
	BITFIELD bInitializeMarker:1;
	FUIScreenValue_Position MousePosition;
	FLOAT MousePositionDelta;
	FScriptDelegate __OnScrollActivity__Delegate;
	FScriptDelegate __OnClickedScrollZone__Delegate;

	void Initialize(UUIScene* InOwnerScene, UUIObject* InOwner) override;
	void OnStyleResolved(UUIStyle* Style, const FName& StylePropertyName, INT StyleIndex, UBOOL bChanged) override;

	FLOAT GetMarkerButtonPosition();
	FLOAT GetScrollZoneExtent(FLOAT* OutStart = NULL);
	FLOAT GetScrollZoneWidth();
	void SetMarkerSize(FLOAT NewSizePercent);
	void SetMarkerPosition(FLOAT NewPositionPercent);
	void SetNudgeSizePercent(FLOAT NewNudgePercent);
	void SetNudgeSizePixels(FLOAT NudgePixels);
	void EnableCornerPadding(UBOOL bEnable);
	void ScrollIncrement(UUIScreenObject* Sender, INT PlayerIndex);
	void ScrollDecrement(UUIScreenObject* Sender, INT PlayerIndex);
	void DragScrollBegin(UUIScreenObject* Sender, INT PlayerIndex);
	void DragScrollEnd(UUIScreenObject* Sender, INT PlayerIndex);
	void DragScroll(UUIScrollbarMarkerButton* Sender, INT PlayerIndex);
	void IssuePreRenderCallback() override;
	UBOOL ProcessInputKey(const FSubscribedInputEventParameters& EventParms) override;

	DECLARE_FUNCTION(execGetMarkerButtonPosition);
	DECLARE_FUNCTION(execGetScrollZoneExtent);
	DECLARE_FUNCTION(execGetScrollZoneWidth);
	DECLARE_FUNCTION(execSetMarkerSize);
	DECLARE_FUNCTION(execSetMarkerPosition);
	DECLARE_FUNCTION(execSetNudgeSizePercent);
	DECLARE_FUNCTION(execSetNudgeSizePixels);
	DECLARE_FUNCTION(execEnableCornerPadding);
	DECLARE_FUNCTION(execScrollIncrement);
	DECLARE_FUNCTION(execScrollDecrement);
	DECLARE_FUNCTION(execDragScrollBegin);
	DECLARE_FUNCTION(execDragScrollEnd);
	DECLARE_FUNCTION(execDragScroll);
	void ResolveFacePosition(EUIWidgetFace Face) override;

	DECLARE_CLASS(UUIScrollbar, UUIObject, 0, Engine)

protected:
	void InitializeWidgetComponents() override;

private:
	void RefreshDocking(UBOOL bForce);
	void MoveMarker(FLOAT Delta);
	void RefreshMarkerPosition();
	void RefreshMarkerSize();
	void RefreshNudgeValue();
	UBOOL RequestMarkerInitialization();
};

#endif
