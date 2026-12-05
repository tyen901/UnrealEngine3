#include "EnginePrivate.h"
#include "EngineSequenceClassesProfile.h"
#include "EngineUserInterfaceClasses.h"

#if UE3_RETAIL_NATIVE_LOOKUP

class USeqVar_Name : public USequenceVariable
{
public:
	FName NameValue;

	FName* GetNameRef() override { return &NameValue; }
	FString GetValueStr() override { return NameValue.ToString(); }
	UBOOL SupportsProperty(UProperty* Property) override;
	void PublishValue(USequenceOp* Op, UProperty* Property, FSeqVarLink& VarLink) override;
	void PopulateValue(USequenceOp* Op, UProperty* Property, FSeqVarLink& VarLink) override;

	DECLARE_BASE_CLASS(USeqVar_Name, USequenceVariable, 0, CASTCLASS_None, Engine)
	DECLARE_SERIALIZER_AND_DTOR(USeqVar_Name)
	enum { IsIntrinsic = 0 };
	static void InternalConstructor(void* Mem) { new (static_cast<EInternal*>(Mem)) USeqVar_Name; }
};

class USeqVar_UIRange : public USequenceVariable
{
public:
	FUIRangeData RangeValue;

	FUIRangeData* GetUIRangeRef() override { return &RangeValue; }
	FString GetValueStr() override
	{
		return FString::Printf(TEXT("%.2f (%.2f/%.2f)"), RangeValue.GetCurrentValue(),
			RangeValue.MinValue, RangeValue.MaxValue);
	}
	UBOOL SupportsProperty(UProperty* Property) override;
	void PublishValue(USequenceOp* Op, UProperty* Property, FSeqVarLink& VarLink) override;
	void PopulateValue(USequenceOp* Op, UProperty* Property, FSeqVarLink& VarLink) override;

	DECLARE_BASE_CLASS(USeqVar_UIRange, USequenceVariable, 0, CASTCLASS_None, Engine)
	DECLARE_SERIALIZER_AND_DTOR(USeqVar_UIRange)
	enum { IsIntrinsic = 0 };
	static void InternalConstructor(void* Mem) { new (static_cast<EInternal*>(Mem)) USeqVar_UIRange; }
};

IMPLEMENT_CLASS(USeqVar_Name);
IMPLEMENT_CLASS(USeqVar_UIRange);

IMPLEMENT_CLASS(USeqVar_RandomFloat);
IMPLEMENT_CLASS(USeqVar_RandomInt);

#if _WINDOWS && !PLATFORM_64BITS
static_assert(sizeof(USequenceVariable) == 0x8c);
static_assert(sizeof(USeqVar_Name) == 0x94);
static_assert(sizeof(USeqVar_UIRange) == 0xa0);
static_assert(offsetof(USeqVar_Name, NameValue) == 0x8c);
static_assert(offsetof(USeqVar_UIRange, RangeValue) == 0x8c);
static_assert(sizeof(USeqVar_Bool) == 0x90);
static_assert(sizeof(USeqVar_Int) == 0x90);
static_assert(sizeof(USeqVar_Float) == 0x90);
static_assert(sizeof(USeqVar_String) == 0x98);
static_assert(sizeof(USeqVar_Vector) == 0x98);
static_assert(offsetof(USeqVar_Vector, VectValue) == 0x8c);
static_assert(sizeof(USeqVar_Union) == 0xb4);
#endif

IMPLEMENT_CLASS(USequenceVariable);
IMPLEMENT_CLASS(USeqVar_Union);
IMPLEMENT_CLASS(USeqVar_Bool);
IMPLEMENT_CLASS(USeqVar_Int);
IMPLEMENT_CLASS(USeqVar_Float);
IMPLEMENT_CLASS(USeqVar_String);
IMPLEMENT_CLASS(USeqVar_Vector);

namespace UE3::RetailEngine
{
UClass* StaticClassSeqVar_External()
{
	return USeqVar_External::StaticClass();
}

UClass* StaticClassSeqVar_Name()
{
	return USeqVar_Name::StaticClass();
}

UClass* StaticClassSeqVar_UIRange()
{
	return USeqVar_UIRange::StaticClass();
}

UClass* StaticClassSeqVar_Named()
{
	return USeqVar_Named::StaticClass();
}

UClass* StaticClassSequenceVariable()
{
	return USequenceVariable::StaticClass();
}

UClass* StaticClassSeqVar_Union()
{
	return USeqVar_Union::StaticClass();
}

UClass* StaticClassSeqVar_Bool()
{
	return USeqVar_Bool::StaticClass();
}

UClass* StaticClassSeqVar_Int()
{
	return USeqVar_Int::StaticClass();
}

UClass* StaticClassSeqVar_Float()
{
	return USeqVar_Float::StaticClass();
}

UClass* StaticClassSeqVar_String()
{
	return USeqVar_String::StaticClass();
}

UClass* StaticClassSeqVar_Vector()
{
	return USeqVar_Vector::StaticClass();
}
}

UBOOL FSeqVarLink::SupportsVariableType(UClass* SequenceVariableClass, UBOOL bRequireExactClass) const
{
	if (ExpectedType == NULL || !ExpectedType->IsChildOf(USequenceVariable::StaticClass()))
	{
		return FALSE;
	}
	if (SequenceVariableClass == ExpectedType ||
		(!bRequireExactClass && SequenceVariableClass->IsChildOf(ExpectedType)))
	{
		return TRUE;
	}
	if (SequenceVariableClass == USeqVar_Union::StaticClass())
	{
		const USeqVar_Union* Defaults = USeqVar_Union::StaticClass()->GetDefaultObject<USeqVar_Union>();
		for (INT Index = 0; Index < Defaults->SupportedVariableClasses.Num(); ++Index)
		{
			UClass* SupportedType = Defaults->SupportedVariableClasses(Index);
			if (ExpectedType == SupportedType || (!bRequireExactClass && ExpectedType->IsChildOf(SupportedType)))
			{
				return TRUE;
			}
		}
	}
	return FALSE;
}

void USequenceVariable::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	if (PropertyChangedEvent.Property != NULL &&
		PropertyChangedEvent.Property->GetFName() == FName(TEXT("VarName")))
	{
		ParentSequence->UpdateNamedVarStatus();
		USequence* Root = ParentSequence;
		while (Root->ParentSequence != NULL)
		{
			Root = Root->ParentSequence;
		}
		Root->UpdateInterpActionConnectors();
	}
	Super::PostEditChangeProperty(PropertyChangedEvent);
}

UClass* USeqVar_Union::GetSupportedClass(UClass* ExpectedType) const
{
	if (ExpectedType != NULL)
	{
		for (INT Index = 0; Index < SupportedVariableClasses.Num(); ++Index)
		{
			UClass* Candidate = SupportedVariableClasses(Index);
			if (Candidate != NULL && ExpectedType->IsChildOf(Candidate))
			{
				return Candidate;
			}
		}
	}
	return NULL;
}

void USeqVar_Union::PublishValue(USequenceOp* Op, UProperty* Property, FSeqVarLink& VarLink)
{
	if (Op != NULL && Property != NULL)
	{
		if (UClass* Supported = GetSupportedClass(VarLink.ExpectedType))
		{
			Supported->GetDefaultObject<USequenceVariable>()->PublishValue(Op, Property, VarLink);
		}
	}
}

void USeqVar_Union::PopulateValue(USequenceOp* Op, UProperty* Property, FSeqVarLink& VarLink)
{
	if (Op != NULL && Property != NULL)
	{
		if (UClass* Supported = GetSupportedClass(VarLink.ExpectedType))
		{
			Supported->GetDefaultObject<USequenceVariable>()->PopulateValue(Op, Property, VarLink);
		}
	}
}

void USeqVar_Union::PostPopulateValue(USequenceOp* Op, FSeqVarLink& VarLink)
{
	if (Op == NULL || VarLink.ExpectedType == NULL)
	{
		return;
	}

	UClass* Supported = GetSupportedClass(VarLink.ExpectedType);
	if (Supported == USeqVar_Bool::StaticClass())
	{
		IntValue = BoolValue;
		FloatValue = static_cast<FLOAT>(BoolValue);
		StringValue = BoolValue != 0 ? GTrue : GFalse;
	}
	else if (Supported == USeqVar_Int::StaticClass())
	{
		FloatValue = static_cast<FLOAT>(IntValue);
		BoolValue = IntValue != 0;
		StringValue = appItoa(IntValue);
	}
	else if (Supported == USeqVar_Object::StaticClass())
	{
		IntValue = 0;
		FloatValue = 0.f;
		BoolValue = ObjectValue != NULL;
		StringValue = ObjectValue != NULL ? ObjectValue->GetPathName() : FString(TEXT("None"));
		return;
	}
	else if (Supported == USeqVar_String::StaticClass())
	{
		if (StringValue == TEXT("0") || StringValue == GFalse || StringValue == TEXT("No"))
		{
			BoolValue = 0;
			IntValue = 0;
			FloatValue = 0.f;
		}
		else if (StringValue == TEXT("1") || StringValue == GTrue || StringValue == TEXT("Yes"))
		{
			BoolValue = 1;
			IntValue = 1;
			FloatValue = 0.f;
		}
		else
		{
			if (StringValue.Len() == 0)
			{
				BoolValue = 0;
			}
			else
			{
				BoolValue = 1;
			}
			IntValue = appAtoi(*StringValue);
			FloatValue = appAtof(*StringValue);
			if (StringValue.Len() != 0)
			{
				ObjectValue = FindObject<UObject>(ANY_PACKAGE, *StringValue);
				return;
			}
		}
	}
	else if (Supported == USeqVar_Float::StaticClass())
	{
		BoolValue = FloatValue != 0.f;
		IntValue = appTrunc(FloatValue);
		StringValue = FString::Printf(TEXT("%f"), FloatValue);
	}
	else
	{
		return;
	}
	ObjectValue = NULL;
}

FString USeqVar_Union::GetValueStr()
{
	if (ObjectValue != NULL)
	{
		return ObjectValue->GetPathName();
	}
	if (StringValue.Len() != 0)
	{
		return StringValue;
	}
	if (IntValue != 0)
	{
		return appItoa(IntValue);
	}
	if (FloatValue != 0.f)
	{
		return FString::Printf(TEXT("%2.3f"), FloatValue);
	}
	return BoolValue != 0 ? FString(GTrue) : FString();
}

namespace
{
template <class T, T* (USequenceVariable::*GetRef)()>
void CollectVariables(const USequenceOp& Op, TArray<T*>& Values, const TCHAR* Description, UClass* VariableClass,
	UBOOL bRequireExactClass = FALSE)
{
	for (INT Index = 0; Index < Op.VariableLinks.Num(); ++Index)
	{
		const FSeqVarLink& Link = Op.VariableLinks(Index);
		if (!Link.SupportsVariableType(VariableClass, bRequireExactClass) || (Description != NULL && Link.LinkDesc != Description))
		{
			continue;
		}

		for (INT LinkedIndex = 0; LinkedIndex < Link.LinkedVariables.Num(); ++LinkedIndex)
		{
			if (USequenceVariable* Variable = Link.LinkedVariables(LinkedIndex))
			{
				if (T* Value = (Variable->*GetRef)())
				{
					Values.AddItem(Value);
				}
			}
		}
	}
}

template <class T, class TProperty, class TAccumulator>
void PublishNumber(USequenceOp* Op, UProperty* Property, FSeqVarLink& VarLink,
	void (USequenceOp::*Collect)(TArray<T*>&, const TCHAR*) const)
{
	if (Op == NULL || Property == NULL)
	{
		return;
	}

	TArray<T*> Values;
	(Op->*Collect)(Values, *VarLink.LinkDesc);
	BYTE* Storage = reinterpret_cast<BYTE*>(Op) + Property->Offset;
	if (Cast<TProperty>(Property) != NULL)
	{
		TAccumulator Sum = 0;
		for (INT Index = 0; Index < Values.Num(); ++Index)
		{
			Sum += static_cast<TAccumulator>(*Values(Index));
		}
		*reinterpret_cast<T*>(Storage) = static_cast<T>(Sum);
	}
	else if (UArrayProperty* ArrayProperty = Cast<UArrayProperty>(Property))
	{
		if (TProperty* Inner = Cast<TProperty>(ArrayProperty->Inner))
		{
			FScriptArray& Array = *reinterpret_cast<FScriptArray*>(Storage);
			const INT ElementSize = Inner->ElementSize;
			Array.Empty(Values.Num(), ElementSize);
			Array.AddZeroed(Values.Num(), ElementSize);
			for (INT Index = 0; Index < Values.Num(); ++Index)
			{
				*reinterpret_cast<T*>(static_cast<BYTE*>(Array.GetData()) + Index * ElementSize) = *Values(Index);
			}
		}
	}
}

template <class T, class TProperty>
void PopulateNumber(USequenceOp* Op, UProperty* Property, FSeqVarLink& VarLink,
	void (USequenceOp::*Collect)(TArray<T*>&, const TCHAR*) const)
{
	if (Op == NULL || Property == NULL)
	{
		return;
	}

	TArray<T*> Values;
	(Op->*Collect)(Values, *VarLink.LinkDesc);
	const BYTE* Storage = reinterpret_cast<const BYTE*>(Op) + Property->Offset;
	if (Cast<TProperty>(Property) != NULL)
	{
		const T Value = *reinterpret_cast<const T*>(Storage);
		for (INT Index = 0; Index < Values.Num(); ++Index)
		{
			*Values(Index) = Value;
		}
	}
	else if (UArrayProperty* ArrayProperty = Cast<UArrayProperty>(Property))
	{
		if (TProperty* Inner = Cast<TProperty>(ArrayProperty->Inner))
		{
			const FScriptArray& Array = *reinterpret_cast<const FScriptArray*>(Storage);
			const INT ElementSize = Inner->ElementSize;
			for (INT Index = 0; Index < Values.Num() && Index < Array.Num(); ++Index)
			{
				*Values(Index) = *reinterpret_cast<const T*>(static_cast<const BYTE*>(Array.GetData()) + Index * ElementSize);
			}
		}
	}
}
}

void USequenceOp::GetBoolVars(TArray<UBOOL*>& Values, const TCHAR* Description) const
{
	CollectVariables<UBOOL, &USequenceVariable::GetBoolRef>(*this, Values, Description, USeqVar_Bool::StaticClass());
}

void USequenceOp::GetIntVars(TArray<INT*>& Values, const TCHAR* Description) const
{
	CollectVariables<INT, &USequenceVariable::GetIntRef>(*this, Values, Description, USeqVar_Int::StaticClass());
}

void USequenceOp::GetFloatVars(TArray<FLOAT*>& Values, const TCHAR* Description) const
{
	CollectVariables<FLOAT, &USequenceVariable::GetFloatRef>(*this, Values, Description, USeqVar_Float::StaticClass());
}

void USequenceOp::GetVectorVars(TArray<FVector*>& Values, const TCHAR* Description) const
{
	CollectVariables<FVector, &USequenceVariable::GetVectorRef>(
		*this, Values, Description, USeqVar_Vector::StaticClass(), TRUE);
}

void USequenceOp::GetStringVars(TArray<FString*>& Values, const TCHAR* Description) const
{
	CollectVariables<FString, &USequenceVariable::GetStringRef>(*this, Values, Description, USeqVar_String::StaticClass());
}

void USequenceOp::GetNameVars(TArray<FName*>& OutNames, const TCHAR* Description) const
{
    CollectVariables<FName, &USequenceVariable::GetNameRef>(
        *this, OutNames, Description, USeqVar_Name::StaticClass(), TRUE);
}

UBOOL USeqVar_Vector::SupportsProperty(UProperty* Property)
{
	if (UArrayProperty* Array = Cast<UArrayProperty>(Property))
	{
		Property = Array->Inner;
	}
	const UStructProperty* Struct = Cast<UStructProperty>(Property);
	return Struct != NULL && Struct->Struct->GetFName() == NAME_Vector;
}

void USeqVar_Bool::PublishValue(USequenceOp* Op, UProperty* Property, FSeqVarLink& VarLink)
{
	if (Op == NULL || Property == NULL)
	{
		return;
	}

	TArray<UBOOL*> Values;
	Op->GetBoolVars(Values, *VarLink.LinkDesc);
	UBOOL bValue = TRUE;
	for (INT Index = 0; Index < Values.Num() && bValue; ++Index)
	{
		bValue = *Values(Index) != 0;
	}
	if (UBoolProperty* Boolean = Cast<UBoolProperty>(Property))
	{
		BITFIELD& Storage = *reinterpret_cast<BITFIELD*>(reinterpret_cast<BYTE*>(Op) + Boolean->Offset);
		Storage = bValue ? Storage | Boolean->BitMask : Storage & ~Boolean->BitMask;
	}
}

void USeqVar_Bool::PopulateValue(USequenceOp* Op, UProperty* Property, FSeqVarLink& VarLink)
{
	if (Op == NULL || Property == NULL)
	{
		return;
	}

	TArray<UBOOL*> Values;
	Op->GetBoolVars(Values, *VarLink.LinkDesc);
	if (UBoolProperty* Boolean = Cast<UBoolProperty>(Property))
	{
		const BITFIELD Storage = *reinterpret_cast<const BITFIELD*>(reinterpret_cast<BYTE*>(Op) + Boolean->Offset);
		const UBOOL bValue = (Storage & Boolean->BitMask) != 0;
		for (INT Index = 0; Index < Values.Num(); ++Index)
		{
			*Values(Index) = bValue;
		}
	}
}

void USeqVar_Int::PublishValue(USequenceOp* Op, UProperty* Property, FSeqVarLink& VarLink)
{
	PublishNumber<INT, UIntProperty, UINT>(Op, Property, VarLink, &USequenceOp::GetIntVars);
}

void USeqVar_Int::PopulateValue(USequenceOp* Op, UProperty* Property, FSeqVarLink& VarLink)
{
	PopulateNumber<INT, UIntProperty>(Op, Property, VarLink, &USequenceOp::GetIntVars);
}

void USeqVar_Float::PublishValue(USequenceOp* Op, UProperty* Property, FSeqVarLink& VarLink)
{
	PublishNumber<FLOAT, UFloatProperty, FLOAT>(Op, Property, VarLink, &USequenceOp::GetFloatVars);
}

void USeqVar_Float::PopulateValue(USequenceOp* Op, UProperty* Property, FSeqVarLink& VarLink)
{
	PopulateNumber<FLOAT, UFloatProperty>(Op, Property, VarLink, &USequenceOp::GetFloatVars);
}

void USeqVar_String::PublishValue(USequenceOp* Op, UProperty* Property, FSeqVarLink& VarLink)
{
	if (Op == NULL || Property == NULL)
	{
		return;
	}

	TArray<FString*> Values;
	Op->GetStringVars(Values, *VarLink.LinkDesc);
	FString Value;
	for (INT Index = 0; Index < Values.Num(); ++Index)
	{
		Value += *Values(Index);
	}
	if (UStrProperty* String = Cast<UStrProperty>(Property))
	{
		*reinterpret_cast<FString*>(reinterpret_cast<BYTE*>(Op) + String->Offset) = Value;
	}
}

void USeqVar_String::PopulateValue(USequenceOp* Op, UProperty* Property, FSeqVarLink& VarLink)
{
	if (Op == NULL || Property == NULL)
	{
		return;
	}

	TArray<FString*> Values;
	Op->GetStringVars(Values, *VarLink.LinkDesc);
	if (UStrProperty* String = Cast<UStrProperty>(Property))
	{
		const FString Value = *reinterpret_cast<const FString*>(reinterpret_cast<const BYTE*>(Op) + String->Offset);
		for (INT Index = 0; Index < Values.Num(); ++Index)
		{
			*Values(Index) = Value;
		}
	}
}

UBOOL USeqVar_Name::SupportsProperty(UProperty* Property)
{
	return Cast<UNameProperty>(Property) != NULL;
}

void USeqVar_Name::PublishValue(USequenceOp* Op, UProperty* Property, FSeqVarLink& VarLink)
{
	if (!Op || !SupportsProperty(Property))
		return;

	TArray<FName*> Values;
	Op->GetNameVars(Values, *VarLink.LinkDesc);
	const FName Name = Values.Num() ? *Values.Last() : NAME_None;
	*reinterpret_cast<FName*>(reinterpret_cast<BYTE*>(Op) + Property->Offset) = Name;
}

void USeqVar_Name::PopulateValue(USequenceOp* Op, UProperty* Property, FSeqVarLink& VarLink)
{
	if (!Op || !SupportsProperty(Property))
		return;

	TArray<FName*> Values;
	Op->GetNameVars(Values, *VarLink.LinkDesc);
	const FName& Name = *reinterpret_cast<const FName*>(reinterpret_cast<const BYTE*>(Op) + Property->Offset);
	for (INT Index = 0; Index < Values.Num(); ++Index)
	{
		*Values(Index) = Name;
	}
}

UBOOL USeqVar_UIRange::SupportsProperty(UProperty* Property)
{
	if (UArrayProperty* Array = Cast<UArrayProperty>(Property))
		Property = Array->Inner;

	const UStructProperty* RangeProperty = Cast<UStructProperty>(Property);
	if (!RangeProperty || !RangeProperty->Struct)
		return FALSE;

	UScriptStruct* RangeStruct = FindObject<UScriptStruct>(UUIRoot::StaticClass(), TEXT("UIRangeData"));
	return RangeStruct && RangeProperty->Struct->IsChildOf(RangeStruct);
}

void USeqVar_UIRange::PublishValue(USequenceOp* Op, UProperty* Property, FSeqVarLink& VarLink)
{
	if (!Op || !SupportsProperty(Property))
		return;

	TArray<FUIRangeData*> Values;
	CollectVariables<FUIRangeData, &USequenceVariable::GetUIRangeRef>(*Op, Values,
		VarLink.LinkDesc.Len() ? *VarLink.LinkDesc : NULL, StaticClass());

	BYTE* Storage = reinterpret_cast<BYTE*>(Op) + Property->Offset;
	INT Stride = Property->ElementSize;
	INT Count = Min(Property->ArrayDim, Values.Num());
	if (const UArrayProperty* ArrayProperty = Cast<UArrayProperty>(Property))
	{
		FScriptArray& Array = *reinterpret_cast<FScriptArray*>(Storage);
		Stride = ArrayProperty->Inner->ElementSize;
		Count = Values.Num();
		Array.Empty(Count, Stride);
		Array.AddZeroed(Count, Stride);
		Storage = static_cast<BYTE*>(Array.GetData());
	}

	for (INT Index = 0; Index < Count; ++Index)
		*reinterpret_cast<FUIRangeData*>(Storage + Index * Stride) = *Values(Index);
}

void USeqVar_UIRange::PopulateValue(USequenceOp* Op, UProperty* Property, FSeqVarLink& VarLink)
{
	if (!Op || !SupportsProperty(Property))
		return;

	TArray<FUIRangeData*> Values;
	CollectVariables<FUIRangeData, &USequenceVariable::GetUIRangeRef>(*Op, Values,
		VarLink.LinkDesc.Len() ? *VarLink.LinkDesc : NULL, StaticClass());

	const BYTE* Storage = reinterpret_cast<const BYTE*>(Op) + Property->Offset;
	if (const UArrayProperty* ArrayProperty = Cast<UArrayProperty>(Property))
	{
		const FScriptArray& Array = *reinterpret_cast<const FScriptArray*>(Storage);
		const BYTE* Data = static_cast<const BYTE*>(Array.GetData());
		for (INT Index = 0; Index < Min(Array.Num(), Values.Num()); ++Index)
			*Values(Index) = *reinterpret_cast<const FUIRangeData*>(Data + Index * ArrayProperty->Inner->ElementSize);
	}
	else
	{
		for (INT Index = 0; Index < Values.Num(); ++Index)
		{
			const INT ElementIndex = Index < Property->ArrayDim ? Index : 0;
			*Values(Index) = *reinterpret_cast<const FUIRangeData*>(Storage + ElementIndex * Property->ElementSize);
		}
	}
}

#include "UnSequenceNamedVariables.inl"

#endif
