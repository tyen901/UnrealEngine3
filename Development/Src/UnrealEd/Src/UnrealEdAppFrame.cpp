/**
 * Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
 */

#if UE3_RETAIL_TD
#include "RetailEditorFrame.h"
#include "RetailEditorModes.h"
#include "RetailUnrealEdEngine.h"
#else
#include "UnrealEd.h"
#endif

UUnrealEdEngine* GUnrealEd;
WxUnrealEdApp* GApp;

/**
 * Function for getting the editor frame window without knowing about it
 */
class wxWindow* GetEditorFrame(void)
{
	return GApp->EditorFrame;
}

/**
 * Uses INI file configuration to determine which class to use to create
 * the editor's frame. Will fall back to Epic's hardcoded frame if it is
 * unable to create the configured one properly
 */
WxEditorFrame* WxUnrealEdApp::CreateEditorFrame(void)
{
	// Look up the name of the frame we are creating
	FString EditorFrameName;
	GConfig->GetString(TEXT("EditorFrame"),TEXT("FrameClassName"),
		EditorFrameName,GEditorIni);
	// In case the INI is messed up
	if (EditorFrameName.Len() == 0)
	{
		EditorFrameName = TEXT("WxEditorFrame");
	}
	// Use the wxWindows' RTTI system to create the window
	wxObject* NewObject = wxCreateDynamicObject(*EditorFrameName);
	if (NewObject == NULL)
	{
		debugf(TEXT("Failed to create the editor frame class %s"),
			*EditorFrameName);
		debugf(TEXT("Falling back to WxEditorFrame"));
		// Fallback to the default frame
		NewObject = new WxEditorFrame();
	}
	// Make sure it's the right type too
	if (wxDynamicCast(NewObject,WxEditorFrame) == NULL)
	{
		debugf(TEXT("Class %s is not derived from WxEditorFrame"),
			*EditorFrameName);
		debugf(TEXT("Falling back to WxEditorFrame"));
		delete NewObject;
		NewObject = new WxEditorFrame();
	}
	WxEditorFrame* Frame = wxDynamicCast(NewObject,WxEditorFrame);
	check(Frame);
	// Now do the window intialization
	Frame->Create();
	return Frame;
}

// Used for dynamic creation of the window. This must be declared for any
// subclasses of WxEditorFrame
IMPLEMENT_DYNAMIC_CLASS(WxEditorFrame,wxFrame);

/**
 * Default constructor. Construction is a 2 phase process: class creation
 * followed by a call to Create(). This is required for dynamically determining
 * which editor frame class to create for the editor's main frame.
 */
WxEditorFrame::WxEditorFrame() :
	ViewportContainer( NULL ),
	DlgFolderList( NULL )
{
	MainMenuBar = NULL;
	MainToolBar = NULL;
	DragGridMenu = NULL;
	RotationGridMenu = NULL;
	AutoSaveOptionsMenu = NULL;
	ButtonBar = NULL;
#if UE3_RETAIL_TD
	ModeBar = NULL;
#endif
	ViewportConfigData = NULL;
	bViewportResizeTogether = TRUE;
	bShouldUpdateUI = FALSE;

	FramePos.x = -1;
	FramePos.y = -1;
	FrameSize.Set( -1, -1 );
	bFrameMaximized = TRUE;

	// Set default grid sizes, powers of two
	for( INT i = 0 ; i < FEditorConstraints::MAX_GRID_SIZES ; ++i )
	{
		GEditor->Constraints.GridSizes[i] = (float)(1 << i);
	}

}

void WxEditorFrame::Send(ECallbackEventType Event)
{
}

void WxEditorFrame::SetStatusBarType(EStatusBar InStatusBar)
{
	wxFrame::SetStatusBar(StatusBars[InStatusBar]);
	if (StatusBars[InStatusBar])
	{
		const wxRect Rect = StatusBars[SB_Standard]->GetRect();
		for (INT Index = 0; Index < SB_Max; ++Index)
		{
			StatusBars[Index]->SetSize(Rect);
		}
		for (INT Index = 0; Index < SB_Max; ++Index)
		{
			StatusBars[Index]->Show(Index == InStatusBar);
		}
	}
}

void WxEditorFrame::OnMove(wxMoveEvent&)
{
	if (!IsIconized() && !IsMaximized())
	{
		FramePos = GetPosition();
	}
}

void WxEditorFrame::OnSplitterChanging(wxSplitterEvent& Event)
{
	if (ViewportConfigData && ViewportConfigData->IsViewportMaximized())
	{
		Event.Veto();
	}
}

void WxEditorFrame::OnSplitterDblClk(wxSplitterEvent& Event)
{
	Event.Veto();
}

#if UE3_RETAIL_TD
void WxEditorFrame::OnIconize(wxIconizeEvent&)
{
	if (!IsIconized())
	{
		RestoreAllChildren();
	}
}

void WxEditorFrame::OnMaximize(wxMaximizeEvent&)
{
	if (IsMaximized())
	{
		RestoreAllChildren();
	}
}

void WxEditorFrame::RestoreAllChildren()
{
	const wxWindowList Children = GetChildren();
	for (wxWindowList::compatibility_iterator Node = Children.GetFirst(); Node; Node = Node->GetNext())
	{
		wxTopLevelWindow* Child = wxDynamicCast(Node->GetData(), wxTopLevelWindow);
		if (Child && Child->IsIconized())
		{
			Child->Iconize(false);
		}
	}
}

WxEditorFrame::~WxEditorFrame()
{
	UE3::RetailUnrealEd::FEditorModeTools& ModeTools = UE3::RetailUnrealEd::GEditorModeTools();
	if (ModeTools.GetCurrentModeID() == UE3::RetailUnrealEd::EM_CoverEdit)
	{
		ModeTools.SetCurrentMode(UE3::RetailUnrealEd::EM_Default);
	}

	if (ViewportConfigData)
	{
		ViewportConfigData->SaveToINI();
	}
	delete ViewportConfigData;
	ViewportConfigData = NULL;

	GEditor->SaveConfig();
	ModeTools.SaveConfig();

	GUnrealEd->GetBrowserManager()->SaveState();
	GUnrealEd->GetBrowserManager()->DestroyBrowsers();

	GConfig->SetInt(TEXT("EditorFrame"), TEXT("FramePos.x"), FramePos.x, GEditorUserSettingsIni);
	GConfig->SetInt(TEXT("EditorFrame"), TEXT("FramePos.y"), FramePos.y, GEditorUserSettingsIni);
	GConfig->SetInt(TEXT("EditorFrame"), TEXT("FrameSize.x"), FrameSize.x, GEditorUserSettingsIni);
	GConfig->SetInt(TEXT("EditorFrame"), TEXT("FrameSize.y"), FrameSize.y, GEditorUserSettingsIni);
	GConfig->SetInt(TEXT("EditorFrame"), TEXT("FrameMaximized"), bFrameMaximized, GEditorUserSettingsIni);
	GConfig->SetBool(TEXT("EditorFrame"), TEXT("ViewportResizeTogether"), bViewportResizeTogether, GEditorUserSettingsIni);

	GIsRequestingExit = TRUE;
}

void WxEditorFrame::Create()
{
	const wxString Caption(*GetLocalizedCaption());
	GConfig->GetInt(TEXT("EditorFrame"), TEXT("FramePos.x"), FramePos.x, GEditorUserSettingsIni);
	GConfig->GetInt(TEXT("EditorFrame"), TEXT("FramePos.y"), FramePos.y, GEditorUserSettingsIni);
	GConfig->GetInt(TEXT("EditorFrame"), TEXT("FrameSize.x"), FrameSize.x, GEditorUserSettingsIni);
	GConfig->GetInt(TEXT("EditorFrame"), TEXT("FrameSize.y"), FrameSize.y, GEditorUserSettingsIni);
	GConfig->GetBool(TEXT("EditorFrame"), TEXT("ViewportResizeTogether"), bViewportResizeTogether, GEditorUserSettingsIni);

	const bool bSuccess = wxFrame::Create(NULL, wxID_ANY, Caption, FramePos, FrameSize);
	check(bSuccess);

	StatusBars[SB_Standard] = NULL;
	if (HWND Window = (HWND)GetHandle())
	{
		::SetWindowPos(Window, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
		::SetForegroundWindow(Window);
		::SetWindowPos(Window, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
	}
}

FString WxEditorFrame::GetLocalizedCaption()
{
	FString LocalizationFile(TEXT("UnrealEd"));
	GConfig->GetString(TEXT("EditorFrame"), TEXT("LocalizationFile"), LocalizationFile, GEditorIni);

	FString CaptionFormat = Localize(TEXT("EditorFrame"), TEXT("Caption"), *LocalizationFile, NULL, TRUE);
	if (CaptionFormat.Len() == 0)
	{
		CaptionFormat = TEXT("UnrealEd");
	}

	FString GameName;
	FString GameNameShort;
	GConfig->GetString(TEXT("URL"), TEXT("GameName"), GameName, GEngineIni);
	GConfig->GetString(TEXT("URL"), TEXT("GameNameShort"), GameNameShort, GEngineIni);
	return FString::Printf(LocalizeSecure(CaptionFormat, *GameName, *GameNameShort));
}

void WxEditorFrame::RefreshCaption(const FFilename* LevelFilename)
{
	FString GameName;
	FString GameNameShort;
	GConfig->GetString(TEXT("URL"), TEXT("GameName"), GameName, GEngineIni);
	GConfig->GetString(TEXT("URL"), TEXT("GameNameShort"), GameNameShort, GEngineIni);

	const FString MapName = LevelFilename->Len() ? LevelFilename->GetBaseFilename() : LocalizeUnrealEd("Untitled");
	FString CaptionFormat = LocalizeUnrealEd("UnrealEdCaption_F");
	const FString Caption = FString::Printf(LocalizeSecure(CaptionFormat, *MapName, *GameName, *GameNameShort));
	SetTitle(*Caption);
}
#else
/**
 * Part 2 of the 2 phase creation process. First it loads the localized caption.
 * Then it creates the window with that caption. And finally finishes the
 * window initialization
 */
void WxEditorFrame::Create()
{
	wxString Caption = *GetLocalizedCaption();

	GConfig->GetInt( TEXT("EditorFrame"), TEXT("FramePos.x"), (INT&)FramePos.x, GEditorUserSettingsIni );
	GConfig->GetInt( TEXT("EditorFrame"), TEXT("FramePos.y"), (INT&)FramePos.y, GEditorUserSettingsIni );
	GConfig->GetInt( TEXT("EditorFrame"), TEXT("FrameSize.x"), (INT&)FrameSize.x, GEditorUserSettingsIni );
	GConfig->GetInt( TEXT("EditorFrame"), TEXT("FrameSize.y"), (INT&)FrameSize.y, GEditorUserSettingsIni );
	GConfig->GetBool( TEXT("EditorFrame"), TEXT("ViewportResizeTogether"), bViewportResizeTogether, GEditorUserSettingsIni );

	// Ensure that the window doesn't overlap the windows toolbar
	FWindowUtil::ForceTopLeftPosOffToolbar( FramePos.x, FramePos.y );

	// Assert if this fails
	const bool bSuccess = wxFrame::Create( NULL, -1, Caption, FramePos, FrameSize );
	check( bSuccess );

	for( INT StatusBarIndex = 0; StatusBarIndex < SB_Max; ++StatusBarIndex )
	{
		StatusBars[ StatusBarIndex ] = NULL;
	}

	HWND WindowHnd = (HWND)this->GetHandle();
	if( WindowHnd )
	{
		// Set the window icon
		{
			extern INT GEditorIcon;

			// @todo: Ideally we could set the icon a bit earlier, or adjust the window class's icon before the window is created
			// @todo: Consider using wxIcon and wxFrame::SetIcon here instead (which will propagate icons to child windows)
			HICON EditorIconHandle = LoadIcon( hInstance, MAKEINTRESOURCE( GEditorIcon ) );
			if( EditorIconHandle != NULL )
			{
				::SendMessage( WindowHnd, WM_SETICON, (WPARAM)ICON_SMALL, (LPARAM)EditorIconHandle );
				::SendMessage( WindowHnd, WM_SETICON, (WPARAM)ICON_BIG, (LPARAM)EditorIconHandle );
			}
		}

		// Make window foreground.
		SetWindowPos( WindowHnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE );
		SetWindowPos( WindowHnd, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE );
	}
	
	//read constants from the 
	InitWireframeConstants();

	GCallbackEvent->Register(CALLBACK_FileChanged, this);

	//turn on file notifications if we need to 
	SetFileSystemNotifications(GEditor->AccessUserSettings().bAutoReimportTextures, GEditor->AccessUserSettings().bAutoReimportApexAssets);

	// Set help text to appear in the 5th slot of the status bar
	SetStatusBarPane(5);
}

/**
 * Returns the localized caption for this frame window. It looks in the
 * editor's INI file to determine which localization file to use
 */
FString WxEditorFrame::GetLocalizedCaption(FString levelName)
{
	if(levelName == TEXT(""))
	{
		return FString::Printf(TEXT("Duke's Enormous Tool 2004"));
	}

	return FString::Printf(TEXT("Duke's Enormous Tool 2004: %s"), *levelName);
}

/**
 * Updates the application's title bar caption.
 */
void WxEditorFrame::RefreshCaption(const FFilename* LevelFilename)
{
	FString BaseCaption;
	
	if(LevelFilename->Len() > 0)
		BaseCaption = GetLocalizedCaption(*LevelFilename);
	else
		BaseCaption = GetLocalizedCaption(TEXT("Untitled"));

	//const FString CaptionWithLevel = *FString::Printf( LocalizeSecure(LocalizeUnrealEd("UnrealEdCaption_F"), (LevelFilename->Len()?*LevelFilename->GetBaseFilename():*LocalizeUnrealEd("Untitled")), *BaseCaption) );
	SetTitle( *BaseCaption );
}
#endif
