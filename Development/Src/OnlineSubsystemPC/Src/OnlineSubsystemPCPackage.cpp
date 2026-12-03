/**
 * Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
 */

#include "OnlineSubsystemPC.h"

#if WITH_UE3_NETWORKING

#include "UnCoreNative.h"

#define NAMES_ONLY
#define AUTOGENERATE_NAME(Name) FName ONLINESUBSYSTEMPC_##Name;
#include "OnlineSubsystemPCNamesProfile.h"
#undef AUTOGENERATE_NAME
#undef NAMES_ONLY

#if UE3_RETAIL_TD
namespace
{
const Native* FindOnlineSubsystemPCNative(const TCHAR* Name)
{
	struct FEntry
	{
		const TCHAR* Name;
		Native Function;
	};
	static const FEntry Entries[] =
	{
		{ TEXT("intUOnlineSubsystemPCexecWriteProfileSettings"), static_cast<Native>(&UOnlineSubsystemPC::execWriteProfileSettings) },
		{ TEXT("intUOnlineSubsystemPCexecReadProfileSettings"), static_cast<Native>(&UOnlineSubsystemPC::execReadProfileSettings) },
		{ TEXT("intUOnlineSubsystemPCexecInit"), static_cast<Native>(&UOnlineSubsystemPC::execInit) },
	};
	for (const FEntry& Entry : Entries)
	{
		if (appStrcmp(Entry.Name, Name) == 0)
		{
			return &Entry.Function;
		}
	}
	return NULL;
}
}

void AutoInitializeRegistrantsOnlineSubsystemPC(INT& Lookup)
{
	UOnlineSubsystemPC::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindOnlineSubsystemPCNative);
}

#else
#define STATIC_LINKING_MOJO 1
#define NAMES_ONLY
#define AUTOGENERATE_NAME(Name)
#define AUTOGENERATE_FUNCTION(Class, Index, Name) IMPLEMENT_FUNCTION(Class, Index, Name)
#include "OnlineSubsystemPCClasses.h"
#undef AUTOGENERATE_FUNCTION

#define NATIVES_ONLY
#define AUTOGENERATE_FUNCTION(Class, Index, Name)
#include "OnlineSubsystemPCClasses.h"
#undef AUTOGENERATE_FUNCTION
#undef NATIVES_ONLY
#undef AUTOGENERATE_NAME
#undef NAMES_ONLY
#undef STATIC_LINKING_MOJO

void AutoInitializeRegistrantsOnlineSubsystemPC(INT& Lookup)
{
	AUTO_INITIALIZE_REGISTRANTS_ONLINESUBSYSTEMPC;
}
#endif

void AutoGenerateNamesOnlineSubsystemPC()
{
#define NAMES_ONLY
#define AUTOGENERATE_NAME(Name) ONLINESUBSYSTEMPC_##Name = FName(TEXT(#Name));
#include "OnlineSubsystemPCNamesProfile.h"
#undef AUTOGENERATE_NAME
#undef NAMES_ONLY
}

#endif
