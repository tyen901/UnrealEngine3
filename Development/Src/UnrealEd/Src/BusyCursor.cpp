/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#if UE3_RETAIL_TD
#include "XWindow.h"
#include "Core.h"
#else
#include "UnrealEd.h"
#endif
#include "BusyCursor.h"

static INT GScopedBusyCursorReferenceCounter = 0;

FScopedBusyCursor::FScopedBusyCursor()
{
	// Reference count so FScopedBusyCursor instances can nest.
#if UE3_RETAIL_TD
	if (GScopedBusyCursorReferenceCounter == 0)
#else
	if ( !GIsUCC && GScopedBusyCursorReferenceCounter == 0 )
#endif
	{
		wxBeginBusyCursor( wxHOURGLASS_CURSOR );
	}
	GScopedBusyCursorReferenceCounter++;
}

FScopedBusyCursor::~FScopedBusyCursor()
{
	// Reference count so FScopedBusyCursor instances can nest.
	--GScopedBusyCursorReferenceCounter;
#if UE3_RETAIL_TD
	if (GScopedBusyCursorReferenceCounter == 0)
#else
	if ( !GIsUCC && GScopedBusyCursorReferenceCounter == 0 )
#endif
	{
		wxEndBusyCursor();
	}
}
