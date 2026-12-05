#pragma once

#if UE3_RETAIL_TD
#include "EngineSequenceClassesProfile.h"
#include "UIEventContainer.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class UUIScreenObject;
class UUIState;

class UUISequence : public USequence, public IUIEventContainer
{
public:
	TArray<UUIEvent*> UIEvents;

	static UUISequence* ConstructOwnedSequence(UClass* SequenceClass, UObject* Outer,
		UUIScreenObject* Widget, FName SequenceName, UUISequence* PrefabSequence);

	UUIScreenObject* GetOwner();
	const FString GetEdHelperClassName() const override;
	virtual void PostLoad() override;
	void InitializeSequence() override;
	virtual UBOOL AddNestedSequence(USequence* Sequence);
	virtual UBOOL RemoveNestedSequence(USequence* Sequence);
	UObject* GetUObjectInterfaceUIEventContainer() override { return this; }
	void GetUIEvents(TArray<UUIEvent*>& OutEvents, UClass* LimitClass) override;
	UBOOL AddSequenceObject(USequenceObject* NewObject, UBOOL bRecurse = FALSE) override;
	void RemoveObject(USequenceObject* ObjectToRemove) override;
	void RemoveSequenceObject(USequenceObject* ObjectToRemove) override;
	void RemoveSequenceObjects(const TArray<USequenceObject*>& ObjectsToRemove) override;

	DECLARE_FUNCTION(execGetOwner);
	DECLARE_FUNCTION(execGetUIEvents);
	DECLARE_FUNCTION(execAddSequenceObject);
	DECLARE_FUNCTION(execRemoveSequenceObject);
	DECLARE_FUNCTION(execRemoveSequenceObjects);

	DECLARE_CLASS(UUISequence, USequence, 0, Engine)

private:
	void FindUIEvents(UClass* EventClass, TArray<UUIEvent*>& OutEvents) const;
};

class UUIStateSequence : public UUISequence
{
public:
	UUIState* GetOwnerState();
	class UUIEvent_MetaObject* InitializeInputMetaObject();
	void PreSave() override;
	DECLARE_FUNCTION(execGetOwnerState);

	DECLARE_CLASS(UUIStateSequence, UUISequence, 0, Engine)
};
#endif
