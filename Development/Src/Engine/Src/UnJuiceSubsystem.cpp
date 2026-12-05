#include "EnginePrivate.h"
#include "UnCoreNative.h"

#if UE3_RETAIL_NATIVE_LOOKUP
#pragma pack(push, 4)
class UJuiceSubsystem : public USubsystem
{
public:
	DECLARE_BASE_CLASS(UJuiceSubsystem, USubsystem, CLASS_Config | CLASS_Transient, CASTCLASS_None, Engine)
	DECLARE_SERIALIZER_AND_DTOR(UJuiceSubsystem)
	DECLARE_INTRINSIC_CONSTRUCTOR(UJuiceSubsystem)
	enum { IsIntrinsic = 0 };

	static const TCHAR* StaticConfigName() { return TEXT("Juice"); }

	FString ServerIP;
	FString BackupServerIP;
	FLOAT FPSLowerThreshold;
	BITFIELD bRecordLevelStats:1;
	FString BuildName;
	DOUBLE LevelStartTime;

	DECLARE_FUNCTION(execGetSubsystem);
	DECLARE_FUNCTION(execJuiceGameEvent);
	DECLARE_FUNCTION(execLevelEventD);
	DECLARE_FUNCTION(execLevelStatI);
	DECLARE_FUNCTION(execTriggerEvent);
	DECLARE_FUNCTION(execGameEventD);
	DECLARE_FUNCTION(execGameStatF);
	DECLARE_FUNCTION(execGameStatI);
	DECLARE_FUNCTION(execAssetCoverage);
	DECLARE_FUNCTION(execSetChannelLevel);
	DECLARE_FUNCTION(execGetMapName);
	DECLARE_FUNCTION(execGetBuildInfo);
	DECLARE_FUNCTION(execLevelStart);
	DECLARE_FUNCTION(execOpenFile);
	DECLARE_FUNCTION(execCloseFile);
	DECLARE_FUNCTION(execWriteToFile);
	DECLARE_FUNCTION(execFlushFile);
};
#pragma pack(pop)

IMPLEMENT_CLASS(UJuiceSubsystem)

#if _WINDOWS && !PLATFORM_64BITS
static_assert(sizeof(UJuiceSubsystem) == 0x74);
static_assert(offsetof(UJuiceSubsystem, ServerIP) == 0x40);
static_assert(offsetof(UJuiceSubsystem, BuildName) == 0x60);
static_assert(offsetof(UJuiceSubsystem, LevelStartTime) == 0x6c);
#endif

// Win32 compiles out the Juice backend; keep the VM argument evaluation.
void UJuiceSubsystem::execGetSubsystem(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<UJuiceSubsystem**>(Result) = NULL;
}

void UJuiceSubsystem::execJuiceGameEvent(FFrame& Stack, RESULT_DECL)
{
	P_GET_STR(Category);
	P_GET_STR(EventName);
	P_GET_STR(Outcome);
	P_GET_INT(IValue);
	P_GET_FLOAT(FValue);
	P_GET_STR(StrResult);
	P_GET_STR(MapName);
	P_GET_VECTOR(MapLoc);
	P_FINISH;
}

void UJuiceSubsystem::execLevelEventD(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT(Group);
	P_GET_INT(Channel);
	P_GET_INT(Level);
	P_GET_STR(Category);
	P_GET_STR(EventName);
	P_GET_STR(Outcome);
	P_GET_INT(IValue);
	P_GET_FLOAT(FValue);
	P_GET_STR(StrResult);
	P_GET_VECTOR(MapLoc);
	P_FINISH;
}

void UJuiceSubsystem::execLevelStatI(FFrame& Stack, RESULT_DECL)
{
	P_GET_STR(Category);
	P_GET_STR(StatName);
	P_GET_INT(StatValue);
	P_FINISH;
}

void UJuiceSubsystem::execTriggerEvent(FFrame& Stack, RESULT_DECL)
{
	P_GET_STR(EventName);
	P_GET_STR(EventParam);
	P_FINISH;
}

void UJuiceSubsystem::execGameEventD(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT(Group);
	P_GET_INT(Channel);
	P_GET_INT(Level);
	P_GET_STR(Category);
	P_GET_STR(EventName);
	P_GET_STR(Outcome);
	P_GET_INT(IValue);
	P_GET_FLOAT(FValue);
	P_GET_STR(StrResult);
	P_GET_STR(MapName);
	P_GET_VECTOR(MapLoc);
	P_FINISH;
}

void UJuiceSubsystem::execGameStatF(FFrame& Stack, RESULT_DECL)
{
	P_GET_STR(Category);
	P_GET_STR(StatName);
	P_GET_FLOAT(StatValue);
	P_FINISH;
}

void UJuiceSubsystem::execGameStatI(FFrame& Stack, RESULT_DECL)
{
	P_GET_STR(Category);
	P_GET_STR(StatName);
	P_GET_INT(StatValue);
	P_FINISH;
}

void UJuiceSubsystem::execAssetCoverage(FFrame& Stack, RESULT_DECL)
{
	P_GET_STR(Category);
	P_GET_STR(AssetName);
	P_GET_INT(NumHits);
	P_FINISH;
}

void UJuiceSubsystem::execSetChannelLevel(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT(Group);
	P_GET_INT(Category);
	P_GET_INT(Level);
	P_FINISH;
}

void UJuiceSubsystem::execGetMapName(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<FString*>(Result) = TEXT("");
}

void UJuiceSubsystem::execGetBuildInfo(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<FString*>(Result) = TEXT("");
}

void UJuiceSubsystem::execLevelStart(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
}

void UJuiceSubsystem::execOpenFile(FFrame& Stack, RESULT_DECL)
{
	P_GET_STR(Filename);
	P_GET_UBOOL_OPTX(bOpenForWrite, TRUE);
	P_GET_UBOOL_OPTX(bText, TRUE);
	P_FINISH;
	*static_cast<INT*>(Result) = 0;
}

void UJuiceSubsystem::execCloseFile(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT(FileHandle);
	P_FINISH;
}

void UJuiceSubsystem::execWriteToFile(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT(FileHandle);
	P_GET_STR(TextToWrite);
	P_FINISH;
}

void UJuiceSubsystem::execFlushFile(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT(FileHandle);
	P_FINISH;
}

namespace
{
const Native* FindJuiceSubsystemNative(const TCHAR* Name)
{
	static const struct
	{
		const TCHAR* Name;
		Native Function;
	} Entries[] =
	{
		{TEXT("intUJuiceSubsystemexecFlushFile"), static_cast<Native>(&UJuiceSubsystem::execFlushFile)},
		{TEXT("intUJuiceSubsystemexecWriteToFile"), static_cast<Native>(&UJuiceSubsystem::execWriteToFile)},
		{TEXT("intUJuiceSubsystemexecCloseFile"), static_cast<Native>(&UJuiceSubsystem::execCloseFile)},
		{TEXT("intUJuiceSubsystemexecOpenFile"), static_cast<Native>(&UJuiceSubsystem::execOpenFile)},
		{TEXT("intUJuiceSubsystemexecLevelStart"), static_cast<Native>(&UJuiceSubsystem::execLevelStart)},
		{TEXT("intUJuiceSubsystemexecGetBuildInfo"), static_cast<Native>(&UJuiceSubsystem::execGetBuildInfo)},
		{TEXT("intUJuiceSubsystemexecGetMapName"), static_cast<Native>(&UJuiceSubsystem::execGetMapName)},
		{TEXT("intUJuiceSubsystemexecSetChannelLevel"), static_cast<Native>(&UJuiceSubsystem::execSetChannelLevel)},
		{TEXT("intUJuiceSubsystemexecAssetCoverage"), static_cast<Native>(&UJuiceSubsystem::execAssetCoverage)},
		{TEXT("intUJuiceSubsystemexecGameStatI"), static_cast<Native>(&UJuiceSubsystem::execGameStatI)},
		{TEXT("intUJuiceSubsystemexecGameStatF"), static_cast<Native>(&UJuiceSubsystem::execGameStatF)},
		{TEXT("intUJuiceSubsystemexecGameEventD"), static_cast<Native>(&UJuiceSubsystem::execGameEventD)},
		{TEXT("intUJuiceSubsystemexecTriggerEvent"), static_cast<Native>(&UJuiceSubsystem::execTriggerEvent)},
		{TEXT("intUJuiceSubsystemexecLevelStatI"), static_cast<Native>(&UJuiceSubsystem::execLevelStatI)},
		{TEXT("intUJuiceSubsystemexecLevelEventD"), static_cast<Native>(&UJuiceSubsystem::execLevelEventD)},
		{TEXT("intUJuiceSubsystemexecJuiceGameEvent"), static_cast<Native>(&UJuiceSubsystem::execJuiceGameEvent)},
		{TEXT("intUJuiceSubsystemexecGetSubsystem"), static_cast<Native>(&UJuiceSubsystem::execGetSubsystem)},
	};
	for (const auto& Entry : Entries)
	{
		if (appStrcmp(Name, Entry.Name) == 0)
		{
			return &Entry.Function;
		}
	}
	return NULL;
}
}

void InitializeRetailJuiceSubsystemRegistrant(INT& Lookup)
{
	UJuiceSubsystem::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindJuiceSubsystemNative);
}
#endif
