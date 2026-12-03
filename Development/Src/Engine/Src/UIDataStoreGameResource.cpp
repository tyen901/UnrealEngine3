/*=============================================================================
    Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "FConfigCacheIni.h"
#include "EngineUserInterfaceClasses.h"
#include "EngineUIPrivateClasses.h"

#if UE3_RETAIL_TD

static_assert(sizeof(FGameResourceDataProvider) == 0x18);
static_assert(offsetof(FGameResourceDataProvider, ProviderClass) == 0x14);
static_assert(sizeof(UUIDataStore_GameResource) == 0xc4);
static_assert(offsetof(UUIDataStore_GameResource, ElementProviderTypes) == 0x7c);
static_assert(offsetof(UUIDataStore_GameResource, ListElementProviders) == 0x88);

IMPLEMENT_CLASS(UUIDataStore_GameResource)

#include "UIDataStoreGameResource.inl"

namespace UE3::RetailEngine
{
UClass* StaticClassUIDataStore_GameResource()
{
	return UUIDataStore_GameResource::StaticClass();
}
}

TScriptInterface<IUIListElementProvider> UUIDataStore_GameResource::ResolveListElementProvider(const FString& PropertyName)
{
	const INT IndexSeparator = PropertyName.InStr(TEXT(";"));
	const FName FieldTag(*(IndexSeparator == INDEX_NONE ? PropertyName : PropertyName.Left(IndexSeparator)));
	TArray<FUIDataProviderField> Fields;
	GetSupportedDataFields(Fields);
	for (INT Index = 0; Index < Fields.Num(); ++Index)
	{
		if (Fields(Index).FieldTag == FieldTag)
			return TScriptInterface<IUIListElementProvider>(this);
	}
	if (IUIListElementCellProvider* Cells = InterfaceCast<IUIListElementCellProvider>(this))
	{
		TMap<FName, FString> Tags;
		Cells->GetElementCellTags(NAME_None, Tags);
		if (Tags.Find(FieldTag))
			return TScriptInterface<IUIListElementProvider>(this);
	}
	return TScriptInterface<IUIListElementProvider>();
}

void UUIDataStore_GameResource::GetSupportedDataFields(TArray<FUIDataProviderField>& OutFields)
{
	OutFields.Empty();
	for (INT Index = 0; Index < ElementProviderTypes.Num(); ++Index)
	{
		const FName Tag = ElementProviderTypes(Index).ProviderTag;
		TArray<UUIResourceDataProvider*> Providers;
		ListElementProviders.MultiFind(Tag, Providers);
		FUIDataProviderField& Field = *new (OutFields) FUIDataProviderField;
		Field.FieldTag = Tag;
		Field.FieldType = DATATYPE_ProviderCollection;
		for (INT ProviderIndex = 0; ProviderIndex < Providers.Num(); ++ProviderIndex)
			Field.FieldProviders.AddItem(Providers(ProviderIndex));
	}
	Super::GetSupportedDataFields(OutFields);
}

TArray<FName> UUIDataStore_GameResource::GetElementProviderTags()
{
	TArray<FName> Tags;
	for (INT Index = 0; Index < ElementProviderTypes.Num(); ++Index)
		Tags.AddItem(ElementProviderTypes(Index).ProviderTag);
	return Tags;
}

INT UUIDataStore_GameResource::GetElementCount(FName FieldName)
{
	TArray<UUIResourceDataProvider*> Providers;
	ListElementProviders.MultiFind(FieldName, Providers);
	return Providers.Num();
}

UBOOL UUIDataStore_GameResource::GetListElements(FName FieldName, TArray<INT>& OutElements)
{
	TArray<UUIResourceDataProvider*> Providers;
	if (!GetResourceProviders(FieldName, Providers))
		return FALSE;

	OutElements.Empty();
	for (INT Index = 0; Index < Providers.Num(); ++Index)
		OutElements.AddItem(Index);
	return TRUE;
}

UBOOL UUIDataStore_GameResource::IsElementEnabled(FName FieldName, INT ListIndex)
{
	TArray<UUIResourceDataProvider*> Providers;
	ListElementProviders.MultiFind(FieldName, Providers);
	if (!Providers.IsValidIndex(ListIndex))
		return FALSE;

	UUIResourceDataProvider* Provider = Providers(ListIndex);
	UBOOL bDisabled = FALSE;
	Provider->ProcessEvent(Provider->FindFunctionChecked(ENGINE_IsProviderDisabled), &bDisabled);
	return !bDisabled;
}

TScriptInterface<IUIListElementCellProvider> UUIDataStore_GameResource::GetElementCellSchemaProvider(FName FieldName)
{
	const INT ProviderTypeIndex = FindProviderTypeIndex(FieldName);
	if (ProviderTypeIndex != INDEX_NONE)
	{
		UClass* ProviderClass = ElementProviderTypes(ProviderTypeIndex).ProviderClass;
		if (ProviderClass)
			return ScriptInterfaceCast<IUIListElementCellProvider>(ProviderClass->GetDefaultObject(FALSE));
	}
	return TScriptInterface<IUIListElementCellProvider>();
}

TScriptInterface<IUIListElementCellProvider> UUIDataStore_GameResource::GetElementCellValueProvider(FName FieldName, INT ListIndex)
{
	TArray<UUIResourceDataProvider*> Providers;
	ListElementProviders.MultiFind(FieldName, Providers);
	if (Providers.IsValidIndex(ListIndex))
		return ScriptInterfaceCast<IUIListElementCellProvider>(Providers(ListIndex));
	return TScriptInterface<IUIListElementCellProvider>();
}

void UUIDataStore_GameResource::LoadDependentClasses()
{
	for (INT Index = ElementProviderTypes.Num() - 1; Index >= 0; --Index)
	{
		FGameResourceDataProvider& Type = ElementProviderTypes(Index);
		if (Type.ProviderClassName.Len())
		{
			Type.ProviderClass = LoadClass<UUIResourceDataProvider>(NULL, *Type.ProviderClassName, NULL, LOAD_None, NULL);
			if (Type.ProviderClass == NULL)
				ElementProviderTypes.Remove(Index);
		}
	}
}

void UUIDataStore_GameResource::InitializeDataStore()
{
	InitializeListElementProviders();
}

void UUIDataStore_GameResource::InitializeListElementProviders()
{
	ListElementProviders.Empty();
	for (INT Index = 0; Index < ElementProviderTypes.Num(); ++Index)
	{
		const FGameResourceDataProvider& Type = ElementProviderTypes(Index);
		UClass* ProviderClass = Type.ProviderClass;
		TArray<FString> Sections;
		if (!GConfig->GetPerObjectConfigSections(*ProviderClass->GetConfigName(), ProviderClass->GetName(), Sections))
			continue;

		for (INT SectionIndex = 0; SectionIndex < Sections.Num(); ++SectionIndex)
		{
			const FString& Section = Sections(SectionIndex);
			const FName Name(*Section.Left(Section.InStr(TEXT(" "))));
			if (Name == NAME_None)
				continue;

			UUIResourceDataProvider* Provider = Cast<UUIResourceDataProvider>(
				StaticFindObject(ProviderClass, ANY_PACKAGE, *Name.ToString(), TRUE));
			if (Provider == NULL)
				Provider = ConstructObject<UUIResourceDataProvider>(ProviderClass, this, Name);
			if (Provider != NULL)
				ListElementProviders.Add(Type.ProviderTag, Provider);
		}
	}
}

void UUIDataStore_GameResource::AddReferencedObjects(TArray<UObject*>& ObjectArray)
{
	for (TMultiMap<FName, UUIResourceDataProvider*>::TIterator It(ListElementProviders); It; ++It)
	{
		if (UUIResourceDataProvider* Provider = It.Value())
			AddReferencedObject(ObjectArray, Provider);
	}
}

void UUIDataStore_GameResource::Serialize(FArchive& Ar)
{
	Super::Serialize(Ar);
	if (!Ar.IsPersistent())
	{
		for (TMultiMap<FName, UUIResourceDataProvider*>::TIterator It(ListElementProviders); It; ++It)
		{
			UUIResourceDataProvider* Provider = It.Value();
			Ar << Provider;
		}
	}
}

void UUIDataStore_GameResource::PostReloadConfig(UProperty* PropertyThatWasLoaded)
{
	if (!HasAnyFlags(RF_ClassDefaultObject) &&
		(PropertyThatWasLoaded == NULL || PropertyThatWasLoaded->GetFName() == FName(TEXT("ElementProviderTypes"))))
	{
		LoadDependentClasses();
		InitializeListElementProviders();
		eventRefreshSubscribers();
	}
}

#endif
