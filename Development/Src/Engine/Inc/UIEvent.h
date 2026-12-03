#pragma once

#if UE3_RETAIL_TD
#include "EngineSequenceClassesProfile.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class UUIScreenObject;

class UUIEvent : public USequenceEvent
{
public:
	UUIScreenObject* EventOwner;
	UObject* EventActivator;
	FStringNoInit Description;
	BITFIELD bShouldRegisterEvent:1;
	BITFIELD bPropagateEvent:1;
	FScriptDelegate __AllowEventActivation__Delegate;

	UUIScreenObject* GetOwner();
	DECLARE_FUNCTION(execGetOwner);

	DECLARE_ABSTRACT_CLASS(UUIEvent, USequenceEvent, 0, Engine)
};
#endif
