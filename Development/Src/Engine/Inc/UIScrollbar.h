#pragma once

#if UE3_RETAIL_TD

#include "UIObject.h"
#include "UIStyleData.h"
#include "UIScreenValueExtent.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class UUIComp_DrawImage;

class UUIButton : public UUIObject
{
public:
	UUIComp_DrawImage* BackgroundImageComponent;
	FName ClickedCue;

	void InitializeWidgetComponents() override;

	DECLARE_CLASS(UUIButton, UUIObject, 0, Engine)
};

class UUIScrollbarButton : public UUIButton
{
public:
	DECLARE_CLASS(UUIScrollbarButton, UUIButton, 0, Engine)
};

class UUIScrollbarMarkerButton : public UUIScrollbarButton
{
public:
	FScriptDelegate __OnButtonDragged__Delegate;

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

	void SetMarkerPosition(FLOAT NewPositionPercent);
	void ResolveFacePosition(EUIWidgetFace Face) override;

	DECLARE_CLASS(UUIScrollbar, UUIObject, 0, Engine)

protected:
	void InitializeWidgetComponents() override;

private:
	FLOAT GetScrollZoneExtent(FLOAT* OutStart = NULL);
	void RefreshMarkerPosition();
	void RefreshMarkerSize();
	void RefreshNudgeValue();
	UBOOL RequestMarkerInitialization();
};

#endif
