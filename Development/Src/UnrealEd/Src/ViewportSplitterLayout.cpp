/**
 * Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
 */

#if UE3_RETAIL_TD
#include "RetailEditorFrame.h"
#else
#include "UnrealEd.h"
#endif

/*
 * Scales the splitter windows proportionally.
 * Used when switching between windowed and maximized mode.
 */
void FViewportConfig_Data::ResizeProportionally( FLOAT ScaleX, FLOAT ScaleY, UBOOL bRedraw/*=TRUE*/ )
{
	if ( MaximizedViewport >= 0 )
	{
		Layout();
	}
	else
	{
		for( INT x = 0 ; x < SplitterWindows.Num() ; ++x )
		{
			wxSplitterWindow* Splitter = SplitterWindows(x);
			wxSize WindowSize = Splitter->GetSize();
			FLOAT Scale, OldSize;
			if (Splitter->GetSplitMode() == wxSPLIT_HORIZONTAL)
			{
				Scale = ScaleY;
				OldSize = WindowSize.y;
			}
			else
			{
				Scale = ScaleX;
				OldSize = WindowSize.x;
			}
			FLOAT NewSize = FLOAT(OldSize) * Scale;
			FLOAT Proportion = FLOAT(Splitter->GetSashPosition()) / OldSize;
			INT Sash = appTrunc( Proportion * NewSize );
			Splitter->SetSashPosition( Sash, bRedraw == TRUE );
		}
	}
}

/**
 * Returns TRUE if a viewport is maximized, otherwise FALSE.
 */
UBOOL FViewportConfig_Data::IsViewportMaximized()
{
	return (MaximizedViewport >= 0);
}

/**
 * Finds which SplitterWindow contains the specified window.
 * Returns the index in the SplitterWindow array, or -1 if not found.
 * It also returns which window it was:
 *    WindowID == 1 if it was the first window (GetWindow1)
 *    WindowID == 2 if it was the second window (GetWindow2)
 * WindowID may be NULL.
 */
INT FViewportConfig_Data::FindSplitter( wxWindow* ContainedWindow, INT *WhichWindow/*=NULL*/ )
{
	// First, find the ViewportWindow:
	INT i;
	wxSplitterWindow* Splitter;
	INT Found=0;
	for( i=0; i < SplitterWindows.Num(); ++i )
	{
		Splitter = SplitterWindows(i);
		if ( ContainedWindow == Splitter->GetWindow1() )
		{
			Found = 1;
			break;
		}
		if ( ContainedWindow == Splitter->GetWindow2() )
		{
			Found = 2;
			break;
		}
	}
	if ( !Found )
	{
		return -1;
	}
	if ( WhichWindow )
	{
		*WhichWindow = Found;
	}
	return i;
}

#if UE3_RETAIL_TD
void FViewportConfig_Data::Layout()
{
	if (!IsViewportMaximized())
	{
		return;
	}

	constexpr INT MaxSplitters = 3;
	INT Path[MaxSplitters] = {};
	check(SplitterWindows.Num() <= MaxSplitters);

	wxWindow* Window = Viewports[MaximizedViewport].ViewportWindow;
	INT Child;
	INT Index = FindSplitter(Window, &Child);
	while (Index != INDEX_NONE)
	{
		Path[Index] = Child;
		Window = SplitterWindows(Index);
		Index = FindSplitter(Window, &Child);
	}

	for (INT SplitterIndex = 0; SplitterIndex < SplitterWindows.Num(); ++SplitterIndex)
	{
		wxSplitterWindow* Splitter = SplitterWindows(SplitterIndex);
		const wxSize Client = Splitter->GetClientSize();
		const INT Extent = Splitter->GetSplitMode() == wxSPLIT_HORIZONTAL ? Client.y : Client.x;
		// wxSplitterWindow interprets a negative sash offset from the far edge.
		const INT Position = Path[SplitterIndex] == 1 ? Extent : Path[SplitterIndex] == 2 ? -Extent : 0;
		Splitter->SetSashPosition(Position, false);
		Splitter->UpdateSize();
	}
}
#endif
