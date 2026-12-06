interface OnlinePlayerInterface
	dependson(OnlineSubsystem);

delegate OnLoginChange();

delegate OnLoginCancelled();

delegate OnMutingChange();

delegate OnFriendsChange();

function bool ShowLoginUI(optional bool bShowOnlineOnly=false);

function bool Login(byte LocalUserNum, string LoginName, string Password, optional bool bWantsLocalOnly);

function bool AutoLogin();

delegate OnLoginFailed(byte LocalUserNum, OnlineSubsystem.EOnlineServerConnectionStatus ErrorCode);

function AddLoginFailedDelegate(byte LocalUserNum, delegate<OnLoginFailed> LoginDelegate);

function ClearLoginFailedDelegate(byte LocalUserNum, delegate<OnLoginFailed> LoginDelegate);

function bool Logout(byte LocalUserNum);

delegate OnLogoutCompleted(bool bWasSuccessful);

function AddLogoutCompletedDelegate(byte LocalUserNum, delegate<OnLogoutCompleted> LogoutDelegate);

function ClearLogoutCompletedDelegate(byte LocalUserNum, delegate<OnLogoutCompleted> LogoutDelegate);

function OnlineSubsystem.ELoginStatus GetLoginStatus(byte LocalUserNum);

function bool GetUniquePlayerId(byte LocalUserNum, out OnlineSubsystem.UniqueNetId PlayerId);

function string GetPlayerNickname(byte LocalUserNum);

function OnlineSubsystem.EFeaturePrivilegeLevel CanPlayOnline(byte LocalUserNum);

function OnlineSubsystem.EFeaturePrivilegeLevel CanCommunicate(byte LocalUserNum);

function OnlineSubsystem.EFeaturePrivilegeLevel CanDownloadUserContent(byte LocalUserNum);

function OnlineSubsystem.EFeaturePrivilegeLevel CanPurchaseContent(byte LocalUserNum);

function OnlineSubsystem.EFeaturePrivilegeLevel CanViewPlayerProfiles(byte LocalUserNum);

function OnlineSubsystem.EFeaturePrivilegeLevel CanShowPresenceInformation(byte LocalUserNum);

function bool IsFriend(byte LocalUserNum, OnlineSubsystem.UniqueNetId PlayerId);

function bool AreAnyFriends(byte LocalUserNum, out array<OnlineSubsystem.FriendsQuery> Query);

function bool IsMuted(byte LocalUserNum, OnlineSubsystem.UniqueNetId PlayerId);

function bool ShowFriendsUI(byte LocalUserNum);

function AddLoginChangeDelegate(delegate<OnLoginChange> LoginDelegate, optional byte LocalUserNum=255);

function ClearLoginChangeDelegate(delegate<OnLoginChange> LoginDelegate, optional byte LocalUserNum=255);

function AddLoginCancelledDelegate(delegate<OnLoginCancelled> CancelledDelegate);

function ClearLoginCancelledDelegate(delegate<OnLoginCancelled> CancelledDelegate);

function AddMutingChangeDelegate(delegate<OnMutingChange> MutingDelegate);

function ClearMutingChangeDelegate(delegate<OnMutingChange> MutingDelegate);

function AddFriendsChangeDelegate(byte LocalUserNum, delegate<OnFriendsChange> FriendsDelegate);

function ClearFriendsChangeDelegate(byte LocalUserNum, delegate<OnFriendsChange> FriendsDelegate);

function bool ReadProfileSettings(byte LocalUserNum, OnlineProfileSettings ProfileSettings);

delegate OnReadProfileSettingsComplete(bool bWasSuccessful);

function AddReadProfileSettingsCompleteDelegate(byte LocalUserNum, delegate<OnReadProfileSettingsComplete> ReadProfileSettingsCompleteDelegate);

function ClearReadProfileSettingsCompleteDelegate(byte LocalUserNum, delegate<OnReadProfileSettingsComplete> ReadProfileSettingsCompleteDelegate);

function OnlineProfileSettings GetProfileSettings(byte LocalUserNum);

function bool WriteProfileSettings(byte LocalUserNum, OnlineProfileSettings ProfileSettings);

delegate OnWriteProfileSettingsComplete(bool bWasSuccessful);

function AddWriteProfileSettingsCompleteDelegate(byte LocalUserNum, delegate<OnWriteProfileSettingsComplete> WriteProfileSettingsCompleteDelegate);

function ClearWriteProfileSettingsCompleteDelegate(byte LocalUserNum, delegate<OnWriteProfileSettingsComplete> WriteProfileSettingsCompleteDelegate);

function bool ReadFriendsList(byte LocalUserNum, optional int Count, optional int StartingAt);

delegate OnReadFriendsComplete(bool bWasSuccessful);

function AddReadFriendsCompleteDelegate(byte LocalUserNum, delegate<OnReadFriendsComplete> ReadFriendsCompleteDelegate);

function ClearReadFriendsCompleteDelegate(byte LocalUserNum, delegate<OnReadFriendsComplete> ReadFriendsCompleteDelegate);

function OnlineSubsystem.EOnlineEnumerationReadState GetFriendsList(byte LocalUserNum, out array<OnlineSubsystem.OnlineFriend> Friends, optional int Count, optional int StartingAt);

function SetOnlineStatus(byte LocalUserNum, int StatusId, const out array<Settings.LocalizedStringSetting> LocalizedStringSettings, const out array<Settings.SettingsProperty> Properties);

function bool ShowKeyboardUI(byte LocalUserNum, string TitleText, string DescriptionText, optional bool bIsPassword=false, optional bool bShouldValidate=true, optional string DefaultText, optional int MaxResultLength=256);

function AddKeyboardInputDoneDelegate(delegate<OnKeyboardInputComplete> InputDelegate);

function ClearKeyboardInputDoneDelegate(delegate<OnKeyboardInputComplete> InputDelegate);

function string GetKeyboardInputResults(out byte bWasCanceled);

delegate OnKeyboardInputComplete(bool bWasSuccessful);

function bool AddFriend(byte LocalUserNum, OnlineSubsystem.UniqueNetId NewFriend, optional string Message);

function bool AddFriendByName(byte LocalUserNum, string FriendName, optional string Message);

delegate OnAddFriendByNameComplete(bool bWasSuccessful);

function AddAddFriendByNameCompleteDelegate(byte LocalUserNum, delegate<OnAddFriendByNameComplete> FriendDelegate);

function ClearAddFriendByNameCompleteDelegate(byte LocalUserNum, delegate<OnAddFriendByNameComplete> FriendDelegate);

function bool AcceptFriendInvite(byte LocalUserNum, OnlineSubsystem.UniqueNetId RequestingPlayer);

function bool DenyFriendInvite(byte LocalUserNum, OnlineSubsystem.UniqueNetId RequestingPlayer);

function bool RemoveFriend(byte LocalUserNum, OnlineSubsystem.UniqueNetId FormerFriend);

delegate OnFriendInviteReceived(byte LocalUserNum, OnlineSubsystem.UniqueNetId RequestingPlayer, string RequestingNick, string Message);

function AddFriendInviteReceivedDelegate(byte LocalUserNum, delegate<OnFriendInviteReceived> InviteDelegate);

function ClearFriendInviteReceivedDelegate(byte LocalUserNum, delegate<OnFriendInviteReceived> InviteDelegate);

function bool SendMessageToFriend(byte LocalUserNum, OnlineSubsystem.UniqueNetId Friend, string Message);

function SendMessageByUsername(byte LocalUserNum, string UserName, string Message);

delegate OnSendMessageByUsername(bool bSuccess);

function AddSendMessageByUsernameDelegate(byte LocalUserNum, delegate<OnSendMessageByUsername> SendMessageDelegate);

function ClearSendMessageByUsernameDelegate(byte LocalUserNum, delegate<OnSendMessageByUsername> SendMessageDelegate);

function bool SendGameInviteToFriend(byte LocalUserNum, OnlineSubsystem.UniqueNetId Friend, optional string Text);

function bool SendGameInviteToFriends(byte LocalUserNum, array<OnlineSubsystem.UniqueNetId> Friends, optional string Text);

delegate OnReceivedGameInvite(byte LocalUserNum, string InviterName);

function AddReceivedGameInviteDelegate(byte LocalUserNum, delegate<OnReceivedGameInvite> ReceivedGameInviteDelegate);

function ClearReceivedGameInviteDelegate(byte LocalUserNum, delegate<OnReceivedGameInvite> ReceivedGameInviteDelegate);

function bool JoinFriendGame(byte LocalUserNum, OnlineSubsystem.UniqueNetId Friend);

delegate OnJoinFriendGameComplete(bool bWasSuccessful);

function AddJoinFriendGameCompleteDelegate(delegate<OnJoinFriendGameComplete> JoinFriendGameCompleteDelegate);

function ClearJoinFriendGameCompleteDelegate(delegate<OnJoinFriendGameComplete> JoinFriendGameCompleteDelegate);

function bool ReadPlayersList(byte LocalUserNum, optional int Count, optional int StartingAt);

delegate OnReadPlayersComplete();

function SetReadPlayersCompleteDelegate(byte LocalUserNum, delegate<OnReadPlayersComplete> ReadPlayersCompleteDelegate);

function ClearReadPlayersCompleteDelegate(byte LocalUserNum, delegate<OnReadPlayersComplete> ReadPlayersCompleteDelegate);

function OnlineSubsystem.EOnlineEnumerationReadState GetPlayersList(byte LocalUserNum, out array<OnlineSubsystem.OnlinePlayer> Players, optional int Count, optional int StartingAt);

function GetFriendMessages(byte LocalUserNum, out array<OnlineSubsystem.OnlineFriendMessage> FriendMessages);

delegate OnFriendMessageReceived(byte LocalUserNum, OnlineSubsystem.UniqueNetId SendingPlayer, string SendingNick, string Message);

function AddFriendMessageReceivedDelegate(byte LocalUserNum, delegate<OnFriendMessageReceived> MessageDelegate);

function ClearFriendMessageReceivedDelegate(byte LocalUserNum, delegate<OnFriendMessageReceived> MessageDelegate);

function bool DeleteMessage(byte LocalUserNum, int MessageIndex);

function SetActiveControllerId(byte LocalUserNum);
