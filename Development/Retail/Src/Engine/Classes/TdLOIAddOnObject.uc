class TdLOIAddOnObject extends Object
	native
	abstract
	config(LOI)
	inherits(FTickableObject);

var transient PlayerController PlayerRef;
var transient float LookAtDelay;
var transient float ProximityDelay;
var transient float DistanceSquared;
var transient bool bUse2DDistance;
var bool bIsKismetActivated;
var transient bool bIsActivated;
var transient vector CachedLocation;
var vector CachedDirection;
var float ActivationAngle;
var transient array<MaterialInstanceConstant> LOIMaterialInstances;
var transient float LOILevel;
var transient float ActualLOILevel;
var transient float LOILevelTimer;
var transient float LookAtTimer;
var transient float ProximityTimer;
var config float FadeInSpeed;
var config float FadeOutSpeed;
var float MinDuration;

native function RegisterLOIGroups(array<name> LOIGroups);
native function ActivateLOIGroups(array<name> LOIGroups);
function InitLOIMtrlInstances();
event ActivateLOI();

cpptext
{
	virtual void BeginDestroy();
	virtual void Tick(FLOAT DeltaTime);
	virtual UBOOL IsTickable() const;

private:
	void UpdateLOIProximity();
	void ApplyLOIStrength();

public:
}

function OnActivateLOI(SeqAct_ActivateLOI Sender)
{
	if (Sender != None)
	{
		FadeInSpeed = Sender.FadeInSpeed;
	}
	else
	{
		FadeInSpeed = class'SeqAct_ActivateLOI'.default.FadeInSpeed;
	}

	ActivateThisLOIObject();
	bIsKismetActivated = true;
	LOILevelTimer = 1;
}

function OnDeactivateLOI(SeqAct_DeactivateLOI Sender)
{
	if (Sender != None)
	{
		FadeOutSpeed = Sender.FadeOutSpeed;
	}
	else
	{
		FadeOutSpeed = class'SeqAct_DeactivateLOI'.default.FadeOutSpeed;
	}

	LOILevel = 0.0;
	bIsKismetActivated = false;
	LOILevelTimer = 0;
}

function InitLOI(Actor Player)
{
	local PlayerController PC;

	PC = PlayerController(Player);
	if (PC != None)
	{
		PlayerRef = PC;
	}
}

function LookAtActivationAttempt()
{
	if (LookAtDelay < 0.0)
	{
		return;
	}

	LookAtTimer -= 2.0 * PlayerRef.WorldInfo.DeltaSeconds;
	if (LookAtTimer <= 0.0)
	{
		ActivateLOI();
	}
}

event ActivateThisLOIObject()
{
	if (LOIMaterialInstances.Length == 0)
	{
		InitLOIMtrlInstances();
	}

	LOILevel = 1.0;
	LOILevelTimer = MinDuration;
	bIsActivated = true;
}

defaultproperties
{
	FadeInSpeed=1.0
	FadeOutSpeed=4.0
	MinDuration=0.5
}
