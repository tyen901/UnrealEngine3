#include "EnginePrivate.h"
#include "UIList.h"
#include "UIListPresenter.h"
#include "UIEvent.h"
#include "UIScrollbar.h"
#include "UIScene.h"
#include "UIState.h"
#include "UnCoreNative.h"
#include "UIString.h"

#if UE3_RETAIL_TD
static_assert(sizeof(FUIScreenValue_Extent) == 0x8);
static_assert(sizeof(UUIList) == 0x670);
static_assert(offsetof(UUIList, RowHeight) == 0x3e0);
static_assert(offsetof(UUIList, GlobalCellStyle) == 0x438);
static_assert(offsetof(UUIList, DataSource) == 0x5c4);
static_assert(offsetof(UUIList, DataProvider) == 0x5f4);
static_assert(offsetof(UUIList, SelectedItems) == 0x608);
static_assert(offsetof(UUIList, CellDataComponent) == 0x618);

IMPLEMENT_CLASS(UUIList)

UObject* UUIList::GetUObjectInterfaceUIDataStoreSubscriber()
{
	return this;
}

void UUIList::Initialize(UUIScene* InOwnerScene, UUIObject* InOwner)
{
	if (!VerticalScrollbar)
	{
		VerticalScrollbar = CastChecked<UUIScrollbar>(CreateWidget(this, UUIScrollbar::StaticClass()));
		VerticalScrollbar->ScrollbarOrientation = UIORIENT_Vertical;
		InsertChild(VerticalScrollbar, INDEX_NONE, TRUE);
	}

	Super::Initialize(InOwnerScene, InOwner);
	if (SortComponent)
	{
		SortComponent->ResetSortColumns(FALSE);
	}
}

UBOOL UUIList::AddDockingNode(TArray<FUIDockingNode>& Stack, EUIWidgetFace Face)
{
	return CellDataComponent ? CellDataComponent->AddDockingNode(Stack, Face) : Super::AddDockingNode(Stack, Face);
}

void UUIList::RefreshSceneFormatting()
{
	if (CellDataComponent && CellDataComponent->bReapplyFormatting)
	{
		CellDataComponent->RefreshListFormatting();
	}
}

void UUIList::Render_Widget(FCanvas* Canvas)
{
	if (CellDataComponent)
	{
		CellDataComponent->Render_List(Canvas);
	}
}

TScriptInterface<IUIListElementProvider> UUIList::ResolveListElementProvider()
{
	const TScriptInterface<IUIDataStoreSubscriber> Subscriber(this);
	return DataSource.ResolveMarkup(Subscriber)
		? DataSource.ResolvedDataStore->ResolveListElementProvider(DataSource.DataStoreField.ToString())
		: TScriptInterface<IUIListElementProvider>();
}

UBOOL UUIList::RefreshListData(UBOOL bResolveDataProvider)
{
	if (!DataProvider || bResolveDataProvider)
	{
		DataProvider = ResolveListElementProvider();
		if (CellDataComponent)
		{
			CellDataComponent->RefreshElementSchema();
		}
	}
	ClearList();
	return DataProvider && PopulateListFromProvider();
}

UBOOL UUIList::PopulateListFromProvider()
{
	if (!DataProvider)
	{
		return FALSE;
	}

	TArray<INT> Elements;
	if (DataProvider->GetListElements(DataSource.DataStoreField, Elements) && !Elements.Num() && ShouldDisplayDataBindings())
	{
		Elements.AddItem(0);
	}
	InsertElements(Elements, INDEX_NONE, FALSE);
	return TRUE;
}

UBOOL UUIList::IsInputInside(const FSubscribedInputEventParameters& EventParms)
{
	FVector2D Cursor(0.f, 0.f);
	return !IsMouseButton(EventParms.InputKeyName)
		|| !GetCursorPosition(Cursor, GetScene()) || ContainsPoint(Cursor);
}

UBOOL UUIList::BeginSubmitSelection(INT PlayerIndex)
{
	if (!GIsGame || GetMaxVisibleElementCount() <= 0 || !Items.IsValidIndex(Index))
	{
		return FALSE;
	}

	if (__OnSubmitSelection__Delegate.IsCallable(this))
	{
		struct { UUIList* Sender; INT PlayerIndex; } Params = { this, PlayerIndex };
		ProcessDelegate(ENGINE_OnSubmitSelection, &__OnSubmitSelection__Delegate, &Params);
	}
	if (IsElementEnabled(Index))
	{
		return TRUE;
	}
	if (UUIInteraction* Controller = GetCurrentUIController())
	{
		Controller->PlayUISound(SubmitDataFailedCue, PlayerIndex);
	}
	return FALSE;
}

void UUIList::SubmitSelection(INT PlayerIndex)
{
	if (!BeginSubmitSelection(PlayerIndex))
	{
		return;
	}
	if (UUIInteraction* Controller = GetCurrentUIController())
	{
		Controller->PlayUISound(SubmitDataSuccessCue, PlayerIndex);
	}
	TArray<UUIEvent*> Events;
	ActivateEventByClass(PlayerIndex, UUIEvent_SubmitListData::StaticClass(), this, FALSE, NULL, &Events);
	const INT SelectedItem = Items.IsValidIndex(Index) ? Items(Index) : INDEX_NONE;
	for (INT EventIndex = 0; EventIndex < Events.Num(); ++EventIndex)
	{
		UUIEvent_SubmitListData* Event = CastChecked<UUIEvent_SubmitListData>(Events(EventIndex));
		Event->SelectedItem = SelectedItem;
		Event->PopulateLinkedVariableValues();
	}
}

INT UUIList::GetResizeColumn(const FCellHitDetectionInfo* ClickedCell)
{
	FCellHitDetectionInfo MouseCell;
	if (!ClickedCell)
	{
		FVector2D Cursor(0.f, 0.f);
		if (!GetCursorPosition(Cursor, GetScene())
			|| !CalculateCellHit(FIntPoint(appTrunc(Cursor.X), appTrunc(Cursor.Y)), MouseCell))
		{
			return INDEX_NONE;
		}
		ClickedCell = &MouseCell;
	}
	const INT ResizeIndex = ClickedCell->ResizeColumn;
	return ClickedCell->HitRow == INDEX_NONE
		&& (ResizeIndex == INDEX_NONE || ResizeIndex == GetColumnCount() - 1 || ColumnAutoSizeMode != CELLAUTOSIZE_None)
		? INDEX_NONE : ResizeIndex;
}

UBOOL UUIList::MoveSelection(UBOOL bForward, UBOOL bPage, UBOOL bHorizontal)
{
	const INT ItemsPerLine = bHorizontal
		? (CellLinkType == LINKED_Rows ? MaxVisibleItems : GetColumnCount())
		: (CellLinkType == LINKED_Columns ? MaxVisibleItems : (CellLinkType == LINKED_None ? RowCount : GetRowCount()));
	const INT StepMagnitude = bPage ? GetMaxVisibleElementCount() : 1;
	const INT Count = GetItemCount();
	if (ItemsPerLine <= 0 || StepMagnitude <= 0 || Count < 2)
	{
		return FALSE;
	}
	const ECellLinkType AlignedCells = bHorizontal ? LINKED_Rows : LINKED_Columns;
	if (CellLinkType == AlignedCells)
	{
		if (!bHorizontal)
		{
			SetTopIndex(TopIndex + GetColumnCount() * (bForward ? 1 : -1), TRUE);
		}
		return TRUE;
	}

	INT From = Index;
	INT Step = bForward ? StepMagnitude : -StepMagnitude;
	for (;;)
	{
		const UBOOL bAtBoundary = (CellLinkType == LINKED_None
			|| CellLinkType == (bHorizontal ? LINKED_Rows : LINKED_Columns))
			? From == (bForward ? Count - 1 : 0)
			: From % ItemsPerLine == (bForward ? ItemsPerLine - 1 : 0);
		INT Candidate = Clamp(From + Step, 0, Count - 1);
		if (bAtBoundary)
		{
			if (WrapType == LISTWRAP_None || WrapType == LISTWRAP_MAX)
			{
				return FALSE;
			}
			Candidate = ((bForward ? INDEX_NONE : Count) + Step) % Count;
		}
		if (Candidate == Index || !Items.IsValidIndex(Candidate))
		{
			return FALSE;
		}
		if (bAllowDisabledItemSelection || IsElementEnabled(Candidate))
		{
			SetIndex(Candidate, TRUE, FALSE);
			return TRUE;
		}
		From = Candidate;
		Step = bForward ? 1 : -1;
	}
}

UBOOL UUIList::CallListClickDelegate(FName Name, FScriptDelegate& Delegate, INT PlayerIndex)
{
	if (!Delegate.IsCallable(this))
	{
		return FALSE;
	}
	const UBOOL bReturnsValue = Name == ENGINE_OnClicked;
	struct { UUIScreenObject* Sender; INT PlayerIndex; UBOOL ReturnValue; } Params = { this, PlayerIndex, FALSE };
	ProcessDelegate(Name, &Delegate, &Params);
	return bReturnsValue && Params.ReturnValue;
}

UBOOL UUIList::ProcessInputKey(const FSubscribedInputEventParameters& EventParms)
{
	static const FName Clicked(TEXT("Clicked"));
	static const FName SubmitListSelection(TEXT("SubmitListSelection"));
	static const FName MoveUp(TEXT("MoveSelectionUp"));
	static const FName MoveDown(TEXT("MoveSelectionDown"));
	static const FName MoveLeft(TEXT("MoveSelectionLeft"));
	static const FName MoveRight(TEXT("MoveSelectionRight"));
	static const FName SelectFirst(TEXT("SelectFirstElement"));
	static const FName SelectLast(TEXT("SelectLastElement"));
	static const FName SelectAll(TEXT("SelectAllItems"));
	static const FName PageUp(TEXT("PageUp"));
	static const FName PageDown(TEXT("PageDown"));
	const FName Alias = EventParms.InputAliasName;
	const INT PlayerIndex = EventParms.PlayerIndex;
	const EInputEvent Event = static_cast<EInputEvent>(EventParms.EventType);
	const auto PlayCue = [this, PlayerIndex](FName Cue)
	{
		if (UUIInteraction* Controller = GetCurrentUIController())
		{
			Controller->PlayUISound(Cue, PlayerIndex);
		}
	};

	if (Alias == SubmitListSelection)
	{
		if (Event == IE_Released && IsInputInside(EventParms))
		{
			SubmitSelection(PlayerIndex);
		}
		return TRUE;
	}
	if (Alias == Clicked)
	{
		UClass* PressedState = UUIState_Pressed::StaticClass();
		switch (Event)
		{
		case IE_Pressed:
		case IE_DoubleClick:
		{
			bSortingList = FALSE;
			CallListClickDelegate(ENGINE_OnPressed, __OnPressed__Delegate, PlayerIndex);
			if (Event == IE_DoubleClick)
			{
				CallListClickDelegate(ENGINE_OnDoubleClick, __OnDoubleClick__Delegate, PlayerIndex);
			}
			ActivateStateByClass(PressedState, PlayerIndex);
			if (CellDataComponent && CellDataComponent->ShouldDisplayColumnHeaders())
			{
				FVector2D Cursor(0.f, 0.f);
				FCellHitDetectionInfo Hit;
				if (SortComponent && GetCursorPosition(Cursor, GetScene()) &&
					CalculateCellHit(FIntPoint(appTrunc(Cursor.X), appTrunc(Cursor.Y)), Hit))
				{
					ResizeColumn = GetResizeColumn(&Hit);
					if (ResizeColumn == INDEX_NONE && Hit.HitRow == INDEX_NONE
						&& CellDataComponent->ElementSchema.Cells.IsValidIndex(Hit.HitColumn))
					{
						bSortingList = TRUE;
						if (SortComponent->SortByColumn(Hit.HitColumn, EventParms.bShiftPressed, EventParms.bAltPressed))
						{
							ReapplyFormatting();
						}
					}
				}
				else
				{
					ResizeColumn = GetResizeColumn(NULL);
				}
			}
			if (Event == IE_DoubleClick)
			{
				ActivateEventByClass(PlayerIndex, UUIEvent_OnDoubleClick::StaticClass(), this, FALSE, NULL, NULL);
				if (ResizeColumn == INDEX_NONE && !bSortingList && !bSingleClickSubmission)
				{
					SubmitSelection(PlayerIndex);
				}
			}
			return TRUE;
		}
		case IE_Repeat:
			if (!bSortingList && ResizeColumn == INDEX_NONE)
			{
				CallListClickDelegate(ENGINE_OnPressRepeat, __OnPressRepeat__Delegate, PlayerIndex);
			}
			return TRUE;
		case IE_Released:
			CallListClickDelegate(ENGINE_OnPressRelease, __OnPressRelease__Delegate, PlayerIndex);
			if (HasActiveStateOfClass(PressedState, PlayerIndex, NULL))
			{
				if (!bSortingList && ResizeColumn == INDEX_NONE)
				{
					if (!IsInputInside(EventParms))
					{
						NavigateFocus(NULL, UIFACE_Left, PlayerIndex);
						PlayCue(NavigateLeftCue);
					}
					else
					{
						if (!CallListClickDelegate(ENGINE_OnClicked, __OnClicked__Delegate, PlayerIndex))
						{
							const INT Item = FindItemUnderCursor(TRUE);
							if (Item != INDEX_NONE)
							{
								SetIndex(Item, TRUE, FALSE);
							}
							ActivateEventByClass(PlayerIndex, UUIEvent_OnClick::StaticClass(), this, FALSE, NULL, NULL);
						}
						if (bSingleClickSubmission)
						{
							SubmitSelection(PlayerIndex);
						}
					}
				}
				bSortingList = FALSE;
				ResizeColumn = INDEX_NONE;
				DeactivateStateByClass(PressedState, PlayerIndex);
			}
			return TRUE;
		default:
			break;
		}
	}
	const UBOOL bPrevious = Alias == MoveUp || Alias == MoveLeft || Alias == PageUp;
	const UBOOL bNext = Alias == MoveDown || Alias == MoveRight || Alias == PageDown;
	if (bPrevious || bNext || Alias == SelectFirst || Alias == SelectLast || Alias == SelectAll)
	{
		if (Event != IE_Pressed && Event != IE_Repeat)
		{
			return TRUE;
		}
		const INT Previous = Index;
		if (Alias == SelectAll)
		{
			if (bEnableMultiSelect)
			{
				for (INT ItemIndex = 0; ItemIndex < GetItemCount(); ++ItemIndex)
				{
					SelectItem(ItemIndex, TRUE);
				}
			}
			return TRUE;
		}
		if (Alias == SelectFirst || Alias == SelectLast)
		{
			const INT Endpoint = Alias == SelectFirst ? 0 : GetItemCount() - 1;
			const UBOOL bCloserToEndpoint = Alias == SelectFirst ? Previous > Endpoint : Previous < Endpoint;
			if (GetItemCount() >= 2 && bCloserToEndpoint)
			{
				SetIndex(Endpoint, TRUE, FALSE);
				PlayCue(Alias == SelectFirst ? DecrementIndexCue : IncrementIndexCue);
			}
			return TRUE;
		}
		const UBOOL bHorizontal = Alias == MoveLeft || Alias == MoveRight;
		const UBOOL bPage = Alias == PageUp || Alias == PageDown;
		if (MoveSelection(bNext, bPage, bHorizontal) && Index != Previous)
		{
			PlayCue(bNext ? IncrementIndexCue : DecrementIndexCue);
		}
		else if (Alias == MoveRight || Alias == MoveUp || Alias == PageUp)
		{
			const EUIWidgetFace Face = Alias == MoveRight ? UIFACE_Right
				: UIFACE_Top;
			NavigateFocus(NULL, Face, PlayerIndex);
			PlayCue(Alias == MoveRight ? NavigateRightCue : NavigateUpCue);
		}
		if ((Alias == MoveLeft && CellLinkType == LINKED_Columns) ||
			(Alias == MoveDown && CellLinkType == LINKED_Rows))
		{
			return Super::ProcessInputKey(EventParms);
		}
		return TRUE;
	}
	return Super::ProcessInputKey(EventParms);
}

void UUIList::ReapplyFormatting()
{
	bInitializeScrollbars = TRUE;
	if (CellDataComponent)
	{
		CellDataComponent->ReapplyFormatting();
	}
}

void UUIList::OnElementsSorted()
{
	const INT PreviouslySelectedElement = Items.IsValidIndex(Index) ? Items(Index) : INDEX_NONE;
	if (CellDataComponent)
	{
		TArrayNoInit<FUIListItem>& Rows = CellDataComponent->ListItems;
		Items.Empty(Rows.Num());
		Items.AddZeroed(Rows.Num());
		for (INT Row = 0; Row < Rows.Num(); ++Row)
		{
			Items(Row) = Rows(Row).DataSource.DataSourceIndex;
			for (INT Column = 0; Column < Rows(Row).Cells.Num(); ++Column)
			{
				Rows(Row).Cells(Column).ContainerElementIndex = Row;
			}
		}
		for (INT Selected = SelectedItems.Num() - 1; Selected >= 0; --Selected)
		{
			if (!Items.ContainsItem(SelectedItems(Selected)))
			{
				SelectedItems.Remove(Selected);
			}
		}

		const INT NewIndex = Items.FindItemIndex(PreviouslySelectedElement);
		const UUIScene* Scene = GetScene();
		if (Scene && Scene->bIssuedPreRenderCallback)
		{
			if (NewIndex != INDEX_NONE && !SetIndex(NewIndex, TRUE, TRUE))
			{
				SelectItem(NewIndex, FALSE);
				SelectItem(Index, TRUE);
			}
		}
		else if (NewIndex != Index)
		{
			SelectItem(NewIndex, FALSE);
			SelectItem(Index, TRUE);
		}
	}
	ReapplyFormatting();

	if (__OnListElementsSorted__Delegate.IsCallable(this))
	{
		UUIList* Sender = this;
		ProcessDelegate(ENGINE_OnListElementsSorted, &__OnListElementsSorted__Delegate, &Sender);
	}
}

INT UUIList::InsertElement(INT Element, INT InsertionIndex, UBOOL bSkipSorting)
{
	const INT ItemIndex = CellDataComponent->InsertElement(InsertionIndex, Element);
	if (!Items.IsValidIndex(ItemIndex))
	{
		return INDEX_NONE;
	}

	ReapplyFormatting();
	SetIndex(Index, TRUE, FALSE);
	if (!bSkipSorting && SortComponent)
	{
		SortComponent->ResortItems(FALSE);
		return Items.FindItemIndex(Element);
	}
	return ItemIndex;
}

INT UUIList::InsertElements(const TArray<INT>& Elements, INT InsertionIndex, UBOOL bSkipSorting)
{
	INT Inserted = 0;
	ProcessEvent(FindFunctionChecked(ENGINE_DisableSetIndex), NULL);
	for (INT Index = 0; Index < Elements.Num(); ++Index)
	{
		if (Items.IsValidIndex(CellDataComponent->InsertElement(InsertionIndex, Elements(Index))))
		{
			++Inserted;
		}
	}
	ProcessEvent(FindFunctionChecked(ENGINE_EnableSetIndex), NULL);
	if (Inserted)
	{
		ReapplyFormatting();
		SetIndex(Index, TRUE, FALSE);
		if (!bSkipSorting && SortComponent)
		{
			SortComponent->ResortItems(FALSE);
		}
	}
	return Inserted;
}

UBOOL UUIList::MoveElement(INT ItemIndex, INT MoveCount)
{
	if (!Items.IsValidIndex(ItemIndex) || MoveCount == 0 ||
		MoveCount < -ItemIndex || MoveCount >= Items.Num() - ItemIndex)
	{
		return FALSE;
	}

	const INT NewIndex = ItemIndex + MoveCount;
	if (MoveCount == 1 || MoveCount == -1)
	{
		if (CellDataComponent && !CellDataComponent->SwapElements(ItemIndex, NewIndex))
		{
			return FALSE;
		}

		Items.SwapItems(ItemIndex, NewIndex);
	}
	else
	{
		const INT Element = Items(ItemIndex);
		RemoveElement(ItemIndex);
		InsertElement(Element, NewIndex, FALSE);
	}

	if (Index == ItemIndex)
	{
		SetIndex(NewIndex, TRUE, FALSE);
	}
	return TRUE;
}

INT UUIList::RemoveElement(INT ItemIndex)
{
	const INT Removed = CellDataComponent->RemoveElement(ItemIndex);
	if (!Items.IsValidIndex(Removed))
	{
		return INDEX_NONE;
	}
	const INT Element = Items(Removed);
	Items.Remove(Removed);
	ReapplyFormatting();
	SelectedItems.RemoveItem(Element);
	SetIndex(Index, TRUE, FALSE);
	return ItemIndex;
}

INT UUIList::RemoveElements(const TArray<INT>& Elements)
{
	if (!Items.Num())
	{
		return 0;
	}

	INT Removed = 0;
	ProcessEvent(FindFunctionChecked(ENGINE_DisableSetIndex), NULL);
	for (INT Index = 0; Index < Elements.Num(); ++Index)
	{
		const INT Element = Elements(Index);
		const INT ItemIndex = Items.FindItemIndex(Element);
		if (ItemIndex != INDEX_NONE && RemoveElement(ItemIndex) != INDEX_NONE
			&& !Items.ContainsItem(Element))
		{
			++Removed;
		}
	}
	ProcessEvent(FindFunctionChecked(ENGINE_EnableSetIndex), NULL);
	if (Removed)
	{
		SetIndex(Index, TRUE, FALSE);
	}
	return Removed;
}

INT UUIList::GetItemCount() const
{
	return Items.Num();
}

INT UUIList::GetMaxVisibleElementCount() const
{
	return MaxVisibleItems;
}

INT UUIList::GetColumnCount() const
{
	switch (CellLinkType)
	{
	case LINKED_None: return ColumnCount;
	case LINKED_Rows: return MaxVisibleItems;
	case LINKED_Columns: return CellDataComponent ? CellDataComponent->ElementSchema.Cells.Num() : ColumnCount;
	default: return 0;
	}
}

INT UUIList::GetRowCount() const
{
	switch (CellLinkType)
	{
	case LINKED_None: return ColumnCount > 0 ? appCeil(static_cast<FLOAT>(GetItemCount()) / ColumnCount) : 0;
	case LINKED_Rows: return CellDataComponent ? CellDataComponent->ElementSchema.Cells.Num() : RowCount;
	case LINKED_Columns: return GetItemCount();
	default: return 0;
	}
}

FVector2D UUIList::GetAvailableListBounds()
{
	FVector2D Bounds(GetBounds(UIORIENT_Horizontal, EVALPOS_PixelViewport, FALSE),
		GetBounds(UIORIENT_Vertical, EVALPOS_PixelViewport, FALSE));
	if (VerticalScrollbar && !VerticalScrollbar->bHidden)
	{
		Bounds.X -= VerticalScrollbar->BarWidth.GetValue(VerticalScrollbar);
	}
	if (CellDataComponent && CellDataComponent->ShouldDisplayColumnHeaders()
		&& CellDataComponent->ElementSchema.Cells.Num())
	{
		Bounds.Y -= GetRowHeight(INDEX_NONE, TRUE, FALSE) + HeaderElementSpacing.GetValue(this);
	}
	return Bounds;
}

namespace
{
template <class Visitor>
void VisitSizedListCells(const UUIComp_ListPresenter& Presenter, INT ItemIndex, Visitor&& Visit)
{
	if (Presenter.ListItems.IsValidIndex(ItemIndex))
	{
		const TArray<FUIListElementCell>& Cells = Presenter.ListItems(ItemIndex).Cells;
		for (INT Index = 0; Index < Cells.Num(); ++Index)
		{
			Visit(Cells(Index));
		}
	}
	else
	{
		const TArray<FUIListElementCellTemplate>& Cells = Presenter.ElementSchema.Cells;
		for (INT Index = 0; Index < Cells.Num(); ++Index)
		{
			Visit(Cells(Index));
		}
	}
}
}

FLOAT UUIList::GetColumnWidth(INT ColumnIndex, UBOOL bForceAutoSize, UBOOL bIgnoreFormattedExtent)
{
	FLOAT Width = 0.f;
	if (ColumnAutoSizeMode == CELLAUTOSIZE_Uniform)
	{
		const INT Count = CellLinkType == LINKED_Rows ? GetItemCount() : GetColumnCount();
		if (Count > 0)
		{
			Width = GetAvailableListBounds().X / Count;
		}
	}
	else if (CellDataComponent)
	{
		if ((IsElementAutoSizingEnabled() || bForceAutoSize) && CellLinkType == LINKED_Rows)
		{
			const FLOAT ViewportHeight = GetViewportHeight();
			VisitSizedListCells(*CellDataComponent, ColumnIndex, [&](const FUIListElementCell& Cell)
			{
				const UUIListString& String = *Cell.ValueString;
				const FLOAT Extent = String.StringExtent.X;
				Width = Max(Width, Extent != 0.f && !bIgnoreFormattedExtent
					? Extent : String.GetDominantLineHeight(ViewportHeight));
			});
		}
		else if (CellLinkType == LINKED_Columns && CellDataComponent->ElementSchema.Cells.IsValidIndex(ColumnIndex))
		{
			Width = CellDataComponent->ElementSchema.Cells(ColumnIndex).CellSize.GetValue(this);
		}
	}
	if (Width == 0.f)
	{
		Width = ColumnWidth.GetValue(this);
	}
	return ColumnAutoSizeMode == CELLAUTOSIZE_Uniform ? Width : Max(Width, MinColumnSize.GetValue(this));
}

FLOAT UUIList::GetRowHeight(INT RowIndex, UBOOL bHeader, UBOOL bIgnoreFormattedExtent)
{
	FLOAT Height = 0.f;
	FLOAT TextPadding = 0.f;
	UBOOL bIncludePadding = FALSE;
	if (RowAutoSizeMode == CELLAUTOSIZE_Uniform && !bHeader)
	{
		const INT Count = GetRowCount();
		if (Count > 0)
		{
			Height = GetAvailableListBounds().Y / Count;
		}
	}
	else if (CellDataComponent)
	{
		if (CellLinkType == LINKED_Rows && CellDataComponent->ElementSchema.Cells.IsValidIndex(RowIndex))
		{
			Height = CellDataComponent->ElementSchema.Cells(RowIndex).CellSize.GetValue(this);
		}
		else if (CellLinkType != LINKED_Rows && (IsElementAutoSizingEnabled() || bHeader))
		{
			constexpr FLOAT ReferenceHeight = 768.f;
			constexpr FLOAT ReferenceAspectHeightPerWidth = 0.56249994f;
			const FLOAT TargetHeight = GetViewportWidth() * ReferenceAspectHeightPerWidth;
			VisitSizedListCells(*CellDataComponent, RowIndex, [&](const FUIListElementCell& Cell)
			{
				if (const UUIListString* String = Cell.ValueString)
				{
					const FUICombinedStyleData& Style = String->StringStyleData;
					FLOAT Extent = String->StringExtent.Y;
					if (Extent == 0.f || bIgnoreFormattedExtent)
					{
						Extent = String->GetDominantLineHeight(TargetHeight);
						switch (Style.TextAutoScaling.AutoScaleMode)
						{
						case UIAUTOSCALE_ResolutionBased:
							Extent *= TargetHeight * (1.f / ReferenceHeight);
							break;
						case UIAUTOSCALE_None:
							Extent *= Style.TextScale.Y;
							break;
						}
					}
					Height = Max(Height, Extent);
					TextPadding = Max(TextPadding, 2.f * Style.TextPadding[UIORIENT_Vertical]);
				}
			});
			bIncludePadding = TRUE;
		}
	}
	if (Height == 0.f)
	{
		Height = RowHeight.GetValue(this);
		bIncludePadding = TRUE;
	}
	return bIncludePadding ? Height + TextPadding
		+ (bHeader ? HeaderCellPadding : CellPadding).GetValue(this) : Height;
}

UBOOL UUIList::CalculateCellHit(const FIntPoint& Cursor, FCellHitDetectionInfo& Hit)
{
	const FVector2D PixelPosition(static_cast<FLOAT>(Cursor.X), static_cast<FLOAT>(Cursor.Y));
	if (!ContainsPoint(PixelPosition))
	{
		return FALSE;
	}

	const FVector Local = PixelToWidget(PixelPosition);
	const FLOAT Spacing = CellSpacing.GetValue(this);
	constexpr FLOAT ResizeHandleTolerance = 5.f;
	Hit = { INDEX_NONE, INDEX_NONE, INDEX_NONE, INDEX_NONE };

	FLOAT Right = RenderBounds[UIFACE_Left];
	UBOOL bSearchedColumnResize = FALSE;
	const INT NumColumns = GetColumnCount();
	for (INT Column = 0; Column < NumColumns && (Hit.HitColumn == INDEX_NONE || !bSearchedColumnResize); ++Column)
	{
		Right += GetColumnWidth(Column, FALSE, FALSE);
		if (Hit.HitColumn == INDEX_NONE && Right >= Local.X)
		{
			Hit.HitColumn = Column;
		}
		if (!bSearchedColumnResize)
		{
			if (Abs(Right - Local.X) <= ResizeHandleTolerance)
			{
				Hit.ResizeColumn = Column;
				bSearchedColumnResize = TRUE;
			}
			else
			{
				bSearchedColumnResize = Right > Local.X;
			}
		}
		if (CellLinkType != LINKED_Columns)
		{
			Right += Spacing;
		}
	}

	FLOAT Bottom = RenderBounds[UIFACE_Top];
	UBOOL bSearchedRowResize = FALSE;
	if (CellDataComponent && CellDataComponent->ShouldDisplayColumnHeaders())
	{
		Bottom += GetRowHeight(INDEX_NONE, TRUE, FALSE);
		if (Bottom >= Local.Y)
		{
			return TRUE;
		}
		Bottom += HeaderElementSpacing.GetValue(this);
	}
	const INT NumRows = CellLinkType == LINKED_Columns ? MaxVisibleItems : GetRowCount();
	const INT VisibleRows = CellLinkType == LINKED_None ? RowCount : NumRows;
	for (INT Row = 0; Row < VisibleRows && (Hit.HitRow == INDEX_NONE || !bSearchedRowResize); ++Row)
	{
		Bottom += GetRowHeight(Row, FALSE, FALSE);
		if (Hit.HitRow == INDEX_NONE && Bottom >= Local.Y)
		{
			Hit.HitRow = Row;
		}
		if (!bSearchedRowResize)
		{
			if (Abs(Bottom - Local.Y) <= ResizeHandleTolerance)
			{
				Hit.ResizeRow = Row;
				bSearchedRowResize = TRUE;
			}
			else
			{
				bSearchedRowResize = Bottom > Local.Y;
			}
		}
		if (CellLinkType != LINKED_Rows)
		{
			Bottom += Spacing;
		}
	}
	return TRUE;
}

INT UUIList::FindItemUnderCursor(UBOOL bRequireVisibleItem)
{
	INT Result = INDEX_NONE;
	if (GetItemCount() > 0)
	{
		const UGameUISceneClient* Client = GetSceneClient();
		FCellHitDetectionInfo Hit;
		if (Client && CalculateCellHit(Client->MousePosition, Hit) && Hit.HitRow != INDEX_NONE)
		{
			switch (CellLinkType)
			{
			case LINKED_None: Result = TopIndex + Hit.HitRow * GetColumnCount() + Hit.HitColumn; break;
			case LINKED_Rows: Result = TopIndex + Hit.HitColumn; break;
			case LINKED_Columns: Result = TopIndex + Hit.HitRow; break;
			}
			if (bRequireVisibleItem && !Items.IsValidIndex(Result))
			{
				Result = INDEX_NONE;
			}
		}
	}
	return Result;
}

UBOOL UUIList::SetTopIndex(INT NewTopIndex, UBOOL bClampValue)
{
	const INT ItemCount = GetItemCount();
	const INT VisibleCount = GetMaxVisibleElementCount();
	if (bClampValue && !Items.IsValidIndex(NewTopIndex))
	{
		NewTopIndex = ItemCount > 0 ? Clamp(NewTopIndex, 0, ItemCount - 1) : INDEX_NONE;
	}

	const INT PreviousTopIndex = TopIndex;
	TopIndex = NewTopIndex;
	if (TopIndex + VisibleCount > ItemCount)
	{
		TopIndex = Max(ItemCount - VisibleCount, 0);
	}
	if (TopIndex == PreviousTopIndex)
	{
		return FALSE;
	}

	ReapplyFormatting();
	const INT NewItemCount = GetItemCount();
	const INT NewVisibleCount = GetMaxVisibleElementCount();
	const INT ScrollableItems = NewItemCount - NewVisibleCount;
	VerticalScrollbar->SetMarkerPosition(ScrollableItems > 0 && NewVisibleCount > 0
		? static_cast<FLOAT>(TopIndex) / ScrollableItems : 0.f);
	return TRUE;
}

UBOOL UUIList::SetIndex(INT NewIndex, UBOOL bClampValue, UBOOL bSkipNotification)
{
	const INT PreviousIndex = Index;
	const INT ItemCount = GetItemCount();
	if (bClampValue)
	{
		NewIndex = ItemCount > 0 ? Clamp(NewIndex, 0, ItemCount - 1) : INDEX_NONE;
	}
	else if (!Items.IsValidIndex(NewIndex))
	{
		NewIndex = INDEX_NONE;
	}
	if (NewIndex != INDEX_NONE && !CanSelectElement(NewIndex))
	{
		return FALSE;
	}

	UBOOL bIndexEnabled = FALSE;
	ProcessEvent(FindFunctionChecked(ENGINE_IsSetIndexEnabled), &bIndexEnabled);
	if (!bIndexEnabled)
	{
		return FALSE;
	}

	const UBOOL bChanged = Index != NewIndex;
	Index = NewIndex;
	const INT VisibleCount = GetMaxVisibleElementCount();
	if (Index < 0 || VisibleCount <= 0)
	{
		SetTopIndex(INDEX_NONE, TRUE);
	}
	else if (Index < TopIndex)
	{
		SetTopIndex(Index, bIndexEnabled);
	}
	else if (Index >= TopIndex + VisibleCount)
	{
		SetTopIndex(Index - VisibleCount + 1, bIndexEnabled);
	}
	else if (TopIndex > 0 && NewIndex > ItemCount)
	{
		SetTopIndex(ItemCount - VisibleCount - 1, bIndexEnabled);
	}
	else if (TopIndex == INDEX_NONE)
	{
		SetTopIndex(0, bIndexEnabled);
	}

	if (bChanged)
	{
		SelectItem(PreviousIndex, FALSE);
		SelectItem(Index, TRUE);
		if (!bSkipNotification)
		{
			UBOOL bNotify = FALSE;
			ProcessEvent(FindFunctionChecked(ENGINE_IsValueChangeNotificationEnabled), &bNotify);
			if (bNotify)
			{
				NotifyIndexChanged(PreviousIndex, GetBestPlayerIndex());
			}
		}
	}
	else if (Items.IsValidIndex(Index) && !SelectedItems.ContainsItem(Items(Index)))
	{
		SelectItem(Index, TRUE);
	}
	return bChanged;
}

void UUIList::NotifyIndexChanged(INT PreviousIndex, INT PlayerIndex)
{
	NotifyValueChanged(PlayerIndex);
	if (GIsGame)
	{
		TArray<UUIEvent*> Activated;
		ActivateEventByClass(PlayerIndex, UUIEvent_ListIndexChanged::StaticClass(), this, FALSE, NULL, &Activated);
		for (INT EventIndex = 0; EventIndex < Activated.Num(); ++EventIndex)
		{
			UUIEvent_ListIndexChanged* Event = CastChecked<UUIEvent_ListIndexChanged>(Activated(EventIndex));
			Event->PreviousIndex = PreviousIndex;
			Event->CurrentIndex = Index;
			Event->PopulateLinkedVariableValues();
		}
	}
}

void UUIList::SelectItem(INT ItemIndex, UBOOL bSelect)
{
	bSelect = bSelect && CanSelectElement(ItemIndex);
	if (!CellDataComponent || !Items.IsValidIndex(ItemIndex))
	{
		return;
	}

	EUIListElementState State = ELEMENT_Normal;
	if (bUpdateItemUnderCursor && (!bSelect || bHoverStateOverridesSelected)
		&& FindItemUnderCursor(TRUE) == ItemIndex)
	{
		State = ELEMENT_UnderCursor;
	}
	else if (bSelect)
	{
		State = ELEMENT_Selected;
	}
	else if (Index == ItemIndex)
	{
		State = ELEMENT_Active;
	}
	if (CellDataComponent->SetElementState(ItemIndex, State))
	{
		RequestSceneUpdate(FALSE, TRUE, FALSE, FALSE);
	}
	if (bSelect)
	{
		SelectedItems.AddItem(Items(ItemIndex));
	}
	else
	{
		SelectedItems.RemoveItem(Items(ItemIndex));
	}
}

void UUIList::ClearList()
{
	const TArray<INT> Elements = Items;
	RemoveElements(Elements);
}

UBOOL UUIList::ShouldDisplayDataBindings() const
{
	return bDisplayDataBindings && (!GIsGame || GetDefaultUIController()->GetDefaultSceneClient()->bRenderDebugInfo);
}

UBOOL UUIList::IsElementAutoSizingEnabled() const
{
	const UBOOL bSizeColumns = ColumnAutoSizeMode == CELLAUTOSIZE_Constrain || ColumnAutoSizeMode == CELLAUTOSIZE_AdjustList;
	const UBOOL bSizeRows = RowAutoSizeMode == CELLAUTOSIZE_Constrain || RowAutoSizeMode == CELLAUTOSIZE_AdjustList;
	switch (CellLinkType)
	{
	case LINKED_None:
		return bSizeColumns || bSizeRows;
	case LINKED_Rows:
		return bSizeColumns;
	case LINKED_Columns:
		return bSizeRows;
	default:
		return FALSE;
	}
}

UBOOL UUIList::IsElementEnabled(INT ElementIndex)
{
	return !DataProvider || !Items.IsValidIndex(ElementIndex) ||
		DataProvider->IsElementEnabled(DataSource.DataStoreField, Items(ElementIndex));
}

UBOOL UUIList::CanSelectElement(INT ElementIndex)
{
	return Items.IsValidIndex(ElementIndex) &&
		(bAllowDisabledItemSelection || IsElementEnabled(ElementIndex));
}

DECLARE_FUNCTION(UUIList::execIsElementEnabled)
{
	P_GET_INT(ElementIndex);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = IsElementEnabled(ElementIndex);
}

DECLARE_FUNCTION(UUIList::execCanSelectElement)
{
	P_GET_INT(ElementIndex);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = CanSelectElement(ElementIndex);
}

void UUIList::SetDataStoreBinding(const FString& MarkupText, INT BindingIndex)
{
	if (BindingIndex >= FIRST_DEFAULT_DATABINDING_INDEX)
	{
		SetDefaultDataStoreBinding(MarkupText, BindingIndex);
	}
	else if (DataSource.MarkupString != MarkupText)
	{
		Modify(FALSE);
		DataSource.MarkupString = MarkupText;
		RefreshSubscriberValue(BindingIndex);
	}
}

FString UUIList::GetDataStoreBinding(INT BindingIndex) const
{
	if (BindingIndex >= FIRST_DEFAULT_DATABINDING_INDEX)
	{
		return GetDefaultDataStoreBinding(BindingIndex);
	}
	return DataSource.MarkupString;
}

UBOOL UUIList::RefreshSubscriberValue(INT BindingIndex)
{
	if (__OnRefreshSubscriberValue__Delegate.IsCallable(this))
	{
		struct
		{
			UUIObject* Sender;
			INT BindingIndex;
			UBOOL ReturnValue;
		} Params = { this, BindingIndex, FALSE };
		ProcessDelegate(ENGINE_OnRefreshSubscriberValue, &__OnRefreshSubscriberValue__Delegate, &Params);
		if (Params.ReturnValue)
		{
			return TRUE;
		}
	}
	if (BindingIndex >= FIRST_DEFAULT_DATABINDING_INDEX)
	{
		return RefreshDefaultDataStoreBinding(BindingIndex);
	}

	const UBOOL bDispatchUpdates = DataSource.ResolvedDataStore || Items.Num() != 0;
	ProcessEvent(FindFunctionChecked(ENGINE_IncrementAllMutexes), NULL);
	if (RefreshListData(TRUE) && DataSource.ResolvedDataStore)
	{
		FUIProviderFieldValue Selection{};
		const UBOOL bHasSelection = DataSource.GetBindingValue(Selection) && Selection.ArrayValue.Num() != 0;
		UBOOL bDispatchImmediately = FALSE;
		ProcessEvent(FindFunctionChecked(ENGINE_DecrementAllMutexes), &bDispatchImmediately);
		if (bHasSelection)
		{
			SetIndex(Items.FindItemIndex(Selection.ArrayValue(0)), TRUE, FALSE);
			for (INT ItemIndex = 0; ItemIndex < Items.Num(); ++ItemIndex)
			{
				SelectItem(ItemIndex, Selection.ArrayValue.ContainsItem(Items(ItemIndex)));
			}
			return TRUE;
		}

		SetIndex(Index, TRUE, FALSE);
		return FALSE;
	}

	UBOOL bNotify = bDispatchUpdates;
	ProcessEvent(FindFunctionChecked(ENGINE_DecrementAllMutexes), &bNotify);
	return FALSE;
}

void UUIList::NotifyDataStoreValueUpdated(UUIDataStore* SourceDataStore, UBOOL bValuesInvalidated,
	FName PropertyTag, UUIDataProvider*, INT)
{
	if (SourceDataStore != DataSource.ResolvedDataStore
		|| (PropertyTag != NAME_None && PropertyTag != DataSource.DataStoreField))
	{
		return;
	}
	if (bValuesInvalidated)
	{
		RefreshSubscriberValue(DataSource.BindingIndex);
		return;
	}

	if (!DataProvider)
	{
		DataProvider = ResolveListElementProvider();
		if (CellDataComponent)
		{
			CellDataComponent->RefreshElementSchema();
		}
	}
	if (!DataProvider)
	{
		return;
	}

	ProcessEvent(FindFunctionChecked(ENGINE_DisableSetIndex), NULL);
	TArray<INT> Elements;
	if (DataProvider->GetListElements(DataSource.DataStoreField, Elements))
	{
		if (Elements.Num())
		{
			for (INT ElementIndex = Items.Num(); ElementIndex < Elements.Num(); ++ElementIndex)
			{
				InsertElement(Elements(ElementIndex), ElementIndex, ElementIndex + 1 < Elements.Num());
			}
		}
		else
		{
			ClearList();
		}
	}
	ProcessEvent(FindFunctionChecked(ENGINE_EnableSetIndex), NULL);

	if (!Items.Num() && Index != INDEX_NONE)
	{
		SetIndex(INDEX_NONE, FALSE, FALSE);
	}
	else if (Items.Num() && Index == INDEX_NONE)
	{
		FUIProviderFieldValue Selection{};
		const INT FirstIndex = DataSource.GetBindingValue(Selection) && Selection.ArrayValue.Num()
			? Selection.ArrayValue(0) : 0;
		if (!SetIndex(FirstIndex, TRUE, FALSE))
		{
			SelectItem(FirstIndex, TRUE);
		}
	}
}

UBOOL UUIList::SaveSubscriberValue(TArray<UUIDataStore*>& OutBoundDataStores, INT)
{
	FUIProviderFieldValue Value{};
	Value.PropertyTag = DataSource.DataStoreField;
	Value.PropertyType = DATATYPE_Collection;
	Value.ArrayValue = SelectedItems;
	GetBoundDataStores(OutBoundDataStores);
	return DataSource.SetBindingValue(Value);
}

void UUIList::GetBoundDataStores(TArray<UUIDataStore*>& OutBoundDataStores)
{
	GetDefaultBoundDataStores(OutBoundDataStores);
	if (DataSource.ResolvedDataStore)
	{
		OutBoundDataStores.AddUniqueItem(DataSource.ResolvedDataStore);
	}
	if (CellDataComponent)
	{
		CellDataComponent->GetBoundDataStores(OutBoundDataStores);
	}
}

void UUIList::ClearBoundDataStores()
{
	TArray<FUIDataStoreBinding*> Bindings;
	GetDataStoreBindings(Bindings);
	for (INT Index = 0; Index < Bindings.Num(); ++Index)
	{
		Bindings(Index)->ClearDataBinding();
	}

	TArray<UUIDataStore*> BoundDataStores;
	GetBoundDataStores(BoundDataStores);
	const TScriptInterface<IUIDataStoreSubscriber> Subscriber(this);
	for (INT Index = 0; Index < BoundDataStores.Num(); ++Index)
	{
		BoundDataStores(Index)->eventSubscriberDetached(Subscriber);
	}
}
void UUIList::SetActiveCursorUpdate(UBOOL bEnable)
{
	Super::SetActiveCursorUpdate(bEnable);
	bUpdateItemUnderCursor = bEnable;
	if (!bEnable && CellDataComponent)
	{
		const INT ItemIndex = FindItemUnderCursor(TRUE);
		if (Items.IsValidIndex(ItemIndex))
		{
			CellDataComponent->SetElementState(ItemIndex, SelectedItems.ContainsItem(Items(ItemIndex))
				? ELEMENT_Selected : (ItemIndex == Index ? ELEMENT_Active : ELEMENT_Normal));
		}
	}
}

UBOOL UUIList::ClearCellBinding()
{
	if (!CellDataComponent || !CellDataComponent->ElementSchema.Cells.Num())
	{
		return FALSE;
	}
	CellDataComponent->ClearElementSchema();
	RefreshListData(FALSE);
	return TRUE;
}

FString UUIList::GetElementValue(INT ElementIndex, INT CellIndex) const
{
	if (CellDataComponent && CellDataComponent->ListItems.IsValidIndex(ElementIndex))
	{
		const TArray<FUIListElementCell>& Cells = CellDataComponent->ListItems(ElementIndex).Cells;
		const INT Column = CellIndex == INDEX_NONE ? 0 : CellIndex;
		if (Cells.IsValidIndex(Column) && Cells(Column).ValueString)
		{
			return Cells(Column).ValueString->GetValue(TRUE);
		}
	}
	return FString();
}

void UUIList::execScrollVertical(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UUIScrollbar, Sender);
	P_GET_FLOAT(PositionChange);
	P_GET_UBOOL_OPTX(bMaxed, FALSE);
	P_FINISH;
	UBOOL bResult = FALSE;
	if (Sender)
	{
		const INT VisibleRows = CellLinkType == LINKED_Columns ? MaxVisibleItems
			: (CellLinkType == LINKED_Rows ? GetRowCount() : RowCount);
		const INT Top = bMaxed ? (PositionChange < 0.f ? 0 : GetItemCount() - VisibleRows)
			: TopIndex + appRound(PositionChange);
		if (Top != INDEX_NONE)
		{
			bResult = SetTopIndex(Top, TRUE);
			if (bResult)
			{
				ReapplyFormatting();
			}
		}
	}
	*static_cast<UBOOL*>(Result) = bResult;
}

void UUIList::execRemoveElement(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT(Element);
	P_FINISH;
	*static_cast<INT*>(Result) = RemoveElement(Element);
}

void UUIList::execGetItemCount(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<INT*>(Result) = GetItemCount();
}

void UUIList::execGetMaxVisibleElementCount(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<INT*>(Result) = GetMaxVisibleElementCount();
}

void UUIList::execGetMaxNumVisibleRows(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<INT*>(Result) = CellLinkType == LINKED_Columns ? MaxVisibleItems
		: (CellLinkType == LINKED_Rows ? GetRowCount() : RowCount);
}

void UUIList::execGetMaxNumVisibleColumns(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<INT*>(Result) = GetColumnCount();
}

void UUIList::execGetTotalRowCount(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<INT*>(Result) = CellLinkType == LINKED_None ? RowCount : GetRowCount();
}

void UUIList::execGetTotalColumnCount(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<INT*>(Result) = CellLinkType == LINKED_Rows ? GetItemCount() : GetColumnCount();
}

void UUIList::execSetColumnCount(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT(Count);
	P_FINISH;
	ColumnCount = Count;
	ReapplyFormatting();
}

void UUIList::execSetRowCount(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT(Count);
	P_FINISH;
	RowCount = Count;
	ReapplyFormatting();
}

void UUIList::execGetColumnWidth(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT_OPTX(Column, INDEX_NONE);
	P_GET_UBOOL_OPTX(bHeader, FALSE);
	P_GET_UBOOL_OPTX(bIgnoreFormattedExtent, FALSE);
	P_FINISH;
	*static_cast<FLOAT*>(Result) = GetColumnWidth(Column, bHeader, bIgnoreFormattedExtent);
}

void UUIList::execGetRowHeight(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT_OPTX(Row, INDEX_NONE);
	P_GET_UBOOL_OPTX(bHeader, FALSE);
	P_GET_UBOOL_OPTX(bIgnoreFormattedExtent, FALSE);
	P_FINISH;
	*static_cast<FLOAT*>(Result) = GetRowHeight(Row, bHeader, bIgnoreFormattedExtent);
}

void UUIList::execGetClientRegion(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<FVector2D*>(Result) = GetAvailableListBounds();
}

void UUIList::execCalculateIndexFromCursorLocation(FFrame& Stack, RESULT_DECL)
{
	P_GET_UBOOL_OPTX(bRequireValid, TRUE);
	P_FINISH;
	*static_cast<INT*>(Result) = FindItemUnderCursor(bRequireValid);
}

void UUIList::execGetResizeColumn(FFrame& Stack, RESULT_DECL)
{
	P_GET_STRUCT_OPTX_REF(FCellHitDetectionInfo, ClickedCell, FCellHitDetectionInfo());
	P_FINISH;
	*static_cast<INT*>(Result) = GetResizeColumn(pClickedCell);
}

void UUIList::execGetSelectedItems(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<TArray<INT>*>(Result) = SelectedItems;
}

INT UUIList::GetCurrentItem() const
{
	return Items.IsValidIndex(Index) ? Items(Index) : INDEX_NONE;
}

void UUIList::execGetCurrentItem(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<INT*>(Result) = GetCurrentItem();
}

void UUIList::execGetElementValue(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT(ElementIndex);
	P_GET_INT_OPTX(CellIndex, INDEX_NONE);
	P_FINISH;
	*static_cast<FString*>(Result) = GetElementValue(ElementIndex, CellIndex);
}

void UUIList::execFindItemIndex(FFrame& Stack, RESULT_DECL)
{
	P_GET_STR(ItemValue);
	P_GET_INT_OPTX(CellIndex, INDEX_NONE);
	P_FINISH;
	INT Found = INDEX_NONE;
	for (INT ItemIndex = 0; ItemIndex < GetItemCount(); ++ItemIndex)
	{
		const FString Value = GetElementValue(ItemIndex, CellIndex);
		if (Value.Len() && appStricmp(*Value, *ItemValue) == 0)
		{
			Found = ItemIndex;
			break;
		}
	}
	*static_cast<INT*>(Result) = Found;
}

void UUIList::execSetIndex(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT(Index);
	P_GET_UBOOL_OPTX(bClamp, FALSE);
	P_GET_UBOOL_OPTX(bSkip, FALSE);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = SetIndex(Index, bClamp, bSkip);
}

void UUIList::execSetTopIndex(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT(Index);
	P_GET_UBOOL_OPTX(bClamp, FALSE);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = SetTopIndex(Index, bClamp);
}

void UUIList::execSetHotTracking(FFrame& Stack, RESULT_DECL)
{
	P_GET_UBOOL(bEnable);
	P_FINISH;
	SetActiveCursorUpdate(bEnable);
}

void UUIList::execIsHotTrackingEnabled(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<UBOOL*>(Result) = bUpdateItemUnderCursor;
}

void UUIList::execSetDataStoreBinding(FFrame& Stack, RESULT_DECL)
{
	P_GET_STR(MarkupText);
	P_GET_INT_OPTX(BindingIndex, INDEX_NONE);
	P_FINISH;
	SetDataStoreBinding(MarkupText, BindingIndex);
}

void UUIList::execGetDataStoreBinding(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT_OPTX(BindingIndex, INDEX_NONE);
	P_FINISH;
	*static_cast<FString*>(Result) = GetDataStoreBinding(BindingIndex);
}

void UUIList::execRefreshSubscriberValue(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT_OPTX(BindingIndex, INDEX_NONE);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = RefreshSubscriberValue(BindingIndex);
}

void UUIList::execNotifyDataStoreValueUpdated(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UUIDataStore, Store);
	P_GET_UBOOL(bValuesInvalidated);
	P_GET_NAME(PropertyTag);
	P_GET_OBJECT(UUIDataProvider, Provider);
	P_GET_INT(ArrayIndex);
	P_FINISH;
	NotifyDataStoreValueUpdated(Store, bValuesInvalidated, PropertyTag, Provider, ArrayIndex);
}

void UUIList::execGetBoundDataStores(FFrame& Stack, RESULT_DECL)
{
	P_GET_TARRAY_REF(UUIDataStore*, Stores);
	P_FINISH;
	GetBoundDataStores(Stores);
}

void UUIList::execClearBoundDataStores(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	ClearBoundDataStores();
}

void UUIList::execIsElementAutoSizingEnabled(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<UBOOL*>(Result) = IsElementAutoSizingEnabled();
}

void UUIList::execSaveSubscriberValue(FFrame& Stack, RESULT_DECL)
{
	P_GET_TARRAY_REF(UUIDataStore*, Stores);
	P_GET_INT_OPTX(BindingIndex, INDEX_NONE);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = SaveSubscriberValue(Stores, BindingIndex);
}

void UUIList::execClearCellBinding(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<UBOOL*>(Result) = ClearCellBinding();
}

namespace
{
const Native* FindUIListNative(const TCHAR* Name)
{
	static const struct { const TCHAR* Name; Native Function; } Entries[] = {
		{ TEXT("intUUIListexecClearCellBinding"), static_cast<Native>(&UUIList::execClearCellBinding) },
		{ TEXT("intUUIListexecSaveSubscriberValue"), static_cast<Native>(&UUIList::execSaveSubscriberValue) },
		{ TEXT("intUUIListexecIsElementAutoSizingEnabled"), static_cast<Native>(&UUIList::execIsElementAutoSizingEnabled) },
		{ TEXT("intUUIListexecClearBoundDataStores"), static_cast<Native>(&UUIList::execClearBoundDataStores) },
		{ TEXT("intUUIListexecGetBoundDataStores"), static_cast<Native>(&UUIList::execGetBoundDataStores) },
		{ TEXT("intUUIListexecNotifyDataStoreValueUpdated"), static_cast<Native>(&UUIList::execNotifyDataStoreValueUpdated) },
		{ TEXT("intUUIListexecRefreshSubscriberValue"), static_cast<Native>(&UUIList::execRefreshSubscriberValue) },
		{ TEXT("intUUIListexecGetDataStoreBinding"), static_cast<Native>(&UUIList::execGetDataStoreBinding) },
		{ TEXT("intUUIListexecSetDataStoreBinding"), static_cast<Native>(&UUIList::execSetDataStoreBinding) },
		{ TEXT("intUUIListexecIsHotTrackingEnabled"), static_cast<Native>(&UUIList::execIsHotTrackingEnabled) },
		{ TEXT("intUUIListexecSetHotTracking"), static_cast<Native>(&UUIList::execSetHotTracking) },
		{ TEXT("intUUIListexecCanSelectElement"), static_cast<Native>(&UUIList::execCanSelectElement) },
		{ TEXT("intUUIListexecIsElementEnabled"), static_cast<Native>(&UUIList::execIsElementEnabled) },
		{ TEXT("intUUIListexecSetTopIndex"), static_cast<Native>(&UUIList::execSetTopIndex) },
		{ TEXT("intUUIListexecSetIndex"), static_cast<Native>(&UUIList::execSetIndex) },
		{ TEXT("intUUIListexecFindItemIndex"), static_cast<Native>(&UUIList::execFindItemIndex) },
		{ TEXT("intUUIListexecGetElementValue"), static_cast<Native>(&UUIList::execGetElementValue) },
		{ TEXT("intUUIListexecGetCurrentItem"), static_cast<Native>(&UUIList::execGetCurrentItem) },
		{ TEXT("intUUIListexecGetSelectedItems"), static_cast<Native>(&UUIList::execGetSelectedItems) },
		{ TEXT("intUUIListexecGetResizeColumn"), static_cast<Native>(&UUIList::execGetResizeColumn) },
		{ TEXT("intUUIListexecCalculateIndexFromCursorLocation"), static_cast<Native>(&UUIList::execCalculateIndexFromCursorLocation) },
		{ TEXT("intUUIListexecGetClientRegion"), static_cast<Native>(&UUIList::execGetClientRegion) },
		{ TEXT("intUUIListexecGetRowHeight"), static_cast<Native>(&UUIList::execGetRowHeight) },
		{ TEXT("intUUIListexecGetColumnWidth"), static_cast<Native>(&UUIList::execGetColumnWidth) },
		{ TEXT("intUUIListexecSetRowCount"), static_cast<Native>(&UUIList::execSetRowCount) },
		{ TEXT("intUUIListexecSetColumnCount"), static_cast<Native>(&UUIList::execSetColumnCount) },
		{ TEXT("intUUIListexecGetTotalColumnCount"), static_cast<Native>(&UUIList::execGetTotalColumnCount) },
		{ TEXT("intUUIListexecGetTotalRowCount"), static_cast<Native>(&UUIList::execGetTotalRowCount) },
		{ TEXT("intUUIListexecGetMaxNumVisibleColumns"), static_cast<Native>(&UUIList::execGetMaxNumVisibleColumns) },
		{ TEXT("intUUIListexecGetMaxNumVisibleRows"), static_cast<Native>(&UUIList::execGetMaxNumVisibleRows) },
		{ TEXT("intUUIListexecGetMaxVisibleElementCount"), static_cast<Native>(&UUIList::execGetMaxVisibleElementCount) },
		{ TEXT("intUUIListexecGetItemCount"), static_cast<Native>(&UUIList::execGetItemCount) },
		{ TEXT("intUUIListexecRemoveElement"), static_cast<Native>(&UUIList::execRemoveElement) },
		{ TEXT("intUUIListexecScrollVertical"), static_cast<Native>(&UUIList::execScrollVertical) },
	};
	static_assert(ARRAY_COUNT(Entries) == 34);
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

void InitializeRetailUIListRegistrant(INT& Lookup)
{
	UUIList::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindUIListNative);
}
#endif
