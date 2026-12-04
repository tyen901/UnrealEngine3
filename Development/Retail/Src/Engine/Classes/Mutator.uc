class Mutator extends Info
	native
	abstract
	hidecategories(Navigation, Movement, Collision);

var Mutator NextMutator;
var() array<string> GroupNames;
var bool bUserAdded;

event PreBeginPlay()
{
	if (!MutatorIsAllowed())
		Destroy();
}

function bool MutatorIsAllowed()
{
	return !WorldInfo.IsDemoBuild();
}

event Destroyed()
{
	WorldInfo.Game.RemoveMutator(self);
	Super.Destroyed();
}

function Mutate(string MutateString, PlayerController Sender)
{
	if (NextMutator != None)
		NextMutator.Mutate(MutateString, Sender);
}

function ModifyLogin(out string Portal, out string Options)
{
	if (NextMutator != None)
		NextMutator.ModifyLogin(Portal, Options);
}

function ModifyPlayer(Pawn Other)
{
	if (NextMutator != None)
		NextMutator.ModifyPlayer(Other);
}

function AddMutator(Mutator M)
{
	if (NextMutator == None)
		NextMutator = M;
	else
		NextMutator.AddMutator(M);
}

function bool AlwaysKeep(Actor Other)
{
	if (NextMutator != None)
		return NextMutator.AlwaysKeep(Other);

	return false;
}

function bool IsRelevant(Actor Other)
{
	local bool bResult;

	bResult = CheckReplacement(Other);
	if (bResult && NextMutator != None)
		bResult = NextMutator.IsRelevant(Other);

	return bResult;
}

function bool CheckRelevance(Actor Other)
{
	local bool bResult;

	if (AlwaysKeep(Other))
		return true;

	bResult = IsRelevant(Other);
	return bResult;
}

function bool CheckReplacement(Actor Other)
{
	return true;
}

function GetServerDetails(out Info.ServerResponseLine ServerState)
{
	local int I;

	I = ServerState.ServerInfo.Length;
	ServerState.ServerInfo.Length = I + 1;
	ServerState.ServerInfo[I].Key = "Mutator";
	ServerState.ServerInfo[I].Value = GetHumanReadableName();
}

function GetServerPlayers(out Info.ServerResponseLine ServerState);

function string ParseChatPercVar(Controller Who, string Cmd)
{
	if (NextMutator != None)
		Cmd = NextMutator.ParseChatPercVar(Who, Cmd);

	return Cmd;
}

function NotifyLogout(Controller Exiting)
{
	if (NextMutator != None)
		NextMutator.NotifyLogout(Exiting);
}

function NotifyLogin(Controller NewPlayer)
{
	if (NextMutator != None)
		NextMutator.NotifyLogin(NewPlayer);
}

function DriverEnteredVehicle(Vehicle V, Pawn P)
{
	if (NextMutator != None)
		NextMutator.DriverEnteredVehicle(V, P);
}

function bool CanLeaveVehicle(Vehicle V, Pawn P)
{
	if (NextMutator != None)
		return NextMutator.CanLeaveVehicle(V, P);

	return true;
}

function DriverLeftVehicle(Vehicle V, Pawn P)
{
	if (NextMutator != None)
		NextMutator.DriverLeftVehicle(V, P);
}

function InitMutator(string Options, out string ErrorMessage)
{
	if (NextMutator != None)
		NextMutator.InitMutator(Options, ErrorMessage);
}

function GetSeamlessTravelActorList(bool bToEntry, out array<Actor> ActorList)
{
	if (bToEntry)
		ActorList[ActorList.Length] = self;

	if (NextMutator != None)
		NextMutator.GetSeamlessTravelActorList(bToEntry, ActorList);
}

defaultproperties
{
	Begin Object Name=Sprite
	End Object
	Components(0)=Sprite
}
