class UITabControl extends UIObject
	native(UserInterface)
	config(UI)
	placeable;

enum EUITabAutosizeType
{
	TAST_Manual,
	TAST_Fill,
	TAST_Auto
};

var() editconst editinline editfixedsize array<UITabPage> Pages;
var() transient editconst editinline UITabPage ActivePage, PendingPage;
var(Presentation) EUIWidgetFace TabDockFace;
var(Presentation) EUITabAutosizeType TabSizeMode;
var(Presentation) UIScreenValue_Extent TabButtonSize, TabButtonPadding[2];
var UIStyleReference TabButtonBackgroundStyle, TabButtonCaptionStyle;
var(Presentation) config bool bAllowPagePreviews;
var transient bool bUpdateLayout;
var(Sound) name ActivateTabCue;

public delegate OnPageActivated(UITabControl Sender, UITabPage NewlyActivePage, int PlayerIndex);

public delegate OnPageInserted(UITabControl Sender, UITabPage NewPage, int PlayerIndex);

public delegate OnPageRemoved(UITabControl Sender, UITabPage OldPage, int PlayerIndex);

native final public function RequestLayoutUpdate();

native final public function int GetPageCount();

native final public function UITabPage GetPageAtIndex(int PageIndex);

native final public function UITabButton FindTargetedTab(int PlayerIndex);

native public function UITabPage CreateTabPage(class<UITabPage> TabPageClass, optional UITabPage PagePrefab);

protected event PrivateActivatePage(UITabPage PageToActivate, int PlayerIndex)
{
	if ((ActivePage != None) && (PageToActivate != ActivePage))
	{
		ActivePage.ActivatePage(PlayerIndex, false);
	}
	PendingPage = None;
	ActivePage = PageToActivate;
	OnPageActivated(self, ActivePage, PlayerIndex);
}

public event bool InsertPage(
	UITabPage PageToInsert,
	int PlayerIndex,
	optional int InsertIndex = -1,
	optional bool bActivateImmediately = true
)
{
	local bool bResult;
	local UITabButton NewTab;
	local int ChildInsertIndex;
	local int EventIdx;
	local array<UIEvent> InsertedPageEvents;

	if ((PageToInsert != None) && (Pages.Find(PageToInsert) == -1))
	{
		bActivateImmediately = (bActivateImmediately || ((Pages.Length == 1) && IsVisible()));
		NewTab = PageToInsert.GetTabButton(self);
		if (NewTab != None)
		{
			if ((InsertIndex < 0) || (InsertIndex >= Pages.Length))
			{
				InsertIndex = Pages.Length;
			}
			if (InsertIndex > 0)
			{
				ChildInsertIndex = Children.Find(Pages[(InsertIndex - 1)].GetTabButton());
				ChildInsertIndex++;
			}
			else
			{
				ChildInsertIndex = InsertIndex;
			}
			PageToInsert.LinkToTabButton(NewTab, self);
			if (InsertChild(NewTab, ChildInsertIndex, false) != -1)
			{
				Pages.Insert(InsertIndex, 1);
				Pages[InsertIndex] = PageToInsert;
				NewTab.TabIndex = ChildInsertIndex;
				PageToInsert.AddedToTabControl(self);
				OnPageInserted(self, PageToInsert, PlayerIndex);
				PageToInsert.ActivateEventByClass(PlayerIndex, class'UIEvent_TabPageInserted', PageToInsert, false,, InsertedPageEvents);
				EventIdx = 0;
				while (EventIdx < InsertedPageEvents.Length)
				{
					UIEvent_TabPageInserted(InsertedPageEvents[EventIdx]).InsertedIndex = InsertIndex;
					EventIdx++;
				}
				if ((!bActivateImmediately) || (!ActivatePage(PageToInsert, PlayerIndex, true)))
				{
					PageToInsert.SetVisibility(false);
				}
				RequestLayoutUpdate();
				bResult = true;
			}
		}
	}
	return bResult;
}

public event bool RemovePage(UITabPage PageToRemove, int PlayerIndex)
{
	local bool bResult;
	local int PageIndex;

	if (PageToRemove != None)
	{
		PageIndex = FindPageIndexByPageRef(PageToRemove);
		if ((PageIndex >= 0) && (PageIndex < Pages.Length))
		{
			Pages.Remove(PageIndex, 1);
			if (PageToRemove.GetTabButton() != None)
			{
				RemoveChild(PageToRemove.GetTabButton());
			}
			OnPageRemoved(self, PageToRemove, PlayerIndex);
			PageToRemove.ActivateEventByClass(PlayerIndex, class'UIEvent_TabPageRemoved');
			if (PageToRemove == ActivePage)
			{
				ActivePage = None;
				ActivateBestTab(PlayerIndex, true, PageIndex);
			}
			RequestLayoutUpdate();
			bResult = true;
		}
	}
	return bResult;
}

public event bool ReplacePage(UITabPage ExistingPage, UITabPage NewPage, int PlayerIndex, optional bool bFocusPage = true)
{
	local bool bResult;
	local int PageIndex;

	if ((ExistingPage != None) && (NewPage != None))
	{
		PageIndex = FindPageIndexByPageRef(ExistingPage);
		if (PageIndex != -1)
		{
			if (InsertPage(NewPage, PlayerIndex, PageIndex, bFocusPage))
			{
				if (RemovePage(ExistingPage, PlayerIndex))
				{
					bResult = true;
					RequestLayoutUpdate();
				}
				else
				{
					RemovePage(NewPage, PlayerIndex);
				}
			}
		}
	}
	return bResult;
}

public event bool ActivatePage(UITabPage PageToActivate, int PlayerIndex, optional bool bFocusPage = true)
{
	local bool bResult;

	if (((PageToActivate != None) && (PendingPage == None)) && PageToActivate.CanActivatePage(PlayerIndex))
	{
		if (PageToActivate != ActivePage)
		{
			PendingPage = PageToActivate;
			if (PendingPage.ActivatePage(PlayerIndex, true, bFocusPage))
			{
				PrivateActivatePage(PageToActivate, PlayerIndex);
				PlayUISound(ActivateTabCue);
				bResult = true;
			}
			else
			{
				PendingPage = None;
			}
		}
		else
		{
			bResult = ActivePage.ActivatePage(PlayerIndex, true, bFocusPage);
		}
	}
	return bResult;
}

public event bool ActivateNextPage(int PlayerIndex, optional bool bFocusPage = true, optional bool bAllowWrapping = true)
{
	local bool bResult;
	local int PageIndex;
	local int NumPages;
	local UITabPage NextPage;

	NumPages = GetPageCount();
	if (NumPages > 1)
	{
		PageIndex = FindPageIndexByPageRef(ActivePage);
		if ((PageIndex >= 0) && (PageIndex < (NumPages - 1)))
		{
			PageIndex++;
		}
		else if ((ActivePage == None) || bAllowWrapping)
		{
			PageIndex = 0;
		}
		else
		{
			PageIndex = NumPages;
		}
		NextPage = GetPageAtIndex(PageIndex);
		bResult = ActivatePage(NextPage, PlayerIndex, bFocusPage);
	}
	return bResult;
}

public event bool ActivatePreviousPage(int PlayerIndex, optional bool bFocusPage = true, optional bool bAllowWrapping = true)
{
	local bool bResult;
	local int PageIndex;
	local int NumPages;
	local UITabPage PreviousPage;

	NumPages = GetPageCount();
	if (NumPages > 1)
	{
		PageIndex = FindPageIndexByPageRef(ActivePage);
		if ((PageIndex > 0) && (PageIndex < NumPages))
		{
			PageIndex--;
		}
		else if ((ActivePage == None) || bAllowWrapping)
		{
			PageIndex = (NumPages - 1);
		}
		else
		{
			PageIndex = -1;
		}
		PreviousPage = GetPageAtIndex(PageIndex);
		bResult = ActivatePage(PreviousPage, PlayerIndex, bFocusPage);
	}
	return bResult;
}

public event bool EnableTabPage(
	UITabPage PageToEnable,
	int PlayerIndex,
	optional bool bEnablePage = true,
	optional bool bActivatePage,
	optional bool bFocusPage = true
)
{
	local bool bResult;
	local int PageIndex;

	if (PageToEnable != None)
	{
		if (bEnablePage)
		{
			if (PageToEnable.IsEnabled(PlayerIndex))
			{
				bResult = true;
				PageToEnable.GetTabButton().EnableWidget(PlayerIndex);
			}
			else if (PageToEnable.GetTabButton().EnableWidget(PlayerIndex))
			{
				bResult = PageToEnable.EnableWidget(PlayerIndex);
			}
			if (bResult && bActivatePage)
			{
				ActivatePage(PageToEnable, PlayerIndex, bFocusPage);
			}
		}
		else
		{
			PageToEnable.GetTabButton().DisableWidget(PlayerIndex);
			if (!PageToEnable.IsEnabled(PlayerIndex))
			{
				bResult = true;
			}
			else
			{
				PageIndex = FindPageIndexByPageRef(PageToEnable);
				if (PageToEnable == ActivePage)
				{
					ActivePage = None;
					PendingPage = None;
					ActivateBestTab(PlayerIndex, PageToEnable.IsFocused(PlayerIndex), PageIndex);
				}
				bResult = PageToEnable.DisableWidget(PlayerIndex);
			}
		}
	}
	return bResult;
}

public event PostInitialize()
{
	Super.PostInitialize();
	ActivateBestTab(GetBestPlayerIndex());
}

public event AddedChild(UIScreenObject WidgetOwner, UIObject NewChild)
{
	local UITabButton TabButton;

	Super.AddedChild(WidgetOwner, NewChild);
	if (WidgetOwner == self)
	{
		TabButton = UITabButton(NewChild);
		if (TabButton != None)
		{
			TabButton.OnClicked = TabButtonClicked;
		}
	}
}

public function bool ActivatePageByCaption(string PageCaption, int PlayerIndex, optional bool bFocusPage = true)
{
	local int PageIndex;
	local bool bResult;

	PageIndex = FindPageIndexByCaption(PageCaption);
	if (PageIndex != -1)
	{
		bResult = ActivatePage(Pages[PageIndex], PlayerIndex, bFocusPage);
	}
	return bResult;
}

public function bool ActivateBestTab(int PlayerIndex, optional bool bFocusPage = true, optional int StartIndex = 0)
{
	local int PageIndex;
	local bool bResult;

	if (Pages.Length > 0)
	{
		if (StartIndex < 0 || StartIndex >= Pages.Length)
		{
			StartIndex = 0;
		}
		PageIndex = StartIndex;
		do
		{
			if (ActivatePage(Pages[PageIndex], PlayerIndex, bFocusPage))
			{
				bResult = true;
				break;
			}
			if (++PageIndex >= Pages.Length)
			{
				PageIndex = 0;
			}
		} until (PageIndex == StartIndex);
	}
	return bResult;
}

public function int FindPageIndexByCaption(string PageCaption, optional bool bMarkupString)
{
	local int PageIndex;
	local UITabButton btn;

	PageIndex = -1;
	if (Len(PageCaption) > 0)
	{
		PageIndex = (Pages.Length - 1);
		while (PageIndex >= 0)
		{
			if (Pages[PageIndex] != None)
			{
				btn = Pages[PageIndex].GetTabButton();
				if (btn != None)
				{
					if (bMarkupString)
					{
						if (btn.GetDataStoreBinding() ~= PageCaption)
						{
							break;
						}
					}
					else if (btn.GetCaption() ~= PageCaption)
					{
						break;
					}
				}
			}
			PageIndex--;
		}
	}
	return PageIndex;
}

public function int FindPageIndexByButton(UITabButton SearchButton)
{
	local int PageIndex;

	PageIndex = -1;
	if (SearchButton != None)
	{
		PageIndex = (Pages.Length - 1);
		while (PageIndex >= 0)
		{
			if ((Pages[PageIndex] != None) && (Pages[PageIndex].GetTabButton() == SearchButton))
			{
				break;
			}
			PageIndex--;
		}
	}
	return PageIndex;
}

public function int FindPageIndexByPageRef(UITabPage SearchPage)
{
	local int PageIndex;

	PageIndex = -1;
	if (SearchPage != None)
	{
		PageIndex = (Pages.Length - 1);
		while (PageIndex >= 0)
		{
			if (Pages[PageIndex] == SearchPage)
			{
				break;
			}
			PageIndex--;
		}
	}
	return PageIndex;
}

public function bool ProcessInputKey(const out InputEventParameters EventParms)
{
	local bool bResult;
	local name PrevKey, NextKey;

	if (IsVisible() && bAllowPagePreviews
		&& (EventParms.EventType == IE_Pressed || EventParms.EventType == IE_Repeat)
		&& IsFocused(EventParms.PlayerIndex) && GetFocusedControl(false, EventParms.PlayerIndex) == None)
	{
		switch (TabDockFace)
		{
		case UIFACE_Top:
		case UIFACE_Bottom:
			PrevKey = 'Left';
			NextKey = 'Right';
			break;
		case UIFACE_Left:
		case UIFACE_Right:
			PrevKey = 'Up';
			NextKey = 'Down';
			break;
		}

		if (EventParms.InputKeyName == PrevKey)
		{
			ActivatePreviousPage(EventParms.PlayerIndex, false, true);
			bResult = true;
		}
		else if (EventParms.InputKeyName == NextKey)
		{
			ActivateNextPage(EventParms.PlayerIndex, false, true);
			bResult = true;
		}
	}
	return bResult;
}

public function bool TabButtonClicked(UIScreenObject EventObject, int PlayerIndex)
{
	local UITabButton ClickedButton;
	local UITabPage PageToActivate;
	local bool bResult;

	ClickedButton = UITabButton(EventObject);
	if (ClickedButton != None)
	{
		PageToActivate = ClickedButton.GetTabPage();
		if ((PageToActivate != None) && (Pages.Find(PageToActivate) != -1))
		{
			ActivatePage(PageToActivate, PlayerIndex, true);
			bResult = true;
		}
	}
	return bResult;
}

defaultproperties
{
	TabDockFace=UIFACE_Top
	TabSizeMode=TAST_Auto
	TabButtonSize=(Value=0.02,ScaleType=UIEXTENTEVAL_PercentOwner,Orientation=UIORIENT_Vertical)
	TabButtonPadding(0)=(Value=0.02,ScaleType=UIEXTENTEVAL_PercentOwner,Orientation=UIORIENT_Horizontal)
	TabButtonPadding(1)=(Value=0.02,ScaleType=UIEXTENTEVAL_PercentOwner,Orientation=UIORIENT_Vertical)
	TabButtonBackgroundStyle=(DefaultStyleTag=TabButtonBackgroundStyle,RequiredStyleClass=class'UIStyle_Image')
	TabButtonCaptionStyle=(DefaultStyleTag=DefaultTabButtonStringStyle,RequiredStyleClass=class'UIStyle_Combo')
	bAllowPagePreviews=true
	bUpdateLayout=true
	bSupportsPrimaryStyle=false
	DefaultStates(0)=class'UIState_Enabled'
	DefaultStates(1)=class'UIState_Disabled'
	DefaultStates(2)=class'UIState_Focused'
	DefaultStates(3)=class'UIState_Pressed'
	DefaultStates(4)=class'UIState_Active'
	OnRawInputKey=ProcessInputKey
}
