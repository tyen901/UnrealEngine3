#pragma once

#include "EngineUserInterfaceClasses.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class UUILayerBase : public UUIRoot
{
	DECLARE_ABSTRACT_CLASS(UUILayerBase, UUIRoot, 0, Engine)
};
