/**
 * Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
 */

#include "LaunchPrivate.h"

#if _WINDOWS

#include "SplashScreen.h"

#if WITH_EDITOR
#include "PropertyWindowManager.h"
#endif
#include <errorrep.h>
#include <werapi.h>

#pragma comment(lib, "Faultrep.lib")
#pragma comment(lib, "wer.lib")


//
// Minidump support/ exception handling.
//

#pragma pack(push,8)
#include <dbghelp.h>
#pragma pack(pop)

TCHAR MiniDumpFilenameW[1024] = TEXT("");
static UBOOL GAlreadyCreatedMinidump = FALSE;

INT CreateMiniDump( LPEXCEPTION_POINTERS ExceptionInfo )
{
	// Only create a minidump the first time this function is called.
	// (Can be called the first time from the RenderThread, then a second time from the MainThread.)
	if ( GAlreadyCreatedMinidump == FALSE )
	{
		GAlreadyCreatedMinidump = TRUE;

		// Try to create file for minidump.
		HANDLE FileHandle	= CreateFileW( MiniDumpFilenameW, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL );
			
		// Write a minidump.
		if( FileHandle != INVALID_HANDLE_VALUE )
		{
			MINIDUMP_EXCEPTION_INFORMATION DumpExceptionInfo;

            DumpExceptionInfo.ThreadId			= ::GetCurrentThreadId();
			DumpExceptionInfo.ExceptionPointers	= ExceptionInfo;
			DumpExceptionInfo.ClientPointers	= true;

			MiniDumpWriteDump( GetCurrentProcess(), GetCurrentProcessId(), FileHandle, MiniDumpWithIndirectlyReferencedMemory, &DumpExceptionInfo, NULL, NULL );
			CloseHandle( FileHandle );
		}

		const SIZE_T StackTraceSize = 65535;
		ANSICHAR* StackTrace = (ANSICHAR*) appSystemMalloc( StackTraceSize );
		StackTrace[0] = 0;
		// Walk the stack and dump it to the allocated memory.
		appStackWalkAndDump( StackTrace, StackTraceSize, 0, ExceptionInfo->ContextRecord );
#if !CONSOLE
		appStrncat( GErrorHist, ANSI_TO_TCHAR(StackTrace), ARRAY_COUNT(GErrorHist) - 1 );
#endif
		appSystemFree( StackTrace );

#if SHIPPING_PC_GAME 
		DWORD dwOpt = 0;
		EFaultRepRetVal repret = ReportFault( ExceptionInfo, dwOpt);
#endif
	}

	return EXCEPTION_EXECUTE_HANDLER;
}

#endif   //_WINDOWS
