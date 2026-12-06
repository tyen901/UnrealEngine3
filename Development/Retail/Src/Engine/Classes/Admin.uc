class Admin extends PlayerController
	config(Game)
	notplaceable
	hidecategories(Navigation);

simulated event PostBeginPlay()
{
	super.PostBeginPlay();
	AddCheats();
}

exec function Admin(string CommandLine)
{
	ServerAdmin(CommandLine);
}

reliable server function ServerAdmin(string CommandLine)
{
	local string Result;

	Result = ConsoleCommand(CommandLine);
	if(Result != "")
	{
		ClientMessage(Result);
	}
}

exec function KickBan(string S)
{
	ServerKickBan(S);
}

reliable server function ServerKickBan(string S)
{
	WorldInfo.Game.KickBan(S);
}

exec function Kick(string S)
{
	ServerKick(S);
}

reliable server function ServerKick(string S)
{
	WorldInfo.Game.Kick(S);
}

exec function PlayerList()
{
	local PlayerReplicationInfo PRI;

	foreach DynamicActors(Class'Engine.PlayerReplicationInfo', PRI)
	{
	}
}

exec function RestartMap()
{
	ServerRestartMap();
}

reliable server function ServerRestartMap()
{
	ClientTravel("?restart", 2);
}

exec function Switch(string URL)
{
	ServerSwitch(URL);
}

reliable server function ServerSwitch(string URL)
{
	WorldInfo.ServerTravel(URL);
}

defaultproperties
{
	begin object name="CollisionCylinder"
	end object
	CylinderComponent=CollisionCylinder
	begin object name="Sprite"
	end object
	Components(0)=Sprite
	Components(1)=CollisionCylinder
	CollisionComponent=CollisionCylinder
}
