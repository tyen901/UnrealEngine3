#include "EnginePrivate.h"
#include "EngineUserInterfaceClasses.h"
#include "EngineUIPrivateClasses.h"
#include "UnCoreNative.h"

#if UE3_RETAIL_TD
IMPLEMENT_CLASS(UUIDataStore_Remote);
IMPLEMENT_CLASS(UUIDataStore_OnlineStats);

static_assert(sizeof(UUIDataStore_Remote) == 0x78);
static_assert(sizeof(UUIDataStore_OnlineStats) == 0xe8);
static_assert(offsetof(UUIDataStore_OnlineStats, StatsReadClasses) == 0x80);
static_assert(offsetof(UUIDataStore_OnlineStats, StatsRead) == 0xd0);
static_assert(offsetof(UUIDataStore_OnlineStats, StatsInterface) == 0xd8);

void UUIDataStore_OnlineStats::InitializeDataStore()
{
	for (INT Index = 0; Index < StatsReadClasses.Num(); ++Index)
	{
		UClass* ReadClass = StatsReadClasses(Index);
		if (ReadClass == NULL)
		{
			StatsReadObjects.AddItem(NULL);
			continue;
		}
		StatsRead = ConstructObject<UOnlineStatsRead>(ReadClass);
		if (StatsRead != NULL)
		{
			StatsReadObjects.AddItem(StatsRead);
			if (GIsEditor && !GIsGame && StatsRead->Rows.Num() == 0)
			{
				FOnlineStatsRow& Row = StatsRead->Rows(StatsRead->Rows.AddZeroed());
				for (INT ColumnIndex = 0; ColumnIndex < StatsRead->ColumnIds.Num(); ++ColumnIndex)
				{
					FOnlineStatsColumn& Column = Row.Columns(Row.Columns.AddZeroed());
					Column.ColumnNo = StatsRead->ColumnIds(ColumnIndex);
					Column.StatValue.SetData(100);
				}
			}
		}
	}
	ProcessEvent(FindFunctionChecked(FName(TEXT("Init"))), NULL);
}

void UUIDataStore_OnlineStats::GetSupportedDataFields(TArray<FUIDataProviderField>& OutFields)
{
	OutFields.Empty();
	OutFields.AddItem(FUIDataProviderField{StatsReadName, DATATYPE_Collection, TArray<UUIDataProvider*>()});
	OutFields.AddItem(FUIDataProviderField{TotalRowsName, DATATYPE_Property, TArray<UUIDataProvider*>()});
}

UBOOL UUIDataStore_OnlineStats::GetFieldValue(const FString& FieldName,
	FUIProviderFieldValue& FieldValue, INT ArrayIndex)
{
	if (FName(*FieldName) == TotalRowsName)
	{
		FieldValue.PropertyTag = TotalRowsName;
		FieldValue.PropertyType = DATATYPE_Property;
		FieldValue.StringValue = FString::Printf(TEXT("%d"), StatsRead != NULL ? StatsRead->TotalRowsInView : 0);
		return TRUE;
	}
	return Super::GetFieldValue(FieldName, FieldValue, ArrayIndex);
}

TScriptInterface<IUIListElementProvider> UUIDataStore_OnlineStats::ResolveListElementProvider(const FString& PropertyName)
{
	const INT Delimiter = PropertyName.InStr(TEXT(";"));
	const FString Field = Delimiter == INDEX_NONE ? PropertyName : PropertyName.Left(Delimiter);
	return FName(*Field) == StatsReadName
		? TScriptInterface<IUIListElementProvider>(this)
		: Super::ResolveListElementProvider(PropertyName);
}

TArray<FName> UUIDataStore_OnlineStats::GetElementProviderTags()
{
	TArray<FName> Tags;
	Tags.AddItem(StatsReadName);
	return Tags;
}

INT UUIDataStore_OnlineStats::GetElementCount(FName FieldName)
{
	return FieldName == StatsReadName ? StatsRead->Rows.Num() : 0;
}

UBOOL UUIDataStore_OnlineStats::GetListElements(FName FieldName, TArray<INT>& OutElements)
{
	if (FieldName != StatsReadName)
		return FALSE;
	for (INT RowIndex = 0; RowIndex < StatsRead->Rows.Num(); ++RowIndex)
		OutElements.AddItem(RowIndex);
	return TRUE;
}

TScriptInterface<IUIListElementCellProvider> UUIDataStore_OnlineStats::GetElementCellSchemaProvider(FName FieldName)
{
	return FieldName == StatsReadName
		? TScriptInterface<IUIListElementCellProvider>(this)
		: TScriptInterface<IUIListElementCellProvider>();
}

TScriptInterface<IUIListElementCellProvider> UUIDataStore_OnlineStats::GetElementCellValueProvider(
	FName FieldName, INT ListIndex)
{
	return GetElementCellSchemaProvider(FieldName);
}

void UUIDataStore_OnlineStats::GetReadObjectCellTags(const UOnlineStatsRead& ReadObject,
	TMap<FName, FString>& OutTags) const
{
	OutTags.Set(PlayerNickData.PlayerNickName,
		PlayerNickData.PlayerNickColumnName.Len() ? static_cast<const FString&>(PlayerNickData.PlayerNickColumnName) : PlayerNickData.PlayerNickName.ToString());
	OutTags.Set(RankNameMetaData.RankName,
		RankNameMetaData.RankColumnName.Len() ? static_cast<const FString&>(RankNameMetaData.RankColumnName) : RankNameMetaData.RankName.ToString());
	for (INT Index = 0; Index < ReadObject.ColumnMappings.Num(); ++Index)
	{
		const FColumnMetaData& Column = ReadObject.ColumnMappings(Index);
		OutTags.Set(Column.Name, Column.ColumnName.Len() ? static_cast<const FString&>(Column.ColumnName) : Column.Name.ToString());
	}
}

void UUIDataStore_OnlineStats::GetElementCellTags(FName FieldName, TMap<FName, FString>& OutTags)
{
	OutTags.Empty();
	if (FieldName == StatsReadName && StatsRead != NULL)
		GetReadObjectCellTags(*StatsRead, OutTags);
}

UBOOL UUIDataStore_OnlineStats::GetCellFieldType(FName FieldName, const FName& CellTag, BYTE& OutFieldType)
{
	if (FieldName != StatsReadName)
		return FALSE;
	OutFieldType = DATATYPE_Property;
	return TRUE;
}

UBOOL UUIDataStore_OnlineStats::GetCellFieldValue(FName FieldName, const FName& CellTag, INT ListIndex,
	FUIProviderFieldValue& OutValue, INT ArrayIndex)
{
	if (FieldName != StatsReadName || StatsRead == NULL || !StatsRead->Rows.IsValidIndex(ListIndex))
		return FALSE;
	const FOnlineStatsRow& Row = StatsRead->Rows(ListIndex);
	if (CellTag == RankNameMetaData.RankName)
	{
		OutValue.PropertyTag = RankNameMetaData.RankName;
		OutValue.StringValue = Row.Rank.ToString();
		return TRUE;
	}
	if (CellTag == PlayerNickData.PlayerNickName)
	{
		OutValue.PropertyTag = PlayerNickData.PlayerNickName;
		OutValue.StringValue = Row.NickName;
		return TRUE;
	}
	UBOOL bFound = FALSE;
	for (INT Index = 0; Index < StatsRead->ColumnMappings.Num(); ++Index)
	{
		const FColumnMetaData& Mapping = StatsRead->ColumnMappings(Index);
		if (Mapping.Name == CellTag)
		{
			for (INT ColumnIndex = 0; ColumnIndex < Row.Columns.Num(); ++ColumnIndex)
			{
				const FOnlineStatsColumn& Column = Row.Columns(ColumnIndex);
				if (Column.ColumnNo == Mapping.Id)
				{
					OutValue.PropertyTag = CellTag;
					OutValue.StringValue = Column.StatValue.ToString();
					bFound = TRUE;
				}
			}
		}
	}
	return bFound;
}

namespace
{
struct FStatRowSorter
{
	static INT Compare(const FOnlineStatsRow& A, const FOnlineStatsRow& B)
	{
		INT ARank = MAXINT;
		INT BRank = MAXINT;
		A.Rank.GetData(ARank);
		B.Rank.GetData(BRank);
		return ARank - BRank;
	}
};
}

void UUIDataStore_OnlineStats::SortResultsByRank()
{
	if (StatsRead != NULL && StatsRead->Rows.Num() > 0)
		::Sort<FOnlineStatsRow, FStatRowSorter>(&StatsRead->Rows(0), StatsRead->Rows.Num());
}

void UUIDataStore_OnlineStats::execSortResultsByRank(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	SortResultsByRank();
}

namespace UE3::RetailEngine
{
UClass* StaticClassUIDataStore_Remote() { return UUIDataStore_Remote::StaticClass(); }

void RegisterUIDataStore_OnlineStatsNativeLookup(INT& Lookup)
{
	RegisterRetailNativeLookupProvider(Lookup, [](const TCHAR* Name) -> const Native*
	{
		static const Native Sort = static_cast<Native>(&UUIDataStore_OnlineStats::execSortResultsByRank);
		return appStrcmp(Name, TEXT("intUUIDataStore_OnlineStatsexecSortResultsByRank")) == 0 ? &Sort : NULL;
	});
}
}

void InitializeRetailUIDataStore_OnlineStatsRegistrant(INT& Lookup)
{
	UUIDataStore_OnlineStats::StaticClass();
	UE3::RetailEngine::RegisterUIDataStore_OnlineStatsNativeLookup(Lookup);
}
#endif
