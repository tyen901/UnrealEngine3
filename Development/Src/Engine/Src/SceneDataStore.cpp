#include "EnginePrivate.h"
#include "SceneDataStore.h"
#include "UIDynamicFieldProvider.h"
#include "UIScene.h"

#if UE3_RETAIL_TD
static_assert(sizeof(USceneDataStore) == 0x88);
static_assert(offsetof(USceneDataStore, OwnerScene) == 0x80);
static_assert(offsetof(USceneDataStore, SceneDataProvider) == 0x84);

IMPLEMENT_CLASS(USceneDataStore)

namespace
{
const TCHAR* const ContextMenuItems = TEXT("ContextMenuItems");
}

void USceneDataStore::InitializeDataStore()
{
	if (!SceneDataProvider)
	{
		SceneDataProvider = ConstructObject<UUIDynamicFieldProvider>(UUIDynamicFieldProvider::StaticClass(), this);
	}
	SceneDataProvider->InitializeRuntimeFields();
}

UBOOL USceneDataStore::GetFieldValue(const FString& FieldName, FUIProviderFieldValue& FieldValue, INT ArrayIndex)
{
	return SceneDataProvider && SceneDataProvider->GetFieldValue(FieldName, FieldValue, ArrayIndex);
}

UBOOL USceneDataStore::SetFieldValue(const FString& FieldName, const FUIProviderFieldValue& FieldValue, INT ArrayIndex)
{
	return SceneDataProvider && SceneDataProvider->SetFieldValue(FieldName, FieldValue, ArrayIndex);
}

void USceneDataStore::GetSupportedDataFields(TArray<FUIDataProviderField>& OutFields)
{
	OutFields.Empty();
	if (UUIScene* ParentScene = OwnerScene->GetParentScene(TRUE))
	{
		if (USceneDataStore* ParentStore = ParentScene->GetSceneDataStore())
		{
			FUIDataProviderField Field{FName(TEXT("ParentScene")), DATATYPE_Provider, {}};
			Field.FieldProviders.AddItem(ParentStore);
			OutFields.AddItem(Field);
		}
	}
	if (SceneDataProvider)
	{
		SceneDataProvider->GetSupportedDataFields(OutFields);
	}
}

UUIDataProvider* USceneDataStore::GetDefaultDataProvider()
{
	return SceneDataProvider ? static_cast<UUIDataProvider*>(SceneDataProvider) : this;
}

TScriptInterface<IUIListElementProvider> USceneDataStore::ResolveListElementProvider(const FString&)
{
	return TScriptInterface<IUIListElementProvider>(this);
}

TArray<FName> USceneDataStore::GetElementProviderTags()
{
	TArray<FName> Tags;
	Tags.AddItem(FName(ContextMenuItems));
	return Tags;
}

INT USceneDataStore::GetElementCount(FName)
{
	return 0;
}

UBOOL USceneDataStore::GetListElements(FName FieldName, TArray<INT>& OutElements)
{
	if (!SceneDataProvider)
	{
		return FALSE;
	}

	FString Remaining = FieldName.ToString();
	FString FirstTag;
	const UBOOL bHasRemaining = ParseNextDataTag(Remaining, FirstTag);
	TArray<FString> Values;
	if (SceneDataProvider->GetCollectionValueArray(FName(*(bHasRemaining ? Remaining : FirstTag)), Values, FALSE, NAME_None))
	{
		for (INT Index = 0; Index < Values.Num(); ++Index)
		{
			OutElements.AddItem(Index);
		}
	}
	return TRUE;
}

TScriptInterface<IUIListElementCellProvider> USceneDataStore::GetElementCellSchemaProvider(FName FieldName)
{
	FString Remaining = FieldName.ToString();
	FString FirstTag;
	if (ParseNextDataTag(Remaining, FirstTag) &&
		(appStricmp(*FirstTag, ContextMenuItems) == 0 || appStricmp(*Remaining, ContextMenuItems) == 0))
	{
		return TScriptInterface<IUIListElementCellProvider>(this);
	}
	return TScriptInterface<IUIListElementCellProvider>();
}

TScriptInterface<IUIListElementCellProvider> USceneDataStore::GetElementCellValueProvider(FName, INT)
{
	return TScriptInterface<IUIListElementCellProvider>(this);
}

void USceneDataStore::GetElementCellTags(FName, TMap<FName, FString>& OutTags)
{
	if (SceneDataProvider)
	{
		OutTags.Set(FName(ContextMenuItems), FString(ContextMenuItems));
	}
}

UBOOL USceneDataStore::GetCellFieldType(FName, const FName& CellTag, BYTE& OutFieldType)
{
	if (SceneDataProvider && CellTag == FName(ContextMenuItems))
	{
		OutFieldType = DATATYPE_Collection;
		return TRUE;
	}
	return FALSE;
}

UBOOL USceneDataStore::GetCellFieldValue(FName, const FName& CellTag, INT ListIndex,
	FUIProviderFieldValue& OutValue, INT)
{
	if (!SceneDataProvider)
	{
		return FALSE;
	}

	FString Remaining = CellTag.ToString();
	FString FirstTag;
	const UBOOL bHasRemaining = ParseNextDataTag(Remaining, FirstTag);
	const FString& FieldName = bHasRemaining ? Remaining : FirstTag;
	if (!FieldName.IsEmpty())
	{
		const FName Tag(*FieldName);
		FString Value;
		if (SceneDataProvider->GetCollectionValue(Tag, ListIndex, Value, FALSE, NAME_None))
		{
			OutValue.PropertyTag = Tag;
			OutValue.PropertyType = DATATYPE_Property;
			OutValue.StringValue = Value;
			return TRUE;
		}
	}
	return FALSE;
}

namespace UE3::RetailEngine
{
UClass* StaticClassSceneDataStore()
{
	return USceneDataStore::StaticClass();
}
}
#endif
