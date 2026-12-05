#pragma once

#include "Engine.h"

struct FPlayGroupListEntry
{
	FUniqueNetId UserId;
	BITFIELD IsLeader : 1;
};

struct FPlayGroupCreateParams
{
	INT Size;
	BITFIELD bInviteOnly : 1;
	BITFIELD bAutoJoinFriends : 1;
	BITFIELD bAutoJoinRecentPlayers : 1;
	BITFIELD bAutoJoinMembersFriends : 1;
	BITFIELD bAutoJoinMembersRecentPlayers : 1;
};

static_assert(sizeof(FPlayGroupListEntry) == 0xc);
static_assert(sizeof(FPlayGroupCreateParams) == 0x8);
