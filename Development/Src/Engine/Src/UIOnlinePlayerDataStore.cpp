#include "EnginePrivate.h"
#include "EngineUserInterfaceClasses.h"
#include "EngineUIPrivateClasses.h"

#if UE3_RETAIL_TD
IMPLEMENT_CLASS(UUIDataStore_OnlinePlayerData);

static_assert(sizeof(UUIDataStore_OnlinePlayerData) == 0xf8);
static_assert(offsetof(UUIDataStore_OnlinePlayerData, ProfileSettingsClass) == 0xac);
static_assert(offsetof(UUIDataStore_OnlinePlayerData, ProfileProvider) == 0xb0);

namespace
{
const FName PlayerNicknameField(TEXT("PlayerNickName"));
const FName NewDownloadsField(TEXT("NumNewDownloadsAvailable"));
const FName TotalDownloadsField(TEXT("TotalDownloadsAvailable"));
const FName FriendsField(TEXT("Friends"));
const FName FriendMessagesField(TEXT("FriendMessages"));
const FName PlayersField(TEXT("Players"));
const FName ClanMatesField(TEXT("ClanMates"));

template <class Provider>
UClass* LoadProviderClass(const FString& ClassName)
{
	UClass* Class = NULL;
	if (ClassName.Len() > 0)
		Class = LoadClass<Provider>(NULL, *ClassName, NULL, LOAD_None, NULL);
	return Class != NULL ? Class : Provider::StaticClass();
}

void AddField(TArray<FUIDataProviderField>& OutFields, FName Tag, BYTE Type)
{
	OutFields.AddItem(FUIDataProviderField{Tag, Type, {}});
}
}

void UUIDataStore_OnlinePlayerData::LoadDependentClasses()
{
	ProfileSettingsClass = LoadClass<UOnlineProfileSettings>(NULL, *ProfileSettingsClassName, NULL, LOAD_None, NULL);
	FriendsProviderClass = LoadProviderClass<UUIDataProvider_OnlineFriends>(FriendsProviderClassName);
	FriendMessagesProviderClass = LoadProviderClass<UUIDataProvider_OnlineFriendMessages>(FriendMessagesProviderClassName);
	PlayersProviderClass = LoadProviderClass<UUIDataProvider_OnlinePlayers>(PlayersProviderClassName);
	ClanMatesProviderClass = LoadProviderClass<UUIDataProvider_OnlineClanMates>(ClanMatesProviderClassName);
}

void UUIDataStore_OnlinePlayerData::InitializeDataStore()
{
	if (FriendsProvider == NULL)
		FriendsProvider = ConstructObject<UUIDataProvider_OnlineFriends>(FriendsProviderClass);
	if (PlayersProvider == NULL)
		PlayersProvider = ConstructObject<UUIDataProvider_OnlinePlayers>(PlayersProviderClass);
	if (ClanMatesProvider == NULL)
		ClanMatesProvider = ConstructObject<UUIDataProvider_OnlineClanMates>(ClanMatesProviderClass);
	if (ProfileProvider == NULL)
		ProfileProvider = ConstructObject<UUIDataProvider_OnlineProfileSettings>(UUIDataProvider_OnlineProfileSettings::StaticClass());
	if (FriendMessagesProvider == NULL)
		FriendMessagesProvider = ConstructObject<UUIDataProvider_OnlineFriendMessages>(FriendMessagesProviderClass);

	static const FName RegisterDelegates(TEXT("RegisterDelegates"));
	ProcessEvent(FindFunctionChecked(RegisterDelegates), NULL);
}

void UUIDataStore_OnlinePlayerData::OnRegister(ULocalPlayer* PlayerOwner)
{
	if (FriendsProvider != NULL)
		FriendsProvider->eventOnRegister(PlayerOwner);
	if (FriendMessagesProvider != NULL)
		FriendMessagesProvider->eventOnRegister(PlayerOwner);
	if (PlayersProvider != NULL)
		PlayersProvider->eventOnRegister(PlayerOwner);
	if (ClanMatesProvider != NULL)
		ClanMatesProvider->eventOnRegister(PlayerOwner);
	if (ProfileProvider != NULL && ProfileSettingsClass != NULL)
	{
		UOnlineProfileSettings* Profile = ConstructObject<UOnlineProfileSettings>(ProfileSettingsClass);
		ProfileProvider->BindProfile(Profile);
		ProfileProvider->eventOnRegister(PlayerOwner);
	}
	eventOnRegister(PlayerOwner);
}

void UUIDataStore_OnlinePlayerData::OnUnregister(ULocalPlayer*)
{
	if (FriendsProvider != NULL)
		FriendsProvider->eventOnUnregister();
	if (FriendMessagesProvider != NULL)
		FriendMessagesProvider->eventOnUnregister();
	if (PlayersProvider != NULL)
		PlayersProvider->eventOnUnregister();
	if (ClanMatesProvider != NULL)
		ClanMatesProvider->eventOnUnregister();
	if (ProfileProvider != NULL)
		ProfileProvider->eventOnUnregister();
	eventOnUnregister();
}

UBOOL UUIDataStore_OnlinePlayerData::GetFieldValue(const FString& FieldName,
	FUIProviderFieldValue& FieldValue, INT)
{
	const FName Tag(*FieldName, FNAME_Find);
	if (Tag == PlayerNicknameField)
		FieldValue.StringValue = PlayerNick;
	else if (Tag == NewDownloadsField)
		FieldValue.StringValue = FString::Printf(TEXT("%d"), NumNewDownloads);
	else if (Tag == TotalDownloadsField)
		FieldValue.StringValue = FString::Printf(TEXT("%d"), NumTotalDownloads);
	else
		return FALSE;
	FieldValue.PropertyTag = Tag;
	FieldValue.PropertyType = DATATYPE_Property;
	return TRUE;
}

void UUIDataStore_OnlinePlayerData::GetSupportedDataFields(TArray<FUIDataProviderField>& OutFields)
{
	AddField(OutFields, PlayerNicknameField, DATATYPE_Property);
	AddField(OutFields, NewDownloadsField, DATATYPE_Property);
	AddField(OutFields, TotalDownloadsField, DATATYPE_Property);
	UUIDataProvider_OnlineProfileSettings* Provider = ProfileProvider;
	if (GIsEditor && !GIsGame)
	{
		UUIDataProvider_OnlineFriends::StaticClass()->GetDefaultObject<UUIDataProvider_OnlineFriends>()->GetSupportedDataFields(OutFields);
		UUIDataProvider_OnlineFriendMessages::StaticClass()->GetDefaultObject<UUIDataProvider_OnlineFriendMessages>()->GetSupportedDataFields(OutFields);
		UUIDataProvider_OnlinePlayers::StaticClass()->GetDefaultObject<UUIDataProvider_OnlinePlayers>()->GetSupportedDataFields(OutFields);
		UUIDataProvider_OnlineClanMates::StaticClass()->GetDefaultObject<UUIDataProvider_OnlineClanMates>()->GetSupportedDataFields(OutFields);
		Provider = NULL;
		if (ProfileSettingsClass != NULL)
		{
			Provider = UUIDataProvider_OnlineProfileSettings::StaticClass()->GetDefaultObject<UUIDataProvider_OnlineProfileSettings>();
			if (Provider->Profile == NULL)
			{
				UOnlineProfileSettings* Defaults = ProfileSettingsClass->GetDefaultObject<UOnlineProfileSettings>();
				Defaults->ProfileSettings = Defaults->DefaultSettings;
				Provider->BindProfile(Defaults);
			}
		}
	}
	else
	{
		FriendsProvider->GetSupportedDataFields(OutFields);
		FriendMessagesProvider->GetSupportedDataFields(OutFields);
		PlayersProvider->GetSupportedDataFields(OutFields);
		ClanMatesProvider->GetSupportedDataFields(OutFields);
	}
	if (Provider != NULL)
	{
		FUIDataProviderField Field{Provider->ProviderName, DATATYPE_Provider, {}};
		Field.FieldProviders.AddItem(Provider);
		OutFields.AddItem(Field);
	}
}

TScriptInterface<IUIListElementProvider> UUIDataStore_OnlinePlayerData::ResolveListElementProvider(
	const FString& PropertyName)
{
	FString RemainingName = PropertyName;
	FString FirstTag;
	ParseNextDataTag(RemainingName, FirstTag);
	if (FName(*FirstTag, FNAME_Find) == ProfileProvider->ProviderName)
		return ProfileProvider->ResolveListElementProvider(RemainingName);
	return TScriptInterface<IUIListElementProvider>(this);
}

TArray<FName> UUIDataStore_OnlinePlayerData::GetElementProviderTags()
{
	TArray<FName> Tags;
	Tags.AddItem(FriendsField);
	Tags.AddItem(FriendMessagesField);
	return Tags;
}

INT UUIDataStore_OnlinePlayerData::GetElementCount(FName)
{
	return 0;
}

UBOOL UUIDataStore_OnlinePlayerData::GetListElements(FName FieldName, TArray<INT>& OutElements)
{
	INT Count;
	if (FieldName == FriendsField)
		Count = FriendsProvider->FriendsList.Num();
	else if (FieldName == FriendMessagesField)
		Count = FriendMessagesProvider->Messages.Num();
	else if (FieldName == PlayersField)
		Count = PlayersProvider->PlayersList.Num();
	else if (FieldName == ClanMatesField)
		Count = 0;
	else
		return FALSE;

	for (INT Index = 0; Index < Count; ++Index)
		OutElements.AddItem(Index);
	return TRUE;
}

TScriptInterface<IUIListElementCellProvider> UUIDataStore_OnlinePlayerData::GetElementCellSchemaProvider(FName FieldName)
{
	if (FieldName == FriendsField)
		return TScriptInterface<IUIListElementCellProvider>(FriendsProvider);
	if (FieldName == FriendMessagesField)
		return TScriptInterface<IUIListElementCellProvider>(FriendMessagesProvider);
	if (FieldName == PlayersField)
		return TScriptInterface<IUIListElementCellProvider>(PlayersProvider);
	if (FieldName == ClanMatesField)
		return TScriptInterface<IUIListElementCellProvider>(ClanMatesProvider);
	return TScriptInterface<IUIListElementCellProvider>();
}

TScriptInterface<IUIListElementCellProvider> UUIDataStore_OnlinePlayerData::GetElementCellValueProvider(FName FieldName, INT)
{
	return GetElementCellSchemaProvider(FieldName);
}

namespace UE3::RetailEngine
{
UClass* StaticClassUIDataStore_OnlinePlayerData() { return UUIDataStore_OnlinePlayerData::StaticClass(); }
}
#endif
