class DynamicSMActor extends Actor
	abstract
	native
	notplaceable
	hidecategories(Navigation);

var() const export editconst editinline StaticMeshComponent StaticMeshComponent;
var() const export editconst editinline LightEnvironmentComponent LightEnvironment;
var repnotify StaticMesh ReplicatedMesh;
var repnotify MaterialInterface ReplicatedMaterial;
var repnotify Vector ReplicatedMeshTranslation;
var repnotify Rotator ReplicatedMeshRotation;
var repnotify Vector ReplicatedMeshScale3D;
var() bool bPawnCanBaseOn;
var() bool bSafeBaseIfAsleep;

replication
{
	if (bNetDirty)
		ReplicatedMesh, ReplicatedMaterial, ReplicatedMeshTranslation, ReplicatedMeshRotation, ReplicatedMeshScale3D;
}

event PostBeginPlay()
{
	Super.PostBeginPlay();
	ReplicatedMesh = StaticMeshComponent.StaticMesh;
}

simulated event ReplicatedEvent(name VarName)
{
	if (VarName == 'ReplicatedMesh')
	{
		StaticMeshComponent.SetStaticMesh(ReplicatedMesh);
	}
	else if (VarName == 'ReplicatedMaterial')
	{
		StaticMeshComponent.SetMaterial(0, ReplicatedMaterial);
	}
	else if (VarName == 'ReplicatedMeshTranslation')
	{
		StaticMeshComponent.SetTranslation(ReplicatedMeshTranslation);
	}
	else if (VarName == 'ReplicatedMeshRotation')
	{
		StaticMeshComponent.SetRotation(ReplicatedMeshRotation);
	}
	else if (VarName == 'ReplicatedMeshScale3D')
	{
		StaticMeshComponent.SetScale3D(ReplicatedMeshScale3D);
	}
	else
	{
		Super.ReplicatedEvent(VarName);
	}
}

function OnSetStaticMesh(SeqAct_SetStaticMesh Action)
{
	if ((Action.NewStaticMesh != None) && (Action.NewStaticMesh != StaticMeshComponent.StaticMesh))
	{
		StaticMeshComponent.SetStaticMesh(Action.NewStaticMesh);
		ReplicatedMesh = Action.NewStaticMesh;
		ForceNetRelevant();
	}
}

function OnSetMaterial(SeqAct_SetMaterial Action)
{
	StaticMeshComponent.SetMaterial(Action.MaterialIndex, Action.NewMaterial);
	if (Action.MaterialIndex == 0)
	{
		ReplicatedMaterial = Action.NewMaterial;
		ForceNetRelevant();
	}
}

function SetStaticMesh(
	StaticMesh NewMesh,
	optional Vector NewTranslation,
	optional Rotator NewRotation,
	optional Vector NewScale3D
)
{
	StaticMeshComponent.SetStaticMesh(NewMesh);
	StaticMeshComponent.SetTranslation(NewTranslation);
	StaticMeshComponent.SetRotation(NewRotation);
	if (!IsZero(NewScale3D))
	{
		StaticMeshComponent.SetScale3D(NewScale3D);
		ReplicatedMeshScale3D = NewScale3D;
	}
	ReplicatedMesh = NewMesh;
	ReplicatedMeshTranslation = NewTranslation;
	ReplicatedMeshRotation = NewRotation;
	ForceNetRelevant();
}

simulated function bool CanBasePawn(Pawn P)
{
	if (bPawnCanBaseOn || ((bSafeBaseIfAsleep && (StaticMeshComponent != None)) && (!StaticMeshComponent.RigidBodyIsAwake())))
	{
		return true;
	}
	return false;
}

event Attach(Actor Other)
{
	local Pawn P;

	Super.Attach(Other);
	if (bSafeBaseIfAsleep)
	{
		P = Pawn(Other);
		if (P != None)
		{
			SetPhysics(PHYS_None);
		}
	}
}

event Detach(Actor Other)
{
	local int Idx;
	local Pawn P;
	local Pawn Test;
	local bool bResetPhysics;

	Super.Detach(Other);
	P = Pawn(Other);
	if (P != None)
	{
		bResetPhysics = true;
		Idx = 0;
		while (Idx < Attached.Length)
		{
			Test = Pawn(Attached[Idx]);
			if ((Test != None) && (Test != P))
			{
				bResetPhysics = false;
				break;
			}
			Idx++;
		}
		if (bResetPhysics)
		{
			SetPhysics(PHYS_RigidBody);
		}
	}
}

defaultproperties
{
	Begin Object Class=DynamicLightEnvironmentComponent Name=MyLightEnvironment
		bEnabled=False
	End Object

	Begin Object Class=StaticMeshComponent Name=StaticMeshComponent0
		LightEnvironment=MyLightEnvironment
		BlockRigidBody=False
	End Object

	StaticMeshComponent=StaticMeshComponent0
	LightEnvironment=MyLightEnvironment
	bPawnCanBaseOn=True
	bGameRelevant=True
	bEdShouldSnap=True
	bPathColliding=True
	Components(0)=MyLightEnvironment
	Components(1)=StaticMeshComponent0
	RemoteRole=ROLE_SimulatedProxy
	CollisionComponent=StaticMeshComponent0
}
