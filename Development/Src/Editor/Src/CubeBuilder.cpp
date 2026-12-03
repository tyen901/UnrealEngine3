/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "../Inc/CubeBuilder.h"

namespace UE3::RetailEditor
{
IMPLEMENT_CLASS(UCubeBuilder)

static_assert(sizeof(UCubeBuilder) == 0x94);

UClass* StaticClassCubeBuilder()
{
	return UCubeBuilder::StaticClass();
}
}
