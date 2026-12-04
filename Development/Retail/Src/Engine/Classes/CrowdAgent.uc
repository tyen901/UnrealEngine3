class CrowdAgent extends Actor
	native
	placeable
	hidecategories(Navigation);

enum EAgentMoveState
{
	EAMS_Move,
	EAMS_Idle
};

var SeqAct_CrowdSpawner Spawner;
var() EAgentMoveState AgentState;
var float EndActionTime, NextActionTime, VelDamping;
var rotator ToTargetRot;
var bool bRotateToTargetRot, bHadNearbyTarget, bTargetZPosInitialized;
var vector CurrentMoveTargetPos;
var float InterpZTranslation;
var() export editinline SkeletalMeshComponent SkeletalMeshComponent;
var AnimNodeBlend SpeedBlendNode, ActionBlendNode;
var AnimNodeSequence ActionSeqNode, WalkSeqNode, RunSeqNode;
var AnimTree AgentTree;
var int Health;
var() const editconst export editinline LightEnvironmentComponent LightEnvironment;
var transient int ConformTraceFrameCount, AwareUpdateFrameCount;
var transient array<CrowdAgent> NearbyAgents;
var transient array<CrowdAttractor> RelevantAttractors;
var transient ReachSpec NearestPath;

native function PlayDeath();

function TakeDamage(int DamageAmount, Controller EventInstigator, vector HitLocation,
	vector Momentum, class<DamageType> DamageType, optional Actor.TraceHitInfo HitInfo,
	optional Actor DamageCauser)
{
	Health -= DamageAmount;
	if (Health <= 0)
	{
		PlayDeath();
		SetCollision(false, false, false);
	}
}

simulated event SpawnActionEffect(vector ActionTarget);

defaultproperties
{
	Begin Object Class=DynamicLightEnvironmentComponent Name=MyLightEnvironment
		InvisibleUpdateTime=5
		MinTimeBetweenFullUpdates=2
		bCastShadows=false
		bEnabled=false
		TickGroup=TG_DuringAsyncWork
	End Object

	Begin Object Class=SkeletalMeshComponent Name=SkeletalMeshComponent0
		bUpdateSkelWhenNotRendered=false
		bEnableLineCheckWithBounds=true
		LightEnvironment=MyLightEnvironment
		bCastDynamicShadow=false
		CollideActors=true
		BlockZeroExtent=true
		RBChannel=RBCC_GameplayPhysics
		RBCollideWithChannels=(Default=true,GameplayPhysics=true,EffectPhysics=true)
	End Object

	SkeletalMeshComponent=SkeletalMeshComponent0
	LightEnvironment=MyLightEnvironment
	bCollideActors=true
	bProjTarget=true
	bNoEncroachCheck=true
	Components(0)=MyLightEnvironment
	Components(1)=SkeletalMeshComponent0
	Physics=PHYS_Interpolating
}
