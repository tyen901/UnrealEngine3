/*=============================================================================
	UnVcWin32Format.cpp: Win32 argument-list and system message formatting.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "CorePrivate.h"

#if _WINDOWS && !CONSOLE

#include <stdio.h>

INT appGetVarArgs( TCHAR* Dest, SIZE_T DestSize, INT Count, const TCHAR*& Fmt, va_list ArgPtr )
{
	const INT Result = _vsnwprintf_s(Dest, DestSize, Count, Fmt, ArgPtr);
	va_end( ArgPtr );
	return Result;
}

INT appGetVarArgsAnsi( ANSICHAR* Dest, SIZE_T DestSize, INT Count, const ANSICHAR*& Fmt, va_list ArgPtr )
{
	const INT Result = _vsnprintf_s(Dest, DestSize, Count, Fmt, ArgPtr);
	va_end( ArgPtr );
	return Result;
}

UBOOL GUnicodeOS = FALSE;

void appInitWin32Unicode()
{
	OSVERSIONINFOW Version = {};
	Version.dwOSVersionInfoSize = sizeof(Version);
	GetVersionExW(&Version);
	GUnicodeOS = Version.dwPlatformId == VER_PLATFORM_WIN32_NT;
}

const TCHAR* appGetSystemErrorMessage(INT Error)
{
	static TCHAR Message[1024];
	Message[0] = TEXT('\0');
	if( Error == 0 )
	{
		Error = GetLastError();
	}

	if( GUnicodeOS )
	{
		FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM, NULL, Error, 0, Message, ARRAY_COUNT(Message), NULL);
	}
	else
	{
		ANSICHAR AnsiMessage[ARRAY_COUNT(Message)];
		const DWORD Length = FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM, NULL, Error, 0,
			AnsiMessage, ARRAY_COUNT(AnsiMessage), NULL);
		if( Length != 0 )
		{
			MultiByteToWideChar(CP_ACP, 0, AnsiMessage, Length + 1, Message, ARRAY_COUNT(Message));
		}
	}

	if( TCHAR* End = appStrchr(Message, TEXT('\r')) )
	{
		*End = TEXT('\0');
	}
	if( TCHAR* End = appStrchr(Message, TEXT('\n')) )
	{
		*End = TEXT('\0');
	}
	return Message;
}

#endif
