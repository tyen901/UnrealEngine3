interface OnlineContentInterface
	dependson(OnlineSubsystem);

delegate OnContentChange();

function AddContentChangeDelegate(delegate<OnContentChange> ContentDelegate, optional byte LocalUserNum=255);

function ClearContentChangeDelegate(delegate<OnContentChange> ContentDelegate, optional byte LocalUserNum=255);

delegate OnReadContentComplete(bool bWasSuccessful);

function AddReadContentComplete(byte LocalUserNum, delegate<OnReadContentComplete> ReadContentCompleteDelegate);

function ClearReadContentComplete(byte LocalUserNum, delegate<OnReadContentComplete> ReadContentCompleteDelegate);

function bool ReadContentList(byte LocalUserNum);

function OnlineSubsystem.EOnlineEnumerationReadState GetContentList(byte LocalUserNum, out array<OnlineSubsystem.OnlineContent> ContentList);

function bool QueryAvailableDownloads(byte LocalUserNum);

delegate OnQueryAvailableDownloadsComplete(bool bWasSuccessful);

function AddQueryAvailableDownloadsComplete(byte LocalUserNum, delegate<OnQueryAvailableDownloadsComplete> QueryDownloadsDelegate);

function ClearQueryAvailableDownloadsComplete(byte LocalUserNum, delegate<OnQueryAvailableDownloadsComplete> QueryDownloadsDelegate);

function GetAvailableDownloadCounts(byte LocalUserNum, out int NewDownloads, out int TotalDownloads);
