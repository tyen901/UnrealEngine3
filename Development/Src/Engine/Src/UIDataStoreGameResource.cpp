/*=============================================================================
    Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineUserInterfaceClasses.h"
#include "EngineUIPrivateClasses.h"

#if UE3_RETAIL_TD

#include "UIDataStoreGameResource.inl"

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

#endif
