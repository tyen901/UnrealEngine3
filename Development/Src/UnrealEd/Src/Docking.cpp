/**
 * Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
 */

#include "UnrealEd.h"

// -----------------------------------------------------------------------------

IMPLEMENT_DYNAMIC_CLASS(WxFloatingFrame,wxFrame);
IMPLEMENT_DYNAMIC_CLASS(WxDockingContainer,WxFloatingFrame);

BEGIN_EVENT_TABLE( WxFloatingFrame, wxFrame )
	EVT_ACTIVATE(WxFloatingFrame::OnActivate)
	EVT_SIZE( WxFloatingFrame::OnSize )
	EVT_MENU_RANGE( wxID_HIGHEST, wxID_HIGHEST+65535, WxFloatingFrame::OnCommand )
	EVT_CLOSE( WxFloatingFrame::OnClose )
	EVT_SHOW(WxFloatingFrame::OnShow)
	EVT_ICONIZE( WxFloatingFrame::OnIconize )
	EVT_UPDATE_UI( IDM_DockWindow, WxFloatingFrame::UI_DockWindow )
	EVT_UPDATE_UI( IDM_FloatWindow, WxFloatingFrame::UI_FloatWindow )
END_EVENT_TABLE()

WxFloatingFrame::WxFloatingFrame( wxWindow* InParent, wxWindowID InID, const FString& InDockName )
	: wxFrame( InParent, InID, TEXT("FloatingFrame"), wxDefaultPosition, wxDefaultSize, wxMINIMIZE_BOX | wxMAXIMIZE_BOX | wxRESIZE_BORDER | wxSYSTEM_MENU | wxCAPTION | wxCLOSE_BOX | wxCLIP_CHILDREN | wxFRAME_FLOAT_ON_PARENT | wxFRAME_NO_TASKBAR | wxCLIP_SIBLINGS )
{
	ChildWindow = NULL;
	DockName = InDockName;

	bClosed = FALSE;

	FWindowUtil::LoadPosSize( *FString::Printf( TEXT("FloatingFrame_%s"), *DockName ), this, -1, -1, 800, 600 );
}

WxFloatingFrame::~WxFloatingFrame()
{
	FWindowUtil::SavePosSize( *FString::Printf( TEXT("FloatingFrame_%s"), *DockName ), this );
}

void WxFloatingFrame::OnSize( wxSizeEvent& In )
{
	wxRect rc = GetClientRect();

	if( ChildWindow )
	{
		ChildWindow->SetSize( rc );
	}
}

void WxFloatingFrame::OnCommand( wxCommandEvent& In )
{
	if( ChildWindow )
	{
		::wxPostEvent( ChildWindow, In );
	}
}

void WxFloatingFrame::OnClose( wxCloseEvent& In )
{
	// Don't actually close these windows.  Just hide them so they can be recalled later.
	Hide();
	bClosed = TRUE;

	if( ChildWindow != NULL )
	{
		ChildWindow->SetVisibleState( FALSE );
	}

	In.Veto();
}

/*
 * Event handler for managing a floating frames behavior when being minimized.
 * Unlike standard windows, when a floating frame is closed, it is merely hidden.
 * There exists an issue in wxwidgets where an iconize event can cause hidden windows
 * to be re-shown but without a handle. So if we are closed(i.e. Hidden) we ignore 
 * this command
 *
 * @param   In		The event handler object passed from wxwidgets
 *
 * @return  void
 *
 */
void WxFloatingFrame::OnIconize( wxIconizeEvent& In )
{
	if( bClosed )
	{
		In.Skip();
	}
}

/*
 * Event handler for managing a floating frames behavior when being shown.
 * Unlike standard windows, when a floating frame is closed, it is merely hidden.
 * So this code is important in reinstating the window and notifying itself that it
 * is no longer closed 
 *
 * @param   In		The event handler object passed from wxwidgets
 *
 * @return  void
 *
 */
void WxFloatingFrame::OnShow( wxShowEvent& In )
{
	if( In.GetShow() )
	{
		bClosed = FALSE;
		if( IsIconized() )
		{
			Restore();
		}
	}

	if( ChildWindow != NULL )
	{
		ChildWindow->SetVisibleState( TRUE );
	}
}

void WxFloatingFrame::UI_DockWindow( wxUpdateUIEvent& In )
{
	In.Check( 0 );
}

void WxFloatingFrame::UI_FloatWindow( wxUpdateUIEvent& In )
{
	In.Check( 1 );
}

void WxFloatingFrame::SetChildWindow(WxBrowser* InChildWindow)
{
	ChildWindow = InChildWindow;
	if (InChildWindow)
	{
		// Have wxWindows properly change parentage
		InChildWindow->Reparent(this);
	}
}


// -----------------------------------------------------------------------------

BEGIN_EVENT_TABLE( WxDockingContainer, WxFloatingFrame )
	EVT_SIZE( WxDockingContainer::OnSize )
	EVT_ACTIVATE(WxDockingContainer::OnActivate)
	EVT_SHOW(WxDockingContainer::OnShow)
	EVT_NOTEBOOK_PAGE_CHANGING( ID_NOTEBOOK_DOCK, WxDockingContainer::OnPageAboutToChange )
	EVT_NOTEBOOK_PAGE_CHANGED( ID_NOTEBOOK_DOCK, WxDockingContainer::OnPageChanged )
	EVT_MENU_RANGE( wxID_HIGHEST, wxID_HIGHEST+65535, WxDockingContainer::OnCommand )
	EVT_CLOSE( WxDockingContainer::OnClose )
	EVT_UPDATE_UI( IDM_DockWindow, WxDockingContainer::UI_DockWindow )
	EVT_UPDATE_UI( IDM_FloatWindow, WxDockingContainer::UI_FloatWindow )
	EVT_UPDATE_UI(IDM_RemoveBrowser,WxDockingContainer::UI_RemoveWindow)
	EVT_UPDATE_UI(IDM_CloneBrowser,WxDockingContainer::UI_CloneWindow)
END_EVENT_TABLE()

WxDockingContainer::WxDockingContainer( wxWindow* InParent, wxWindowID InID )
	: WxFloatingFrame( InParent, InID, TEXT("DockingContainer") ), NumberDockedTabs(-1)
{
	Notebook = new wxNotebook( this, ID_NOTEBOOK_DOCK );

	FWindowUtil::LoadPosSize( TEXT("DockingContainer"), this, -1, -1, 800, 600 );
}

WxDockingContainer::~WxDockingContainer()
{
	Notebook->Destroy();

	FWindowUtil::SavePosSize( TEXT("DockingContainer"), this );
}

void WxDockingContainer::OnSize( wxSizeEvent& In )
{	
	UBOOL Maximized = this->IsMaximized();
	UBOOL Minimized = this->IsIconized();

	if( !Minimized && !Maximized )
	{
		wxRect rc = this->GetRect();
		FString Wk = *FString::Printf( TEXT("%d,%d,%d,%d"), rc.GetX(), rc.GetY(), rc.GetWidth(), rc.GetHeight() );
		GConfig->SetString( TEXT("WindowPosManager"), TEXT("DockingContainer"), *Wk, GEditorUserSettingsIni );
	}
	Notebook->SetSize( GetClientRect() );
}

void WxDockingContainer::OnActivate( wxActivateEvent& Event )
{
	WxFloatingFrame::OnActivate(Event);
	if ( Event.GetActive() )
	{
		// Make sure we have at least one browser window to set focus to
		if( Notebook->GetPageCount() > (size_t)Notebook->GetSelection() )
		{
			WxBrowser* dw = (WxBrowser*)Notebook->GetPage( Notebook->GetSelection() );
			if ( dw != NULL )
			{
				dw->SetFocus();
			}
		}
	}
}

/**
*  The docked page in the browser is about to switch 
*
*  @param In	The switch event
*/
void WxDockingContainer::OnPageAboutToChange( wxNotebookEvent& In )
{
	// Get the browser tabs
	TArray<FTrackableEntry> TrackableWindows;
	WxTrackableWindowBase::GetTrackableWindows(TrackableWindows);

	INT CommandCode = In.GetInt(); // Indicates the type of selection.  Value is 0 if on startup or from keyboard.

	if( (CommandCode == 0) && // Not selected via the mouse
		!(WxTrackableWindowBase::IsCtrlTabActive()) && // Not from WxCtrlTabDialog
		GUnrealEd->GetBrowserManager()->bHasStateBeenRestored && // Not on startup
		!(GUnrealEd->GetBrowserManager()->bIsBrowserLayoutChanging) && // Didn't just delete a pane or change selection (TrackableWindows.Num won't be updated yet)
		(TrackableWindows.Num() == NumberDockedTabs) // Didn't just add a pane
	  )
	{// The tabs are being switched via Ctrl+Tab.  Veto in favor of UE3 Ctrl+Tab method.
		In.Veto();
		WxTrackableWindowBase::HandleCtrlTab( GApp->EditorFrame, FALSE );
	}

	NumberDockedTabs = TrackableWindows.Num();
}

void WxDockingContainer::OnPageChanged(	wxNotebookEvent& In )
{
	WxBrowser* dw = (WxBrowser*)Notebook->GetPage( In.GetSelection() );
	dw->Activated();
	dw->SetParentCaption();
}

void WxDockingContainer::OnCommand( wxCommandEvent& In )
{
	wxWindow* win = Notebook->GetPage( Notebook->GetSelection() );
	::wxPostEvent( win, In );
}

void WxDockingContainer::OnClose( wxCloseEvent& In )
{
	// Let the parent deal with closing, to eliminate any issues hiding/showing issues
	// WxWidgets introduces through Iconize()
	WxFloatingFrame::OnClose( In );

	In.Veto();
}

void WxDockingContainer::UI_DockWindow( wxUpdateUIEvent& In )
{
	In.Check( 1 );
}

void WxDockingContainer::UI_FloatWindow( wxUpdateUIEvent& In )
{
	In.Check( 0 );
}

/**
 * Determines whether this menu item can be selected or not. Docked clones
 * are removed. Docked originals aren't affected. Floating originals are
 * hidden. Floating clones are removable.
 *
 * @param Event the update event to modify
 */
void WxDockingContainer::UI_RemoveWindow(wxUpdateUIEvent& Event)
{
	// Figure out which page is selected
	INT Index = Notebook->GetSelection();
	// Get the pointer to that browser so we can get the dock id
	WxBrowser* Page = (WxBrowser*)Notebook->GetPage(Index);
	// Enable it based upon state
	Event.Enable(Page->IsFloating() ||
		(Page->IsDocked() && 
		GUnrealEd->GetBrowserManager()->IsCanonicalBrowser(Page->GetDockID()) == FALSE));
}

/**
 * Determines whether this menu item can be selected or not. It only allows
 * the number of panes that matches the number of available menu items
 *
 * @param Event the update event to modify
 */
void WxDockingContainer::UI_CloneWindow(wxUpdateUIEvent& Event)
{
	// Figure out which page is selected
	INT Index = Notebook->GetSelection();
	// Get the pointer to that browser so we can get the dock id
	WxBrowser* Page = (WxBrowser*)Notebook->GetPage(Index);
	// Enable it based upon whether it can be cloned and the number of browsers
	// in the manager is acceptable
	Event.Enable(Page->IsClonable() &&
		GUnrealEd->GetBrowserManager()->GetBrowserCount() <
			(IDM_BROWSER_END - IDM_BROWSER_START));
}
