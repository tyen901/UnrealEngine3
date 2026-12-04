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
#include "UIString.h"
#include "UIDynamicFieldProvider.h"

IMPLEMENT_CLASS(UUIDataStore_Images)
IMPLEMENT_CLASS(UUIDataStore_Registry)

static_assert(sizeof(UUIDataStore_Registry) == 0x7c);
static_assert(offsetof(UUIDataStore_Registry, RegistryDataProvider) == 0x78);

void UUIDataStore_Registry::InitializeDataStore()
{
	if (!RegistryDataProvider)
	{
		RegistryDataProvider = ConstructObject<UUIDynamicFieldProvider>(
			UUIDynamicFieldProvider::StaticClass(), this, FName(TEXT("UIRegistryDataProvider")));
	}
	RegistryDataProvider->InitializeRuntimeFields();
}

UBOOL UUIDataStore_Registry::GetFieldValue(const FString& FieldName, FUIProviderFieldValue& FieldValue, INT ArrayIndex)
{
	return RegistryDataProvider && RegistryDataProvider->GetFieldValue(FieldName, FieldValue, ArrayIndex);
}

UBOOL UUIDataStore_Registry::SetFieldValue(const FString& FieldName, const FUIProviderFieldValue& FieldValue, INT ArrayIndex)
{
	if (!RegistryDataProvider)
	{
		return FALSE;
	}
	RegistryDataProvider->AddField(FName(*FieldName), FieldValue.PropertyType, FALSE);
	return RegistryDataProvider->SetFieldValue(FieldName, FieldValue, ArrayIndex);
}

void UUIDataStore_Registry::GetSupportedDataFields(TArray<FUIDataProviderField>& OutFields)
{
	OutFields.Empty();
	if (RegistryDataProvider)
	{
		RegistryDataProvider->GetSupportedDataFields(OutFields);
	}
	Super::GetSupportedDataFields(OutFields);
}

void UUIDataStore_Registry::OnCommit()
{
	if (RegistryDataProvider)
	{
		RegistryDataProvider->SavePersistentProviderData();
	}
}

namespace UE3::RetailEngine
{
UClass* StaticClassUIDataStore_Images()
{
	return UUIDataStore_Images::StaticClass();
}

UClass* StaticClassUIDataStore_Registry()
{
	return UUIDataStore_Registry::StaticClass();
}
}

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

UBOOL UUIDataProvider::GetDataStoreValue(const FString& FieldReference, FUIProviderFieldValue& OutValue)
{
	UUIDataProvider* Provider = NULL;
	INT ArrayIndex = INDEX_NONE;
	FString FieldName;
	return ParseDataStoreReference(FieldReference, Provider, FieldName, ArrayIndex)
		&& Provider && Provider->GetFieldValue(FieldName, OutValue, ArrayIndex);
}

UBOOL UUIDataProvider::ApplyStringStyle(const FString&, FUIStringNodeModifier&)
{
	return FALSE;
}

FString UUIDataProvider::GenerateFillerData(const FString& Field)
{
	struct FGenerateFillerDataParameters
	{
		FString DataTag;
		FString ReturnValue;
	};
	static const FName FunctionName(TEXT("GenerateFillerData"));
	FGenerateFillerDataParameters Parameters{Field, FString()};
	ProcessEvent(FindFunctionChecked(FunctionName), &Parameters);
	return Parameters.ReturnValue;
}

namespace
{
INT ConsumeDataStoreArrayIndex(FString& Tag)
{
	const INT Separator = Tag.InStr(TEXT(";"));
	if (Separator == INDEX_NONE)
	{
		return INDEX_NONE;
	}

	const INT ArrayIndex = appAtoi(*Tag + Separator + 1);
	Tag = Tag.Left(Separator);
	return ArrayIndex;
}
}

UBOOL UUIDataProvider::SetDataStoreValue(const FString& FieldReference, const FUIProviderFieldValue& Value)
{
	UUIDataProvider* Provider = NULL;
	FString FieldName;
	INT ArrayIndex = INDEX_NONE;
	return ParseDataStoreReference(FieldReference, Provider, FieldName, ArrayIndex) && Provider &&
		Provider->WriteAccessType != ACCESS_ReadOnly && Provider->SetFieldValue(FieldName, Value, ArrayIndex);
}

UBOOL UUIDataProvider::ParseDataStoreReference(const FString& FieldReference,
	UUIDataProvider*& OutProvider, FString& OutFieldName, INT& OutArrayIndex)
{
	FString Remainder = FieldReference;
	FString Tag;
	if (!ParseNextDataTag(Remainder, Tag))
	{
		if (!Tag.Len())
		{
			return FALSE;
		}
		OutProvider = GetDefaultDataProvider();
		OutArrayIndex = ConsumeDataStoreArrayIndex(Tag);
		OutFieldName = Tag;
		return TRUE;
	}

	const INT ArrayIndex = ConsumeDataStoreArrayIndex(Tag);
	const FName FieldTag(*Tag);
	TArray<FUIDataProviderField> Fields;
	GetSupportedDataFields(Fields);
	for (INT Index = 0; Index < Fields.Num(); ++Index)
	{
		const FUIDataProviderField& Field = Fields(Index);
		if (Field.FieldTag != FieldTag)
		{
			continue;
		}
		if (Field.FieldType == DATATYPE_Provider || Field.FieldType == DATATYPE_ProviderCollection)
		{
			const INT ProviderIndex = ArrayIndex == INDEX_NONE ? 0 : ArrayIndex;
			if (Field.FieldProviders.IsValidIndex(ProviderIndex))
			{
				return Field.FieldProviders(ProviderIndex)->ParseDataStoreReference(Remainder,
					OutProvider, OutFieldName, OutArrayIndex);
			}
		}
		break;
	}
	return FALSE;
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

static_assert(sizeof(UUIDataStore_Images) == 0x78);

UBOOL UUIDataStore_Images::GetDataStoreValue(const FString& FieldReference, FUIProviderFieldValue& OutValue)
{
	// Image references are object paths, not nested fields in a data provider.
	return GetFieldValue(FieldReference, OutValue, INDEX_NONE);
}

UBOOL UUIDataStore_Images::GetFieldValue(const FString& FieldName, FUIProviderFieldValue& FieldValue, INT)
{
	if (FieldName.IsEmpty())
	{
		return FALSE;
	}

	FString ImagePath;
	FString Sizing;
	if (!FieldName.Split(TEXT(";"), &ImagePath, &Sizing))
	{
		ImagePath = FieldName;
	}

	FLOAT Width = 0.f;
	FLOAT Height = 0.f;
	if (!Sizing.IsEmpty())
	{
		Parse(*FieldName, TEXT("XL="), Width);
		Parse(*FieldName, TEXT("YL="), Height);
	}

	USurface* Surface = LoadObject<USurface>(NULL, *ImagePath, NULL, LOAD_None, NULL);
	UUITexture* Image = NULL;
	if (Surface)
	{
		Image = ConstructObject<UUITexture>(UUITexture::StaticClass(), UObject::GetTransientPackage(),
			NAME_None, RF_Transient);
	}
	else
	{
		Image = FindObject<UUITexture>(ANY_PACKAGE, *ImagePath);
		Surface = Image ? Image->ImageTexture : NULL;
	}
	if (!Surface)
	{
		return FALSE;
	}

	FUIStringNode_Image* Node = new FUIStringNode_Image(ImagePath);
	Image->ImageTexture = Surface;
	Node->Image = Image;
	Node->ForcedExtent = FVector2D(Width, Height);
	Node->AtlasCoords = FTextureCoordinates(0.f, 0.f, 0.f, 0.f);

	FieldValue.PropertyTag = Surface->GetFName();
	FieldValue.PropertyType = DATATYPE_Property;
	FieldValue.ImageValue = Surface;
	FieldValue.CustomStringNode = Node;
	return TRUE;
}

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
