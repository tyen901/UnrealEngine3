#include "EnginePrivate.h"
#include "EngineSequenceClassesProfile.h"

#if UE3_RETAIL_NATIVE_LOOKUP

#if _WINDOWS && !PLATFORM_64BITS
static_assert(sizeof(USequenceVariable) == 0x8c);
static_assert(sizeof(USeqVar_Object) == 0x9c);
static_assert(sizeof(USeqVar_ObjectList) == 0xa8);
static_assert(sizeof(USeqVar_Group) == 0xb4);
static_assert(sizeof(USeqVar_ObjectVolume) == 0xbc);
static_assert(sizeof(USeqVar_Player) == 0xb0);
static_assert(offsetof(AActor, Group) == 0xbc);
static_assert(offsetof(USeqVar_Group, GroupName) == 0x9c);
static_assert(offsetof(USeqVar_Group, Actors) == 0xa8);
static_assert(offsetof(USeqVar_ObjectVolume, LastUpdateTime) == 0x9c);
static_assert(offsetof(USeqVar_ObjectVolume, ContainedObjects) == 0xa0);
static_assert(offsetof(USeqVar_ObjectVolume, ExcludeClassList) == 0xac);
static_assert(offsetof(USeqVar_Player, Players) == 0x9c);
static_assert(offsetof(USeqVar_Player, PlayerIdx) == 0xac);
#endif

IMPLEMENT_CLASS(USeqVar_Object);
IMPLEMENT_CLASS(USeqVar_ObjectList);
IMPLEMENT_CLASS(USeqVar_Group);
IMPLEMENT_CLASS(USeqVar_ObjectVolume);
IMPLEMENT_CLASS(USeqVar_Player);

namespace UE3::RetailEngine
{
UClass* StaticClassSeqVar_Object()
{
	return USeqVar_Object::StaticClass();
}

UClass* StaticClassSeqVar_ObjectList()
{
	return USeqVar_ObjectList::StaticClass();
}

UClass* StaticClassSeqVar_Group()
{
	return USeqVar_Group::StaticClass();
}

UClass* StaticClassSeqVar_ObjectVolume()
{
	return USeqVar_ObjectVolume::StaticClass();
}

UClass* StaticClassSeqVar_Player()
{
	return USeqVar_Player::StaticClass();
}
}

void USequenceOp::GetObjectVars(TArray<UObject**>& OutObjects, const TCHAR* InDesc) const
{
	for (INT Index = 0; Index < VariableLinks.Num(); ++Index)
	{
		const FSeqVarLink& Link = VariableLinks(Index);
		if (InDesc != NULL && *InDesc != 0 && Link.LinkDesc != InDesc)
		{
			continue;
		}

		if (Link.SupportsVariableType(USeqVar_ObjectList::StaticClass()))
		{
			for (INT LinkedIndex = 0; LinkedIndex < Link.LinkedVariables.Num(); ++LinkedIndex)
			{
				if (USeqVar_ObjectList* List = Cast<USeqVar_ObjectList>(Link.LinkedVariables(LinkedIndex)))
				{
					for (INT ValueIndex = 0; ValueIndex < List->ObjList.Num(); ++ValueIndex)
					{
						if (UObject** Value = List->GetObjectRef(ValueIndex))
						{
							OutObjects.AddItem(Value);
						}
					}
				}
			}
		}
		else if (Link.SupportsVariableType(USeqVar_Object::StaticClass(), FALSE))
		{
			for (INT LinkedIndex = 0; LinkedIndex < Link.LinkedVariables.Num(); ++LinkedIndex)
			{
				if (USequenceVariable* Variable = Link.LinkedVariables(LinkedIndex))
				{
					for (INT ValueIndex = 0; ; ++ValueIndex)
					{
						UObject** Value = Variable->GetObjectRef(ValueIndex);
						if (Value == NULL)
						{
							break;
						}
						OutObjects.AddItem(Value);
					}
				}
			}
		}
	}
}

FString USeqVar_Object::GetValueStr()
{
	return FString::Printf(TEXT("%s"), ObjValue != NULL ? *ObjValue->GetName() : TEXT("???"));
}

void USeqVar_Object::PublishValue(USequenceOp* Op, UProperty* Property, FSeqVarLink& VarLink)
{
	if (Op == NULL || Property == NULL)
	{
		return;
	}

	TArray<UObject**> ObjectVars;
	Op->GetObjectVars(ObjectVars, *VarLink.LinkDesc);
	BYTE* ValueStorage = reinterpret_cast<BYTE*>(Op) + Property->Offset;
	if (UObjectProperty* ObjectProperty = Cast<UObjectProperty>(Property))
	{
		for (INT Index = 0; Index < ObjectVars.Num(); ++Index)
		{
			UObject* Value = *ObjectVars(Index);
			if (Value != NULL && Value->IsA(ObjectProperty->PropertyClass))
			{
				*reinterpret_cast<UObject**>(ValueStorage) = Value;
				break;
			}
		}
	}
	else if (UArrayProperty* ArrayProperty = Cast<UArrayProperty>(Property))
	{
		if (UObjectProperty* Inner = Cast<UObjectProperty>(ArrayProperty->Inner))
		{
			FScriptArray* Array = reinterpret_cast<FScriptArray*>(ValueStorage);
			const INT ElementSize = Inner->ElementSize;
			Array->Empty(ObjectVars.Num(), ElementSize);
			Array->AddZeroed(ObjectVars.Num(), ElementSize);
			for (INT Index = 0; Index < ObjectVars.Num(); ++Index)
			{
				UObject* Value = *ObjectVars(Index);
				if (Value != NULL && Value->IsA(Inner->PropertyClass))
				{
					*reinterpret_cast<UObject**>(static_cast<BYTE*>(Array->GetData()) + Index * ElementSize) = Value;
				}
			}
		}
	}
}

void USeqVar_Object::PopulateValue(USequenceOp* Op, UProperty* Property, FSeqVarLink& VarLink)
{
	if (Op == NULL || Property == NULL)
	{
		return;
	}

	TArray<UObject**> ObjectVars;
	Op->GetObjectVars(ObjectVars, *VarLink.LinkDesc);
	const BYTE* ValueStorage = reinterpret_cast<const BYTE*>(Op) + Property->Offset;
	if (Cast<UObjectProperty>(Property) != NULL)
	{
		UObject* const Value = *reinterpret_cast<UObject* const*>(ValueStorage);
		for (INT Index = 0; Index < ObjectVars.Num(); ++Index)
		{
			*ObjectVars(Index) = Value;
		}
	}
	else if (UArrayProperty* ArrayProperty = Cast<UArrayProperty>(Property))
	{
		if (UObjectProperty* Inner = Cast<UObjectProperty>(ArrayProperty->Inner))
		{
			const FScriptArray* Array = reinterpret_cast<const FScriptArray*>(ValueStorage);
			const INT ElementSize = Inner->ElementSize;
			for (INT Index = 0; Index < ObjectVars.Num() && Index < Array->Num(); ++Index)
			{
				*ObjectVars(Index) = *reinterpret_cast<UObject* const*>(
					static_cast<const BYTE*>(Array->GetData()) + Index * ElementSize);
			}
		}
	}
}

void USeqVar_ObjectList::OnCreated()
{
	ObjInstanceVersion = ObjClassVersion;
	ObjList.Empty();
}

void USeqVar_ObjectList::OnExport()
{
}

UObject** USeqVar_ObjectList::GetObjectRef(INT Index)
{
	return ObjList.IsValidIndex(Index) ? &ObjList(Index) : NULL;
}

FString USeqVar_ObjectList::GetValueStr()
{
	FString Value = FString::Printf(TEXT("ObjectList Entries(%d):  "), ObjList.Num());
	for (INT Index = 0; Index < ObjList.Num(); ++Index)
	{
		if (UObject* Object = ObjList(Index))
		{
			Value = FString::Printf(TEXT("%s|%s"), *Value, *Object->GetName());
		}
	}
	return Value;
}

FString USeqVar_Group::GetValueStr()
{
	return GroupName == NAME_None ? FString(TEXT("Invalid")) : GroupName.ToString();
}

UObject** USeqVar_Group::GetObjectRef(INT Index)
{
	if (GWorld == NULL || GroupName == NAME_None)
	{
		return NULL;
	}
	if (!bCachedList)
	{
		Actors.Empty();
		bCachedList = TRUE;
		const FString Group = GroupName.ToString();
		for (FActorIterator It; It; ++It)
		{
			AActor* Actor = *It;
			if (Actor->Group != NAME_None)
			{
				TArray<FString> Layers;
				Actor->Group.ToString().ParseIntoArray(&Layers, TEXT(","), FALSE);
				if (Layers.ContainsItem(Group))
				{
					Actors.AddItem(Actor);
				}
			}
		}
	}
	return Actors.IsValidIndex(Index) ? &Actors(Index) : NULL;
}

UObject** USeqVar_ObjectVolume::GetObjectRef(INT Index)
{
	if (GWorld == NULL || !GWorld->HasBegunPlay())
	{
		return Super::GetObjectRef(Index);
	}

	if (LastUpdateTime != GWorld->GetTimeSeconds())
	{
		LastUpdateTime = GWorld->GetTimeSeconds();
		ContainedObjects.Empty();
		if (AVolume* Volume = Cast<AVolume>(ObjValue))
		{
			if (bCollidingOnly)
			{
				for (INT TouchIndex = 0; TouchIndex < Volume->Touching.Num(); ++TouchIndex)
				{
					AActor* Actor = Volume->Touching(TouchIndex);
					if (Actor != NULL && !Actor->bDeleteMe && !ExcludeClassList.ContainsItem(Actor->GetClass()))
					{
						ContainedObjects.AddUniqueItem(Actor);
					}
				}
			}
			else
			{
				for (FActorIterator It; It; ++It)
				{
					AActor* Actor = *It;
					if (Actor != NULL && !Actor->IsPendingKill() && Volume->Encompasses(Actor->Location)
						&& !ExcludeClassList.ContainsItem(Actor->GetClass()))
					{
						ContainedObjects.AddItem(Actor);
					}
				}
			}
		}
	}
	return ContainedObjects.IsValidIndex(Index) ? &ContainedObjects(Index) : NULL;
}

UObject** USeqVar_Player::GetObjectRef(INT Index)
{
	Players.Reset();
	if (GWorld != NULL)
	{
		for (AController* Controller = GWorld->GetFirstController(); Controller; Controller = Controller->NextController)
		{
			if (Controller->IsPlayerOwner())
			{
				Players.InsertItem(Controller, 0);
			}
		}
	}

	if (bAllPlayers)
	{
		return Players.IsValidIndex(Index) ? &Players(Index) : NULL;
	}
	if (Index != 0)
	{
		return NULL;
	}
	if (Players.IsValidIndex(PlayerIdx))
	{
		ObjValue = Players(PlayerIdx);
	}
	return &ObjValue;
}

#endif
