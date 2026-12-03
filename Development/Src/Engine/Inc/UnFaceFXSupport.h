/*=============================================================================
	UnFaceFXSupport.h: FaceFX support.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#ifndef _UNFACEFXSUPPORT_H_
#define _UNFACEFXSUPPORT_H_

#include "UnFaceFX.h"

#if WITH_FACEFX_SDK

#if PS3_SNC
#pragma diag_suppress=112,552
#endif

#include "../../../External/FaceFX/FxSDK/Inc/FxSDK.h"
#include "../../../External/FaceFX/FxSDK/Inc/FxMemory.h"
#include "../../../External/FaceFX/FxSDK/Inc/FxActor.h"
#include "../../../External/FaceFX/FxSDK/Inc/FxActorInstance.h"
#include "../../../External/FaceFX/FxSDK/Inc/FxArchiveStoreFile.h"
#include "../../../External/FaceFX/FxSDK/Inc/FxArchiveStoreMemory.h"

#if PS3_SNC
#pragma diag_default=112,552
#endif

// Set this to 1 to log FaceFX performance timing data to the log.
#define LOG_FACEFX_PERF 0

#endif // WITH_FACEFX_SDK

#endif // _UNFACEFXSUPPORT_H_