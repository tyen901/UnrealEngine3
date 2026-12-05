#pragma once

#if UE3_RETAIL_TD
#include "UITabControl.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

enum ESafeRegionType : BYTE
{
	ESRT_FullRegion,
	ESRT_TextSafeRegion,
	ESRT_MAX
};

class UUISafeRegionPanel : public UUIContainer
{
public:
	ESafeRegionType RegionType;
	TArrayNoInit<FLOAT> RegionPercentages;
	BITFIELD bForce4x3AspectRatio : 1;
	BITFIELD bUseFullRegionIn4x3 : 1;
	BITFIELD bForce16x9AspectRatio : 1;

	UBOOL CanChangeDocking() const override { return FALSE; }
	void ResolveFacePosition(EUIWidgetFace Face) override;

#if WITH_EDITOR
	void PostEditChangeChainProperty(FPropertyChangedChainEvent& Event) override;
#endif

	DECLARE_CLASS(UUISafeRegionPanel, UUIContainer, CLASS_Config | CLASS_Placeable |
		CLASS_HasComponents | CLASS_HasInstancedProps, Engine)
	static const TCHAR* StaticConfigName() { return TEXT("Game"); }

protected:
	virtual void UpdateSafeRegionBounds();
};
#endif
