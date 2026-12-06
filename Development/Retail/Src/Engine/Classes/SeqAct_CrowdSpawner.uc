class SeqAct_CrowdSpawner extends SeqAct_Latent
	native
	dependson(LightComponent)
	hidecategories(Object);

struct native RandomCrowdAgentData
{
	var() SkeletalMesh FlockMesh;
	var() AnimTree FlockAnimTree;
	var() array<MaterialInterface> RandomMaterials;
};

struct native CrowdTargetActionInfo
{
	var() name AnimName;
	var() bool bFireEffects;
};

struct native CrowdAttachmentInfo
{
	var() StaticMesh StaticMesh;
	var() float Chance;
	var() vector Scale3D;

	structdefaultproperties
	{
		Chance=1
		Scale3D=(X=1,Y=1,Z=1)
	}
};

struct native CrowdAttachmentList
{
	var() name SocketName;
	var() array<CrowdAttachmentInfo> List;
};

var bool bSpawningActive;
var() bool bConformToBSP, bConformToWorld, bLineSpawner, bSpawnAtEdge, bFlockScaleUniform, bDrawDebugInfo;
var(Lighting) bool bEnableCrowdLightEnvironment;
var() float ConformTraceDist;
var() int ConformTraceInterval;
var() vector CollisionBoxScaling;
var transient array<CrowdAttractor> AssignedMoveTargets;
var transient array<Actor> SpawnLocs, SafeSpawnLocs;
var() array<RandomCrowdAgentData> RandomAgents;
var() float RespawnHiddenTime;
var transient array<float> SpawnLocsHiddenTimes;
var transient PlayerController CachedPC;
var transient float HalfCameraFOVCosine;
var transient int TotalSpawnNum;
var() float SpawnRate;
var() int SpawnNum;
var() float Radius;
var float Remainder;
var class<CrowdAgent> AgentClass;
var class<NavigationPoint> CrowdNodeClass;
var() float AwareRadius;
var() int AwareUpdateInterval;
var() float AvoidOtherStrength, AvoidOtherRadius, MatchVelStrength, ToPathStrength, FollowPathStrength,
	PathDistance, ToAttractorStrength, MinVelDamping, MaxVelDamping;
var(Action) rawdistributionfloat ActionDuration, ActionInterval, TargetActionInterval;
var(Action) array<name> ActionAnimNames;
var array<name> TargetActionAnimNames;
var(Action) array<CrowdTargetActionInfo> TargetActions;
var(Action) name SpawnAnimName;
var(Action) array<name> DeathAnimNames;
var(Action) float ActionBlendTime, ReActionDelay, RotateToTargetSpeed;
var() float SpeedBlendStart, SpeedBlendEnd, AnimVelRate, MaxYawRate;
var SkeletalMesh FlockMesh;
var() array<SkeletalMesh> FlockMeshes;
var() array<MaterialInterface> RandomMaterials;
var() vector FlockMeshMinScale3D, FlockMeshMaxScale3D;
var() array<AnimSet> FlockAnimSets;
var name WalkAnimName;
var() array<name> WalkAnimNames;
var name RunAnimName;
var() array<name> RunAnimNames;
var() AnimTree FlockAnimTree;
var() int Health;
var() ParticleSystem ExplosiveDeathEffect;
var() float ExplosiveDeathEffectScale;
var array<CrowdAgent> SpawnedList;
var(Lighting) LightingChannelContainer FlockLighting;
var() array<CrowdAttachmentList> Attachments;
var CrowdReplicationActor RepActor;

native simulated function KillAgents();
native simulated function UpdateSpawning(float DeltaSeconds);

function Reset()
{
	KillAgents();
}

simulated function CreateAttachments(CrowdAgent Agent)
{
	local int AttachIdx, InfoIdx, PickedInfoIdx;
	local float ChanceTotal, RandVal;
	local StaticMeshComponent StaticMeshComp;
	local bool bUseSocket, bUseBone;

	for (AttachIdx = 0; AttachIdx < Attachments.Length; ++AttachIdx)
	{
		if (Attachments[AttachIdx].List.Length == 0)
		{
			continue;
		}

		ChanceTotal = 0.0;
		for (InfoIdx = 0; InfoIdx < Attachments[AttachIdx].List.Length; ++InfoIdx)
		{
			ChanceTotal += Attachments[AttachIdx].List[InfoIdx].Chance;
		}
		RandVal = FRand() * ChanceTotal;
		ChanceTotal = 0.0;
		for (InfoIdx = 0; InfoIdx < Attachments[AttachIdx].List.Length; ++InfoIdx)
		{
			ChanceTotal += Attachments[AttachIdx].List[InfoIdx].Chance;
			if (ChanceTotal >= RandVal)
			{
				PickedInfoIdx = InfoIdx;
				break;
			}
		}
		if (Attachments[AttachIdx].List[PickedInfoIdx].StaticMesh != None)
		{
			bUseSocket = Agent.SkeletalMeshComponent.GetSocketByName(Attachments[AttachIdx].SocketName) != None;
			bUseBone = Agent.SkeletalMeshComponent.MatchRefBone(Attachments[AttachIdx].SocketName) != INDEX_NONE;
			if (bUseSocket || bUseBone)
			{
				StaticMeshComp = new(Agent) class'StaticMeshComponent';
				StaticMeshComp.SetStaticMesh(Attachments[AttachIdx].List[PickedInfoIdx].StaticMesh);
				StaticMeshComp.SetActorCollision(false, false);
				StaticMeshComp.SetScale3D(Attachments[AttachIdx].List[PickedInfoIdx].Scale3D);
				StaticMeshComp.SetLightEnvironment(Agent.LightEnvironment);
				if (bUseSocket)
				{
					Agent.SkeletalMeshComponent.AttachComponentToSocket(StaticMeshComp, Attachments[AttachIdx].SocketName);
				}
				else
				{
					Agent.SkeletalMeshComponent.AttachComponent(StaticMeshComp, Attachments[AttachIdx].SocketName);
				}
			}
		}
	}
}

event CrowdAgent SpawnAgent(Actor SpawnLoc)
{
	local rotator Rot;
	local vector SpawnPos, SpawnLine, AgentScale3D;
	local CrowdAgent Agent;
	local float RandScale;
	local RandomCrowdAgentData RandAgentData;

	if (bLineSpawner)
	{
		RandScale = -1.0 + 2.0 * FRand();
		SpawnLine = vect(0,1,0) >> SpawnLoc.Rotation;
		SpawnPos = SpawnLoc.Location + RandScale * SpawnLine * Radius;
		Rot.Yaw = SpawnLoc.Rotation.Yaw;
	}
	else
	{
		Rot = RotRand(false);
		Rot.Pitch = 0;
		if (bSpawnAtEdge)
		{
			SpawnPos = SpawnLoc.Location + ((vect(1,0,0) * Radius) >> Rot);
		}
		else
		{
			SpawnPos = SpawnLoc.Location + ((vect(1,0,0) * FRand() * Radius) >> Rot);
		}
	}

	Agent = SpawnLoc.Spawn(AgentClass,,, SpawnPos, Rot);
	if (bFlockScaleUniform)
	{
		AgentScale3D = FlockMeshMinScale3D + FRand() * (FlockMeshMaxScale3D - FlockMeshMinScale3D);
	}
	else
	{
		AgentScale3D.X = RandRange(FlockMeshMinScale3D.X, FlockMeshMaxScale3D.X);
		AgentScale3D.Y = RandRange(FlockMeshMinScale3D.Y, FlockMeshMaxScale3D.Y);
		AgentScale3D.Z = RandRange(FlockMeshMinScale3D.Z, FlockMeshMaxScale3D.Z);
	}
	Agent.SetDrawScale3D(AgentScale3D);
	Agent.SkeletalMeshComponent.AnimSets = FlockAnimSets;
	if (RandomAgents.Length > 0)
	{
		RandAgentData = RandomAgents[Rand(RandomAgents.Length)];
		Agent.SkeletalMeshComponent.SetSkeletalMesh(RandAgentData.FlockMesh);
		Agent.SkeletalMeshComponent.SetAnimTreeTemplate(RandAgentData.FlockAnimTree);
	}
	else
	{
		Agent.SkeletalMeshComponent.SetSkeletalMesh(FlockMeshes[Rand(FlockMeshes.Length)]);
		Agent.SkeletalMeshComponent.SetAnimTreeTemplate(FlockAnimTree);
	}
	Agent.SkeletalMeshComponent.SetLightingChannels(FlockLighting);
	Agent.SkeletalMeshComponent.LineCheckBoundsScale = CollisionBoxScaling;
	if (bEnableCrowdLightEnvironment)
	{
		Agent.LightEnvironment.SetEnabled(true);
	}
	if (RandomAgents.Length > 0 && RandAgentData.RandomMaterials.Length > 0)
	{
		Agent.SkeletalMeshComponent.SetMaterial(0, RandAgentData.RandomMaterials[Rand(RandAgentData.RandomMaterials.Length)]);
	}
	else if (RandomMaterials.Length > 0)
	{
		Agent.SkeletalMeshComponent.SetMaterial(0, RandomMaterials[Rand(RandomMaterials.Length)]);
	}

	CreateAttachments(Agent);
	Agent.SpeedBlendNode = AnimNodeBlend(Agent.SkeletalMeshComponent.Animations.FindAnimNode('SpeedBlendNode'));
	Agent.ActionBlendNode = AnimNodeBlend(Agent.SkeletalMeshComponent.Animations.FindAnimNode('ActionBlendNode'));
	Agent.ActionSeqNode = AnimNodeSequence(Agent.SkeletalMeshComponent.Animations.FindAnimNode('ActionSeqNode'));
	Agent.WalkSeqNode = AnimNodeSequence(Agent.SkeletalMeshComponent.Animations.FindAnimNode('WalkSeqNode'));
	Agent.RunSeqNode = AnimNodeSequence(Agent.SkeletalMeshComponent.Animations.FindAnimNode('RunSeqNode'));
	Agent.AgentTree = AnimTree(Agent.SkeletalMeshComponent.Animations);
	if (Agent.WalkSeqNode != None)
	{
		Agent.WalkSeqNode.SetAnim(WalkAnimNames[Rand(WalkAnimNames.Length)]);
	}
	if (Agent.RunSeqNode != None)
	{
		Agent.RunSeqNode.SetAnim(RunAnimNames[Rand(RunAnimNames.Length)]);
	}
	if (Agent.ActionSeqNode != None)
	{
		Agent.ActionSeqNode.bZeroRootTranslation = true;
	}

	Agent.VelDamping = MinVelDamping + FRand() * (MaxVelDamping - MinVelDamping);
	Agent.Health = Health;
	Agent.Spawner = self;
	Agent.AwareUpdateFrameCount = AwareUpdateInterval;
	return Agent;
}

defaultproperties
{
	bFlockScaleUniform=true
	ConformTraceDist=75
	ConformTraceInterval=10
	CollisionBoxScaling=(X=1,Y=1,Z=1)
	RespawnHiddenTime=2
	SpawnRate=10
	SpawnNum=100
	Radius=200
	AgentClass=class'CrowdAgent'
	CrowdNodeClass=class'NavigationPoint'
	AwareRadius=200
	AwareUpdateInterval=15
	AvoidOtherStrength=1500
	AvoidOtherRadius=100
	MatchVelStrength=0.6
	ToPathStrength=200
	FollowPathStrength=30
	PathDistance=300
	ToAttractorStrength=50
	MinVelDamping=0.001
	MaxVelDamping=0.003

	Begin Object Class=DistributionFloatUniform Name=DistributionActionDuration
		Min=0.8
		Max=1.2
	End Object
	ActionDuration=(Distribution=DistributionActionDuration)

	Begin Object Class=DistributionFloatUniform Name=DistributionActionInterval
		Min=10
		Max=20
	End Object
	ActionInterval=(Distribution=DistributionActionInterval)

	Begin Object Class=DistributionFloatUniform Name=DistributionTargetActionInterval
		Min=1
		Max=5
	End Object
	TargetActionInterval=(Distribution=DistributionTargetActionInterval)

	ActionBlendTime=0.1
	ReActionDelay=1
	RotateToTargetSpeed=0.1
	SpeedBlendStart=150
	SpeedBlendEnd=180
	AnimVelRate=0.007
	MaxYawRate=40000
	FlockMeshMinScale3D=(X=1,Y=1,Z=1)
	FlockMeshMaxScale3D=(X=1,Y=1,Z=1)
	Health=100
	ExplosiveDeathEffectScale=1

	InputLinks(0)=(LinkDesc="Start")
	InputLinks(1)=(LinkDesc="Stop")
	InputLinks(2)=(LinkDesc="Destroy All")
	OutputLinks.Empty
	VariableLinks(0)=(ExpectedType=class'SeqVar_Object',LinkDesc="Target",PropertyName=Targets,MinVars=1,MaxVars=255)
	VariableLinks(1)=(ExpectedType=class'SeqVar_Object',LinkDesc="Crowd",bWriteable=true,MinVars=1,MaxVars=255)
	VariableLinks(2)=(ExpectedType=class'SeqVar_Object',LinkDesc="Attractors",MinVars=1,MaxVars=255)
	VariableLinks(3)=(ExpectedType=class'SeqVar_Object',LinkDesc="SafeLoc",MinVars=1,MaxVars=255)
	ObjClassVersion=3
	ObjName="Crowd Spawner"
	ObjCategory="Crowd"
}
