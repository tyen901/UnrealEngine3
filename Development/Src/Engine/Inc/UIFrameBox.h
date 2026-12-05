#pragma once

#if UE3_RETAIL_TD
#include "UITabControl.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

enum EFrameBoxImage : BYTE
{
	FBI_TopLeft,
	FBI_Top,
	FBI_TopRight,
	FBI_CenterLeft,
	FBI_Center,
	FBI_CenterRight,
	FBI_BottomLeft,
	FBI_Bottom,
	FBI_BottomRight,
	FBI_MAX
};

struct FCornerSizes
{
	FLOAT TopLeft[2];
	FLOAT TopRight[2];
	FLOAT BottomLeft[2];
	FLOAT BottomRight[2];
	FLOAT TopHeight;
	FLOAT BottomHeight;
	FLOAT CenterLeftWidth;
	FLOAT CenterRightWidth;
};

class UUIFrameBox : public UUIContainer
{
public:
	UUIComp_DrawImage* BackgroundImageComponent[FBI_MAX];
	FCornerSizes BackgroundCornerSizes;

	void Render_Widget(FCanvas* Canvas) override;
	virtual void SetBackgroundImage(EFrameBoxImage ImageToSet, USurface* NewImage);

	DECLARE_CLASS(UUIFrameBox, UUIContainer, CLASS_Placeable | CLASS_HasComponents | CLASS_HasInstancedProps, Engine)

protected:
	void InitializeWidgetComponents() override;
};
#endif
