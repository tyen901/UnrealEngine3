/*=============================================================================
	Surface.cpp: USurface implementation.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#if UE3_RETAIL_NATIVE_LOOKUP
#include "UnCoreNative.h"
#endif

IMPLEMENT_CLASS(USurface);

#if UE3_RETAIL_NATIVE_LOOKUP
static_assert(sizeof(USurface) == 0x3c);

namespace
{
	const Native* FindSurfaceNative(const TCHAR* Name)
	{
		if (appStrcmp(Name, TEXT("intUSurfaceexecGetSurfaceHeight")) == 0)
		{
			static const Native Height = static_cast<Native>(&USurface::execGetSurfaceHeight);
			return &Height;
		}
		if (appStrcmp(Name, TEXT("intUSurfaceexecGetSurfaceWidth")) == 0)
		{
			static const Native Width = static_cast<Native>(&USurface::execGetSurfaceWidth);
			return &Width;
		}
		return NULL;
	}
}

void InitializeRetailSurfaceRegistrant(INT& Lookup)
{
	USurface::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindSurfaceNative);
}
#endif

void USurface::execGetSurfaceWidth(FFrame& Stack,RESULT_DECL)
{
	P_FINISH;
	*(FLOAT*)Result = GetSurfaceWidth();
}

void USurface::execGetSurfaceHeight(FFrame& Stack,RESULT_DECL)
{
	P_FINISH;
	*(FLOAT*)Result = GetSurfaceHeight();
}
