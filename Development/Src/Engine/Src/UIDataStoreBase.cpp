/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineUserInterfaceClasses.h"
#include "EngineUIPrivateClasses.h"

IMPLEMENT_CLASS(UUIDataProvider)
IMPLEMENT_CLASS(UUIDataStore)

void UUIDataStore::InitializeDataStore()
{
}

void UUIDataStore::OnRegister(ULocalPlayer* PlayerOwner)
{
	eventRegistered(PlayerOwner);
}

void UUIDataStore::OnUnregister(ULocalPlayer* PlayerOwner)
{
	eventUnregistered(PlayerOwner);
}

#if UE3_RETAIL_TD
#include "UnCoreNative.h"

UBOOL UUIDataProvider::GetFieldValueFromScript(const FString& FieldName, FUIProviderFieldValue& FieldValue, INT ArrayIndex)
{
	return GetFieldValue(FieldName, FieldValue, ArrayIndex);
}

namespace
{
struct FScriptFieldValueParameters
{
	FString FieldName;
	FUIProviderScriptFieldValue FieldValue;
	INT ArrayIndex;
	UBOOL ReturnValue;
};
static_assert(sizeof(FScriptFieldValueParameters) == 0x50);
}

UBOOL UUIDataProvider::GetFieldValue(const FString& FieldName, FUIProviderFieldValue& FieldValue, INT ArrayIndex)
{
	static const FName FunctionName(TEXT("GetFieldValue"));
	FScriptFieldValueParameters Params{FieldName, FieldValue, ArrayIndex, FALSE};
	ProcessEvent(FindFunctionChecked(FunctionName), &Params);
	static_cast<FUIProviderScriptFieldValue&>(FieldValue) = Params.FieldValue;
	return Params.ReturnValue;
}

UBOOL UUIDataProvider::SetFieldValue(const FString& FieldName, const FUIProviderFieldValue& FieldValue, INT ArrayIndex)
{
	static const FName FunctionName(TEXT("SetFieldValue"));
	FScriptFieldValueParameters Params{FieldName, FieldValue, ArrayIndex, FALSE};
	ProcessEvent(FindFunctionChecked(FunctionName), &Params);
	return Params.ReturnValue;
}

void UUIDataProvider::GetSupportedDataFields(TArray<FUIDataProviderField>& OutFields)
{
	static const FName FunctionName(TEXT("GetSupportedScriptFields"));
	TArray<FUIDataProviderField> Params = OutFields;
	ProcessEvent(FindFunctionChecked(FunctionName), &Params);
	OutFields = Params;
}

UUIDataProvider* UUIDataProvider::GetDefaultDataProvider()
{
	return this;
}

UBOOL UUIDataProvider::ParseNextDataTag(FString& FieldReference, FString& OutTag)
{
	INT Separator = FieldReference.InStr(TEXT(":"));
	if (Separator == INDEX_NONE)
	{
		Separator = FieldReference.InStr(TEXT("."));
	}
	if (Separator == INDEX_NONE)
	{
		OutTag = FieldReference;
		FieldReference.Empty();
		return FALSE;
	}

	OutTag = FieldReference.Left(Separator);
	FieldReference = FieldReference.Mid(Separator + 1);
	return TRUE;
}

DECLARE_FUNCTION(UUIDataProvider::execGetFieldValueFromScript)
{
	P_GET_STR(FieldName);
	P_GET_STRUCT_REF(FUIProviderFieldValue,FieldValue);
	P_GET_INT_OPTX(ArrayIndex,INDEX_NONE);
	P_FINISH;
	*(UBOOL*)Result = GetFieldValueFromScript(FieldName, FieldValue, ArrayIndex);
}

TScriptInterface<IUIListElementProvider> UUIDataStore::ResolveListElementProvider(const FString&)
{
	return TScriptInterface<IUIListElementProvider>();
}

void UUIDataStore::OnCommit()
{
}

DECLARE_FUNCTION(UUIDataStore::execOnCommit)
{
	P_FINISH;
	OnCommit();
}

namespace
{
const Native* FindUIDataProviderNative(const TCHAR* Name)
{
	static const Native Function = static_cast<Native>(&UUIDataProvider::execGetFieldValueFromScript);
	return appStrcmp(Name, TEXT("intUUIDataProviderexecGetFieldValueFromScript")) == 0 ? &Function : NULL;
}

const Native* FindUIDataStoreNative(const TCHAR* Name)
{
	static const Native Function = static_cast<Native>(&UUIDataStore::execOnCommit);
	return appStrcmp(Name, TEXT("intUUIDataStoreexecOnCommit")) == 0 ? &Function : NULL;
}
}

static_assert(sizeof(FUIProviderScriptFieldValue) == 0x3c);
static_assert(sizeof(FUIProviderFieldValue) == 0x40);
static_assert(sizeof(UUIDataProvider) == 0x58);
static_assert(sizeof(UUIDataStore) == 0x78);

void InitializeRetailUIDataProviderRegistrant(INT& Lookup)
{
	UUIDataProvider::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindUIDataProviderNative);
}

void InitializeRetailUIDataStoreRegistrant(INT& Lookup)
{
	UUIDataStore::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindUIDataStoreNative);
}
#endif
