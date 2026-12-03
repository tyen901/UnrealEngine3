/*=============================================================================
	UnVcWin32NamedEvents.cpp: Windows named profiling events.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "CorePrivate.h"

#if _WINDOWS

/**
 * Platform specific function for adding a named event that can be viewed in PIX
 */
void appBeginNamedEvent(const FColor& Color,const TCHAR* Text)
{
}

/**
 * Platform specific function for closing a named event that can be viewed in PIX
 */
void appEndNamedEvent()
{
}

#endif
