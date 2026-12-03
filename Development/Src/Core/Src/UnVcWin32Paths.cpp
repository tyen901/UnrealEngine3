/*=============================================================================
	UnVcWin32Paths.cpp: Win32 executable paths.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "CorePrivate.h"

#if _WINDOWS && !CONSOLE

extern "C"
{
	HINSTANCE hInstance;
}

const TCHAR* appBaseDir()
{
	static TCHAR Result[512];
	if( !Result[0] )
	{
		if( GUnicodeOS )
		{
			GetModuleFileNameW( hInstance, Result, ARRAY_COUNT(Result) );
		}
		else
		{
			ANSICHAR ModulePath[256] = {};
			GetModuleFileNameA( hInstance, ModulePath, ARRAY_COUNT(ModulePath) );
			MultiByteToWideChar( CP_ACP, 0, ModulePath, -1, Result, ARRAY_COUNT(Result) );
		}
		INT StringLength = appStrlen(Result);

		if( StringLength > 0 )
		{
			--StringLength;
			for(; StringLength > 0; StringLength-- )
			{
				if( Result[StringLength - 1] == PATH_SEPARATOR[0] || Result[StringLength - 1] == '/' )
				{
					break;
				}
			}
		}
		Result[StringLength] = 0;
	}
	return Result;
}


// The save archive uses the same filtered account name on each request.
const TCHAR* appUserName()
{
	static TCHAR Result[256];
	if (!Result[0])
	{
		DWORD Size = ARRAY_COUNT(Result);
		if (GUnicodeOS)
		{
			GetUserNameW(Result, &Size);
		}
		else
		{
			ANSICHAR Name[ARRAY_COUNT(Result)] = {};
			GetUserNameA(Name, &Size);
			MultiByteToWideChar(CP_ACP, 0, Name, -1, Result, ARRAY_COUNT(Result));
		}

		TCHAR* Dest = Result;
		for (const TCHAR* Source = Result; *Source; ++Source)
		{
			if (appIsAlnum(*Source))
			{
				*Dest++ = *Source;
			}
		}
		*Dest = 0;
	}
	return Result;
}

void* appGetDllHandle(const TCHAR* Filename)
{
	if (GUnicodeOS)
	{
		return LoadLibraryW(Filename);
	}
	return LoadLibraryA(TCHAR_TO_ANSI(Filename));
}

void appFreeDllHandle(void* DllHandle)
{
	FreeLibrary(static_cast<HMODULE>(DllHandle));
}

void* appGetDllExport(void* DllHandle, const TCHAR* ProcName)
{
	return reinterpret_cast<void*>(GetProcAddress(static_cast<HMODULE>(DllHandle), TCHAR_TO_ANSI(ProcName)));
}

#endif
