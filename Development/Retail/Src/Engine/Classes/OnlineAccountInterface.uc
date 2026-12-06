interface OnlineAccountInterface
	dependson(OnlineSubsystem);

function bool CreateOnlineAccount(string UserName, string Password, string EmailAddress, optional string ProductKey);

delegate OnCreateOnlineAccountCompleted(OnlineSubsystem.EOnlineAccountCreateStatus ErrorStatus);

function AddCreateOnlineAccountCompletedDelegate(delegate<OnCreateOnlineAccountCompleted> AccountCreateDelegate);

function ClearCreateOnlineAccountCompletedDelegate(delegate<OnCreateOnlineAccountCompleted> AccountCreateDelegate);

function bool CreateLocalAccount(string UserName, optional string Password);

function bool RenameLocalAccount(string NewUserName, string OldUserName, optional string Password);

function bool DeleteLocalAccount(string UserName, optional string Password);

function bool GetLocalAccountNames(out array<string> Accounts);
