#include "EnginePrivate.h"
#include "UIObject.h"
#include "UIEvent.h"
#include "UIScreenObject.h"
#include "UISequence.h"
#include "UIState.h"
#include "UnCoreNative.h"

#if UE3_RETAIL_TD
static_assert(offsetof(UUISequence, NestedSequences) == 0xe0);

IMPLEMENT_CLASS(UUISequence)
IMPLEMENT_CLASS(UUIStateSequence)

UUISequence* UUISequence::ConstructOwnedSequence(UClass* SequenceClass, UObject* Outer,
	UUIScreenObject* Widget, FName SequenceName, UUISequence* PrefabSequence)
{
	EObjectFlags Flags = Outer->GetMaskedFlags(RF_ArchetypeObject | RF_Transient) | RF_Transactional;
	if (!Widget->IsInPrefabInstance()
		&& (Widget->HasAnyFlags(RF_ArchetypeObject) || Widget->IsAPrefabArchetype()
			|| Widget->IsA(UUIPrefab::StaticClass())))
	{
		Flags |= RF_Public;
	}

	if (GIsGame)
	{
		return ConstructObject<UUISequence>(SequenceClass, Outer, SequenceName, Flags, PrefabSequence);
	}

	UUISequence* Sequence = ConstructObject<UUISequence>(SequenceClass, GetTransientPackage(),
		NAME_None, Flags, PrefabSequence);
	Sequence->Modify(FALSE);
	const EObjectFlags SavedPublic = Sequence->GetMaskedFlags(RF_Public);
	Sequence->ClearFlags(RF_Public);
	const FString NewName = SequenceName == NAME_None ? Sequence->GetName() : SequenceName.ToString();
	Sequence->Rename(*NewName, Outer, REN_ForceNoResetLoaders);
	Sequence->SetFlags(SavedPublic);
	return Sequence;
}

const FString UUISequence::GetEdHelperClassName() const
{
	return TEXT("UnrealEd.UISequenceHelper");
}

UUIScreenObject* UUISequence::GetOwner()
{
	return GetTypedOuter<UUIScreenObject>();
}

UBOOL UUISequence::AddNestedSequence(USequence* Sequence)
{
	if (!Sequence)
	{
		return FALSE;
	}
	if (!NestedSequences.ContainsItem(Sequence))
	{
		Modify(TRUE);
		if (!AddSequenceObject(Sequence, FALSE))
		{
			return FALSE;
		}
		NestedSequences.AddItem(Sequence);
	}
	return TRUE;
}

UBOOL UUISequence::RemoveNestedSequence(USequence* Sequence)
{
	const INT Index = Sequence ? NestedSequences.FindItemIndex(Sequence) : INDEX_NONE;
	if (Index == INDEX_NONE)
	{
		return FALSE;
	}

	Modify(FALSE);
	NestedSequences.Remove(Index);
	RemoveObject(Sequence);
	return TRUE;
}

void UUISequence::FindUIEvents(UClass* EventClass, TArray<UUIEvent*>& OutEvents) const
{
	TArray<USequenceObject*> Found;
	FindSeqObjectsByClass(EventClass, Found, FALSE);
	for (INT Index = 0; Index < Found.Num(); ++Index)
	{
		OutEvents.AddItem(CastChecked<UUIEvent>(Found(Index)));
	}
}

void UUISequence::PostLoad()
{
	Super::PostLoad();
	UIEvents.Empty();
	FindUIEvents(UUIEvent::StaticClass(), UIEvents);
}

void UUISequence::InitializeSequence()
{
	Super::InitializeSequence();
	UIEvents.Empty();
	FindUIEvents(UUIEvent::StaticClass(), UIEvents);
}

void UUISequence::GetUIEvents(TArray<UUIEvent*>& OutEvents, UClass* LimitClass)
{
	if (!GIsGame)
	{
		FindUIEvents(LimitClass ? LimitClass : UUIEvent::StaticClass(), OutEvents);
		return;
	}

	if (!LimitClass)
	{
		OutEvents.Append(UIEvents);
		return;
	}

	for (INT Index = 0; Index < UIEvents.Num(); ++Index)
	{
		UUIEvent* Event = UIEvents(Index);
		if (Event->IsA(LimitClass))
		{
			OutEvents.AddUniqueItem(Event);
		}
	}
}

UBOOL UUISequence::AddSequenceObject(USequenceObject* NewObject, UBOOL bRecurse)
{
	const UBOOL bAdded = Super::AddSequenceObject(NewObject, bRecurse);
	if (bAdded == TRUE)
	{
		if (UUIEvent* Event = Cast<UUIEvent>(NewObject))
		{
			if (!Event->HasAnyFlags(RF_Transient))
			{
				UIEvents.AddUniqueItem(Event);
			}
		}
	}
	return bAdded;
}

void UUISequence::RemoveObject(USequenceObject* ObjectToRemove)
{
	Super::RemoveObject(ObjectToRemove);
	if (UUIEvent* Event = Cast<UUIEvent>(ObjectToRemove))
	{
		UIEvents.RemoveItem(Event);
	}
}

void UUISequence::RemoveSequenceObject(USequenceObject* ObjectToRemove)
{
	RemoveObject(ObjectToRemove);
}

void UUISequence::RemoveSequenceObjects(const TArray<USequenceObject*>& ObjectsToRemove)
{
	RemoveObjects(ObjectsToRemove);
}

void UUISequence::execGetOwner(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<UUIScreenObject**>(Result) = GetOwner();
}

void UUISequence::execGetUIEvents(FFrame& Stack, RESULT_DECL)
{
	P_GET_TARRAY_REF(UUIEvent*, OutEvents);
	P_GET_OBJECT_OPTX(UClass, LimitClass, NULL);
	P_FINISH;
	GetUIEvents(OutEvents, LimitClass);
}

void UUISequence::execAddSequenceObject(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(USequenceObject, NewObject);
	P_GET_UBOOL_OPTX(bRecurse, FALSE);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = AddSequenceObject(NewObject, bRecurse);
}

void UUISequence::execRemoveSequenceObject(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(USequenceObject, ObjectToRemove);
	P_FINISH;
	RemoveSequenceObject(ObjectToRemove);
}

void UUISequence::execRemoveSequenceObjects(FFrame& Stack, RESULT_DECL)
{
	P_GET_TARRAY_REF(USequenceObject*, ObjectsToRemove);
	P_FINISH;
	RemoveSequenceObjects(ObjectsToRemove);
}

UUIState* UUIStateSequence::GetOwnerState()
{
	return GetTypedOuter<UUIState>();
}

namespace
{
UUIEvent_MetaObject* FindInputMetaObject(UUIStateSequence& Sequence)
{
	for (INT Index = 0; Index < Sequence.SequenceObjects.Num(); ++Index)
	{
		if (UUIEvent_MetaObject* Event = Cast<UUIEvent_MetaObject>(Sequence.SequenceObjects(Index)))
		{
			return Event;
		}
	}
	return NULL;
}
}

UUIEvent_MetaObject* UUIStateSequence::InitializeInputMetaObject()
{
	UUIEvent_MetaObject* Event = FindInputMetaObject(*this);
	if (!Event)
	{
		const FName EventName(*(GetName() + TEXT("_MetaObject")));
		const EObjectFlags Flags = GetMaskedFlags(RF_Public | RF_ArchetypeObject | RF_Transactional) | RF_Transient;
		Event = ConstructObject<UUIEvent_MetaObject>(UUIEvent_MetaObject::StaticClass(), this, EventName, Flags);
		Event->OnCreated();
		AddSequenceObject(Event, FALSE);
	}

	if (GCallbackEvent)
	{
		GCallbackEvent->Register(CALLBACK_Undo, Event);
	}
	Event->InputLinks.Empty();
	Event->VariableLinks.Empty();
	Event->EventLinks.Empty();
	Event->RebuildOutputLinks();
	return Event;
}

void UUIStateSequence::PreSave()
{
	if (UUIEvent_MetaObject* Event = FindInputMetaObject(*this))
	{
		Event->SaveInputActions();
		Event->bDeletable = TRUE;
		RemoveSequenceObject(Event);
	}
	Super::PreSave();
}

void UUIStateSequence::execGetOwnerState(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<UUIState**>(Result) = GetOwnerState();
}

namespace
{
const Native* FindUISequenceNative(const TCHAR* Name)
{
	static const struct
	{
		const TCHAR* Name;
		Native Pointer;
	} Entries[] =
	{
		{ TEXT("intUUISequenceexecRemoveSequenceObjects"), static_cast<Native>(&UUISequence::execRemoveSequenceObjects) },
		{ TEXT("intUUISequenceexecRemoveSequenceObject"), static_cast<Native>(&UUISequence::execRemoveSequenceObject) },
		{ TEXT("intUUISequenceexecAddSequenceObject"), static_cast<Native>(&UUISequence::execAddSequenceObject) },
		{ TEXT("intUUISequenceexecGetUIEvents"), static_cast<Native>(&UUISequence::execGetUIEvents) },
		{ TEXT("intUUISequenceexecGetOwner"), static_cast<Native>(&UUISequence::execGetOwner) },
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

const Native* FindUIStateSequenceNative(const TCHAR* Name)
{
	static const Native GetOwnerState = static_cast<Native>(&UUIStateSequence::execGetOwnerState);
	return appStrcmp(Name, TEXT("intUUIStateSequenceexecGetOwnerState")) == 0 ? &GetOwnerState : NULL;
}
}

void InitializeRetailUISequenceRegistrant(INT& Lookup)
{
	UUISequence::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindUISequenceNative);
}

void InitializeRetailUIStateSequenceRegistrant(INT& Lookup)
{
	UUIStateSequence::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindUIStateSequenceNative);
}
#endif
