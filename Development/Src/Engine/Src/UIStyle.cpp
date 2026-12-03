/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineUserInterfaceClasses.h"
#include "UnArchive.h"
#include "UnCoreNative.h"
#include "UIStyle.h"

namespace UE3::RetailEngine
{
UClass* StaticClassUIState();
}

namespace
{
constexpr INT RetailStyleStateArchetypeVersion = 505;

UObject* GetStateTemplate(UObject* State)
{
	while (State && !State->IsTemplate())
	{
		State = State->GetArchetype();
		if (State && !State->IsA(UE3::RetailEngine::StaticClassUIState()))
		{
			return NULL;
		}
	}
	return State;
}

void RebaseStyleData(UUIStyle_Data* Data,UUIStyle_Data* NewArchetype)
{
	Data->Modify(TRUE);
	FArchiveReplaceArchetype Ar;
	Ar.ActivateWriter();
	Ar.SerializeObject(Data);
	Data->SetArchetype(NewArchetype);
	Ar.ActivateReader();
	Ar.SerializeObject(Data);
}

template<class T>
void RepairCustomStyleData(UUIStyle* Style,UUIStyle_Combo* Combo,FStyleDataReference& Ref,const FStyleDataReference& ParentRef)
{
	UObject* Subobject = Ref.CustomStyleData;
	UUIStyle* ExistingOwner = Subobject ? Cast<UUIStyle>(Subobject->GetOuter()) : NULL;
	if (Subobject && !ExistingOwner)
	{
		ExistingOwner = Cast<UUIStyle>(Subobject->GetOuter()->GetOuter());
	}

	T* ParentData = Cast<T>(ParentRef.CustomStyleData);
	if (!Subobject || ExistingOwner != Ref.OwnerStyle)
	{
		T* Data = ConstructObject<T>(T::StaticClass(), Combo, NAME_None, RF_Public|RF_Transactional, ParentData);
		Data->Modify(TRUE);
		Data->bEnabled = FALSE;
		Combo->Modify(TRUE);
		Ref.OwnerStyle = Style;
		Ref.CustomStyleData = Data;
	}
	else if (ParentData)
	{
		T* Data = CastChecked<T>(Subobject);
		if (Data->GetArchetype() != ParentData)
		{
			RebaseStyleData(Data, ParentData);
		}
	}
}

const Native* FindUIStyleNative(const TCHAR* Name)
{
	static const struct
	{
		const TCHAR* Name;
		Native Function;
	} Entries[] =
	{
		{ TEXT("intUUIStyleexecGetStyleForStateByClass"), static_cast<Native>(&UUIStyle::execGetStyleForStateByClass) },
		{ TEXT("intUUIStyleexecGetStyleForState"), static_cast<Native>(&UUIStyle::execGetStyleForState) },
	};
	for (const auto& Entry : Entries)
	{
		if (appStrcmp(Name, Entry.Name) == 0)
		{
			return &Entry.Function;
		}
	}
	return NULL;
}
}

UUIStyle_Data* UUIStyle::GetStyleForState(UObject* StateObject) const
{
	if (StateObject)
	{
		const UClass* StateClass = StateObject->GetClass();
		for (UObject* State = GetStateTemplate(StateObject); State && State->GetClass() == StateClass;)
		{
			if (UUIStyle_Data* const* Found = StateDataMap.Find(State))
			{
				if (*Found)
				{
					return *Found;
				}
				break;
			}
			State = State->GetArchetype();
			if (State && !State->IsA(UE3::RetailEngine::StaticClassUIState()))
			{
				break;
			}
		}
	}
	if (UUIStyle* Parent = Cast<UUIStyle>(GetArchetype()))
	{
		for (UObject* Outer = Parent; Outer; Outer = Outer->GetOuter())
		{
			if (Outer->IsTemplate())
			{
				return NULL;
			}
		}
		return Parent->GetStyleForState(StateObject);
	}
	return NULL;
}

UUIStyle_Data* UUIStyle::GetStyleForStateByClass(UClass* StateClass) const
{
	for (TMap<UObject*,UUIStyle_Data*>::TConstIterator It(StateDataMap); It; ++It)
	{
		if (It.Key()->GetClass() == StateClass)
		{
			if (It.Value())
			{
				return It.Value();
			}
			break;
		}
	}
	UUIStyle* Parent = Cast<UUIStyle>(GetArchetype());
	return Parent ? Parent->GetStyleForStateByClass(StateClass) : NULL;
}

UUIStyle_Data* UUIStyle::eventGetDefaultStyle()
{
	UUIStyle_Data* Result = NULL;
	ProcessEvent(FindFunctionChecked(ENGINE_GetDefaultStyle), &Result);
	return Result;
}

FString UUIStyle::GetDisplayName() const
{
	const UUIStyle* Parent = Cast<UUIStyle>(GetArchetype());
	return Parent && StyleName != Parent->StyleName ? FString(StyleName) : StyleTag.ToString();
}

void UUIStyle::ResolveExternalReferences(UUISkin* Skin)
{
	for (TMap<UObject*,UUIStyle_Data*>::TConstIterator It(StateDataMap); It; ++It)
	{
		It.Value()->ResolveExternalReferences(Skin);
		It.Value()->ValidateStyleData();
	}
}

UUIStyle_Data* UUIStyle::AddNewStyleData(UObject* StateObject,UUIStyle_Data* Template)
{
	UObject* State = GetStateTemplate(StateObject);
	if (!State)
	{
		return NULL;
	}

	UUIStyle_Data* Existing = NULL;
	for (TMap<UObject*,UUIStyle_Data*>::TConstIterator It(StateDataMap); It; ++It)
	{
		if (It.Key()->GetClass() == State->GetClass())
		{
			Existing = It.Value();
		}
	}
	if (Existing)
	{
		return Existing;
	}

	UUIStyle_Data* Source = Template ? Template : GetStyleForState(State);
	FName DataName = NAME_None;
	EObjectFlags Flags = RF_Public|RF_Transactional;
	if (Source)
	{
		Flags |= Source->GetFlags();
		if (Source != Template && !Source->HasAnyFlags(RF_ClassDefaultObject))
		{
			DataName = Source->GetFName();
		}
	}

	UUIStyle_Data* Data = ConstructObject<UUIStyle_Data>(StyleDataClass, this, DataName, Flags, Source);
	if (Data)
	{
		Modify(TRUE);
		Data->Modify(FALSE);
		Data->Created(reinterpret_cast<UUIState*>(State));
		StateDataMap.Set(State, Data);
		Data->bEnabled = TRUE;
	}
	return Data;
}

UBOOL UUIStyle::IsDirty(UObject* StateObject) const
{
	if (StateObject)
	{
		if (UUIStyle_Data* Data = GetStyleForState(StateObject))
		{
			return StateDataMap.FindKey(Data) && Data->IsDirty();
		}
	}
	for (TMap<UObject*,UUIStyle_Data*>::TConstIterator It(StateDataMap); It; ++It)
	{
		if (It.Value() && It.Value()->IsDirty())
		{
			return TRUE;
		}
	}
	return FALSE;
}

void UUIStyle::Serialize(FArchive& Ar)
{
	Super::Serialize(Ar);
	Ar << StateDataMap;
	if (Ar.IsLoading() && Ar.Ver() < RetailStyleStateArchetypeVersion)
	{
		for (TMap<UObject*,UUIStyle_Data*>::TIterator It(StateDataMap); It; ++It)
		{
			if (!It.Key() || !It.Key()->HasAnyFlags(RF_ClassDefaultObject))
			{
				It.RemoveCurrent();
				MarkPackageDirty();
			}
		}
	}
}

void UUIStyle::AddReferencedObjects(TArray<UObject*>& Objects)
{
	Super::AddReferencedObjects(Objects);
	for (TMap<UObject*,UUIStyle_Data*>::TConstIterator It(StateDataMap); It; ++It)
	{
		AddReferencedObject(Objects, It.Key());
		AddReferencedObject(Objects, It.Value());
	}
}

UBOOL UUIStyle::GetNativePropertyValues(TMap<FString,FString>& Values,DWORD ExportFlags) const
{
	TMap<FString,FString> StateValues;
	INT LongestState = 0;
	for (TMap<UObject*,UUIStyle_Data*>::TConstIterator It(StateDataMap); It; ++It)
	{
		UObject* State = It.Key();
		UUIStyle_Data* Data = It.Value();
		const FString StatePath = FString::Printf(TEXT("%s'%s'"), *State->GetClass()->GetName(), *State->GetPathName());
		const FString DataPath = FString::Printf(TEXT("%s'%s'"), *Data->GetClass()->GetName(), *Data->GetPathName());
		LongestState = Max(LongestState, StatePath.Len());
		StateValues.Set(StatePath, DataPath);
	}

	INT Index = 0;
	for (TMap<FString,FString>::TConstIterator It(StateValues); It; ++It)
	{
		Values.Set(FString::Printf(TEXT("StateDataMap[%i]:"), Index++),
			FString::Printf(TEXT("%s => %s"), *It.Key().RightPad(LongestState), *It.Value()));
	}
	return Index != 0;
}

void UUIStyle::PostLoad()
{
	Super::PostLoad();
	if (HasAnyFlags(RF_ClassDefaultObject))
	{
		return;
	}

	UUIStyle* Parent = Cast<UUIStyle>(GetArchetype());
	if (!Parent || Parent == UUIStyle::StaticClass()->GetDefaultObject())
	{
		return;
	}

	for (TMap<UObject*,UUIStyle_Data*>::TConstIterator It(StateDataMap); It; ++It)
	{
		UUIStyle_Data* ParentData = Parent->GetStyleForState(It.Key());
		if (!ParentData)
		{
			continue;
		}
		UUIStyle_Data* Data = It.Value();
		if (!ParentData->HasAnyFlags(RF_ClassDefaultObject) && Data->GetArchetype() != ParentData)
		{
			RebaseStyleData(Data, ParentData);
		}
		if (UUIStyle_Combo* Combo = Cast<UUIStyle_Combo>(Data))
		{
			UUIStyle_Combo* ParentCombo = CastChecked<UUIStyle_Combo>(ParentData);
			RepairCustomStyleData<UUIStyle_Text>(this, Combo, Combo->TextStyle, ParentCombo->TextStyle);
			RepairCustomStyleData<UUIStyle_Image>(this, Combo, Combo->ImageStyle, ParentCombo->ImageStyle);
		}
	}
}

IMPLEMENT_CLASS(UUIStyle)
static_assert(sizeof(UUIStyle) == 0xac);
static_assert(sizeof(FStyleDataReference) == 0x20);
static_assert(sizeof(UUIStyle_Combo) == 0xa4);

void InitializeRetailUIStyleRegistrant(INT& Lookup)
{
	UUIStyle::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindUIStyleNative);
}
