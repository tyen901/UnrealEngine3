class SeqEvent_RigidBodyCollision extends SequenceEvent
	native(Sequence)
	notplaceable
	hidecategories(Object);

var() float MinCollisionVelocity;

cpptext
{
	void CheckRBCollisionActivate(const FRigidBodyCollisionInfo& OriginatorInfo, const FRigidBodyCollisionInfo& InstigatorInfo, const TArray<FRigidBodyContactInfo>& ContactInfos, FLOAT ImpactVelocity);
}

defaultproperties
{
	bPlayerOnly=False
	VariableLinks(0)=(ExpectedType=class'SeqVar_Object',LinkedVariables=(),LinkDesc="Instigator",LinkVar=None,PropertyName=None,bWriteable=True,bHidden=False,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=None)
	VariableLinks(1)=(ExpectedType=class'SeqVar_Float',LinkedVariables=(),LinkDesc="ImpactVelocity",LinkVar=None,PropertyName=None,bWriteable=True,bHidden=False,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=None)
	VariableLinks(2)=(ExpectedType=class'SeqVar_Vector',LinkedVariables=(),LinkDesc="ImpactLocation",LinkVar=None,PropertyName=None,bWriteable=True,bHidden=False,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=None)
	ObjName="Rigid Body Collision"
	ObjCategory="Physics"
}
