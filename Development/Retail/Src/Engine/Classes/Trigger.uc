class Trigger extends Actor
	placeable
	native;

struct CheckpointRecord
{
	var bool bCollideActors;
};

var() const export editconst editinline CylinderComponent CylinderComponent;
var bool bRecentlyTriggered;
var() float AITriggerDelay;

cpptext
{
#if WITH_EDITOR
	virtual void EditorApplyScale(const FVector& DeltaScale, const FMatrix& ScaleMatrix, const FVector* PivotLocation, UBOOL bAltDown, UBOOL bShiftDown, UBOOL bCtrlDown);
	virtual void CheckForErrors();
#endif
}

event Touch(Actor Other, PrimitiveComponent OtherComp, vector HitLocation, vector HitNormal)
{
	if (FindEventsOfClass(class'SeqEvent_Touch'))
	{
		bRecentlyTriggered = true;
		SetTimer(AITriggerDelay, false, 'UnTrigger');
	}
}

function UnTrigger()
{
	bRecentlyTriggered = false;
}

simulated function bool StopsProjectile(Projectile P)
{
	return bBlockActors;
}

function CreateCheckpointRecord(out CheckpointRecord Record)
{
	Record.bCollideActors = bCollideActors;
}

function ApplyCheckpointRecord(const out CheckpointRecord Record)
{
	SetCollision(Record.bCollideActors, bBlockActors, bIgnoreEncroachers);
}

defaultproperties
{
	Begin Object Class=SpriteComponent Name=Sprite
		Sprite=Texture2D'EngineResources.S_Trigger'
		AlwaysLoadOnClient=false
		AlwaysLoadOnServer=false
	End Object

	Begin Object Class=CylinderComponent Name=CollisionCylinder
		CollisionHeight=40
		CollisionRadius=40
		CollideActors=true
	End Object

	CylinderComponent=CollisionCylinder
	AITriggerDelay=2.0
	bHidden=true
	bNoDelete=true
	bCollideActors=true
	bProjTarget=true
	Components(0)=Sprite
	Components(1)=CollisionCylinder
	CollisionComponent=CollisionCylinder
	SupportedEvents(0)=class'SeqEvent_Touch'
	SupportedEvents(1)=class'SeqEvent_Destroyed'
	SupportedEvents(2)=class'SeqEvent_TakeDamage'
	SupportedEvents(3)=class'SeqEvent_Used'
}
