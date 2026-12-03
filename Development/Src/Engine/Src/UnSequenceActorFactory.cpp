/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineSequenceClassesProfile.h"
#include "UnSequenceActorFactory.inl"

static_assert(sizeof(USeqAct_ActorFactory) == 0x118);
static_assert(sizeof(USeqAct_ActorFactoryEx) == 0x118);
static_assert(offsetof(USeqAct_ActorFactory, Factory) == 0xf0);
static_assert(offsetof(USeqAct_ActorFactory, SpawnPoints) == 0xf8);
static_assert(offsetof(USeqAct_ActorFactory, RemainingDelay) == 0x114);

namespace UE3::RetailEngine
{
UClass* StaticClassSeqAct_ActorFactory()
{
	return USeqAct_ActorFactory::StaticClass();
}

UClass* StaticClassSeqAct_ActorFactoryEx()
{
	return USeqAct_ActorFactoryEx::StaticClass();
}
}
