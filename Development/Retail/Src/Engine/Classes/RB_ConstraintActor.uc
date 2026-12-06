class RB_ConstraintActor extends Actor
	abstract
	native
	placeable
	hidecategories(Navigation);

var() Actor ConstraintActor1;
var() Actor ConstraintActor2;
var() noclear export editinline RB_ConstraintSetup ConstraintSetup;
var() noclear export editinline RB_ConstraintInstance ConstraintInstance;
var() const bool bDisableCollision;
var() bool bUpdateActor1RefFrame;
var() bool bUpdateActor2RefFrame;
var(Pulley) Actor PulleyPivotActor1;
var(Pulley) Actor PulleyPivotActor2;

native final function SetDisableCollision(bool NewDisableCollision);

native final function InitConstraint(Actor Actor1, Actor Actor2, optional name Actor1Bone, optional name Actor2Bone, optional float BreakThreshold);

native final function TermConstraint();

simulated function OnDestroy(SeqAct_Destroy Action)
{
	TermConstraint();
}

defaultproperties
{
	begin object name="MyConstraintInstance" class=Engine.RB_ConstraintInstance
	end object
	ConstraintInstance=MyConstraintInstance
	bUpdateActor1RefFrame=true
	bUpdateActor2RefFrame=true
	bHidden=true
	bNoDelete=true
	bEdShouldSnap=true
	begin object name="Sprite" class=Engine.SpriteComponent
		HiddenGame=true
		AlwaysLoadOnClient=false
		AlwaysLoadOnServer=false
	end object
	Components(0)=Sprite
	begin object name="MyConDrawComponent" class=Engine.RB_ConstraintDrawComponent
	end object
	Components(1)=MyConDrawComponent
	Physics=PHYS_RigidBody
	TickGroup=TG_PostAsyncWork
	DrawScale=0.5000000
	SupportedEvents(0)=Class'Engine.SeqEvent_Touch'
	SupportedEvents(1)=Class'Engine.SeqEvent_Destroyed'
	SupportedEvents(2)=Class'Engine.SeqEvent_TakeDamage'
	SupportedEvents(3)=Class'Engine.SeqEvent_ConstraintBroken'
}
