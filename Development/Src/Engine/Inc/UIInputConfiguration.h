#pragma once

#if UE3_RETAIL_TD
#include "EngineUserInterfaceClasses.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class UUIInputConfiguration : public UUIRoot
{
public:
	TArrayNoInit<FUIInputAliasClassMap> WidgetInputAliases;
	TArrayNoInit<FUIAxisEmulationDefinition> AxisEmulationDefinitions;

	void LoadInputAliasClasses();
	DECLARE_FUNCTION(execLoadInputAliasClasses);

	DECLARE_CLASS(UUIInputConfiguration, UUIRoot, CLASS_Config, Engine)
	static const TCHAR* StaticConfigName() { return TEXT("Input"); }
};
#endif
