#include "EnginePrivate.h"
#include "EngineSequenceClassesProfile.h"

#if UE3_RETAIL_NATIVE_LOOKUP

#if _WINDOWS && !PLATFORM_64BITS
static_assert(sizeof(USequenceVariable) == 0x8c);
static_assert(sizeof(USeqVar_Object) == 0x9c);
static_assert(sizeof(USeqVar_ObjectList) == 0xa8);
#endif

IMPLEMENT_CLASS(USeqVar_Object);
IMPLEMENT_CLASS(USeqVar_ObjectList);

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

#endif
