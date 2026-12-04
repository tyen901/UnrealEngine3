#include "EnginePrivate.h"
#include "UIListPresenter.h"
#include "UIString.h"
#include "UIState.h"
#include "UIScene.h"
#include "UIStyle.h"
#include "Sorting.h"
#include "UnUIMarkupResolver.h"

#if UE3_RETAIL_TD
static_assert(sizeof(UUIComp_ListComponentBase) == 0x48);
static_assert(sizeof(UUIComp_ListPresenter) == 0xf4);
static_assert(offsetof(UUIComp_ListPresenter, ElementSchema) == 0x4c);
static_assert(offsetof(UUIComp_ListPresenter, ListItems) == 0x58);
static_assert(sizeof(FUIListElementCell) == 0x8c);
static_assert(sizeof(FUIListElementCellTemplate) == 0xac);
static_assert(offsetof(FUIListElementCell, ValueString) == 0x08);
static_assert(offsetof(FUIListItem, Cells) == 0x14);
static_assert(sizeof(FUIListItem) == 0x24);

static_assert(sizeof(UUIComp_ListElementSorter) == 0x5c);
static_assert(offsetof(UUIComp_ListElementSorter, InitialSortColumn) == 0x4c);
static_assert(offsetof(UUIComp_ListElementSorter, PrimarySortColumn) == 0x54);

void FUIListElementCell::InitializeCell(INT ItemIndex, UUIList* InOwnerList)
{
	ContainerElementIndex = ItemIndex;
	OwnerList = InOwnerList;
	EnsureValueString();
}

void FUIListElementCellTemplate::InitializeHeader(UUIList* InOwnerList)
{
	OwnerList = InOwnerList;
	EnsureValueString();
}

void FUIListElementCellTemplate::RefreshHeader(FName NewCellDataField, const FString& HeaderText)
{
	if (ValueString && NewCellDataField != NAME_None)
	{
		CellDataField = NewCellDataField;
		ColumnHeaderText = HeaderText;
		if (!ColumnHeaderText.Len())
		{
			ColumnHeaderText = CellDataField.ToString();
		}

		FUIProviderFieldValue Value;
		Value.PropertyTag = CellDataField;
		Value.PropertyType = DATATYPE_Property;
		Value.StringValue = ColumnHeaderText;
		ValueString->SetValueFromProvider(ColumnHeaderText, Value);
	}

	UUISkin* Skin = OwnerList->GetScene()->SceneClient->ActiveSkin;
	for (INT State = 0; State < ELEMENT_MAX; ++State)
	{
		FUIStyleReference& Reference = CellStyle[State];
		UUIStyle* Previous = Reference.ResolvedStyle;
		Reference.ResolvedStyle = NULL;
		UBOOL bChanged = FALSE;
		UUIStyle* Resolved = Reference.GetResolvedStyle(Skin, bChanged);
		if (!Resolved || Reference.IsDefaultStyle(Resolved))
		{
			UUIStyle* GlobalStyle = OwnerList->GlobalCellStyle[State].ResolvedStyle;
			if (GlobalStyle && GlobalStyle->StyleDataClass
				&& (!Reference.RequiredStyleClass || GlobalStyle->StyleDataClass->IsChildOf(Reference.RequiredStyleClass)))
			{
				Reference.ResolvedStyle = GlobalStyle;
			}
			else if (!GlobalStyle && Reference.AssignedStyleID.IsValid())
			{
				Reference.ResolvedStyle = NULL;
			}
			Reference.AssignedStyleID = FGuid(0, 0, 0, 0);
		}
		if (Previous != Reference.ResolvedStyle)
		{
			SetElementState(static_cast<EUIListElementState>(State));
		}
	}

	UUIStyle* HeaderStyle = OwnerList->ColumnHeaderStyle.ResolvedStyle;
	if (!HeaderStyle)
	{
		HeaderStyle = CellStyle[ELEMENT_Normal].ResolvedStyle;
	}
	if (UUIStyle_Combo* Combo = HeaderStyle ? Cast<UUIStyle_Combo>(HeaderStyle->GetStyleForState(
		OwnerList->GetCurrentState(INDEX_NONE))) : NULL)
	{
		if (ValueString)
		{
			FUICombinedStyleData CombinedStyle(ValueString->StringStyleData);
			CombinedStyle.Initialize(Combo, FALSE);
			ValueString->SetStringStyle(CombinedStyle);
		}
	}
}

void FUIListElementCellTemplate::BindCell(const FUIListItemDataBinding& Binding, FUIListElementCell& Cell)
{
	for (INT State = 0; State < ELEMENT_MAX; ++State)
	{
		Cell.CellStyle[State] = CellStyle[State];
	}

	FUIProviderFieldValue Value;
	UBOOL bParseMarkup = FALSE;
	if (Binding.DataSourceProvider && Cell.ValueString && CellDataField != NAME_None)
	{
		UBOOL bHasValue;
		if (Cell.OwnerList->ShouldDisplayDataBindings())
		{
			Value.PropertyTag = CellDataField;
			Value.PropertyType = DATATYPE_Property;
			Value.StringValue = CellDataField.ToString();
			bHasValue = TRUE;
		}
		else
		{
			bHasValue = Binding.DataSourceProvider->GetCellFieldValue(
				Binding.DataSourceTag, CellDataField, Binding.DataSourceIndex, Value, INDEX_NONE);
		}
		if (bHasValue)
		{
			bParseMarkup = Value.StringValue.Len() && FUIStringParser::StringContainsMarkup(Value.StringValue, FALSE);
			if (!bParseMarkup)
			{
				Cell.ValueString->SetValueFromProvider(CellDataField.ToString(), Value);
			}
		}
	}

	if (const FUIListItem* Item = Cell.GetOwnerItem())
	{
		Cell.SetElementState(static_cast<EUIListElementState>(Item->ElementState));
	}
	if (bParseMarkup)
	{
		Cell.ValueString->SetValue(Value.StringValue, FALSE);
	}
}

void FUIListElementCell::EnsureValueString()
{
	if (!ValueString)
	{
		UObject* Outer = static_cast<UObject*>(OwnerList);
		if (Outer == INVALID_OBJECT)
		{
			Outer = UObject::GetTransientPackage();
		}
		ValueString = ConstructObject<UUIListString>(UUIListString::StaticClass(), Outer);
	}
}

FUIListItem* FUIListElementCell::GetOwnerItem() const
{
	UUIComp_ListPresenter* Presenter = OwnerList ? OwnerList->CellDataComponent : NULL;
	return Presenter && Presenter->ListItems.IsValidIndex(ContainerElementIndex)
		? &Presenter->ListItems(ContainerElementIndex) : NULL;
}

void FUIListElementCell::SetElementState(EUIListElementState State)
{
	const FUIListItem* Item = GetOwnerItem();
	if (!Item || Item->ElementState != State)
	{
		return;
	}

	UBOOL bStyleChanged = FALSE;
	UUIStyle* Style = CellStyle[State].GetResolvedStyle(NULL, bStyleChanged);
	UUIState* WidgetState = OwnerList->GetCurrentState(INDEX_NONE);
	const INT ItemIndex = OwnerList->Items.FindItemIndex(Item->DataSource.DataSourceIndex);
	const TArrayNoInit<FUIListItem>& Items = OwnerList->CellDataComponent->ListItems;
	if (Items.IsValidIndex(ItemIndex))
	{
		const FUIListItemDataBinding& Binding = Items(ItemIndex).DataSource;
		if (!OwnerList->DataProvider->IsElementEnabled(Binding.DataSourceTag, Binding.DataSourceIndex))
		{
			for (INT Index = 0; Index < OwnerList->InactiveStates.Num(); ++Index)
			{
				UUIState* StateObject = OwnerList->InactiveStates(Index);
				if (StateObject->IsA(UUIState_Disabled::StaticClass()))
				{
					WidgetState = StateObject;
					break;
				}
			}
		}
	}
	if (UUIStyle_Combo* CellStyle = Style ? Cast<UUIStyle_Combo>(Style->GetStyleForState(WidgetState)) : NULL)
	{
		if (ValueString)
		{
			FUICombinedStyleData CombinedStyle(ValueString->StringStyleData);
			CombinedStyle.Initialize(CellStyle, FALSE);
			ValueString->SetStringStyle(CombinedStyle);
		}
	}
}

void UUIComp_ListElementSorter::ResetSortColumns(UBOOL bResort)
{
	UUIComp_ListPresenter* Presenter = GetOuterUUIList()->CellDataComponent;
	if (Presenter)
	{
		if (!Presenter->ElementSchema.Cells.IsValidIndex(InitialSortColumn))
		{
			InitialSortColumn = INDEX_NONE;
		}
		if (!Presenter->ElementSchema.Cells.IsValidIndex(InitialSecondarySortColumn))
		{
			InitialSecondarySortColumn = INDEX_NONE;
		}
	}

	PrimarySortColumn = InitialSortColumn;
	SecondarySortColumn = InitialSecondarySortColumn;
	bReversePrimarySorting = FALSE;
	bReverseSecondarySorting = FALSE;
	if (bResort)
	{
		ResortItems(FALSE);
	}
}

namespace
{
const FUIListSortingParameters* ActiveSort = NULL;

struct FCompareUIListItems
{
	static INT CompareColumn(const FUIListItem& A, const FUIListItem& B, INT Column,
		UBOOL bReverse, UBOOL bInt, UBOOL bFloat)
	{
		const FString First = A.Cells(Column).ValueString->GetValue(TRUE);
		const FString Second = B.Cells(Column).ValueString->GetValue(TRUE);
		INT Result;
		if (bInt)
		{
			Result = static_cast<INT>(static_cast<DWORD>(appAtoi(*Second)) - static_cast<DWORD>(appAtoi(*First)));
		}
		else if (bFloat)
		{
			Result = appTrunc(static_cast<FLOAT>(appAtof(*Second) - appAtod(*First)));
		}
		else
		{
			Result = ActiveSort->bCaseSensitive ? appStrcmp(*Second, *First) : appStricmp(*Second, *First);
		}
		return bReverse ? static_cast<INT>(0u - static_cast<DWORD>(Result)) : Result;
	}

	static INT Compare(const FUIListItem& A, const FUIListItem& B)
	{
		const FUIListSortingParameters& Params = *ActiveSort;
		const INT Primary = CompareColumn(A, B, Params.PrimaryIndex, Params.bReversePrimarySorting,
			Params.bIntSortPrimary, Params.bFloatSortPrimary);
		return Primary == 0 && Params.SecondaryIndex != INDEX_NONE
			? CompareColumn(A, B, Params.SecondaryIndex, Params.bReverseSecondarySorting,
				Params.bIntSortSecondary, Params.bFloatSortSecondary)
			: Primary;
	}
};

void GetNumericSortMode(const FUIListItem& Row, INT Column, UBOOL& bInt, UBOOL& bFloat)
{
	bInt = bFloat = FALSE;
	if (Row.Cells.IsValidIndex(Column))
	{
		const FString Value = Row.Cells(Column).ValueString->GetValue(TRUE).Replace(TEXT("/"), TEXT(""));
		if (Value.IsNumeric())
		{
			bFloat = Value.InStr(TEXT(".")) != INDEX_NONE;
			bInt = !bFloat;
		}
	}
}
}

UBOOL UUIComp_ListElementSorter::ResortItems(UBOOL bCaseSensitive)
{
	UUIList* List = GetOuterUUIList();
	UUIComp_ListPresenter* Presenter = List->CellDataComponent;
	if (List->GetItemCount() <= 0 || !Presenter || !Presenter->ElementSchema.Cells.IsValidIndex(PrimarySortColumn))
	{
		return FALSE;
	}

	FUIListSortingParameters Params{};
	Params.PrimaryIndex = PrimarySortColumn;
	Params.SecondaryIndex = SecondarySortColumn;
	Params.bReversePrimarySorting = bReversePrimarySorting;
	Params.bReverseSecondarySorting = bReverseSecondarySorting;
	Params.bCaseSensitive = bCaseSensitive;
	if (Presenter->ListItems.Num())
	{
		const FUIListItem& Row = Presenter->ListItems(0);
		UBOOL bInt, bFloat;
		GetNumericSortMode(Row, PrimarySortColumn, bInt, bFloat);
		Params.bIntSortPrimary = bInt;
		Params.bFloatSortPrimary = bFloat;
		GetNumericSortMode(Row, SecondarySortColumn, bInt, bFloat);
		Params.bIntSortSecondary = bInt;
		Params.bFloatSortSecondary = bFloat;
	}
	if (!List->DataProvider || !List->DataProvider->SortListElements(List->DataSource.DataStoreField, Presenter->ListItems, Params))
	{
		const TGuardValue<const FUIListSortingParameters*> Guard(ActiveSort, &Params);
		SortMemswap<FUIListItem, FCompareUIListItems>(Presenter->ListItems.GetData(), Presenter->ListItems.Num());
	}
	List->OnElementsSorted();
	return TRUE;
}

UBOOL UUIComp_ListPresenter::ShouldDisplayColumnHeaders() const
{
	return bDisplayColumnHeaders && GetOuterUUIList()->CellLinkType == LINKED_Columns;
}

UBOOL UUIComp_ListPresenter::AddDockingNode(TArray<FUIDockingNode>& Stack, EUIWidgetFace Face)
{
	return GetOuterUUIList()->UUIObject::AddDockingNode(Stack, Face);
}

INT UUIComp_ListPresenter::InsertElement(INT InsertionIndex, INT Element)
{
	UUIList* List = GetOuterUUIList();
	if (!List->DataProvider)
	{
		return InsertionIndex;
	}

	const INT ItemIndex = ListItems.IsValidIndex(InsertionIndex) ? InsertionIndex : ListItems.Num();
	const FName FieldName = List->DataSource.DataStoreField;
	const TScriptInterface<IUIListElementCellProvider> ValueProvider = List->DataProvider->GetElementCellValueProvider(FieldName, Element);
	if (!ValueProvider)
	{
		return InsertionIndex;
	}

	List->Items.InsertItem(Element, ItemIndex);
	FUIListItem Item{};
	Item.DataSource.DataSourceProvider = ValueProvider;
	Item.DataSource.DataSourceTag = FieldName;
	Item.DataSource.DataSourceIndex = Element;
	ListItems.InsertItem(Item, ItemIndex);

	FUIListItem& Inserted = ListItems(ItemIndex);
	Inserted.Cells.Empty(ElementSchema.Cells.Num());
	for (INT CellIndex = 0; CellIndex < ElementSchema.Cells.Num(); ++CellIndex)
	{
		const INT Slot = Inserted.Cells.AddItem(FUIListElementCell{});
		FUIListElementCell& Cell = Inserted.Cells(Slot);
		Cell.InitializeCell(ItemIndex, List);
		ElementSchema.Cells(CellIndex).BindCell(Inserted.DataSource, Cell);
	}
	ReapplyFormatting();
	return ItemIndex;
}

INT UUIComp_ListPresenter::RemoveElement(INT ItemIndex)
{
	if (!ListItems.IsValidIndex(ItemIndex))
	{
		return INDEX_NONE;
	}
	ListItems.Remove(ItemIndex);
	ReapplyFormatting();
	return ItemIndex;
}

void UUIComp_ListPresenter::RefreshElementSchema()
{
	UUIList* List = GetOuterUUIList();
	TArray<FUIListElementCellTemplate>& Cells = ElementSchema.Cells;
	const FName FieldName = List->DataSource.DataStoreField;
	const TScriptInterface<IUIListElementCellProvider> Provider = List->DataProvider
		? List->DataProvider->GetElementCellSchemaProvider(FieldName)
		: TScriptInterface<IUIListElementCellProvider>();
	if (!Provider)
	{
		if (Cells.Num())
		{
			Modify(FALSE);
			Cells.Empty();
			ReapplyFormatting();
		}
		return;
	}

	TMap<FName, FString> Tags;
	Provider->GetElementCellTags(FieldName, Tags);
	if (!GIsGame)
	{
		for (INT Index = Cells.Num() - 1; Index >= 0; --Index)
		{
			if (!Tags.Find(Cells(Index).CellDataField))
			{
				Modify(FALSE);
				Cells.Remove(Index);
			}
		}
	}
	if (!Cells.Num())
	{
		Modify(FALSE);
		for (TMap<FName, FString>::TConstIterator It(Tags); It; ++It)
		{
			FUIListElementCellTemplate& Cell = Cells(Cells.AddZeroed());
			Cell.CellDataField = It.Key();
			Cell.ColumnHeaderText = It.Value();
			if (List->CellLinkType == LINKED_None)
			{
				break;
			}
		}
	}
	for (INT Index = 0; Index < Cells.Num(); ++Index)
	{
		FUIListElementCellTemplate& Cell = Cells(Index);
		Cell.InitializeHeader(List);
		const FString* ProviderHeader = Tags.Find(Cell.CellDataField);
		Cell.RefreshHeader(Cell.CellDataField, ProviderHeader ? *ProviderHeader : Cell.ColumnHeaderText);
	}
	ReapplyFormatting();
}

void UUIComp_ListPresenter::ReapplyFormatting()
{
	bReapplyFormatting = TRUE;
	GetOuterUUIList()->RequestSceneUpdate(FALSE, TRUE, FALSE, FALSE);
}

UBOOL UUIComp_ListPresenter::SetElementState(INT ItemIndex, EUIListElementState State)
{
	if (!ListItems.IsValidIndex(ItemIndex))
	{
		return FALSE;
	}

	FUIListItem& Item = ListItems(ItemIndex);
	const UBOOL bChanged = Item.ElementState != State;
	Item.ElementState = static_cast<BYTE>(State);
	if (bChanged)
	{
		for (INT Cell = 0; Cell < Item.Cells.Num(); ++Cell)
		{
			Item.Cells(Cell).SetElementState(State);
		}
		ReapplyFormatting();
	}
	return bChanged;
}

void UUIComp_ListPresenter::GetBoundDataStores(TArray<UUIDataStore*>& OutBoundDataStores) const
{
	for (INT Index = 0; Index < ElementSchema.Cells.Num(); ++Index)
	{
		if (const UUIListString* Header = ElementSchema.Cells(Index).ValueString)
		{
			Header->GetResolvedDataStores(OutBoundDataStores);
		}
	}

	if (ListItems.Num())
	{
		const TArray<FUIListElementCell>& Cells = ListItems(0).Cells;
		for (INT Index = 0; Index < Cells.Num(); ++Index)
		{
			if (const UUIListString* Value = Cells(Index).ValueString)
			{
				Value->GetResolvedDataStores(OutBoundDataStores);
			}
		}
	}
}
#endif
