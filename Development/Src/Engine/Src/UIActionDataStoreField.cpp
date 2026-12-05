#include "EnginePrivate.h"

#if UE3_RETAIL_TD
#include "UIAction.h"
#include "EngineUIPrivateClasses.h"
#include "UIScreenObject.h"
#include "UIScene.h"

class UUIAction_DataStoreField : public UUIAction_DataStore
{
public:
	UUIScene* TargetScene;
	FStringNoInit DataFieldMarkupString;

	DECLARE_ABSTRACT_CLASS(UUIAction_DataStoreField, UUIAction_DataStore, 0, Engine)

protected:
	UBOOL ResolveField(UUIDataProvider*& Provider, FString& Field, UUIDataStore** Store = NULL)
	{
		if (DataFieldMarkupString.Len() == 0)
			return FALSE;

		if (!TargetScene)
		{
			for (INT Index = 0; Index < Targets.Num(); ++Index)
			{
				if (UUIScreenObject* Widget = Cast<UUIScreenObject>(Targets(Index)))
				{
					TargetScene = Widget->GetScene();
					break;
				}
			}
		}

		INT ArrayIndex = INDEX_NONE;
		if (!TargetScene || !UUIRoot::ResolveDataStoreMarkup(DataFieldMarkupString, TargetScene,
			NULL, Provider, Field, ArrayIndex, Store) || !Provider)
			return FALSE;

		if (ArrayIndex != INDEX_NONE)
			Field += FString::Printf(TEXT(";%d"), ArrayIndex);
		return TRUE;
	}
};

class UUIAction_GetDatafieldValue : public UUIAction_DataStoreField
{
public:
	FStringNoInit DataFieldStringValue;
	USurface* DataFieldImageValue;
	TArrayNoInit<INT> DataFieldArrayValue;
	FUIRangeData DataFieldRangeValue;

	void Activated() override;

	DECLARE_CLASS(UUIAction_GetDatafieldValue, UUIAction_DataStoreField, 0, Engine)
};

class UUIAction_SetDatafieldValue : public UUIAction_DataStoreField
{
public:
	FStringNoInit DataFieldStringValue;
	USurface* DataFieldImageValue;
	TArrayNoInit<INT> DataFieldArrayValue;
	FUIRangeData DataFieldRangeValue;
	BITFIELD bCommitValueImmediately : 1;

	void Activated() override;

	DECLARE_CLASS(UUIAction_SetDatafieldValue, UUIAction_DataStoreField, 0, Engine)
};

IMPLEMENT_CLASS(UUIAction_DataStoreField);
IMPLEMENT_CLASS(UUIAction_GetDatafieldValue);
IMPLEMENT_CLASS(UUIAction_SetDatafieldValue);

static_assert(sizeof(UUIAction_DataStoreField) == 0xf8);
static_assert(offsetof(UUIAction_DataStoreField, TargetScene) == 0xe8);
static_assert(offsetof(UUIAction_DataStoreField, DataFieldMarkupString) == 0xec);
static_assert(sizeof(UUIAction_GetDatafieldValue) == 0x128);
static_assert(sizeof(UUIAction_SetDatafieldValue) == 0x12c);
static_assert(offsetof(UUIAction_GetDatafieldValue, DataFieldRangeValue) == 0x114);
static_assert(offsetof(UUIAction_SetDatafieldValue, DataFieldRangeValue) == 0x114);

void UUIAction_GetDatafieldValue::Activated()
{
	Super::Activated();
	UUIDataProvider* Provider = NULL;
	FString Field;
	FUIProviderFieldValue Value;
	if (!ResolveField(Provider, Field) || !Provider->GetDataStoreValue(Field, Value))
	{
		ActivateOutputLink(0);
		return;
	}

	DataFieldStringValue = Value.StringValue;
	DataFieldImageValue = Value.ImageValue;
	DataFieldArrayValue = Value.ArrayValue;
	DataFieldRangeValue = Value.RangeValue;

	if (DataFieldStringValue.Len())
		ActivateOutputLink(1);
	if (DataFieldImageValue)
		ActivateOutputLink(2);
	if (DataFieldArrayValue.Num())
		ActivateOutputLink(3);
	if (DataFieldRangeValue.HasValue())
		ActivateOutputLink(4);
}

void UUIAction_SetDatafieldValue::Activated()
{
	Super::Activated();
	UUIDataProvider* Provider = NULL;
	UUIDataStore* Store = NULL;
	FString Field;
	if (!ResolveField(Provider, Field, &Store))
	{
		ActivateOutputLink(0);
		return;
	}

	FUIProviderFieldValue Value;
	Value.PropertyTag = FName(*Field);
	Value.PropertyType = DataFieldRangeValue.HasValue() ? DATATYPE_RangeProperty :
		DataFieldArrayValue.Num() ? DATATYPE_Collection : DATATYPE_Property;
	Value.StringValue = DataFieldStringValue;
	Value.ImageValue = DataFieldImageValue;
	Value.ArrayValue = DataFieldArrayValue;
	Value.RangeValue = DataFieldRangeValue;

	const UBOOL bWritten = Provider->SetDataStoreValue(Field, Value);
	if (Store && bCommitValueImmediately)
		Store->OnCommit();
	ActivateOutputLink(bWritten ? 1 : 0);
}

namespace UE3::RetailEngine
{
UClass* StaticClassUIAction_DataStoreField()
{
	return UUIAction_DataStoreField::StaticClass();
}

UClass* StaticClassUIAction_GetDatafieldValue()
{
	return UUIAction_GetDatafieldValue::StaticClass();
}

UClass* StaticClassUIAction_SetDatafieldValue()
{
	return UUIAction_SetDatafieldValue::StaticClass();
}
}
#endif
