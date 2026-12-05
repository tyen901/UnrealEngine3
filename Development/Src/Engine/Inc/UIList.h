#pragma once

#if UE3_RETAIL_TD
#include "UIObject.h"
#include "UIScreenValueExtent.h"
#include "EngineUIPrivateClasses.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class IUIListElementProvider;
class UUIComp_ListElementSorter;
class UUIComp_ListPresenter;
class UUIScrollbar;

struct FCellHitDetectionInfo
{
	INT HitColumn;
	INT HitRow;
	INT ResizeColumn;
	INT ResizeRow;
};

enum ECellAutoSizeMode : BYTE
{
	CELLAUTOSIZE_None,
	CELLAUTOSIZE_Uniform,
	CELLAUTOSIZE_Constrain,
	CELLAUTOSIZE_AdjustList,
	CELLAUTOSIZE_MAX
};

enum EListWrapBehavior : BYTE
{
	LISTWRAP_None,
	LISTWRAP_Smooth,
	LISTWRAP_Jump,
	LISTWRAP_MAX
};

enum ECellLinkType : BYTE
{
	LINKED_None,
	LINKED_Rows,
	LINKED_Columns,
	LINKED_MAX
};

class UUIList : public UUIObject, public IUIDataStorePublisher
{
public:
	FUIScreenValue_Extent RowHeight;
	FUIScreenValue_Extent MinColumnSize;
	FUIScreenValue_Extent ColumnWidth;
	FUIScreenValue_Extent HeaderCellPadding;
	FUIScreenValue_Extent HeaderElementSpacing;
	FUIScreenValue_Extent CellSpacing;
	FUIScreenValue_Extent CellPadding;
	INT Index;
	INT TopIndex;
	INT MaxVisibleItems;
	INT ColumnCount;
	INT RowCount;
	ECellAutoSizeMode ColumnAutoSizeMode;
	ECellAutoSizeMode RowAutoSizeMode;
	ECellLinkType CellLinkType;
	BYTE WrapType;
	BITFIELD bEnableMultiSelect:1;
	BITFIELD bEnableVerticalScrollbar:1;
	BITFIELD bInitializeScrollbars:1;
	BITFIELD bAllowDisabledItemSelection:1;
	BITFIELD bSingleClickSubmission:1;
	BITFIELD bUpdateItemUnderCursor:1;
	BITFIELD bHoverStateOverridesSelected:1;
	BITFIELD bAllowColumnResizing:1;
	BITFIELD bDisplayDataBindings:1;
	BITFIELD bSortingList:1;
	UUIScrollbar* VerticalScrollbar;
	FUIStyleReference GlobalCellStyle[4];
	FUIStyleReference ColumnHeaderStyle;
	FUIStyleReference ColumnHeaderBackgroundStyle[3];
	FUIStyleReference ItemOverlayStyle[4];
	INT ResizeColumn;
	INT SetIndexMutex;
	INT ValueChangeNotificationMutex;
	FUIDataStoreBinding DataSource;
	TScriptInterface<IUIListElementProvider> DataProvider;
	TArrayNoInit<INT> Items;
	TArrayNoInit<INT> SelectedItems;
	UUIComp_ListElementSorter* SortComponent;
	UUIComp_ListPresenter* CellDataComponent;
	FName SubmitDataSuccessCue;
	FName SubmitDataFailedCue;
	FName DecrementIndexCue;
	FName IncrementIndexCue;
	FName SortAscendingCue;
	FName SortDescendingCue;
	FScriptDelegate __OnSubmitSelection__Delegate;
	FScriptDelegate __OnListElementsSorted__Delegate;

	void Initialize(UUIScene* InOwnerScene, UUIObject* InOwner) override;
	UBOOL AddDockingNode(TArray<FUIDockingNode>& Stack, EUIWidgetFace Face) override;
	void RefreshSceneFormatting() override;
	void Render_Widget(FCanvas* Canvas) override;
	virtual TScriptInterface<IUIListElementProvider> ResolveListElementProvider();
	virtual UBOOL RefreshListData(UBOOL bResolveDataProvider);
	virtual UBOOL PopulateListFromProvider();
	virtual INT InsertElement(INT Element, INT InsertionIndex, UBOOL bSkipSorting);
	virtual INT RemoveElement(INT ItemIndex);
	virtual INT InsertElements(const TArray<INT>& Elements, INT InsertionIndex, UBOOL bSkipSorting);
	virtual INT RemoveElements(const TArray<INT>& Elements);
	virtual void ClearList();
	virtual INT GetItemCount() const;
	INT GetCurrentItem() const;
	UBOOL MoveElement(INT ItemIndex, INT MoveCount);
	virtual INT GetMaxVisibleElementCount() const;
	virtual UBOOL SetIndex(INT NewIndex, UBOOL bClampValue, UBOOL bSkipNotification);
	virtual UBOOL SetTopIndex(INT NewTopIndex, UBOOL bClampValue);
	virtual void NotifyIndexChanged(INT PreviousIndex, INT PlayerIndex);
	void SelectItem(INT ItemIndex, UBOOL bSelect);
	INT GetColumnCount() const;
	INT GetRowCount() const;
	FVector2D GetAvailableListBounds();
	FLOAT GetColumnWidth(INT ColumnIndex, UBOOL bForceAutoSize, UBOOL bIgnoreFormattedExtent);
	virtual FLOAT GetRowHeight(INT RowIndex, UBOOL bHeader, UBOOL bIgnoreFormattedExtent);
	virtual UBOOL CalculateCellHit(const FIntPoint& Cursor, FCellHitDetectionInfo& Hit);
	virtual INT FindItemUnderCursor(UBOOL bRequireVisibleItem);
	virtual void ReapplyFormatting();
	virtual void OnElementsSorted();
	virtual void SubmitSelection(INT PlayerIndex);
	UBOOL ProcessInputKey(const FSubscribedInputEventParameters& EventParms) override;
	UBOOL ShouldDisplayDataBindings() const;
	UBOOL IsElementAutoSizingEnabled() const;
	UBOOL IsElementEnabled(INT ElementIndex);
	UBOOL CanSelectElement(INT ElementIndex);
	void SetActiveCursorUpdate(UBOOL bEnable) override;
	UBOOL ClearCellBinding();
	FString GetElementValue(INT ElementIndex, INT CellIndex) const;
	DECLARE_FUNCTION(execScrollVertical);
	DECLARE_FUNCTION(execRemoveElement);
	DECLARE_FUNCTION(execGetItemCount);
	DECLARE_FUNCTION(execGetMaxVisibleElementCount);
	DECLARE_FUNCTION(execGetMaxNumVisibleRows);
	DECLARE_FUNCTION(execGetMaxNumVisibleColumns);
	DECLARE_FUNCTION(execGetTotalRowCount);
	DECLARE_FUNCTION(execGetTotalColumnCount);
	DECLARE_FUNCTION(execSetColumnCount);
	DECLARE_FUNCTION(execSetRowCount);
	DECLARE_FUNCTION(execGetColumnWidth);
	DECLARE_FUNCTION(execGetRowHeight);
	DECLARE_FUNCTION(execGetClientRegion);
	DECLARE_FUNCTION(execCalculateIndexFromCursorLocation);
	DECLARE_FUNCTION(execGetResizeColumn);
	DECLARE_FUNCTION(execGetSelectedItems);
	DECLARE_FUNCTION(execGetCurrentItem);
	DECLARE_FUNCTION(execGetElementValue);
	DECLARE_FUNCTION(execFindItemIndex);
	DECLARE_FUNCTION(execSetIndex);
	DECLARE_FUNCTION(execSetTopIndex);
	DECLARE_FUNCTION(execIsElementEnabled);
	DECLARE_FUNCTION(execCanSelectElement);
	DECLARE_FUNCTION(execSetHotTracking);
	DECLARE_FUNCTION(execIsHotTrackingEnabled);
	DECLARE_FUNCTION(execSetDataStoreBinding);
	DECLARE_FUNCTION(execGetDataStoreBinding);
	DECLARE_FUNCTION(execRefreshSubscriberValue);
	DECLARE_FUNCTION(execNotifyDataStoreValueUpdated);
	DECLARE_FUNCTION(execGetBoundDataStores);
	DECLARE_FUNCTION(execClearBoundDataStores);
	DECLARE_FUNCTION(execIsElementAutoSizingEnabled);
	DECLARE_FUNCTION(execSaveSubscriberValue);
	DECLARE_FUNCTION(execClearCellBinding);

	UObject* GetUObjectInterfaceUIDataStoreSubscriber() override;
	void SetDataStoreBinding(const FString& MarkupText, INT BindingIndex = INDEX_NONE) override;
	FString GetDataStoreBinding(INT BindingIndex = INDEX_NONE) const override;
	UBOOL RefreshSubscriberValue(INT BindingIndex = INDEX_NONE) override;
	void NotifyDataStoreValueUpdated(UUIDataStore* SourceDataStore, UBOOL bValuesInvalidated,
		FName PropertyTag, UUIDataProvider* SourceProvider, INT ArrayIndex) override;
	void GetBoundDataStores(TArray<UUIDataStore*>& OutBoundDataStores) override;
	void ClearBoundDataStores() override;
	UBOOL SaveSubscriberValue(TArray<UUIDataStore*>& OutBoundDataStores, INT BindingIndex = INDEX_NONE) override;

protected:
	UBOOL BeginSubmitSelection(INT PlayerIndex);
	UBOOL IsInputInside(const FSubscribedInputEventParameters& EventParms);
	UBOOL MoveSelection(UBOOL bForward, UBOOL bPage, UBOOL bHorizontal);
	INT GetResizeColumn(const FCellHitDetectionInfo* ClickedCell);
	UBOOL CallListClickDelegate(FName Name, FScriptDelegate& Delegate, INT PlayerIndex);

public:
	DECLARE_CLASS(UUIList, UUIObject, CLASS_Placeable | CLASS_HasComponents | CLASS_HasInstancedProps, Engine)
};

#endif
