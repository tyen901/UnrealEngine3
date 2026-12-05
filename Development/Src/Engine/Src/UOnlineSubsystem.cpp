/**
 * Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
 */

#include "EnginePrivate.h"
#include "DownloadableContent.h"
#include "UnIpDrv.h"
#if UE3_RETAIL_NATIVE_LOOKUP
#include "UnCoreNative.h"
#endif

#if WITH_UE3_NETWORKING
FLOAT FOnlineAsyncTask::DefaultMinCompletionTime = 0.0f;
#endif

IMPLEMENT_CLASS(UOnlineSubsystem);
#if !UE3_RETAIL_TD
IMPLEMENT_CLASS(UOnlineGameSettings);
IMPLEMENT_CLASS(UOnlineGameSearch);
IMPLEMENT_CLASS(UOnlineMatchmakingStats);
IMPLEMENT_CLASS(UOnlineAuthInterface);

/**
 * Loads and creates any registered named interfaces
 */
UBOOL UOnlineSubsystem::Init(void)
{
#if WITH_UE3_NETWORKING
	// Set default minimum completion time for all asynch tasks
	FOnlineAsyncTask::DefaultMinCompletionTime = AsyncMinCompletionTime;
#endif
	// Iterate through each configured named interface load it and create an instance
	for (INT InterfaceIndex = 0; InterfaceIndex < NamedInterfaceDefs.Num(); InterfaceIndex++)
	{
		const FNamedInterfaceDef& Def = NamedInterfaceDefs(InterfaceIndex);
		// Load the specified interface class name
		UClass* Class = LoadClass<UObject>(NULL,*Def.InterfaceClassName,NULL,LOAD_None,NULL);
		if (Class)
		{
			INT AddIndex = NamedInterfaces.AddZeroed();
			FNamedInterface& Interface = NamedInterfaces(AddIndex);
			// Set the object and interface names
			Interface.InterfaceName = Def.InterfaceName;
			Interface.InterfaceObject = ConstructObject<UObject>(Class);
			debugf(NAME_DevOnline,
				TEXT("Created named interface (%s) of type (%s)"),
				*Def.InterfaceName.ToString(),
				*Def.InterfaceClassName);
		}
		else
		{
			debugf(NAME_DevOnline,
				TEXT("Failed to load class (%s) for named interface (%s)"),
				*Def.InterfaceClassName,
				*Def.InterfaceName.ToString());
		}
	}
	return TRUE;
}

#endif

/**
 * Generates a string representation of a UniqueNetId struct.
 *
 * @param	IdToConvert		the unique net id that should be converted to a string.
 *
 * @return	the specified UniqueNetId represented as a string.
 */
FString UOnlineSubsystem::UniqueNetIdToString( const FUniqueNetId& IdToConvert )
{
#if UE3_RETAIL_TD
	const BYTE* Bytes = reinterpret_cast<const BYTE*>(&IdToConvert.Uid);
	const DWORD Value = (DWORD(Bytes[0]) << 24) | (DWORD(Bytes[1]) << 16)
		| (DWORD(Bytes[2]) << 8) | DWORD(Bytes[3]);
	return FString::Printf(TEXT("%d"), INT(Value));
#elif PS3 || IPHONE
	FString Result = FString::Printf(TEXT("%llu"), (QWORD&)IdToConvert.Uid);
#else
	FString Result = FString::Printf(TEXT("0x%016I64X"), (QWORD&)IdToConvert.Uid);
#endif
#if !UE3_RETAIL_TD
	return Result;
#endif
}

#if !UE3_RETAIL_TD
FORCEINLINE INT HexDigit(TCHAR c)
{
	INT Result = 0;

	if (c >= '0' && c <= '9')
	{
		Result = c - '0';
	}
	else if (c >= 'a' && c <= 'f')
	{
		Result = c + 10 - 'a';
	}
	else if (c >= 'A' && c <= 'F')
	{
		Result = c + 10 - 'A';
	}
	else
	{
		Result = 0;
	}

	return Result;
}

#endif

/**
 * Converts a string representing a UniqueNetId into a UniqueNetId struct.
 *
 * @param	UniqueNetIdString	the string containing the text representation of the unique id.
 * @param	out_UniqueId		will receive the UniqueNetId generated from the string.
 *
 * @return	TRUE if the string was successfully converted into a UniqueNetId; FALSE if the string was not a valid UniqueNetId.
 */
UBOOL UOnlineSubsystem::StringToUniqueNetId( const FString& UniqueNetIdString, FUniqueNetId& out_UniqueId )
{
#if UE3_RETAIL_TD
	const DWORD Value = DWORD(appAtoi(*UniqueNetIdString));
	BYTE* Bytes = reinterpret_cast<BYTE*>(&out_UniqueId.Uid);
	Bytes[0] = BYTE(Value >> 24);
	Bytes[1] = BYTE(Value >> 16);
	Bytes[2] = BYTE(Value >> 8);
	Bytes[3] = BYTE(Value);
	return TRUE;
#else
	UBOOL bResult=FALSE;

	// strip off the leading 0x, if it was included.
	INT Start=0;
	if ( UniqueNetIdString.Left(2) == TEXT("0x") )
	{
		Start=2;
	}

	QWORD& ConvertedValue = (QWORD&)out_UniqueId.Uid;
	ConvertedValue = 0;
	for ( INT Idx = Start; Idx < UniqueNetIdString.Len(); Idx++ )
	{
		INT NextDigit = HexDigit(UniqueNetIdString[Idx]);
		if ( NextDigit == 0 && UniqueNetIdString[Idx] != TEXT('0') )
		{
			break;
		}

		if ( Idx != Start )
		{
			ConvertedValue <<= 4;
		}
		ConvertedValue |= NextDigit;
		bResult = TRUE;
	}

	return bResult;
#endif
}

#if !UE3_RETAIL_TD
/**
 * Generates a unique number based off of the current script compilation
 *
 * @return the unique number from the current script compilation
 */
INT UOnlineSubsystem::GetBuildUniqueId(void)
{
	INT Crc = 0;
	if (bUseBuildIdOverride == FALSE)
	{
		UPackage* EnginePackage = UEngine::StaticClass()->GetOutermost();
		if (EnginePackage)
		{
			// Use the GUID of the engine package to determine a unique CRC
			Crc = appMemCrc(&EnginePackage->Guid,sizeof(FGuid));
		}
	}
	else
	{
		Crc = BuildIdOverride;
	}
	return Crc;
}

/**
 * Returns the number of players that can be signed in on this platform
 */
INT UOnlineSubsystem::GetNumSupportedLogins(void)
{
#if _XBOX
	return 4;
#else
	return 1;
#endif
}

/**
 * Mark timer as started and store current offset in Secs
 */
void UOnlineMatchmakingStats::StartTimer(struct FMMStats_Timer& Timer)
{
	Timer.MSecs = appSeconds();
	Timer.bInProgress = TRUE;
}
/**
 * Mark timer as stopped and store delta in MSecs
 */
void UOnlineMatchmakingStats::StopTimer(struct FMMStats_Timer& Timer)
{
	if (Timer.bInProgress)
	{
		Timer.MSecs = (appSeconds() - Timer.MSecs) * 1000;
		Timer.bInProgress = FALSE;
	}
}

#else

namespace
{
const Native* FindOnlineSubsystemNative(const TCHAR* Name)
{
	static const Native StringToId = static_cast<Native>(&UOnlineSubsystem::execStringToUniqueNetId);
	static const Native IdToString = static_cast<Native>(&UOnlineSubsystem::execUniqueNetIdToString);
	if (appStrcmp(Name, TEXT("intUOnlineSubsystemexecStringToUniqueNetId")) == 0)
	{
		return &StringToId;
	}
	if (appStrcmp(Name, TEXT("intUOnlineSubsystemexecUniqueNetIdToString")) == 0)
	{
		return &IdToString;
	}
	return NULL;
}
}

void InitializeRetailOnlineSubsystemRegistrant(INT& Lookup)
{
	UOnlineSubsystem::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindOnlineSubsystemNative);
}

static_assert(sizeof(UOnlineSubsystem) == 0x98);
static_assert(offsetof(UOnlineSubsystem, AccountInterface) == 0x40);
static_assert(offsetof(UOnlineSubsystem, FileLockerInterface) == 0x90);

#endif
