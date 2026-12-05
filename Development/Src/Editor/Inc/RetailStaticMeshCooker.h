/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#pragma once

#include "Core.h"

class FConsoleSupport;
struct FConsoleStaticMeshCooker;

namespace UE3::RetailEditor
{
struct FStaticMeshCookElement
{
	const WORD* Indices;
	UINT NumTriangles;
};

static_assert(sizeof(void*) == 4);
static_assert(sizeof(FStaticMeshCookElement) == 8);

namespace StaticMeshCookerABI
{
template<typename Function, INT SlotOffset, typename Object>
Function ReadSlot(Object& Instance)
{
	const void* const* VTable;
	appMemcpy(&VTable, &Instance, sizeof(VTable));
	Function Slot;
	appMemcpy(&Slot, VTable + SlotOffset / sizeof(void*), sizeof(Slot));
	return Slot;
}

inline FConsoleStaticMeshCooker* Get(FConsoleSupport& Support)
{
	using FGetCooker = FConsoleStaticMeshCooker* (__thiscall*)(FConsoleSupport*);
	return ReadSlot<FGetCooker, 0x84>(Support)(&Support);
}

inline void Init(FConsoleStaticMeshCooker& Cooker)
{
	using FInit = void (__thiscall*)(FConsoleStaticMeshCooker*);
	ReadSlot<FInit, 0x04>(Cooker)(&Cooker);
}

// The retail cooker accepts a fixed input pair and a caller-owned
// triangle-list destination, not the later EDGE fragment descriptors.
inline void Cook(FConsoleStaticMeshCooker& Cooker, const FStaticMeshCookElement& Element, WORD* Output)
{
	using FCook = void (__thiscall*)(FConsoleStaticMeshCooker*, const FStaticMeshCookElement*, WORD*);
	ReadSlot<FCook, 0x08>(Cooker)(&Cooker, &Element, Output);
}
}
}
