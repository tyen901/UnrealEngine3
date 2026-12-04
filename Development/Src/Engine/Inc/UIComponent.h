#pragma once

#if UE3_RETAIL_TD
#include "CoreClasses.h"
#include "UIScreenObject.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class UUIEvent;
class UUIEvent_ProcessInput;
class UUISequence;
class UUIStateSequence;

struct FDefaultEventSpecification
{
	UUIEvent* EventTemplate;
	UClass* EventState;
};

class UUIComponent : public UComponent
{
public:
	DECLARE_ABSTRACT_CLASS(UUIComponent, UComponent, 0, Engine)
	DECLARE_WITHIN(UUIScreenObject)
};

class UUIComp_Event : public UUIComponent
{
public:
	TArrayNoInit<FDefaultEventSpecification> DefaultEvents;
	UUISequence* EventContainer;
	UUIEvent_ProcessInput* InputProcessor;
	TArrayNoInit<FName> DisabledEventAliases;

	void InitializeEventProvider(UBOOL bRuntime);
	void EnsureEventContainer();
	void DetachEventContainer();
	virtual UBOOL RegisterSequence(UUIStateSequence* Sequence);
	virtual UBOOL UnregisterSequence(UUIStateSequence* Sequence);
	void RegisterInputEvents(UUIState* InputEventOwner, INT PlayerIndex);
	void UnregisterInputEvents(UUIState* InputEventOwner, INT PlayerIndex);
	DECLARE_FUNCTION(execRegisterInputEvents);
	DECLARE_FUNCTION(execUnregisterInputEvents);

	DECLARE_CLASS(UUIComp_Event, UUIComponent, 0, Engine)

private:
	UBOOL SelectDefaultEvents(TArray<INT>& EventIndices) const;
	UUISequence* CreateGlobalSequence(FName SequenceName);
	void AttachEventContainer();
	void InstanceDefaultEvents(const TMap<UClass*, UUIState*>& DefaultStateInstances,
		const TArray<INT>& EventIndices);
	void CreateInputProcessor();
};
#endif
