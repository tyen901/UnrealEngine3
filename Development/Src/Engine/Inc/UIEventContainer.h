#pragma once

#if UE3_RETAIL_TD
#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class USequenceObject;
class UUIEvent;

class UUIEventContainer : public UInterface
{
public:
	DECLARE_ABSTRACT_CLASS(UUIEventContainer, UInterface, CLASS_Interface, Engine)
	NO_DEFAULT_CONSTRUCTOR(UUIEventContainer)
};

class IUIEventContainer
{
protected:
	virtual ~IUIEventContainer() {}

public:
	typedef UUIEventContainer UClassType;

	virtual UObject* GetUObjectInterfaceUIEventContainer() = 0;
	virtual void GetUIEvents(TArray<UUIEvent*>& OutEvents, UClass* LimitClass) = 0;
	virtual UBOOL AddSequenceObject(USequenceObject* NewObject, UBOOL bRecurse) = 0;
	virtual void RemoveSequenceObject(USequenceObject* ObjectToRemove) = 0;
	virtual void RemoveSequenceObjects(const TArray<USequenceObject*>& ObjectsToRemove) = 0;
};
#endif
