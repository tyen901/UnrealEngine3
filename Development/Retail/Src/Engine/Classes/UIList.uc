class UIList extends UIObject
	native(UserInterface)
	placeable
	implements(UIDataStorePublisher);

enum ECellAutoSizeMode
{
	CELLAUTOSIZE_None,
	CELLAUTOSIZE_Uniform,
	CELLAUTOSIZE_Constrain,
	CELLAUTOSIZE_AdjustList
};

enum ECellLinkType
{
	LINKED_None,
	LINKED_Rows,
	LINKED_Columns
};

enum EListWrapBehavior
{
	LISTWRAP_None,
	LISTWRAP_Smooth,
	LISTWRAP_Jump
};

const ResizeBufferPixels=5;

struct native export CellHitDetectionInfo
{
	var int HitColumn, HitRow, ResizeColumn, ResizeRow;
};

var(Presentation) UIScreenValue_Extent RowHeight, MinColumnSize, ColumnWidth, HeaderCellPadding, HeaderElementSpacing, CellSpacing, CellPadding;
var transient int Index, TopIndex;
var(Presentation) transient editconst duplicatetransient int MaxVisibleItems;
var(List) int ColumnCount, RowCount;
var(List) ECellAutoSizeMode ColumnAutoSizeMode, RowAutoSizeMode;
var(List) ECellLinkType CellLinkType;
var(Presentation) EListWrapBehavior WrapType;
var(List) bool bEnableMultiSelect, bEnableVerticalScrollbar;
var transient bool bInitializeScrollbars;
var(List) bool bAllowDisabledItemSelection, bSingleClickSubmission, bUpdateItemUnderCursor, bHoverStateOverridesSelected, bAllowColumnResizing;
var(Debug) transient bool bDisplayDataBindings;
var const transient bool bSortingList;
var UIScrollbar VerticalScrollbar;
var UIStyleReference GlobalCellStyle[4], ColumnHeaderStyle, ColumnHeaderBackgroundStyle[3], ItemOverlayStyle[4];
var const transient int ResizeColumn;
var transient int SetIndexMutex, ValueChangeNotificationMutex;
var(Data) UIDataStoreBinding DataSource;
var const transient UIListElementProvider DataProvider;
var const transient array<int> Items;
var transient array<int> SelectedItems;
var(Presentation) export editinline UIComp_ListElementSorter SortComponent;
var(Data) export editinline UIComp_ListPresenter CellDataComponent;
var(Sound) name SubmitDataSuccessCue, SubmitDataFailedCue, DecrementIndexCue, IncrementIndexCue, SortAscendingCue, SortDescendingCue;

public delegate OnSubmitSelection(UIList Sender, optional int PlayerIndex);

public delegate OnListElementsSorted(UIList Sender);

native final public function bool ScrollVertical(UIScrollbar Sender, float PositionChange, optional bool bPositionMaxed);

native public function int RemoveElement(int ElementToRemove);

native public function int GetItemCount();

native public function int GetMaxVisibleElementCount();

native final public function int GetMaxNumVisibleRows();

native final public function int GetMaxNumVisibleColumns();

native final public function int GetTotalRowCount();

native final public function int GetTotalColumnCount();

native final public function SetColumnCount(int NewColumnCount);

native final public function SetRowCount(int NewRowCount);

native final public function float GetColumnWidth(
	optional int ColumnIndex,
	optional bool bColHeader,
	optional bool bReturnUnformattedValue
);

native public function float GetRowHeight(
	optional int RowIndex,
	optional bool bColHeader,
	optional bool bReturnUnformattedValue
);

native public function Vector2D GetClientRegion();

native public function int CalculateIndexFromCursorLocation(optional bool bRequireValidIndex);

native public function int GetResizeColumn(const optional out CellHitDetectionInfo ClickedCell);

native final public function array<int> GetSelectedItems();

native final public function int GetCurrentItem();

native final public function string GetElementValue(int ElementIndex, optional int CellIndex);

native final public function int FindItemIndex(string ItemValue, optional int CellIndex);

native final public function bool SetIndex(int NewIndex, optional bool bClampValue, optional bool bSkipNotification);

native final public function bool SetTopIndex(int NewTopIndex, optional bool bClampValue);

native final public function bool IsElementEnabled(int ElementIndex);

native final public function bool CanSelectElement(int ElementIndex);

native final public function SetHotTracking(bool bShouldUpdateItemUnderCursor);

native final public function bool IsHotTrackingEnabled();

native final public function SetDataStoreBinding(string MarkupText, optional int BindingIndex);

native final public function string GetDataStoreBinding(optional int BindingIndex);

native final public function bool RefreshSubscriberValue(optional int BindingIndex);

native final public function NotifyDataStoreValueUpdated(
	UIDataStore SourceDataStore,
	bool bValuesInvalidated,
	name PropertyTag,
	UIDataProvider SourceProvider,
	int ArrayIndex
);

native final public function GetBoundDataStores(out array<UIDataStore> out_BoundDataStores);

native final public function ClearBoundDataStores();

native final public function bool IsElementAutoSizingEnabled();

native public function bool SaveSubscriberValue(out array<UIDataStore> out_BoundDataStores, optional int BindingIndex);

protected final function OnSetListIndex(UIAction_SetListIndex Action)
{
	local int OutputLinkIndex;

	if (Action != None)
	{
		if (!SetIndex(Action.NewIndex, Action.bClampInvalidValues, (!Action.bActivateListChangeEvent)))
		{
			OutputLinkIndex = 1;
		}
		if (!Action.OutputLinks[OutputLinkIndex].bDisabled)
		{
			Action.OutputLinks[OutputLinkIndex].bHasImpulse = true;
		}
	}
}

public function OnGetTextValue(UIAction_GetTextValue Action)
{
	Action.StringValue = GetElementValue(Index, 0);
}

public event Initialized()
{
	Super.Initialized();
	SetActiveCursorUpdate(bUpdateItemUnderCursor);
	if (VerticalScrollbar != None)
	{
		VerticalScrollbar.OnScrollActivity = ScrollVertical;
		VerticalScrollbar.OnClickedScrollZone = ClickedScrollZone;
	}
}

public event PostInitialize()
{
	Super.PostInitialize();
	ConditionalPropagateEnabledState(GetBestPlayerIndex());
}

final public event bool AllMutexesDisabled()
{
	return IsSetIndexEnabled() && IsValueChangeNotificationEnabled();
}

final public event IncrementAllMutexes()
{
	DisableValueChangeNotification();
	DisableSetIndex();
}

final public event DecrementAllMutexes(optional bool bDispatchUpdates)
{
	EnableValueChangeNotification();
	EnableSetIndex();
	if (bDispatchUpdates)
	{
		SetIndex(Index, true);
		if (AllMutexesDisabled())
		{
			RequestFormattingUpdate();
			RequestSceneUpdate(false, true);
		}
	}
}

final public event EnableSetIndex()
{
	if ((--SetIndexMutex) < 0)
	{
		ScriptTrace();
		SetIndexMutex = 0;
	}
}

final public event DisableSetIndex()
{
	SetIndexMutex++;
}

final public event bool IsSetIndexEnabled()
{
	return SetIndexMutex == 0;
}

final public event EnableValueChangeNotification()
{
	if ((--ValueChangeNotificationMutex) < 0)
	{
		ScriptTrace();
		ValueChangeNotificationMutex = 0;
	}
}

final public event DisableValueChangeNotification()
{
	ValueChangeNotificationMutex++;
}

final public event bool IsValueChangeNotificationEnabled()
{
	return ValueChangeNotificationMutex == 0;
}

final public function EnableColumnHeaderRendering(optional bool bShouldRenderColHeaders = true)
{
	if (CellDataComponent != None)
	{
		CellDataComponent.EnableColumnHeaderRendering(bShouldRenderColHeaders);
	}
}

final public function bool ShouldRenderColumnHeaders()
{
	if (CellDataComponent != None)
	{
		return CellDataComponent.ShouldRenderColumnHeaders();
	}
	return false;
}

public function ClickedScrollZone(UIScrollbar Sender, float PositionPerc, int PlayerIndex)
{
	local int MouseX;
	local int MouseY;
	local float MarkerPosition;
	local bool bDecrement;
	local int NewTopItem;

	if (GetCursorPosition(MouseX, MouseY))
	{
		MarkerPosition = Sender.GetMarkerButtonPosition();
		bDecrement = ((int(Sender.ScrollbarOrientation) == 1) ? (float(MouseY) < MarkerPosition) : (float(MouseX) < MarkerPosition));
		NewTopItem = (bDecrement ? (TopIndex - MaxVisibleItems) : (TopIndex + MaxVisibleItems));
		SetTopIndex(NewTopItem, true);
	}
}

final public function OnStateChanged(
	UIScreenObject Sender,
	int PlayerIndex,
	UIState NewlyActiveState,
	optional UIState PreviouslyActiveState
)
{
	if (UIState_Pressed(NewlyActiveState) != None)
	{
		SetMouseCaptureOverride(true);
	}
	else if (UIState_Pressed(PreviouslyActiveState) != None)
	{
		SetMouseCaptureOverride(false);
	}
}

native public function bool ClearCellBinding();


defaultproperties
{
	RowHeight=(Value=16.0,ScaleType=UIEXTENTEVAL_Pixels,Orientation=UIORIENT_Horizontal)
	MinColumnSize=(Value=0.5,ScaleType=UIEXTENTEVAL_Pixels,Orientation=UIORIENT_Horizontal)
	ColumnWidth=(Value=100.0,ScaleType=UIEXTENTEVAL_Pixels,Orientation=UIORIENT_Horizontal)
	Index=INDEX_NONE
	TopIndex=INDEX_NONE
	ColumnCount=1
	RowCount=4
	ColumnAutoSizeMode=CELLAUTOSIZE_Uniform
	RowAutoSizeMode=CELLAUTOSIZE_Constrain
	CellLinkType=LINKED_Columns
	bEnableVerticalScrollbar=true
	bInitializeScrollbars=true
	bAllowColumnResizing=true
	GlobalCellStyle(0)=(DefaultStyleTag="DefaultCellStyleNormal",RequiredStyleClass=class'UIStyle_Combo')
	GlobalCellStyle(1)=(DefaultStyleTag="DefaultCellStyleActive",RequiredStyleClass=class'UIStyle_Combo')
	GlobalCellStyle(2)=(DefaultStyleTag="DefaultCellStyleSelected",RequiredStyleClass=class'UIStyle_Combo')
	GlobalCellStyle(3)=(DefaultStyleTag="DefaultCellStyleHover",RequiredStyleClass=class'UIStyle_Combo')
	ColumnHeaderStyle=(DefaultStyleTag="DefaultColumnHeaderStyle",RequiredStyleClass=class'UIStyle_Combo')
	ColumnHeaderBackgroundStyle(0)=(RequiredStyleClass=class'UIStyle_Image')
	ColumnHeaderBackgroundStyle(1)=(RequiredStyleClass=class'UIStyle_Image')
	ColumnHeaderBackgroundStyle(2)=(RequiredStyleClass=class'UIStyle_Image')
	ItemOverlayStyle(0)=(DefaultStyleTag="ListItemBackgroundNormalStyle",RequiredStyleClass=class'UIStyle_Image')
	ItemOverlayStyle(1)=(DefaultStyleTag="ListItemBackgroundActiveStyle",RequiredStyleClass=class'UIStyle_Image')
	ItemOverlayStyle(2)=(DefaultStyleTag="ListItemBackgroundSelectedStyle",RequiredStyleClass=class'UIStyle_Image')
	ItemOverlayStyle(3)=(DefaultStyleTag="ListItemBackgroundHoverStyle",RequiredStyleClass=class'UIStyle_Image')
	ResizeColumn=INDEX_NONE
	DataSource=(RequiredFieldType=DATATYPE_Collection,BindingIndex=INDEX_NONE)
	SubmitDataSuccessCue=ListSubmit
	SubmitDataFailedCue=GenericError
	DecrementIndexCue=ListUp
	IncrementIndexCue=ListDown
	SortAscendingCue=SortAscending
	SortDescendingCue=SortDescending
	PrimaryStyle=(DefaultStyleTag="DefaultListStyle",RequiredStyleClass=class'UIStyle_Combo')
	PrivateFlags=1024
	bSupportsPrimaryStyle=false
	DebugBoundsColor=(R=255,G=255,B=255,A=255)
	DefaultStates(0)=class'UIState_Enabled'
	DefaultStates(1)=class'UIState_Disabled'
	DefaultStates(2)=class'UIState_Focused'
	DefaultStates(3)=class'UIState_Active'
	DefaultStates(4)=class'UIState_Pressed'
	NotifyActiveStateChanged=OnStateChanged
	Begin Object Class=UIComp_ListPresenter Name=ListPresentationComponent
	End Object
	CellDataComponent=ListPresentationComponent
	Begin Object Class=UIComp_Event Name=WidgetEventComponent
	End Object
	EventProvider=WidgetEventComponent
}
