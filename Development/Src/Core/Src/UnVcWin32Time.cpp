/*=============================================================================
	UnVcWin32Time.cpp: Visual C++ Windows 32-bit core.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "CorePrivate.h"
#if _WINDOWS

void appSleep( FLOAT Seconds )
{
	Sleep( (DWORD)(Seconds * 1000.0) );
}

void appSleepInfinite()
{
	Sleep(INFINITE);
}

void appSystemTime( INT& Year, INT& Month, INT& DayOfWeek, INT& Day, INT& Hour, INT& Min, INT& Sec, INT& MSec )
{
	SYSTEMTIME st;
	GetLocalTime( &st );

	Year		= st.wYear;
	Month		= st.wMonth;
	DayOfWeek	= st.wDayOfWeek;
	Day			= st.wDay;
	Hour		= st.wHour;
	Min			= st.wMinute;
	Sec			= st.wSecond;
	MSec		= st.wMilliseconds;
}

DOUBLE GSecondsPerCycle = 0.0;

DOUBLE appInitTiming()
{
	LARGE_INTEGER Frequency;
	QueryPerformanceFrequency(&Frequency);
	GSecondsPerCycle = 1.0 / Frequency.QuadPart;
	return appReadPerformanceCounterSeconds();
}

DOUBLE GStartTime = appInitTiming();

void appUtcTime( INT& Year, INT& Month, INT& DayOfWeek, INT& Day, INT& Hour, INT& Min, INT& Sec, INT& MSec )
{
	SYSTEMTIME st;
	GetSystemTime( &st );

	Year		= st.wYear;
	Month		= st.wMonth;
	DayOfWeek	= st.wDayOfWeek;
	Day			= st.wDay;
	Hour		= st.wHour;
	Min			= st.wMinute;
	Sec			= st.wSecond;
	MSec		= st.wMilliseconds;
}

#endif
