/*=============================================================================
    WindowPlacement.cpp: Editor window placement.
    Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "XWindow.h"
#include "Engine.h"
#include "Utils.h"

/*-----------------------------------------------------------------------------
	FWindowUtil.
-----------------------------------------------------------------------------*/

// Returns the width of InA as a percentage in relation to InB.
FLOAT FWindowUtil::GetWidthPct( const wxRect& InA, const wxRect& InB )
{
	check( (FLOAT)InB.GetWidth() );
	return InA.GetWidth() / (FLOAT)InB.GetWidth();
}

// Returns the height of InA as a percentage in relation to InB.
FLOAT FWindowUtil::GetHeightPct( const wxRect& InA, const wxRect& InB )
{
	check( (FLOAT)InB.GetHeight() );
	return InA.GetHeight() / (FLOAT)InB.GetHeight();
}

// Returns the real client area of this window, minus any toolbars and other docked controls.
wxRect FWindowUtil::GetClientRect( const wxWindow& InThis, const wxToolBar* InToolBar )
{
	wxRect rc = InThis.GetClientRect();

	if( InToolBar )
	{
		rc.y += InToolBar->GetClientRect().GetHeight();
		rc.height -= InToolBar->GetClientRect().GetHeight();
	}

	return rc;
}

// Loads the position/size and other information about InWindow from the INI file
// and applies them.

void FWindowUtil::LoadPosSize( const FString& InName, wxTopLevelWindow* InWindow, INT InX, INT InY, INT InW, INT InH )
{
	check( InWindow );

	FString Wk;
	GConfig->GetString( TEXT("WindowPosManager"), *InName, Wk, GEditorUserSettingsIni );

	TArray<FString> Args;
	wxRect rc(InX,InY,InW,InH);
	UBOOL Maximized = FALSE, Minimized = FALSE;
	if( Wk.ParseIntoArray( &Args, TEXT(","), 0 ) >= 3 )
	{
		// Break out the arguments

		INT X = appAtoi( *Args(0) );
		INT Y = appAtoi( *Args(1) );
		const INT W = appAtoi( *Args(2) );
		const INT H = appAtoi( *Args(3) );

		FString MaxName = InName+TEXT("Maximized");
		FString MinName = InName+TEXT("Minimized");
		GConfig->GetBool( TEXT("WindowPosManager"), *MaxName, Maximized, GEditorUserSettingsIni );
		GConfig->GetBool( TEXT("WindowPosManager"), *MinName, Minimized, GEditorUserSettingsIni );

		// Make sure that the window is going to be on the visible screen
		const INT Threshold = 20;
		INT vleft = ::GetSystemMetrics( SM_XVIRTUALSCREEN )-Threshold;
		INT vtop = ::GetSystemMetrics( SM_YVIRTUALSCREEN )-Threshold;
		ForceTopLeftPosOffToolbar( vleft, vtop );
		const INT vright = vleft + ::GetSystemMetrics( SM_CXVIRTUALSCREEN )+Threshold;
		const INT vbottom = vtop + ::GetSystemMetrics( SM_CYVIRTUALSCREEN )+Threshold;

		if( X < vleft || X >= vright )		X = vleft;
		if( Y < vtop || Y >= vbottom )		Y = vtop;

		// Set the windows attributes

		rc.SetX( X );
		rc.SetY( Y );
		rc.SetWidth( W );
		rc.SetHeight( H );
	}

	InWindow->SetSize( rc );
	if( Maximized )
	{
		InWindow->Maximize();
	}
	else if( Minimized )
	{
		InWindow->Iconize( TRUE );
	}
}

/**
* If vLeft or vTop are under the windows toolbar, they are moved out from under it
*
* @param	vLeft			The default left position.
* @param	vTop			The default top position
*/
void FWindowUtil::ForceTopLeftPosOffToolbar( INT& vLeft, INT& vTop )
{
	// Get the window's current rectangle ...
	HWND Desktop = GetDesktopWindow();
	RECT rcWnd;
	GetWindowRect( Desktop, &rcWnd );

	// Figure out the best monitor for that window.
	HMONITOR hBestMonitor = MonitorFromRect( &rcWnd, MONITOR_DEFAULTTONEAREST );

	// Get information about that monitor
	MONITORINFO MonitorInfo;
	MonitorInfo.cbSize = sizeof(MonitorInfo);
	GetMonitorInfo( hBestMonitor, &MonitorInfo);

	// Figure out the work area not covered by taskbar
	RECT rcWorkArea = MonitorInfo.rcWork;

	vLeft =  ( (vLeft < rcWorkArea.left) && (vLeft >= 0) ) ? rcWorkArea.left : vLeft;
	vTop =  ( (vTop < rcWorkArea.top)  && (vTop >= 0) ) ? rcWorkArea.top : vTop;
}

// Saves the position/size and other relevant info about InWindow to the INI file.
void FWindowUtil::SavePosSize( const FString& InName, const wxTopLevelWindow* InWindow )
{
	check( InWindow );

	UBOOL Maximized = InWindow->IsMaximized() ? TRUE: FALSE;
	UBOOL Minimized = InWindow->IsIconized() ? TRUE: FALSE;

	FString MaxName = InName+TEXT("Maximized");
	FString MinName = InName+TEXT("Minimized");

	GConfig->SetBool( TEXT("WindowPosManager"), *MaxName, Maximized, GEditorUserSettingsIni );
	GConfig->SetBool( TEXT("WindowPosManager"), *MinName, Minimized, GEditorUserSettingsIni );

	//If the window is not Maximized or Minimized save position and dimensions of window
	if( !Minimized && !Maximized )
	{
		wxRect rc = InWindow->GetRect();
		FString Wk = *FString::Printf( TEXT("%d,%d,%d,%d"), rc.GetX(), rc.GetY(), rc.GetWidth(), rc.GetHeight() );
		GConfig->SetString( TEXT("WindowPosManager"), *InName, *Wk, GEditorUserSettingsIni );
	}
}
