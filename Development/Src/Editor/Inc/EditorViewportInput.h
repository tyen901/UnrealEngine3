#pragma once

#include "EngineUserInterfaceClasses.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

#pragma pack(push, 4)
class UEditorViewportInput : public UInput
{
public:
	DECLARE_CLASS(UEditorViewportInput, UInput, CLASS_Transient | CLASS_Config, Editor)

	UEditorEngine* Editor;
	UBOOL Exec(const TCHAR* Cmd, FOutputDevice& Ar) override;
};
#pragma pack(pop)

#undef DECLARE_CLASS
#undef DECLARE_ABSTRACT_CLASS
