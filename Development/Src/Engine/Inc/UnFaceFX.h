/*=============================================================================
	UnFaceFX.h: FaceFX types and engine entry points.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#ifndef _UNFACEFX_H_
#define _UNFACEFX_H_

#if WITH_FACEFX_SDK

namespace OC3Ent
{
namespace Face
{
class FxActor;
class FxActorInstance;
class FxAnimSet;
}
}

// Initialize FaceFX.
void UnInitFaceFX( void );
// Shut down FaceFX.
void UnShutdownFaceFX( void );
#if STATS
void UpdateFaceFXMemoryStats( void );
#endif

/** FaceFX stats */
enum EFaceFXStats
{
	STAT_FaceFX_TickTime = STAT_FaceFXFirstStat,
	STAT_FaceFX_BeginFrameTime,
	STAT_FaceFX_MorphPassTime,
	STAT_FaceFX_MaterialPassTime,
	STAT_FaceFX_BoneBlendingPassTime,
	STAT_FaceFX_EndFrameTime,
	STAT_FaceFX_PlayAnim,
	STAT_FaceFX_PlayAnim1,
	STAT_FaceFX_PlayAnim2,
	STAT_FaceFX_PlayAnim3,
	STAT_FaceFX_PlayAnim4,
	STAT_FaceFX_PlayAnim5,
	STAT_FaceFX_PlayAnim6,
	STAT_FaceFX_PlayAnim7,
	STAT_FaceFX_Mount,
	STAT_FaceFX_UnMount
};

#endif // WITH_FACEFX_SDK
#endif // _UNFACEFX_H_
