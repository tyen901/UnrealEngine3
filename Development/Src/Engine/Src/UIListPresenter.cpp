#include "EnginePrivate.h"
#include "UIContextMenu.h"
#include "UnCoreNative.h"
#include "UIListPresenter.h"
#include "UIString.h"
#include "UIState.h"
#include "UIScene.h"
#include "UIStyle.h"
#include "UITexture.h"
#include "Sorting.h"
#include "UnUIMarkupResolver.h"

#if UE3_RETAIL_TD
#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class UUIComp_ListPresenterTree : public UUIComp_ListPresenter
{
	DECLARE_CLASS(UUIComp_ListPresenterTree, UUIComp_ListPresenter, CLASS_HasInstancedProps, Engine)
};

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
static_assert(sizeof(UUIComp_ListPresenterCascade) == 0xf4);
static_assert(sizeof(UUIComp_ContextMenuListPresenter) == 0xf4);
static_assert(sizeof(UUIComp_ListPresenterTree) == 0xf4);

IMPLEMENT_CLASS(UUIComp_ListComponentBase)
IMPLEMENT_CLASS(UUIComp_ListElementSorter)
IMPLEMENT_CLASS(UUIComp_ListPresenter)
IMPLEMENT_CLASS(UUIComp_ListPresenterCascade)
IMPLEMENT_CLASS(UUIComp_ContextMenuListPresenter)
IMPLEMENT_CLASS(UUIComp_ListPresenterTree)

namespace UE3::RetailEngine
{
UClass* StaticClassUIComp_ListComponentBase()
{
	return UUIComp_ListComponentBase::StaticClass();
}

UClass* StaticClassUIComp_ListPresenterCascade()
{
	return UUIComp_ListPresenterCascade::StaticClass();
}

UClass* StaticClassUIComp_ContextMenuListPresenter()
{
	return UUIComp_ContextMenuListPresenter::StaticClass();
}

UClass* StaticClassUIComp_ListPresenterTree()
{
	return UUIComp_ListPresenterTree::StaticClass();
}
}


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

UBOOL UUIComp_ListElementSorter::SortByColumn(INT ColumnIndex, UBOOL bSecondary, UBOOL bCaseSensitive)
{
	UUIComp_ListPresenter* Presenter = GetOuterUUIList()->CellDataComponent;
	if (!Presenter || !Presenter->ElementSchema.Cells.IsValidIndex(ColumnIndex))
	{
		return FALSE;
	}

	if (bAllowCompoundSorting && bSecondary && PrimarySortColumn != INDEX_NONE)
	{
		if (ColumnIndex == SecondarySortColumn)
		{
			bReverseSecondarySorting = !bReverseSecondarySorting;
		}
		else
		{
			SecondarySortColumn = ColumnIndex;
			bReverseSecondarySorting = FALSE;
		}
	}
	else
	{
		if (ColumnIndex == PrimarySortColumn)
		{
			bReversePrimarySorting = !bReversePrimarySorting;
		}
		else
		{
			PrimarySortColumn = ColumnIndex;
			bReversePrimarySorting = FALSE;
		}
		SecondarySortColumn = INDEX_NONE;
		bReverseSecondarySorting = FALSE;
	}
	return ResortItems(bCaseSensitive);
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

void UUIComp_ListPresenter::UpdateVisibleElementCount(const FVector2D& ClientRegion)
{
	UUIList* List = GetOuterUUIList();
	if (List->CellLinkType == LINKED_None)
	{
		List->MaxVisibleItems = List->RowCount * List->ColumnCount;
		return;
	}

	const INT ItemCount = List->GetItemCount();
	if (ItemCount <= 0 || List->TopIndex == INDEX_NONE)
	{
		List->MaxVisibleItems = 0;
		return;
	}

	const UBOOL bVertical = List->CellLinkType == LINKED_Columns;
	const FLOAT Available = bVertical ? ClientRegion.Y : ClientRegion.X;
	const FLOAT Spacing = List->CellSpacing.GetValue(List);
	const auto GetElementExtent = [List, bVertical](INT Item)
	{
		return bVertical ? List->GetRowHeight(Item, FALSE, TRUE) : List->GetColumnWidth(Item, FALSE, TRUE);
	};
	FLOAT Used = 0.f;
	INT Item = List->TopIndex;
	for (; Item < ItemCount; ++Item)
	{
		Used += GetElementExtent(Item);
		if (Used >= Available)
		{
			break;
		}
		if (Item < ItemCount - 1)
		{
			Used += Spacing;
		}
	}
	if (Item == ItemCount && Used < Available && List->TopIndex > 0)
	{
		INT Previous = List->TopIndex - 1;
		for (; Previous >= 0; --Previous)
		{
			Used += GetElementExtent(Previous) + Spacing;
			if (Used >= Available)
			{
				break;
			}
		}
		List->SetTopIndex(Previous + 1, TRUE);
	}
	List->MaxVisibleItems = Min(ItemCount, Item - List->TopIndex);
}

void UUIComp_ListPresenter::RefreshListFormatting()
{
	UUIList* List = GetOuterUUIList();
	bReapplyFormatting = FALSE;
	const INT ItemCount = List->GetItemCount();
	const FLOAT Spacing = List->CellSpacing.GetValue(List);
	if (ItemCount > 0 && List->CellLinkType == LINKED_Columns
		&& List->RowAutoSizeMode == CELLAUTOSIZE_AdjustList)
	{
		FLOAT Height = Spacing * (ItemCount - 1);
		for (INT Item = 0; Item < ItemCount; ++Item)
		{
			Height += List->GetRowHeight(Item, FALSE, TRUE);
		}
		if (ShouldDisplayColumnHeaders())
		{
			Height += List->GetRowHeight(INDEX_NONE, TRUE, TRUE) + List->HeaderElementSpacing.GetValue(List);
		}
		List->SetAutoSizedExtent(UIORIENT_Vertical, Height);
	}
	else if (ItemCount > 0 && List->CellLinkType == LINKED_Rows
		&& List->ColumnAutoSizeMode == CELLAUTOSIZE_AdjustList)
	{
		FLOAT Width = Spacing * (ItemCount - 1);
		for (INT Item = 0; Item < ItemCount; ++Item)
		{
			Width += List->GetColumnWidth(Item, FALSE, TRUE);
		}
		List->SetAutoSizedExtent(UIORIENT_Horizontal, Width);
	}

	const FVector2D ClientRegion = List->GetAvailableListBounds();
	UpdateVisibleElementCount(ClientRegion);
	const FLOAT ViewportHeight = List->GetViewportWidth() * 0.56249994f;
	const INT Top = List->TopIndex;
	for (INT Visible = 0; Visible < List->MaxVisibleItems; ++Visible)
	{
		const INT Item = Top + Visible;
		if (!ListItems.IsValidIndex(Item))
		{
			break;
		}
		const TArray<FUIListElementCell>& Cells = ListItems(Item).Cells;
		for (INT CellIndex = 0; CellIndex < Cells.Num(); ++CellIndex)
		{
			if (UUIListString* String = Cells(CellIndex).ValueString)
			{
				const INT Column = List->CellLinkType == LINKED_Columns ? CellIndex : Item;
				const INT Row = List->CellLinkType == LINKED_Rows ? CellIndex : Item;
				FRenderParameters Format{};
				Format.DrawXL = List->GetColumnWidth(Column, FALSE, FALSE);
				Format.DrawYL = List->GetRowHeight(Row, FALSE, FALSE);
				Format.Scaling = String->StringStyleData.TextScale;
				Format.ViewportHeight = ViewportHeight;
				Format.bForcePixelAlignment = !bDisablePixelAligning;
				String->FormatString(Format, FALSE);
			}
		}
	}
}

void UUIComp_ListPresenter::Render_List(FCanvas* Canvas)
{
	UUIList* List = GetOuterUUIList();
	if (bReapplyFormatting)
	{
		RefreshListFormatting();
	}

	FRenderParameters Bounds{};
	const FVector2D ClientRegion = List->GetAvailableListBounds();
	Bounds.DrawX = List->RenderBounds[UIFACE_Left];
	Bounds.DrawY = List->RenderBounds[UIFACE_Top];
	Bounds.DrawXL = ClientRegion.X;
	Bounds.DrawYL = ClientRegion.Y;
	Bounds.Scaling = FVector2D(1.f, 1.f);
	Bounds.ViewportHeight = List->GetViewportWidth() * 0.56249994f;

	if (ShouldDisplayColumnHeaders() && ElementSchema.Cells.Num())
	{
		const FLOAT HeaderHeight = List->GetRowHeight(INDEX_NONE, TRUE, FALSE);
		FRenderParameters Header = Bounds;
		Header.DrawYL = HeaderHeight;
		for (INT Column = 0; Column < ElementSchema.Cells.Num(); ++Column)
		{
			Header.DrawXL = List->GetColumnWidth(Column, TRUE, FALSE);
			if (UUIListString* Label = ElementSchema.Cells(Column).ValueString)
			{
				FRenderParameters Format = Header;
				Format.DrawYL += Format.DrawY;
				Format.Scaling = Label->StringStyleData.TextScale;
				Label->FormatString(Format, FALSE);
				Label->Render(Canvas, Header);
			}
			Header.DrawX += Header.DrawXL + List->CellSpacing.GetValue(List);
		}
		Bounds.DrawY += HeaderHeight + List->HeaderElementSpacing.GetValue(List);
	}

	const INT ItemCount = List->GetItemCount();
	for (INT Visible = 0; Visible < List->MaxVisibleItems; ++Visible)
	{
		const INT Item = List->TopIndex + Visible;
		const INT Row = List->WrapType == LISTWRAP_Smooth && ItemCount > 0 ? Item % ItemCount : Item;
		if (!ListItems.IsValidIndex(Row))
		{
			break;
		}
		Render_ListItem(Canvas, Row, Bounds);
	}
}

void UUIComp_ListPresenter::Render_ListItem(FCanvas* Canvas, INT ItemIndex, FRenderParameters& Bounds)
{
	if (!ListItems.IsValidIndex(ItemIndex))
	{
		return;
	}

	UUIList* List = GetOuterUUIList();
	const FUIListItem& Item = ListItems(ItemIndex);
	const FLOAT Spacing = List->CellSpacing.GetValue(List);
	const UBOOL bColumns = List->CellLinkType == LINKED_Columns;
	const UBOOL bRows = List->CellLinkType == LINKED_Rows;
	const INT ColumnCount = Max(1, List->GetColumnCount());
	const INT GridColumn = ItemIndex % ColumnCount;
	const INT GridRow = ItemIndex / ColumnCount;

	FRenderParameters Overlay = Bounds;
	Overlay.DrawXL = bColumns ? Bounds.DrawXL : List->GetColumnWidth(bRows ? ItemIndex : GridColumn, FALSE, FALSE);
	Overlay.DrawYL = bRows ? Bounds.DrawYL : List->GetRowHeight(bColumns ? ItemIndex : GridRow, FALSE, FALSE);
	const INT State = Item.ElementState;
	if (State < ELEMENT_MAX && ListItemOverlay[State]
		&& (!bOnlyDrawEveryOtherElementOverlay || State == ELEMENT_Selected || (ItemIndex + 1) % 2 == 0))
	{
		Overlay.DrawCoords = ListItemOverlayCoordinates[State];
		ListItemOverlay[State]->Render_Texture(Canvas, Overlay);
	}

	FRenderParameters CellBounds = Bounds;
	CellBounds.bForcePixelAlignment = !bDisablePixelAligning;
	for (INT CellIndex = 0; CellIndex < Item.Cells.Num(); ++CellIndex)
	{
		const INT Column = bColumns ? CellIndex : (bRows ? ItemIndex : GridColumn);
		const INT Row = bRows ? CellIndex : (bColumns ? ItemIndex : GridRow);
		CellBounds.DrawXL = List->GetColumnWidth(Column, FALSE, FALSE);
		CellBounds.DrawYL = List->GetRowHeight(Row, FALSE, FALSE);
		if (const UUIListString* String = Item.Cells(CellIndex).ValueString)
		{
			CellBounds.Scaling = String->StringStyleData.TextScale;
			String->Render(Canvas, CellBounds);
		}
		if (bColumns)
		{
			CellBounds.DrawX += CellBounds.DrawXL + Spacing;
		}
		else if (bRows)
		{
			CellBounds.DrawY += CellBounds.DrawYL + Spacing;
		}
	}

	if (bColumns || (!bRows && GridColumn == ColumnCount - 1))
	{
		Bounds.DrawY += Overlay.DrawYL + Spacing;
		if (!bColumns)
		{
			Bounds.DrawX = List->RenderBounds[UIFACE_Left];
		}
	}
	else
	{
		Bounds.DrawX += Overlay.DrawXL + Spacing;
	}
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

UBOOL UUIComp_ListPresenter::SwapElements(INT FirstItem, INT SecondItem)
{
	if (!ListItems.IsValidIndex(FirstItem) || !ListItems.IsValidIndex(SecondItem))
	{
		return FALSE;
	}

	ListItems.SwapItems(FirstItem, SecondItem);
	return TRUE;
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
	const FName FieldName = List->DataSource.DataStoreField;
	const TScriptInterface<IUIListElementCellProvider> Provider = GetCellSchemaProvider();
	if (!Provider)
	{
		ClearElementSchema();
		return;
	}

	TMap<FName, FString> Tags;
	Provider->GetElementCellTags(FieldName, Tags);
	RefreshSchemaFromTags(Tags);
}

void UUIComp_ContextMenuListPresenter::RefreshElementSchema()
{
	UUIList* List = GetOuterUUIList();
	const FName FieldName = List->DataSource.DataStoreField;
	const TScriptInterface<IUIListElementCellProvider> Provider = GetCellSchemaProvider();
	if (!Provider)
	{
		ClearElementSchema();
		return;
	}

	TMap<FName, FString> Tags;
	Provider->GetElementCellTags(FieldName, Tags);
	static const FName ContextMenuItemTag(TEXT("ContextMenuItems"));
	if (Tags.Remove(ContextMenuItemTag))
	{
		Tags.Set(FieldName, ContextMenuItemTag.ToString());
		RefreshSchemaFromTags(Tags);
	}
}

void UUIComp_ListPresenter::ClearElementSchema()
{
	if (ElementSchema.Cells.Num())
	{
		Modify(FALSE);
		ElementSchema.Cells.Empty();
		ReapplyFormatting();
	}
}

void UUIComp_ListPresenter::RefreshSchemaFromTags(const TMap<FName, FString>& Tags)
{
	UUIList* List = GetOuterUUIList();
	TArray<FUIListElementCellTemplate>& Cells = ElementSchema.Cells;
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

namespace
{
UUITexture** FindPresenterTextureSlot(UUIComp_ListPresenter& Presenter, const UProperty* Property, INT ArrayIndex)
{
	if (Property->GetOuter() != UUIComp_ListPresenter::StaticClass())
	{
		return NULL;
	}

	static const FName ColumnHeaderBackgroundName(TEXT("ColumnHeaderBackground"));
	static const FName ListItemOverlayName(TEXT("ListItemOverlay"));
	const FName PropertyName = Property->GetFName();
	if (PropertyName == ColumnHeaderBackgroundName
		&& ArrayIndex >= 0 && ArrayIndex < ARRAY_COUNT(Presenter.ColumnHeaderBackground))
	{
		return &Presenter.ColumnHeaderBackground[ArrayIndex];
	}
	if (PropertyName == ListItemOverlayName
		&& ArrayIndex >= 0 && ArrayIndex < ARRAY_COUNT(Presenter.ListItemOverlay))
	{
		return &Presenter.ListItemOverlay[ArrayIndex];
	}
	return NULL;
}
}

UBOOL UUIComp_ListPresenter::IsCustomPropertyValueIdentical(UProperty* InProperty,
	const UPropertyValue& NewPropertyValue, INT ArrayIndex)
{
	UUITexture** Slot = FindPresenterTextureSlot(*this, InProperty, ArrayIndex);
	return Slot != NULL && NewPropertyValue.ObjectValue == *Slot;
}

UBOOL UUIComp_ListPresenter::EditorSetPropertyValue(UProperty* InProperty,
	const UPropertyValue& PropertyValue, INT ArrayIndex)
{
	UUITexture** Slot = FindPresenterTextureSlot(*this, InProperty, ArrayIndex);
	if (Slot == NULL)
	{
		return FALSE;
	}

	if (*Slot == NULL)
	{
		Modify(FALSE);
		const EObjectFlags TextureFlags = RF_Transactional
			| (GetFlags() & (RF_Public | RF_Transient | RF_ArchetypeObject));
		*Slot = ConstructObject<UUITexture>(UUITexture::StaticClass(), this, NAME_None, TextureFlags);
	}
	(*Slot)->Modify(FALSE);
	(*Slot)->ImageTexture = Cast<USurface>(PropertyValue.ObjectValue);
	return TRUE;
}

TScriptInterface<IUIListElementCellProvider> UUIComp_ListPresenter::GetCellSchemaProvider() const
{
	UUIList* List = GetOuterUUIList();
	return List->DataProvider ? List->DataProvider->GetElementCellSchemaProvider(List->DataSource.DataStoreField)
		: TScriptInterface<IUIListElementCellProvider>();
}

void UUIComp_ListPresenter::execFindElementIndex(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT(DataSourceIndex);
	P_FINISH;
	INT Found = INDEX_NONE;
	if (DataSourceIndex >= 0)
	{
		for (INT Item = 0; Item < ListItems.Num(); ++Item)
		{
			if (ListItems(Item).DataSource.DataSourceIndex == DataSourceIndex)
			{
				Found = Item;
				break;
			}
		}
	}
	*static_cast<INT*>(Result) = Found;
}

void UUIComp_ListPresenter::execGetCellSchemaProvider(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<TScriptInterface<IUIListElementCellProvider>*>(Result) = GetCellSchemaProvider();
}

void UUIComp_ListPresenter::execShouldAdjustListBounds(FFrame& Stack, RESULT_DECL)
{
	P_GET_BYTE_OPTX(Orientation, UIORIENT_Horizontal);
	P_FINISH;
	const UUIList* List = GetOuterUUIList();
	*static_cast<UBOOL*>(Result) = Orientation == UIORIENT_Horizontal
		? List->ColumnAutoSizeMode == CELLAUTOSIZE_AdjustList
		: (Orientation == UIORIENT_Vertical && List->RowAutoSizeMode == CELLAUTOSIZE_AdjustList);
}

void UUIComp_ListPresenter::execShouldRenderColumnHeaders(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<UBOOL*>(Result) = ShouldDisplayColumnHeaders();
}

void UUIComp_ListPresenter::execEnableColumnHeaderRendering(FFrame& Stack, RESULT_DECL)
{
	P_GET_UBOOL_OPTX(bEnable, TRUE);
	P_FINISH;
	if (bDisplayColumnHeaders != bEnable)
	{
		bDisplayColumnHeaders = bEnable;
		ReapplyFormatting();
	}
}

void UUIComp_ListElementSorter::execResortItems(FFrame& Stack, RESULT_DECL)
{
	P_GET_UBOOL_OPTX(bCaseSensitive, FALSE);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = ResortItems(bCaseSensitive);
}

void UUIComp_ListElementSorter::execSortItems(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT(Column);
	P_GET_UBOOL_OPTX(bSecondary, FALSE);
	P_GET_UBOOL_OPTX(bCaseSensitive, FALSE);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = SortByColumn(Column, bSecondary, bCaseSensitive);
}

void UUIComp_ListElementSorter::execResetSortColumns(FFrame& Stack, RESULT_DECL)
{
	P_GET_UBOOL_OPTX(bResort, TRUE);
	P_FINISH;
	ResetSortColumns(bResort);
}

namespace
{
const Native* FindListPresenterNative(const TCHAR* Name)
{
	static const struct { const TCHAR* Name; Native Function; } Entries[] = {
		{ TEXT("intUUIComp_ListPresenterexecFindElementIndex"), static_cast<Native>(&UUIComp_ListPresenter::execFindElementIndex) },
		{ TEXT("intUUIComp_ListPresenterexecGetCellSchemaProvider"), static_cast<Native>(&UUIComp_ListPresenter::execGetCellSchemaProvider) },
		{ TEXT("intUUIComp_ListPresenterexecShouldAdjustListBounds"), static_cast<Native>(&UUIComp_ListPresenter::execShouldAdjustListBounds) },
		{ TEXT("intUUIComp_ListPresenterexecShouldRenderColumnHeaders"), static_cast<Native>(&UUIComp_ListPresenter::execShouldRenderColumnHeaders) },
		{ TEXT("intUUIComp_ListPresenterexecEnableColumnHeaderRendering"), static_cast<Native>(&UUIComp_ListPresenter::execEnableColumnHeaderRendering) },
	};
	for (const auto& Entry : Entries)
	{
		if (appStrcmp(Name, Entry.Name) == 0)
		{
			return &Entry.Function;
		}
	}
	return NULL;
}

const Native* FindListElementSorterNative(const TCHAR* Name)
{
	static const struct { const TCHAR* Name; Native Function; } Entries[] = {
		{ TEXT("intUUIComp_ListElementSorterexecResortItems"), static_cast<Native>(&UUIComp_ListElementSorter::execResortItems) },
		{ TEXT("intUUIComp_ListElementSorterexecSortItems"), static_cast<Native>(&UUIComp_ListElementSorter::execSortItems) },
		{ TEXT("intUUIComp_ListElementSorterexecResetSortColumns"), static_cast<Native>(&UUIComp_ListElementSorter::execResetSortColumns) },
	};
	for (const auto& Entry : Entries)
	{
		if (appStrcmp(Name, Entry.Name) == 0)
		{
			return &Entry.Function;
		}
	}
	return NULL;
}
}

void InitializeRetailUIComp_ListPresenterRegistrant(INT& Lookup)
{
	UUIComp_ListPresenter::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindListPresenterNative);
}

void InitializeRetailUIComp_ListElementSorterRegistrant(INT& Lookup)
{
	UUIComp_ListElementSorter::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindListElementSorterNative);
}
#endif
