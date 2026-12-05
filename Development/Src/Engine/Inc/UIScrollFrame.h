#pragma once

#if UE3_RETAIL_TD
#include "UIScrollbar.h"
#include "UITabControl.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class UUIScrollFrame : public UUIContainer
{
public:
	UUIComp_DrawImage* StaticBackgroundImage;
	UUIScrollbar* ScrollbarHorizontal;
	UUIScrollbar* ScrollbarVertical;
	FUIScreenValue_Extent HorizontalClientRegion;
	FUIScreenValue_Extent VerticalClientRegion;
	FVector2D ClientRegionPosition;
	FLOAT FrameBounds[UIFACE_MAX];
	BITFIELD bRefreshScrollbars:1;
	BITFIELD bRecalculateClientRegion:1;

	void Initialize(UUIScene* InOwnerScene, UUIObject* InOwner) override;
	INT InsertChild(UUIObject* NewChild, INT InsertIndex = INDEX_NONE, UBOOL bRenameExisting = FALSE) override;
	void NotifyRemovedChild(UUIScreenObject* WidgetOwner, UUIObject* OldChild,
		const TArray<UUIObject*>* ExclusionSet) override;
	void ResolveFacePosition(EUIWidgetFace Face) override;
	void Render_Widget(FCanvas* Canvas) override;
	void Render_Children(FCanvas* Canvas) override;
	UBOOL ProcessInputKey(const FSubscribedInputEventParameters& Event) override;

	void GetClipRegion(FLOAT& MinX, FLOAT& MinY, FLOAT& MaxX, FLOAT& MaxY);
	FLOAT GetVisibleRegionPercentage(EUIOrientation Orientation);
	FLOAT GetClientRegionSize(EUIOrientation Orientation);
	FVector2D GetClientRegionSizeVector();
	FLOAT GetClientRegionPosition(EUIOrientation Orientation);
	FVector2D GetClientRegionPositionVector();
	UBOOL SetClientRegionPosition(EUIOrientation Orientation, FLOAT NewPosition);
	UBOOL SetClientRegionPositionVector(const FVector2D& NewPosition);
	UBOOL ScrollRegion(UUIScrollbar* Sender, FLOAT PositionChange, UBOOL bPositionMaxed);
	void ReapplyFormatting(UBOOL bImmediately);
	void RefreshScrollbars(UBOOL bImmediately);

	UBOOL IsScrollbar(const UUIObject* Child) const;
	FVector GetChildScrollOffset(const UUIObject* Child);

	DECLARE_FUNCTION(execGetVisibleRegionPercentage);
	DECLARE_FUNCTION(execGetClipRegion);
	DECLARE_FUNCTION(execGetClientRegionSizeVector);
	DECLARE_FUNCTION(execGetClientRegionPositionVector);
	DECLARE_FUNCTION(execGetClientRegionSize);
	DECLARE_FUNCTION(execGetClientRegionPosition);
	DECLARE_FUNCTION(execSetClientRegionPositionVector);
	DECLARE_FUNCTION(execSetClientRegionPosition);
	DECLARE_FUNCTION(execScrollRegion);
	DECLARE_FUNCTION(execReapplyFormatting);
	DECLARE_FUNCTION(execRefreshScrollbars);

	DECLARE_CLASS(UUIScrollFrame, UUIContainer, CLASS_Config | CLASS_HideDropDown | CLASS_HasComponents | CLASS_HasInstancedProps, Engine)
	NO_DEFAULT_CONSTRUCTOR(UUIScrollFrame)

protected:
	void InitializeWidgetComponents() override;
	void NotifyAddedChild(UUIScreenObject* WidgetOwner, UUIObject* NewChild) override;

private:
	void UpdateClientRegion();
	void UpdateScrollbars();
	UBOOL IsFrameResolved() const;
};
#endif
