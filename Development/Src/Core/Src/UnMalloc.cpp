/*=============================================================================
    UnMalloc.cpp: Native allocator initialization.
    Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "CorePrivate.h"

#include "FMallocAnsi.h"
#include "FMallocDebug.h"
#include "FMallocThreadSafeProxy.h"

#if _WINDOWS && _WIN64
#include "FMallocTBB.h"
#elif _WINDOWS || WIIU
#include "MallocBinned.h"
#endif

#if TRACK_MEM_USING_TAGS
#include "FMallocProxySimpleTag.h"
#elif TRACK_MEM_USING_STAT_SECTIONS
#include "FMallocProxySimpleTrack.h"
#elif USE_MALLOC_PROFILER
void appInstallEngineMallocProfiler();
#endif

/** Helper function called on first allocation to create and initialize GMalloc */
void GCreateMalloc()
{
#if PS3
	#include "FMallocPS3.h"

	// give malloc a buffer to use instead of calling malloc internally
	static char buf[0x8000];
	setvbuf(stdout, buf, _IOLBF, sizeof(buf));

#if USE_FMALLOC_POOLED
	FMallocPS3Pooled::StaticInit();
	static FMallocPS3Pooled MallocPS3;
#endif

#if USE_FMALLOC_DL
	FMallocPS3DL::StaticInit();
	static FMallocPS3DL MallocPS3;
#endif

	// point to the static object
	GMalloc = &MallocPS3;

#elif defined(XBOX)
	GMalloc = new FMallocXenonPooled();
#elif _WIN64
	GMalloc = new FMallocTBB();
#elif IPHONE
	GMalloc = new FMallocIPhoneDL();
#elif ANDROID
	GMalloc = new FMallocAnsi();
#elif FLASH
	GMalloc = new FMallocAnsi();
#elif NGP
	GMalloc = new FMallocNGPDL();
#elif PLATFORM_MACOSX
	GMalloc = new FMallocAnsi();
#elif PLATFORM_UNIX
	GMalloc = new FMallocAnsi();
#elif WIIU
	GMalloc = new FMallocBinned();
#elif _DEBUG && !USE_MALLOC_PROFILER
	GMalloc = new FMallocDebug();
#elif _WINDOWS
	GMalloc = new FMallocBinned();
#else
	#error Please define your platform.
#endif

#if TRACK_MEM_USING_TAGS
#if USE_MALLOC_PROFILER || TRACK_MEM_USING_STAT_SECTIONS
	#error Only a single memory allocator should be used at once.  There are multiple defined
#endif	//#if USE_MALLOC_PROFILER || TRACK_MEM_USING_STAT_SECTIONS
	GMalloc = new FMallocProxySimpleTag( GMalloc );
#elif TRACK_MEM_USING_STAT_SECTIONS
#if USE_MALLOC_PROFILER
	warnf(TEXT("Running with multiple allocators defined!"));
#endif	//#if USE_MALLOC_PROFILER
	GMalloc = new FMallocProxySimpleTrack( GMalloc );
#elif USE_MALLOC_PROFILER
	#if (_WINDOWS && !(defined(_DEBUG)) && !LOAD_SYMBOLS_FOR_STACK_WALKING)
		#pragma message("**** MallocProfiler not supported in this configuration!**** ")
	#endif
	appInstallEngineMallocProfiler();
#endif

	// if the allocator is already thread safe, there is no need for the thread safe proxy
	if (!GMalloc->IsInternallyThreadSafe())
	{
		GMalloc = new FMallocThreadSafeProxy( GMalloc );
	}
}
