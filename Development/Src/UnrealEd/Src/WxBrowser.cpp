/**
 * Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
 */

#if UE3_RETAIL_TD
#include "RetailEditorFrame.h"
#include "Docking.h"
#include "RetailEditorResourceIds.h"
using namespace UE3::RetailUnrealEd;
#else
#include "UnrealEd.h"
#endif

DEFINE_EVENT_TYPE(wxEVT_DOCKINGCHANGE)

// Used for dynamic creation of the window. This must be declared for any
// subclasses of WxBrowser
IMPLEMENT_DYNAMIC_CLASS(WxBrowser,WxTrackableWindow);

BEGIN_EVENT_TABLE( WxBrowser, WxTrackableWindow )
	EVT_SIZE( WxBrowser::OnSize )
	EVT_MENU( IDM_FloatWindow, WxBrowser::OnFloatWindow )
	EVT_MENU( IDM_DockWindow, WxBrowser::OnDockWindow )
	EVT_MENU( IDM_CloneBrowser, WxBrowser::OnClone )
	EVT_MENU( IDM_RemoveBrowser, WxBrowser::OnRemove )
	EVT_MENU( IDM_RefreshBrowser, WxBrowser::OnRefresh )
END_EVENT_TABLE()

WxBrowser::WxBrowser(void) :
	DockID( -1 ),
	bAreWindowsInitialized(FALSE),
	Panel( NULL ),
	MenuBar( NULL )
{
	// Register the AllBrowsers event
	GCallbackEvent->Register(CALLBACK_RefreshEditor_AllBrowsers,this);
}

/**
 * This function is called when the window has been selected from within the ctrl + tab dialog.
 */
void WxBrowser::OnSelected()
{
	wxWindow* Parent = GetParent();
	if(IsDocked())
	{
		wxNotebook* Notebook = (wxNotebook*)Parent;

		if(!Notebook->GetParent()->IsShown())
		{
			Notebook->GetParent()->Show();
		}
		
		for(INT PageIndex = 0; PageIndex < (INT)Notebook->GetPageCount(); ++PageIndex)
		{
			if(Notebook->GetPage(PageIndex) == this)
			{
				// If the page is visible but does not have focus then give it the focus
				if(Notebook->GetSelection() == PageIndex)
				{
					this->SetFocus();
				}
				else
				{
					Notebook->SetSelection(PageIndex);
				}
			}
		}
	}
	else
	{
		if(!Parent->IsShown())
		{
			Parent->Show();
		}

		Parent->Raise();
	}
}

/**
 * Part 2 of the 2 phase creation process. Sets the pane id, friendly name,
 * and the parent window pointers. Forwards the call to wxWindow
 *
 * @param InDockID the unique id to associate with this dockable window
 * @param FriendlyName the friendly name to assign to this window
 * @param Parent the parent of this window (should be a Notebook)
 */
void WxBrowser::Create(INT InDockID,const TCHAR* FriendlyName,
	wxWindow* Parent)
{
	// Assert if the base level fails
	verify(wxWindow::Create(Parent,-1, wxDefaultPosition, wxDefaultSize, 0, FriendlyName));
	// Copy our specific data
	DockID = InDockID;
	DockingName = FriendlyName;
	// Say we've inited
	bAreWindowsInitialized = TRUE;
	SetLabel(FriendlyName);
}

void WxBrowser::SetParentCaption()
{
	wxWindow* parent = GetParent();
	if( IsDocked() )
	{
		parent = parent->GetParent();
	}

	parent->SetLabel( GetLocalizedCaption() );
}

/**
 * Loads the window state for this dockable window
 *
 * @param bInInitiallyHidden True if the window should be hidden if we have no saved state
 */
#if UE3_RETAIL_TD
void WxBrowser::LoadWindowState()
#else
void WxBrowser::LoadWindowState( const UBOOL bInInitiallyHidden )
#endif
{
	FString LocKey = GetLocalizationKey();

	// Load the state from the INI
	UBOOL bIsDocked = TRUE;
	bIsVisible = TRUE;
#if UE3_RETAIL_TD
	GConfig->GetBool(TEXT("Docking"),*(DockingName + TEXT("_Docked")),bIsDocked, GEditorUserSettingsIni);
#else
	const UBOOL bHaveSavedState = GConfig->GetBool(TEXT("Docking"),*(DockingName + TEXT("_Docked")),bIsDocked, GEditorUserSettingsIni);

	// Assume it was visible if we have loaded state, otherwise visibility is determined by the base editor config
	if( !bHaveSavedState && bInInitiallyHidden )
	{
		bIsDocked = FALSE;
		bIsVisible = FALSE;
	}
#endif

	// Now save our state so the container can query it and create the correct
	// wrapper window class
	DockState = bIsDocked == TRUE ? BDS_Docked : BDS_Floating;

	// Load the visible state directly in
	GConfig->GetBool(TEXT("Docking"),*(DockingName + TEXT("_Visible")),
		bIsVisible,GEditorUserSettingsIni);
	// Load the name of the "package" that the localization is in
	// (MyBrowser.int for instance)
	FString Package;
	if (GConfig->GetString(TEXT("Docking"),*(LocKey + TEXT("_Package")),
		Package,GEditorIni) == FALSE)
	{
		Package = TEXT("UnrealEd");
	}
	// Get the localized name for this window
	LocalizedCaption = Localize(TEXT("Caption"),*LocKey,*Package,NULL,TRUE);
	// In case there isn't any localization for this window, use the friendly name
	if (LocalizedCaption.Len() == 0)
	{
		LocalizedCaption = DockingName;
	}
}

/**
 * Saves the window state for this dockable window
 */
void WxBrowser::SaveWindowState(void)
{
	// Write out the current docking state
	GConfig->SetBool(TEXT("Docking"),*(DockingName + TEXT("_Docked")),
		IsDocked(),GEditorUserSettingsIni);
	// And now whether it's visible or not
	GConfig->SetBool(TEXT("Docking"),*(DockingName + TEXT("_Visible")),
		bIsVisible,GEditorUserSettingsIni);
}

/**
 * Detaches the menus from there frame window
 */
void WxBrowser::DetachMenus(void)
{
	// Detach the menu bar if it is valid and currently attached
	if (MenuBar && MenuBar->IsAttached())
	{
		wxFrame* Frame = GetFrame();
		// Give it the default accelerator table
		Frame->SetAcceleratorTable(wxNullAcceleratorTable);
		// Zero these so they aren't cleaned up
		Frame->SetMenuBar(NULL);
		Frame->SetToolBar(NULL);
	}
}

// Called when the browser is first constructed.  Gives it a chance to fill controls, lists and such.
void WxBrowser::InitialUpdate()
{
}

void WxBrowser::Update()
{
}

void WxBrowser::BeginUpdate()
{
	Freeze();
}

void WxBrowser::EndUpdate()
{
	Thaw();
}

// Called when the browser is getting activated (becoming the visible window in it's dockable frame)
void WxBrowser::Activated()
{
	wxFrame* Frame = GetFrame();
	// Now set them to the new owner
	Frame->SetMenuBar( MenuBar );
	// Have the browser attach its key bindings
	SetBrowserAcceleratorTable(Frame);
	WxTrackableWindowBase::MakeFirstEntry(FTrackableEntry(this, this));
}

/**
 * Assembles an accelerator key table for the browser by calling down to AddAcceleratorTableEntries.
 */
void WxBrowser::SetBrowserAcceleratorTable(wxFrame* Frame)
{
	TArray<wxAcceleratorEntry> Entries;

	// Allow derived classes an opportunity to register accelerator keys.
	AddAcceleratorTableEntries( Entries );

	// Create the new table with these.
	Frame->SetAcceleratorTable( wxAcceleratorTable(Entries.Num(),Entries.GetTypedData()) );
}

/**
 * Adds entries to the browser's accelerator key table.  Derived classes should call up to their parents.
 */
void WxBrowser::AddAcceleratorTableEntries(TArray<wxAcceleratorEntry>& Entries)
{
	// Bind F5 to refresh.
	Entries.AddItem( wxAcceleratorEntry(wxACCEL_NORMAL,WXK_F5,IDM_RefreshBrowser) );
}

void WxBrowser::PostCreateInit()
{
}

void WxBrowser::OnSize( wxSizeEvent& In )
{
	if( Panel )
	{
		Panel->SetSize( GetClientRect() );
	}
}

void WxBrowser::OnFloatWindow( wxCommandEvent& In )
{
	WxDockEvent evt( DockID, DCT_Floating );
	evt.SetEventType( wxEVT_DOCKINGCHANGE );

	::wxPostEvent( GApp->EditorFrame, evt );
}

void WxBrowser::OnDockWindow( wxCommandEvent& In )
{
	WxDockEvent evt( DockID, DCT_Docking );
	evt.SetEventType( wxEVT_DOCKINGCHANGE );

	::wxPostEvent( GApp->EditorFrame, evt );
}

/**
 * Forwards this event onto the frame window. This must be done because
 * the event may need to modify this window in a way that would cause
 * aberrant behavior if done synchronously
 *
 * @param Event the event that is going to be forwarded
 */
void WxBrowser::OnClone(wxCommandEvent& Event)
{
	// Tell the frame to make a clone of this browser
	WxDockEvent NewEvent(DockID,DCT_Clone);
	NewEvent.SetEventType( wxEVT_DOCKINGCHANGE );
	// Async post this
	::wxPostEvent(GApp->EditorFrame,NewEvent);
}

/**
 * Forwards this event onto the frame window. This must be done because
 * the event may need to modify this window in a way that would cause
 * aberrant behavior if done synchronously
 *
 * @param Event the event that is going to be forwarded
 */
void WxBrowser::OnRemove(wxCommandEvent& Event)
{
	// Tell the frame to remove this browser
	WxDockEvent NewEvent(DockID,DCT_Remove);
	NewEvent.SetEventType( wxEVT_DOCKINGCHANGE );
	// Async post this
	::wxPostEvent(GApp->EditorFrame,NewEvent);
}

/**
 * Default handler for IDM_RefreshBrowser events.  Derived classes
 * override this function to handle browser refreshes.
 */
void WxBrowser::OnRefresh(wxCommandEvent& Event)
{
}

/**
 * Builds a docking menu and appends it to the menu passed in
 *
 * @param InMenu the menu to add the hand built one to
 */
void WxBrowser::AddDockingMenu(wxMenuBar* InMenu)
{
	wxMenu* DockMenu = new wxMenu();

	DockMenu->AppendCheckItem(IDM_DockWindow,*LocalizeUnrealEd("Docked"),TEXT(""));
	DockMenu->AppendCheckItem(IDM_FloatWindow,*LocalizeUnrealEd("Floating"),TEXT(""));

	DockMenu->AppendSeparator();

	DockMenu->Append(IDM_CloneBrowser,*LocalizeUnrealEd("CloneBrowser"),TEXT(""));
	DockMenu->Append(IDM_RemoveBrowser,*LocalizeUnrealEd("RemoveBrowser"),TEXT(""));

	InMenu->Append( DockMenu, *LocalizeUnrealEd("Docking") );
}
