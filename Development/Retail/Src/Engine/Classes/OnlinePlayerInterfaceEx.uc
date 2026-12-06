interface OnlinePlayerInterfaceEx
	dependson(OnlineSubsystem);

function bool ShowFeedbackUI(byte LocalUserNum, OnlineSubsystem.UniqueNetId PlayerId);

function bool ShowGamerCardUI(byte LocalUserNum, OnlineSubsystem.UniqueNetId PlayerId);

function AddShowGamerCardResultDelegate(delegate<OnShowGamerCardResult> GamerCardDelegate);

function ClearShowGamerCardResultDelegate(delegate<OnShowGamerCardResult> GamerCardDelegate);

delegate OnShowGamerCardResult(bool bWasSuccessful);

function CancelShowGamerCardUI();

function bool ShowMessagesUI(byte LocalUserNum);

function bool ShowAchievementsUI(byte LocalUserNum);

function bool ShowInviteUI(byte LocalUserNum, optional string InviteText);

function bool ShowContentMarketplaceUI(byte LocalUserNum);

function bool ShowMembershipMarketplaceUI(byte LocalUserNum);

function bool ShowDeviceSelectionUI(byte LocalUserNum, int SizeNeeded, optional bool bForceShowUI=false);

function AddDeviceSelectionDoneDelegate(byte LocalUserNum, delegate<OnDeviceSelectionComplete> DeviceDelegate);

function ClearDeviceSelectionDoneDelegate(byte LocalUserNum, delegate<OnDeviceSelectionComplete> DeviceDelegate);

function int GetDeviceSelectionResults(byte LocalUserNum, out string DeviceName);

delegate OnDeviceSelectionComplete(bool bWasSuccessful);

function bool IsDeviceValid(int DeviceID);

function bool UnlockAchievement(byte LocalUserNum, int AchievementId);

function AddUnlockAchievementCompleteDelegate(byte LocalUserNum, delegate<OnUnlockAchievementComplete> UnlockAchievementCompleteDelegate);

function ClearUnlockAchievementCompleteDelegate(byte LocalUserNum, delegate<OnUnlockAchievementComplete> UnlockAchievementCompleteDelegate);

delegate OnUnlockAchievementComplete(bool bWasSuccessful);

function bool UnlockGamerPicture(byte LocalUserNum, int PictureId);

delegate OnProfileDataChanged();

function AddProfileDataChangedDelegate(byte LocalUserNum, delegate<OnProfileDataChanged> ProfileDataChangedDelegate);

function ClearProfileDataChangedDelegate(byte LocalUserNum, delegate<OnProfileDataChanged> ProfileDataChangedDelegate);

function bool ShowFriendsInviteUI(byte LocalUserNum, OnlineSubsystem.UniqueNetId PlayerId);

function bool ShowPlayersUI(byte LocalUserNum);

function bool ShowSendMessageUI(OnlineSubsystem.UniqueNetId PlayerId, bool bIsFriendRequest);
