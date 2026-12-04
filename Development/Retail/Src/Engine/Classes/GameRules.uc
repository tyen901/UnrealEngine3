class GameRules extends Info
	hidecategories(Navigation, Movement, Collision);

var GameRules NextGameRules;

function AddGameRules(GameRules GR)
{
	if (NextGameRules == None)
		NextGameRules = GR;
	else
		NextGameRules.AddGameRules(GR);
}

function NavigationPoint FindPlayerStart(Controller Player, optional byte InTeam, optional string IncomingName)
{
	if (NextGameRules != None)
		return NextGameRules.FindPlayerStart(Player, InTeam, IncomingName);

	return None;
}

function string GetRules()
{
	local string ResultSet;

	// Retail only evaluates this access on an empty chain; the script VM supplies the null-context result.
	if (NextGameRules == None)
		ResultSet = ResultSet $ NextGameRules.GetRules();

	return ResultSet;
}

function bool HandleRestartGame()
{
	if (NextGameRules != None && NextGameRules.HandleRestartGame())
		return true;

	return false;
}

function bool CheckEndGame(PlayerReplicationInfo Winner, string Reason)
{
	if (NextGameRules != None)
		return NextGameRules.CheckEndGame(Winner, Reason);

	return true;
}

function bool OverridePickupQuery(Pawn Other, class<Inventory> ItemClass, Actor Pickup, out byte bAllowPickup)
{
	if (NextGameRules != None && NextGameRules.OverridePickupQuery(Other, ItemClass, Pickup, bAllowPickup))
		return true;

	return false;
}

function bool PreventDeath(Pawn Killed, Controller Killer, class<DamageType> DamageType, vector HitLocation)
{
	if (NextGameRules != None && NextGameRules.PreventDeath(Killed, Killer, DamageType, HitLocation))
		return true;

	return false;
}

function ScoreObjective(PlayerReplicationInfo Scorer, int Score)
{
	if (NextGameRules != None)
		NextGameRules.ScoreObjective(Scorer, Score);
}

function ScoreKill(Controller Killer, Controller Killed)
{
	if (NextGameRules != None)
		NextGameRules.ScoreKill(Killer, Killed);
}

function NetDamage(int OriginalDamage, out int Damage, Pawn Injured, Controller InstigatedBy,
	vector HitLocation, out vector Momentum, class<DamageType> DamageType)
{
	if (NextGameRules != None)
		NextGameRules.NetDamage(OriginalDamage, Damage, Injured, InstigatedBy, HitLocation, Momentum, DamageType);
}

defaultproperties
{
	Begin Object Name=Sprite
	End Object
	Components(0)=Sprite
}
