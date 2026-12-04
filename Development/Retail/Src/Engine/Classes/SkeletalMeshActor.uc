class SkeletalMeshActor extends Actor
	native(Anim)
	placeable;

var() editinline SkeletalMeshComponent SkeletalMeshComponent;
var() const editconst editinline LightEnvironmentComponent LightEnvironment;
var editinline AudioComponent FacialAudioComp;
var repnotify SkeletalMesh ReplicatedMesh;
var(Interaction) const float LOILookAtDelay;
var(Interaction) const float LOIProximityDelay;
var(Interaction) const float LOIMinDuration;
var(Interaction) const float LOIDistance;
var(Interaction) const bool LOIUse2DDistance;
var(Interaction) const array<name> LOIGroups;
var TdLOIAddOnObject TdLOIAddOn;

replication
{
	if (Role == ROLE_Authority)
		ReplicatedMesh;
}

event PostBeginPlay()
{
	if (bLOIObject && WorldInfo.IsLOIEnabled())
	{
		InitLOI();
	}
	if (SkeletalMeshComponent != None)
	{
		ReplicatedMesh = SkeletalMeshComponent.SkeletalMesh;
	}

	Super.PostBeginPlay();

	if (SkeletalMeshComponent != None && SkeletalMeshComponent.bEnableFullAnimWeightBodies
		&& SkeletalMeshComponent.PhysicsAssetInstance != None)
	{
		SkeletalMeshComponent.PhysicsAssetInstance.SetFullAnimWeightBonesFixed(false, SkeletalMeshComponent);
	}
	if (SkeletalMeshComponent != None && SkeletalMeshComponent.bEnableClothSimulation
		&& SkeletalMeshComponent.bEnableValidBounds)
	{
		SkeletalMeshComponent.SetClothValidBounds(SkeletalMeshComponent.ValidBoundsMin, SkeletalMeshComponent.ValidBoundsMax);
		SkeletalMeshComponent.EnableClothValidBounds(true);
	}
	if (SkeletalMeshComponent != None && SkeletalMeshComponent.bEnableClothSimulation)
	{
		SkeletalMeshComponent.bForceMeshObjectUpdates = false;
	}
}

simulated event ReplicatedEvent(name VarName)
{
	if (VarName == 'ReplicatedMesh')
	{
		SkeletalMeshComponent.SetSkeletalMesh(ReplicatedMesh);
	}
}

event TakeDamage(
	int DamageAmount,
	Controller EventInstigator,
	vector HitLocation,
	vector Momentum,
	class<DamageType> DamageType,
	optional TraceHitInfo HitInfo,
	optional Actor DamageCauser
)
{
	local Weapon DamageWeapon;

	Super.TakeDamage(DamageAmount, EventInstigator, HitLocation, Momentum, DamageType, HitInfo, DamageCauser);

	if (SkeletalMeshComponent.bEnableClothSimulation && !SkeletalMeshComponent.bClothFrozen)
	{
		DamageWeapon = Weapon(DamageCauser);
		if (DamageWeapon != None)
		{
			SkeletalMeshComponent.AddImpulseAtClothPos(HitLocation,
				Sqrt(SkeletalMeshComponent.ClothForceScale) * DamageWeapon.ClothImpulseScale * Momentum,
				DamageWeapon.ClothImpulseRadius);
		}
	}
}

simulated function OnToggle(SeqAct_Toggle Action)
{
	local AnimNodeSequence SeqNode;

	SeqNode = AnimNodeSequence(SkeletalMeshComponent.Animations);
	if (Action.InputLinks[0].bHasImpulse)
	{
		if (!SeqNode.bPlaying)
		{
			SeqNode.PlayAnim(SeqNode.bLooping, SeqNode.Rate, 0.0);
		}
	}
	else if (Action.InputLinks[1].bHasImpulse)
	{
		if (SeqNode.bPlaying)
		{
			SeqNode.StopAnim();
		}
	}
	else if (Action.InputLinks[2].bHasImpulse)
	{
		if (SeqNode.bPlaying)
		{
			SeqNode.StopAnim();
		}
		else
		{
			SeqNode.PlayAnim(SeqNode.bLooping, SeqNode.Rate, 0.0);
		}
	}
}

simulated event BeginAnimControl(array<AnimSet> InAnimSets)
{
	local AnimNodeSequence SeqNode;

	SeqNode = AnimNodeSequence(SkeletalMeshComponent.Animations);
	SkeletalMeshComponent.SaveAnimSets();
	SkeletalMeshComponent.AnimSets = InAnimSets;
	SeqNode.SetAnim('None');
}

simulated event SetAnimPosition(
	name SlotName,
	int ChannelIndex,
	name InAnimSeqName,
	float InPosition,
	bool bFireNotifies,
	bool bLooping
)
{
	local AnimNodeSequence SeqNode;

	SeqNode = AnimNodeSequence(SkeletalMeshComponent.Animations);
	if (SeqNode != None)
	{
		if (SeqNode.AnimSeqName != InAnimSeqName)
		{
			SeqNode.SetAnim(InAnimSeqName);
		}
		SeqNode.bLooping = bLooping;
		SeqNode.SetPosition(InPosition, bFireNotifies);
	}
}

simulated event SetAnimWeights(array<AnimSlotInfo> SlotInfos);

simulated event FinishAnimControl()
{
	SkeletalMeshComponent.RestoreSavedAnimSets();
}

simulated event bool PlayActorFaceFXAnim(FaceFXAnimSet AnimSet, string GroupName, string SeqName)
{
	return SkeletalMeshComponent.PlayFaceFXAnim(AnimSet, SeqName, GroupName);
}

simulated event StopActorFaceFXAnim()
{
	SkeletalMeshComponent.StopFaceFXAnim();
}

simulated event AudioComponent GetFaceFXAudioComponent()
{
	return FacialAudioComp;
}

simulated function OnPlayFaceFXAnim(SeqAct_PlayFaceFXAnim InAction)
{
	local PlayerController PC;

	SkeletalMeshComponent.PlayFaceFXAnim(InAction.FaceFXAnimSetRef, InAction.FaceFXAnimName, InAction.FaceFXGroupName);
	foreach WorldInfo.AllControllers(class'PlayerController', PC)
	{
		if (NetConnection(PC.Player) != None)
		{
			PC.ClientPlayActorFaceFXAnim(self, InAction.FaceFXAnimSetRef, InAction.FaceFXGroupName, InAction.FaceFXAnimName);
		}
	}
}

simulated event FaceFXAsset GetActorFaceFXAsset()
{
	if (SkeletalMeshComponent.SkeletalMesh != None)
	{
		return SkeletalMeshComponent.SkeletalMesh.FaceFXAsset;
	}
	return None;
}

simulated function bool IsActorPlayingFaceFXAnim()
{
	return SkeletalMeshComponent != None && SkeletalMeshComponent.IsPlayingFaceFXAnim();
}

event OnSetSkeletalMesh(SeqAct_SetSkeletalMesh Action)
{
	if (Action.NewSkeletalMesh != None && Action.NewSkeletalMesh != SkeletalMeshComponent.SkeletalMesh)
	{
		SkeletalMeshComponent.SetSkeletalMesh(Action.NewSkeletalMesh);
		ReplicatedMesh = Action.NewSkeletalMesh;
	}
}

event OnSetMaterial(SeqAct_SetMaterial Action)
{
	SkeletalMeshComponent.SetMaterial(Action.MaterialIndex, Action.NewMaterial);
}

simulated event ShutDown()
{
	Super.ShutDown();
	SkeletalMeshComponent.SetEnableClothSimulation(false);
}

function DoKismetAttachment(Actor Attachment, SeqAct_AttachToActor Action)
{
	local bool bOldCollideActors, bOldBlockActors, bValidBone, bValidSocket;

	if (SkeletalMeshComponent != None && Action.BoneName != '')
	{
		bValidSocket = SkeletalMeshComponent.GetSocketByName(Action.BoneName) != None;
		bValidBone = SkeletalMeshComponent.MatchRefBone(Action.BoneName) != INDEX_NONE;
	}

	if (bValidBone || bValidSocket)
	{
		bOldCollideActors = Attachment.bCollideActors;
		bOldBlockActors = Attachment.bBlockActors;
		Attachment.SetCollision(false, false);
		Attachment.SetHardAttach(Action.bHardAttach);

		if (bValidBone && !bValidSocket)
		{
			if (Action.bUseRelativeOffset)
			{
				Attachment.SetLocation(SkeletalMeshComponent.GetBoneLocation(Action.BoneName));
			}
			if (Action.bUseRelativeRotation)
			{
				Attachment.SetRotation(QuatToRotator(SkeletalMeshComponent.GetBoneQuaternion(Action.BoneName)));
			}
		}

		Attachment.SetBase(self,, SkeletalMeshComponent, Action.BoneName);
		if (Action.bUseRelativeRotation)
		{
			Attachment.SetRelativeRotation(Attachment.RelativeRotation + Action.RelativeRotation);
		}
		if (Action.bUseRelativeOffset)
		{
			Attachment.SetRelativeLocation(Attachment.RelativeLocation + Action.RelativeOffset);
		}
		Attachment.SetCollision(bOldCollideActors, bOldBlockActors);
	}
	else
	{
		Super.DoKismetAttachment(Attachment, Action);
	}
}

function AssignPlayerToLOI(Actor Player)
{
	if (TdLOIAddOn == None)
	{
		TdLOIAddOn = new(self) class'TdLOIAddOnSkeletalMeshActor';
	}
	TdLOIAddOn.InitLOI(Player);
}

event ActivateLOI()
{
	if (TdLOIAddOn == None)
	{
		InitLOI();
	}
	TdLOIAddOn.LookAtActivationAttempt();
}

function OnDeactivateLOI(SeqAct_DeactivateLOI Sender)
{
	if (!bLOIObject || !WorldInfo.IsLOIEnabled())
	{
		return;
	}
	if (TdLOIAddOn != None)
	{
		TdLOIAddOn.OnDeactivateLOI(Sender);
	}
}

function OnActivateLOI(SeqAct_ActivateLOI Sender)
{
	if (!bLOIObject || !WorldInfo.IsLOIEnabled())
	{
		return;
	}
	if (TdLOIAddOn == None)
	{
		InitLOI();
	}
	if (TdLOIAddOn != None)
	{
		TdLOIAddOn.OnActivateLOI(Sender);
	}
}

defaultproperties
{
	LOILookAtDelay=-1.0
	LOIMinDuration=1.5
	LOIDistance=1500.0

	Begin Object Class=AnimNodeSequence Name=AnimNodeSeq0
	End Object

	Begin Object Class=DynamicLightEnvironmentComponent Name=MyLightEnvironment
		bEnabled=False
	End Object
	LightEnvironment=MyLightEnvironment
	Components.Add(MyLightEnvironment)

	Begin Object Class=SkeletalMeshComponent Name=SkeletalMeshComponent0
		Animations=AnimNodeSeq0
		bForceMeshObjectUpdates=True
		LightEnvironment=MyLightEnvironment
		CollideActors=True
		BlockZeroExtent=True
		RBChannel=RBCC_GameplayPhysics
		RBCollideWithChannels=(Default=True,GameplayPhysics=True,EffectPhysics=True)
	End Object
	SkeletalMeshComponent=SkeletalMeshComponent0
	CollisionComponent=SkeletalMeshComponent0
	Components.Add(SkeletalMeshComponent0)

	Begin Object Class=AudioComponent Name=FaceAudioComponent
	End Object
	FacialAudioComp=FaceAudioComponent
	Components.Add(FaceAudioComponent)

	bNoDelete=True
	bCollideActors=True
	bProjTarget=True
	bEdShouldSnap=True
}
