#include "EnginePrivate.h"
#include "UISequence.h"
#include "UIState.h"
#include "UnCoreNative.h"
#include <climits>

#if UE3_RETAIL_TD
static_assert(sizeof(FInputKeyAction) == 0x18);
static_assert(sizeof(UUIEventContainer) == 0x3c);
static_assert(sizeof(IUIEventContainer) == 0x4);
static_assert(sizeof(UUIState) == 0x68);
static_assert(sizeof(UUIState_Disabled) == 0x68);
static_assert(sizeof(UUIState_Enabled) == 0x68);
static_assert(sizeof(UUIState_Focused) == 0x68);
static_assert(offsetof(UUIState, StateSequence) == 0x40);
static_assert(offsetof(UUIState, StateInputActions) == 0x44);
static_assert(offsetof(UUIState, DisabledInputActions) == 0x50);
static_assert(offsetof(UUIState, MouseCursorName) == 0x5c);
static_assert(offsetof(UUIState, PlayerIndexMask) == 0x64);
static_assert(offsetof(UUIState, StackPriority) == 0x65);
static_assert(sizeof(UUISequence) == 0x124);
static_assert(sizeof(UUIStateSequence) == 0x124);
static_assert(offsetof(UUISequence, UIEvents) == 0x118);

IMPLEMENT_CLASS(UUIEventContainer)
IMPLEMENT_CLASS(UUIState)
IMPLEMENT_CLASS(UUIState_Disabled)
IMPLEMENT_CLASS(UUIState_Enabled)
IMPLEMENT_CLASS(UUIState_Focused)

UBOOL UUIState::IsActiveForPlayer(INT PlayerIndex) const
{
	const DWORD Shift = static_cast<DWORD>(PlayerIndex) % (sizeof(DWORD) * CHAR_BIT);
	return (PlayerIndexMask & (DWORD(1) << Shift)) != 0;
}

void UUIState::GetUIEvents(TArray<UUIEvent*>& OutEvents, UClass* LimitClass)
{
	if (StateSequence)
	{
		StateSequence->GetUIEvents(OutEvents, LimitClass);
	}
}

UBOOL UUIState::AddSequenceObject(USequenceObject* NewObject, UBOOL)
{
	return NewObject && StateSequence ? StateSequence->AddSequenceObject(NewObject, FALSE) : FALSE;
}

void UUIState::RemoveSequenceObject(USequenceObject* ObjectToRemove)
{
	if (StateSequence)
	{
		StateSequence->RemoveObject(ObjectToRemove);
	}
}

void UUIState::RemoveSequenceObjects(const TArray<USequenceObject*>& ObjectsToRemove)
{
	if (StateSequence)
	{
		StateSequence->RemoveObjects(ObjectsToRemove);
	}
}

void UUIState::execIsActiveForPlayer(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT(PlayerIndex);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = IsActiveForPlayer(PlayerIndex);
}

void UUIState::execGetUIEvents(FFrame& Stack, RESULT_DECL)
{
	P_GET_TARRAY_REF(UUIEvent*, OutEvents);
	P_GET_OBJECT_OPTX(UClass, LimitClass, NULL);
	P_FINISH;
	GetUIEvents(OutEvents, LimitClass);
}

void UUIState::execAddSequenceObject(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(USequenceObject, NewObject);
	P_GET_UBOOL_OPTX(bRecurse, FALSE);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = AddSequenceObject(NewObject, bRecurse);
}

void UUIState::execRemoveSequenceObject(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(USequenceObject, ObjectToRemove);
	P_FINISH;
	RemoveSequenceObject(ObjectToRemove);
}

void UUIState::execRemoveSequenceObjects(FFrame& Stack, RESULT_DECL)
{
	P_GET_TARRAY_REF(USequenceObject*, ObjectsToRemove);
	P_FINISH;
	RemoveSequenceObjects(ObjectsToRemove);
}

namespace
{
const Native* FindUIStateNative(const TCHAR* Name)
{
	static const struct
	{
		const TCHAR* Name;
		Native Pointer;
	} Entries[] =
	{
		{ TEXT("intUUIStateexecRemoveSequenceObjects"), static_cast<Native>(&UUIState::execRemoveSequenceObjects) },
		{ TEXT("intUUIStateexecRemoveSequenceObject"), static_cast<Native>(&UUIState::execRemoveSequenceObject) },
		{ TEXT("intUUIStateexecAddSequenceObject"), static_cast<Native>(&UUIState::execAddSequenceObject) },
		{ TEXT("intUUIStateexecGetUIEvents"), static_cast<Native>(&UUIState::execGetUIEvents) },
		{ TEXT("intUUIStateexecIsActiveForPlayer"), static_cast<Native>(&UUIState::execIsActiveForPlayer) },
	};
	for (const auto& Entry : Entries)
	{
		if (appStrcmp(Name, Entry.Name) == 0)
		{
			return &Entry.Pointer;
		}
	}
	return NULL;
}
}

namespace UE3::RetailEngine
{
UClass* StaticClassUIState()
{
	return UUIState::StaticClass();
}

UClass* StaticClassUIEventContainer()
{
	return UUIEventContainer::StaticClass();
}

UClass* StaticClassUIState_Disabled()
{
	return UUIState_Disabled::StaticClass();
}

UClass* StaticClassUIState_Enabled()
{
	return UUIState_Enabled::StaticClass();
}

UClass* StaticClassUIState_Focused()
{
	return UUIState_Focused::StaticClass();
}
}

void InitializeRetailUIStateRegistrant(INT& Lookup)
{
	UE3::RetailEngine::StaticClassUIState();
	RegisterRetailNativeLookupProvider(Lookup, FindUIStateNative);
}
#endif
