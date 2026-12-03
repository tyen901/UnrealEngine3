#include "EnginePrivate.h"
#include "EngineSequenceClassesProfile.h"

#if UE3_RETAIL_NATIVE_LOOKUP

#include "UnSequenceStreaming.inl"

namespace UE3::RetailEngine
{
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
