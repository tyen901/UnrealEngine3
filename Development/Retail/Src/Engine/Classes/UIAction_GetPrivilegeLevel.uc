class UIAction_GetPrivilegeLevel extends UIAction
	native
	dependson(OnlineSubsystem);

enum EFeaturePrivilegeMode
{
	FPM_Online,
	FPM_Chat,
	FPM_DownloadUserContent,
	FPM_PurchaseContent
};

var() int PlayerId;
var() EFeaturePrivilegeMode PrivMode;

event OnlineSubsystem.EFeaturePrivilegeLevel GetPrivilegeLevel(int ControllerId)
{
	local OnlineSubsystem.EFeaturePrivilegeLevel Result;
	local OnlineSubsystem OnlineSub;
	local OnlinePlayerInterface PlayerInterface;

	Result = FPL_Disabled;
	OnlineSub = class'GameEngine'.static.GetOnlineSubsystem();
	if (OnlineSub != None)
	{
		PlayerInterface = OnlineSub.PlayerInterface;
		if (PlayerInterface != OnlinePlayerInterface(None))
		{
			switch (PrivMode)
			{
			case FPM_Online:
				Result = PlayerInterface.CanPlayOnline(byte(ControllerId));
				break;
			case FPM_Chat:
				Result = PlayerInterface.CanCommunicate(byte(ControllerId));
				break;
			case FPM_DownloadUserContent:
				Result = PlayerInterface.CanDownloadUserContent(byte(ControllerId));
				break;
			case FPM_PurchaseContent:
				Result = PlayerInterface.CanPurchaseContent(byte(ControllerId));
				break;
			}
		}
	}
	return Result;
}

defaultproperties
{
	bAutoActivateOutputLinks=False
	OutputLinks(0)=(LinkDesc="Disabled")
	OutputLinks(1)=(LinkDesc="Enabled for Friends Only")
	OutputLinks(2)=(LinkDesc="Enabled")
	ObjName="Get Privilege Level"
	ObjCategory="Online"
}
