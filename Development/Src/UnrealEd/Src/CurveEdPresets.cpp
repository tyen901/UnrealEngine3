/*=============================================================================
	CurveEdPresets.cpp: CurveEditor preset functions
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#if UE3_RETAIL_NATIVE_LOOKUP
#include "EnginePrivate.h"
#include "../../../Retail/Src/UnrealEd/Inc/CurveEdPresetClasses.h"
#else
#include "UnrealEd.h"
#endif

IMPLEMENT_CLASS(UCurveEdPresetBase);
IMPLEMENT_CLASS(UCurveEdPreset_CosWave);
IMPLEMENT_CLASS(UCurveEdPreset_LinearDecay);
IMPLEMENT_CLASS(UCurveEdPreset_Nothing);
IMPLEMENT_CLASS(UCurveEdPreset_SineWave);
IMPLEMENT_CLASS(UCurveEdPreset_UserSet);

#if UE3_RETAIL_NATIVE_LOOKUP
namespace UE3::RetailUnrealEd
{
static_assert(sizeof(UCurveEdPresetBase) == 0x3c);
UClass* StaticClassCurveEdPresetBase() { return UCurveEdPresetBase::StaticClass(); }
static_assert(sizeof(UCurveEdPreset_CosWave) == 0x48);
UClass* StaticClassCurveEdPreset_CosWave() { return UCurveEdPreset_CosWave::StaticClass(); }
static_assert(sizeof(UCurveEdPreset_LinearDecay) == 0x4c);
UClass* StaticClassCurveEdPreset_LinearDecay() { return UCurveEdPreset_LinearDecay::StaticClass(); }
static_assert(sizeof(UCurveEdPreset_Nothing) == 0x3c);
UClass* StaticClassCurveEdPreset_Nothing() { return UCurveEdPreset_Nothing::StaticClass(); }
static_assert(sizeof(UCurveEdPreset_SineWave) == 0x48);
UClass* StaticClassCurveEdPreset_SineWave() { return UCurveEdPreset_SineWave::StaticClass(); }
static_assert(sizeof(UCurveEdPreset_UserSet) == 0x40);
UClass* StaticClassCurveEdPreset_UserSet() { return UCurveEdPreset_UserSet::StaticClass(); }
}
#endif
