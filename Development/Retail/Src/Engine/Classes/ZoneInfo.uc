class ZoneInfo extends Info
	native;

var() float KillZ;
var() float SoftKill;
var() class<KillZDamageType> KillZDamageType;
var() bool bSoftKillZ;

defaultproperties
{
	KillZ=-262143
	SoftKill=2500
	KillZDamageType=Class'Engine.KillZDamageType'
	bStatic=True
	bNoDelete=True
	bGameRelevant=True
}
