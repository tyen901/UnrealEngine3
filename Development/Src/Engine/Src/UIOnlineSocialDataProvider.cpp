#include "EnginePrivate.h"
#include "EngineUserInterfaceClasses.h"
#include "EngineUIPrivateClasses.h"

#if UE3_RETAIL_TD
IMPLEMENT_CLASS(UUIDataProvider_OnlineFriends);
IMPLEMENT_CLASS(UUIDataProvider_OnlineFriendMessages);
IMPLEMENT_CLASS(UUIDataProvider_OnlinePlayers);
IMPLEMENT_CLASS(UUIDataProvider_OnlineClanMates);

static_assert(sizeof(FOnlineFriend) == 0x24);
static_assert(sizeof(FOnlinePlayer) == 0x24);
static_assert(sizeof(FOnlineFriendMessage) == 0x24);
static_assert(sizeof(UUIDataProvider_OnlineFriends) == 0xc0);
static_assert(sizeof(UUIDataProvider_OnlinePlayers) == 0xc0);
static_assert(sizeof(UUIDataProvider_OnlineFriendMessages) == 0xb4);
static_assert(sizeof(UUIDataProvider_OnlineClanMates) == 0x60);

namespace
{
const FName FriendsTag(TEXT("Friends"));
const FName PlayersTag(TEXT("Players"));
const FName ClanMatesTag(TEXT("ClanMates"));
const FName FriendMessagesTag(TEXT("FriendMessages"));
const FName LastInviteFromTag(TEXT("LastInviteFrom"));
const FName NickNameTag(TEXT("NickName"));
const FName PresenceInfoTag(TEXT("PresenceInfo"));
const FName IsOnlineTag(TEXT("bIsOnline"));
const FName IsPlayingTag(TEXT("bIsPlaying"));
const FName IsPlayingThisGameTag(TEXT("bIsPlayingThisGame"));
const FName IsJoinableTag(TEXT("bIsJoinable"));
const FName HasVoiceSupportTag(TEXT("bHasVoiceSupport"));
const FName SendingPlayerNickTag(TEXT("SendingPlayerNick"));
const FName IsFriendInviteTag(TEXT("bIsFriendInvite"));
const FName WasAcceptedTag(TEXT("bWasAccepted"));
const FName WasDeniedTag(TEXT("bWasDenied"));
const FName MessageTag(TEXT("Message"));

void AddField(TArray<FUIDataProviderField>& OutFields, FName Tag, BYTE Type)
{
	OutFields.AddItem(FUIDataProviderField{Tag, Type, {}});
}

const TCHAR* BoolText(UBOOL Value)
{
	return Value ? GTrue : GFalse;
}

template <class Provider>
void GetPresenceCellTags(const Provider& Source, TMap<FName, FString>& OutTags)
{
	OutTags.Set(NickNameTag, Source.NickNameCol);
	OutTags.Set(PresenceInfoTag, Source.PresenceInfoCol);
	OutTags.Set(IsOnlineTag, Source.bIsOnlineCol);
	OutTags.Set(IsPlayingTag, Source.bIsPlayingCol);
	OutTags.Set(IsPlayingThisGameTag, Source.bIsPlayingThisGameCol);
	OutTags.Set(IsJoinableTag, Source.bIsJoinableCol);
	OutTags.Set(HasVoiceSupportTag, Source.bHasVoiceSupportCol);
}

template <class Account>
UBOOL GetPresenceCellValue(const TArray<Account>& Accounts, INT ListIndex, FName CellTag, FUIProviderFieldValue& OutValue)
{
	OutValue.PropertyTag = CellTag;
	OutValue.PropertyType = DATATYPE_Property;
	if (Accounts.IsValidIndex(ListIndex))
	{
		const Account& Entry = Accounts(ListIndex);
		if (CellTag == NickNameTag)
			OutValue.StringValue = Entry.NickName;
		else if (CellTag == PresenceInfoTag)
			OutValue.StringValue = Entry.PresenceInfo;
		else if (CellTag == IsOnlineTag)
			OutValue.StringValue = BoolText(Entry.bIsOnline);
		else if (CellTag == IsPlayingTag)
			OutValue.StringValue = BoolText(Entry.bIsPlaying);
		else if (CellTag == IsPlayingThisGameTag)
			OutValue.StringValue = BoolText(Entry.bIsPlayingThisGame);
		else if (CellTag == IsJoinableTag)
			OutValue.StringValue = BoolText(Entry.bIsJoinable);
		else if (CellTag == HasVoiceSupportTag)
			OutValue.StringValue = BoolText(Entry.bHasVoiceSupport);
	}
	if (!OutValue.StringValue.Len())
		OutValue.StringValue = TEXT("No whammies");
	return TRUE;
}
}

UBOOL UUIDataProvider_OnlineFriends::GetFieldValue(const FString& FieldName,
	FUIProviderFieldValue& FieldValue, INT ArrayIndex)
{
	return GetCellFieldValue(NAME_None, FName(*FieldName, FNAME_Find), ArrayIndex, FieldValue, INDEX_NONE);
}

void UUIDataProvider_OnlineFriends::GetSupportedDataFields(TArray<FUIDataProviderField>& OutFields)
{
	AddField(OutFields, FriendsTag, DATATYPE_Collection);
}

void UUIDataProvider_OnlineFriends::GetElementCellTags(FName, TMap<FName, FString>& OutTags)
{
	GetPresenceCellTags(*this, OutTags);
}

UBOOL UUIDataProvider_OnlineFriends::GetCellFieldType(FName, const FName&, BYTE& OutFieldType)
{
	OutFieldType = DATATYPE_Property;
	return TRUE;
}

UBOOL UUIDataProvider_OnlineFriends::GetCellFieldValue(FName, const FName& CellTag,
	INT ListIndex, FUIProviderFieldValue& OutValue, INT)
{
	return GetPresenceCellValue(FriendsList, ListIndex, CellTag, OutValue);
}

UBOOL UUIDataProvider_OnlinePlayers::GetFieldValue(const FString& FieldName,
	FUIProviderFieldValue& FieldValue, INT ArrayIndex)
{
	return GetCellFieldValue(NAME_None, FName(*FieldName, FNAME_Find), INDEX_NONE, FieldValue, ArrayIndex);
}

void UUIDataProvider_OnlinePlayers::GetSupportedDataFields(TArray<FUIDataProviderField>& OutFields)
{
	AddField(OutFields, PlayersTag, DATATYPE_Collection);
}

void UUIDataProvider_OnlinePlayers::GetElementCellTags(FName, TMap<FName, FString>& OutTags)
{
	GetPresenceCellTags(*this, OutTags);
}

UBOOL UUIDataProvider_OnlinePlayers::GetCellFieldType(FName, const FName&, BYTE& OutFieldType)
{
	OutFieldType = DATATYPE_Property;
	return TRUE;
}

UBOOL UUIDataProvider_OnlinePlayers::GetCellFieldValue(FName, const FName& CellTag,
	INT ListIndex, FUIProviderFieldValue& OutValue, INT)
{
	return GetPresenceCellValue(PlayersList, ListIndex, CellTag, OutValue);
}

UBOOL UUIDataProvider_OnlineFriendMessages::GetFieldValue(const FString& FieldName,
	FUIProviderFieldValue& FieldValue, INT ArrayIndex)
{
	const FName Tag(*FieldName, FNAME_Find);
	if (Tag == LastInviteFromTag)
	{
		FieldValue.PropertyTag = Tag;
		FieldValue.PropertyType = DATATYPE_Property;
		FieldValue.StringValue = LastInviteFrom;
		return TRUE;
	}
	return GetCellFieldValue(NAME_None, Tag, ArrayIndex, FieldValue, INDEX_NONE);
}

void UUIDataProvider_OnlineFriendMessages::GetSupportedDataFields(TArray<FUIDataProviderField>& OutFields)
{
	AddField(OutFields, FriendMessagesTag, DATATYPE_Collection);
	AddField(OutFields, LastInviteFromTag, DATATYPE_Property);
}

void UUIDataProvider_OnlineFriendMessages::GetElementCellTags(FName, TMap<FName, FString>& OutTags)
{
	OutTags.Set(SendingPlayerNickTag, SendingPlayerNameCol);
	OutTags.Set(IsFriendInviteTag, bIsFriendInviteCol);
	OutTags.Set(WasAcceptedTag, bWasAcceptedCol);
	OutTags.Set(WasDeniedTag, bWasDeniedCol);
	OutTags.Set(MessageTag, MessageCol);
}

UBOOL UUIDataProvider_OnlineFriendMessages::GetCellFieldType(FName, const FName&, BYTE& OutFieldType)
{
	OutFieldType = DATATYPE_Property;
	return TRUE;
}

UBOOL UUIDataProvider_OnlineFriendMessages::GetCellFieldValue(FName, const FName& CellTag,
	INT ListIndex, FUIProviderFieldValue& OutValue, INT)
{
	OutValue.PropertyTag = CellTag;
	OutValue.PropertyType = DATATYPE_Property;
	if (Messages.IsValidIndex(ListIndex))
	{
		const FOnlineFriendMessage& Entry = Messages(ListIndex);
		if (CellTag == SendingPlayerNickTag)
			OutValue.StringValue = Entry.SendingPlayerNick;
		else if (CellTag == IsFriendInviteTag)
			OutValue.StringValue = BoolText(Entry.bIsFriendInvite);
		else if (CellTag == WasAcceptedTag)
			OutValue.StringValue = BoolText(Entry.bWasAccepted);
		else if (CellTag == WasDeniedTag)
			OutValue.StringValue = BoolText(Entry.bWasDenied);
		else if (CellTag == MessageTag)
			OutValue.StringValue = Entry.Message;
	}
	if (!OutValue.StringValue.Len())
		OutValue.StringValue = TEXT(" ");
	return TRUE;
}

UBOOL UUIDataProvider_OnlineClanMates::GetFieldValue(const FString&, FUIProviderFieldValue&, INT)
{
	return FALSE;
}

void UUIDataProvider_OnlineClanMates::GetSupportedDataFields(TArray<FUIDataProviderField>& OutFields)
{
	AddField(OutFields, ClanMatesTag, DATATYPE_Collection);
}

void UUIDataProvider_OnlineClanMates::GetElementCellTags(FName, TMap<FName, FString>&)
{
}

UBOOL UUIDataProvider_OnlineClanMates::GetCellFieldType(FName, const FName&, BYTE&)
{
	return FALSE;
}

UBOOL UUIDataProvider_OnlineClanMates::GetCellFieldValue(FName, const FName&, INT, FUIProviderFieldValue&, INT)
{
	return FALSE;
}

namespace UE3::RetailEngine
{
UClass* StaticClassUIDataProvider_OnlineFriends() { return UUIDataProvider_OnlineFriends::StaticClass(); }
UClass* StaticClassUIDataProvider_OnlineFriendMessages() { return UUIDataProvider_OnlineFriendMessages::StaticClass(); }
UClass* StaticClassUIDataProvider_OnlinePlayers() { return UUIDataProvider_OnlinePlayers::StaticClass(); }
UClass* StaticClassUIDataProvider_OnlineClanMates() { return UUIDataProvider_OnlineClanMates::StaticClass(); }
}
#endif
