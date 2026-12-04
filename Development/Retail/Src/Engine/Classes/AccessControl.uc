class AccessControl extends Info
	dependson(OnlineSubsystem)
	config(Game)
	hidecategories(Navigation, Movement, Collision);

var globalconfig array<string> IPPolicies;
var globalconfig array<UniqueNetId> BannedIDs;
var const localized string IPBanned;
var const localized string WrongPassword;
var const localized string NeedPassword;
var const localized string SessionBanned;
var const localized string KickedMsg;
var const localized string DefaultKickReason;
var const localized string IdleKickReason;
var class<Admin> AdminClass;
var private globalconfig string AdminPassword;
var private globalconfig string GamePassword;
var const localized string ACDisplayText[3];
var const localized string ACDescText[3];
var bool bDontAddDefaultAdmin;

function bool IsAdmin(PlayerController P)
{
	if (P != None)
	{
		if (Admin(P) != None)
		{
			return true;
		}
		if (P.PlayerReplicationInfo != None && P.PlayerReplicationInfo.bAdmin)
		{
			return true;
		}
	}
	return false;
}

function bool SetAdminPassword(string P)
{
	AdminPassword = P;
	return true;
}

function SetGamePassword(string P)
{
	GamePassword = P;
	WorldInfo.Game.UpdateGameSettings();
}

function bool RequiresPassword()
{
	return GamePassword != "";
}

function Controller GetControllerFromString(string Target)
{
	local Controller C;
	local Controller FinalC;
	local int I;

	FinalC = None;
	foreach WorldInfo.AllControllers(class'Controller', C)
	{
		if ((C.PlayerReplicationInfo != None && C.PlayerReplicationInfo.PlayerName ~= Target)
			|| C.PlayerReplicationInfo.GetPlayerAlias() ~= Target)
		{
			FinalC = C;
			break;
		}
	}
	if (C == None && WorldInfo != None && WorldInfo.GRI != None)
	{
		for (I = 0; I < WorldInfo.GRI.PRIArray.Length; I++)
		{
			if (string(WorldInfo.GRI.PRIArray[I].PlayerID) == Target)
			{
				FinalC = Controller(WorldInfo.GRI.PRIArray[I].Owner);
				break;
			}
		}
	}
	return FinalC;
}

function Kick(string Target)
{
	local Controller C;

	C = GetControllerFromString(Target);
	if (C != None && C.PlayerReplicationInfo != None)
	{
		if (PlayerController(C) != None)
		{
			KickPlayer(PlayerController(C), DefaultKickReason);
		}
		else if (C.PlayerReplicationInfo.bBot)
		{
			if (C.Pawn != None)
			{
				C.Pawn.Destroy();
			}
			if (C != None)
			{
				C.Destroy();
			}
		}
	}
}

function KickBan(string Target)
{
	local PlayerController P;
	local string IP;

	P = PlayerController(GetControllerFromString(Target));
	if (NetConnection(P.Player) != None)
	{
		if (!WorldInfo.IsConsoleBuild())
		{
			IP = P.GetPlayerNetworkAddress();
			if (CheckIPPolicy(IP))
			{
				IP = Left(IP, InStr(IP, ":"));
				IPPolicies[IPPolicies.Length] = "DENY," $ IP;
				SaveConfig();
			}
		}
		if (P.PlayerReplicationInfo.UniqueId != P.PlayerReplicationInfo.default.UniqueId
			&& !IsIDBanned(P.PlayerReplicationInfo.UniqueId))
		{
			BannedIDs.AddItem(P.PlayerReplicationInfo.UniqueId);
			SaveConfig();
		}
		KickPlayer(P, DefaultKickReason);
	}
}

function bool KickPlayer(PlayerController C, string KickReason)
{
	if (C != None && !IsAdmin(C) && NetConnection(C.Player) != None)
	{
		if (C.Pawn != None)
		{
			C.Pawn.Suicide();
		}
		C.ClientWasKicked();
		if (C != None)
		{
			C.Destroy();
		}
		return true;
	}
	return false;
}

function bool AdminLogin(PlayerController P, string Password)
{
	if (AdminPassword == "")
	{
		return false;
	}
	if (Password == AdminPassword)
	{
		P.PlayerReplicationInfo.bAdmin = true;
		return true;
	}
	return false;
}

function bool AdminLogout(PlayerController P)
{
	if (P.PlayerReplicationInfo.bAdmin)
	{
		P.PlayerReplicationInfo.bAdmin = false;
		P.bGodMode = false;
		P.Suicide();
		return true;
	}
	return false;
}

function AdminEntered(PlayerController P)
{
	local string LoginString;

	LoginString = P.PlayerReplicationInfo.GetPlayerAlias() @ "logged in as a server administrator.";
	WorldInfo.Game.Broadcast(P, LoginString);
}

function AdminExited(PlayerController P)
{
	local string LogoutString;

	LogoutString = P.PlayerReplicationInfo.GetPlayerAlias() $ "is no longer logged in as a server administrator.";
	WorldInfo.Game.Broadcast(P, LogoutString);
}

function bool ParseAdminOptions(string Options)
{
	local string InAdminName;
	local string InPassword;

	InPassword = class'GameInfo'.static.ParseOption(Options, "Password");
	InAdminName = class'GameInfo'.static.ParseOption(Options, "AdminName");
	return ValidLogin(InAdminName, InPassword);
}

function bool ValidLogin(string UserName, string Password)
{
	return AdminPassword != "" && Password == AdminPassword;
}

event PreLogin(string Options, string Address, out string OutError, bool bSpectator)
{
	local string InPassword;

	OutError = "";
	InPassword = WorldInfo.Game.ParseOption(Options, "Password");
	if (WorldInfo.NetMode != NM_Standalone && WorldInfo.Game.AtCapacity(bSpectator))
	{
		OutError = PathName(WorldInfo.Game.GameMessageClass) $ ".MaxedOutMessage";
	}
	else if (GamePassword != "" && Caps(InPassword) != Caps(GamePassword)
		&& (AdminPassword == "" || Caps(InPassword) != Caps(AdminPassword)))
	{
		OutError = InPassword == "" ? "Engine.AccessControl.NeedPassword" : "Engine.AccessControl.WrongPassword";
	}
	if (!CheckIPPolicy(Address))
	{
		OutError = "Engine.AccessControl.IPBanned";
	}
}

function bool CheckIPPolicy(string Address)
{
	local int I;
	local int J;
	local string Policy;
	local string Mask;
	local bool bAcceptAddress;
	local bool bAcceptPolicy;

	J = InStr(Address, ":");
	if (J != INDEX_NONE)
	{
		Address = Left(Address, J);
	}

	bAcceptAddress = true;
	for (I = 0; I < IPPolicies.Length; I++)
	{
		J = InStr(IPPolicies[I], ",");
		if (J == INDEX_NONE)
		{
			continue;
		}
		Policy = Left(IPPolicies[I], J);
		Mask = Mid(IPPolicies[I], J + 1);
		if (Policy ~= "ACCEPT")
		{
			bAcceptPolicy = true;
		}
		else if (Policy ~= "DENY")
		{
			bAcceptPolicy = false;
		}
		else
		{
			continue;
		}

		J = InStr(Mask, "*");
		if (J != INDEX_NONE)
		{
			if (Left(Mask, J) == Left(Address, J))
			{
				bAcceptAddress = bAcceptPolicy;
			}
		}
		else if (Mask == Address)
		{
			bAcceptAddress = bAcceptPolicy;
		}
	}
	return bAcceptAddress;
}

function bool IsIDBanned(const out UniqueNetId NetID)
{
	local int I;

	for (I = 0; I < BannedIDs.Length; I++)
	{
		if (BannedIDs[I] == NetID)
		{
			return true;
		}
	}
	return false;
}

defaultproperties
{
	IPPolicies(0)="ACCEPT;*"
	IPBanned="Your IP address has been banned on this server."
	WrongPassword="The password you entered is incorrect."
	NeedPassword="You need to enter a password to join this game."
	SessionBanned="Your IP address has been banned from the current game session."
	KickedMsg="You have been forcibly removed from the game."
	DefaultKickReason="None specified"
	IdleKickReason="Kicked for idling."
	AdminClass=class'Admin'
	ACDisplayText(0)="Game Password"
	ACDisplayText(1)="Access Policies"
	ACDisplayText(2)="Admin Password"
	ACDescText(0)="If this password is set, players will have to enter it to join this server."
	ACDescText(1)="Specifies IP addresses or address ranges which have been banned."
	ACDescText(2)="Password required to login with administrator privileges on this server."
}
