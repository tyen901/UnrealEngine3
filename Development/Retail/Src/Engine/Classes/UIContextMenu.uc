class UIContextMenu extends UIList
	native(UserInterface);

enum EContextMenuItemType
{
	CMIT_Normal,
	CMIT_Submenu,
	CMIT_Separator,
	CMIT_Check,
	CMIT_Radio
};

struct native export ContextMenuItem
{
	var const transient UIContextMenu OwnerMenu;
	var const native transient Pointer ParentItem;
	var EContextMenuItemType ItemType;
	var string ItemText;
	var int ItemId;
};

var const transient UIObject InvokingWidget;
var const transient array<ContextMenuItem> MenuItems;
var const transient bool bResolvePosition;

native final public function bool IsActiveContextMenu();

native final public function bool Open(optional int PlayerIndex);

native final public function bool Close(optional int PlayerIndex);

public event bool SetMenuItems(
	UIObject Widget,
	array<string> NewMenuItems,
	optional bool bClearExisting = true,
	optional int InsertIndex = -1
)
{
	local bool bResult;
	local UIScene SceneOwner;
	local SceneDataStore SceneDS;
	local name WidgetDSTag;

	if ((Widget != None) && (Widget.WidgetID.A != 0))
	{
		SceneOwner = GetScene();
		if (SceneOwner != None)
		{
			SceneDS = SceneOwner.GetSceneDataStore();
			if (SceneDS != None)
			{
				WidgetDSTag = name(ConvertWidgetIDToString(Widget));
				if (SceneDS.SetCollectionValueArray(WidgetDSTag, NewMenuItems, bClearExisting, InsertIndex))
				{
					RefreshSubscriberValue();
					bResult = true;
				}
			}
		}
	}
	return bResult;
}

public event bool InsertMenuItem(UIObject Widget, string Item, optional int InsertIndex = -1, optional bool bAllowDuplicates)
{
	local bool bResult;
	local UIScene SceneOwner;
	local SceneDataStore SceneDS;
	local name WidgetDSTag;

	if ((Widget != None) && (Widget.WidgetID.A != 0))
	{
		SceneOwner = GetScene();
		if (SceneOwner != None)
		{
			SceneDS = SceneOwner.GetSceneDataStore();
			if (SceneDS != None)
			{
				WidgetDSTag = name(ConvertWidgetIDToString(Widget));
				if (SceneDS.InsertCollectionValue(WidgetDSTag, Item, InsertIndex,, bAllowDuplicates))
				{
					RefreshSubscriberValue();
					bResult = true;
				}
			}
		}
	}
	return bResult;
}

public event bool ClearMenuItems(UIObject Widget)
{
	local bool bResult;
	local UIScene SceneOwner;
	local SceneDataStore SceneDS;
	local name WidgetDSTag;

	if ((Widget != None) && (Widget.WidgetID.A != 0))
	{
		SceneOwner = GetScene();
		if (SceneOwner != None)
		{
			SceneDS = SceneOwner.GetSceneDataStore();
			if (SceneDS != None)
			{
				WidgetDSTag = name(ConvertWidgetIDToString(Widget));
				if (SceneDS.ClearCollectionValueArray(WidgetDSTag))
				{
					RefreshSubscriberValue();
					bResult = true;
				}
			}
		}
	}
	return bResult;
}

public event bool RemoveMenuItem(UIObject Widget, string ItemToRemove)
{
	local bool bResult;
	local UIScene SceneOwner;
	local SceneDataStore SceneDS;
	local name WidgetDSTag;

	if ((Widget != None) && (Widget.WidgetID.A != 0))
	{
		SceneOwner = GetScene();
		if (SceneOwner != None)
		{
			SceneDS = SceneOwner.GetSceneDataStore();
			if (SceneDS != None)
			{
				WidgetDSTag = name(ConvertWidgetIDToString(Widget));
				if (SceneDS.RemoveCollectionValue(WidgetDSTag, ItemToRemove))
				{
					RefreshSubscriberValue();
					bResult = true;
				}
			}
		}
	}
	return bResult;
}

public event bool RemoveMenuItemAtIndex(UIObject Widget, int IndexToRemove)
{
	local bool bResult;
	local UIScene SceneOwner;
	local SceneDataStore SceneDS;
	local name WidgetDSTag;

	if ((Widget != None) && (Widget.WidgetID.A != 0))
	{
		SceneOwner = GetScene();
		if (SceneOwner != None)
		{
			SceneDS = SceneOwner.GetSceneDataStore();
			if (SceneDS != None)
			{
				WidgetDSTag = name(ConvertWidgetIDToString(Widget));
				if (SceneDS.RemoveCollectionValueByIndex(WidgetDSTag, IndexToRemove))
				{
					RefreshSubscriberValue();
					bResult = true;
				}
			}
		}
	}
	return bResult;
}

public event bool GetAllMenuItems(UIObject Widget, out array<string> out_MenuItems)
{
	local bool bResult;
	local UIScene SceneOwner;
	local SceneDataStore SceneDS;
	local name WidgetDSTag;

	if ((Widget != None) && (Widget.WidgetID.A != 0))
	{
		SceneOwner = GetScene();
		if (SceneOwner != None)
		{
			SceneDS = SceneOwner.GetSceneDataStore();
			if (SceneDS != None)
			{
				WidgetDSTag = name(ConvertWidgetIDToString(Widget));
				bResult = SceneDS.GetCollectionValueArray(WidgetDSTag, out_MenuItems);
			}
		}
	}
	return bResult;
}

public event bool GetMenuItem(UIObject Widget, int IndexToGet, out string out_MenuItem)
{
	local bool bResult;
	local UIScene SceneOwner;
	local SceneDataStore SceneDS;
	local name WidgetDSTag;

	if ((Widget != None) && (Widget.WidgetID.A != 0))
	{
		SceneOwner = GetScene();
		if (SceneOwner != None)
		{
			SceneDS = SceneOwner.GetSceneDataStore();
			if (SceneDS != None)
			{
				WidgetDSTag = name(ConvertWidgetIDToString(Widget));
				bResult = SceneDS.GetCollectionValue(WidgetDSTag, IndexToGet, out_MenuItem);
			}
		}
	}
	return bResult;
}

public event int FindMenuItemIndex(UIObject Widget, string ItemToFind)
{
	local int Result;
	local UIScene SceneOwner;
	local SceneDataStore SceneDS;
	local name WidgetDSTag;

	Result = -1;
	if ((Widget != None) && (Widget.WidgetID.A != 0))
	{
		SceneOwner = GetScene();
		if (SceneOwner != None)
		{
			SceneDS = SceneOwner.GetSceneDataStore();
			if (SceneDS != None)
			{
				WidgetDSTag = name(ConvertWidgetIDToString(Widget));
				Result = SceneDS.FindCollectionValueIndex(WidgetDSTag, ItemToFind);
			}
		}
	}
	return Result;
}


defaultproperties
{
	ColumnAutoSizeMode=CELLAUTOSIZE_AdjustList
	RowAutoSizeMode=CELLAUTOSIZE_AdjustList
	WrapType=LISTWRAP_Jump
	bEnableVerticalScrollbar=false
	bInitializeScrollbars=false
	bSingleClickSubmission=true
	bUpdateItemUnderCursor=true
	bEnableActiveCursorUpdates=true
	bSupportsPrimaryStyle=true
	bHidden=true
	PrimaryStyle=(DefaultStyleTag="DefaultContextMenuStyle",RequiredStyleClass=class'UIStyle_Image')
	Position=(Value[2]=16.0,Value[3]=100.0,ScaleType[0]=EVALPOS_PixelViewport,ScaleType[1]=EVALPOS_PixelViewport,ScaleType[2]=EVALPOS_PixelOwner,ScaleType[3]=EVALPOS_PixelOwner)
	Begin Object Class=UIComp_ContextMenuListPresenter Name=ContextMenuDataComponent
	End Object
	CellDataComponent=ContextMenuDataComponent
	Begin Object Class=UIComp_Event Name=WidgetEventComponent
	End Object
	EventProvider=WidgetEventComponent
}
