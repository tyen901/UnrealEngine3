class DamageType extends Object
	abstract
	native
	notplaceable;

var() const localized string DeathString;
var() const localized string FemaleSuicide;
var() const localized string MaleSuicide;
var() bool bArmorStops;
var() bool bAlwaysGibs;
var() bool bNeverGibs;
var() bool bLocationalHit;
var() bool bCausesBlood;
var() bool bCausesBloodSplatterDecals;
var() bool bKUseOwnDeathVel;
var bool bCausedByWorld;
var bool bExtraMomentumZ;
var() bool bCausesFracture;
var bool bIgnoreDriverDamageMult;
var bool bDontHurtInstigator;
var(RigidBody) bool bKRadialImpulse;
var(RigidBody) bool bRadialDamageVelChange;
var() float GibModifier;
var(RigidBody) float KDamageImpulse;
var(RigidBody) float KDeathVel;
var(RigidBody) float KDeathUpKick;
var(RigidBody) float KImpulseRadius;
var(RigidBody) float RadialDamageImpulse;
var float VehicleDamageScaling;
var float VehicleMomentumScaling;
var ForceFeedbackWaveform DamagedFFWaveform;
var ForceFeedbackWaveform KilledFFWaveform;

static function string DeathMessage(PlayerReplicationInfo Killer, PlayerReplicationInfo Victim)
{
	return default.DeathString;
}

static function string SuicideMessage(PlayerReplicationInfo Victim)
{
	if (Victim != None && Victim.bIsFemale)
	{
		return default.FemaleSuicide;
	}
	else
	{
		return default.MaleSuicide;
	}
}

static function float VehicleDamageScalingFor(Vehicle V)
{
	return default.VehicleDamageScaling;
}

defaultproperties
{
	DeathString="`o was killed by `k."
	FemaleSuicide="`o killed herself."
	MaleSuicide="`o killed himself."
	bArmorStops=True
	bLocationalHit=True
	bCausesBlood=True
	bExtraMomentumZ=True
	GibModifier=1
	KDamageImpulse=800
	KImpulseRadius=250
	VehicleDamageScaling=1
	VehicleMomentumScaling=1
}
