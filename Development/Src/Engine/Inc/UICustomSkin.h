#pragma once

#if UE3_RETAIL_TD
#include "UISkin.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class UUICustomSkin : public UUISkin
{
public:
	UBOOL RemoveStyle(UUIStyle* Style) override;

	DECLARE_CLASS(UUICustomSkin, UUISkin, 0, Engine)

private:
	TMap<FGuid,FGuid> WidgetStyleMap;
};
#endif
