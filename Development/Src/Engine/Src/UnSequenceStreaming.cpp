#include "EnginePrivate.h"
#include "EngineSequenceClassesProfile.h"

#if UE3_RETAIL_NATIVE_LOOKUP

#include "RenderingThread.h"
#include "ShaderManager.h"

#include "UnSequenceStreaming.inl"
#include "UnSequenceMapChange.inl"

#if defined(_WIN32) && !defined(_WIN64)
static_assert(sizeof(USeqAct_Latent) == 0xec);
static_assert(sizeof(FLevelStreamingNameCombo) == 0x0c);
static_assert(sizeof(USeqAct_MultiLevelStreaming) == 0x100);
static_assert(offsetof(USeqAct_MultiLevelStreaming, Levels) == 0xf0);
static_assert(sizeof(USeqAct_PrepareMapChange) == 0x104);
static_assert(sizeof(USeqAct_WaitForLevelsVisible) == 0xfc);
#endif

namespace UE3::RetailEngine
{
UClass* StaticClassSeqAct_CommitMapChange()
{
	return USeqAct_CommitMapChange::StaticClass();
}

UClass* StaticClassSeqAct_PrepareMapChange()
{
	return USeqAct_PrepareMapChange::StaticClass();
}

UClass* StaticClassSeqAct_WaitForLevelsVisible()
{
	return USeqAct_WaitForLevelsVisible::StaticClass();
}

UClass* StaticClassSeqAct_LevelStreaming()
{
	return USeqAct_LevelStreaming::StaticClass();
}

UClass* StaticClassSeqAct_LevelStreamingBase()
{
	return USeqAct_LevelStreamingBase::StaticClass();
}

UClass* StaticClassSeqAct_MultiLevelStreaming()
{
	return USeqAct_MultiLevelStreaming::StaticClass();
}

UClass* StaticClassSeqAct_LevelVisibility()
{
	return USeqAct_LevelVisibility::StaticClass();
}
}

#endif
