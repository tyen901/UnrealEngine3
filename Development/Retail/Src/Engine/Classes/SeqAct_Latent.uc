class SeqAct_Latent extends SequenceAction
	native(Sequence)
	abstract
	hidecategories(Object);

var array<Actor> LatentActors;
var bool bAborted;

native function AbortFor(Actor latentActor);

event bool Update(float DeltaTime);

cpptext
{
	virtual void PreActorHandle(AActor* Actor);
	virtual UBOOL UpdateOp(FLOAT DeltaTime);
	virtual void Activated();
	virtual void DeActivated();
}

defaultproperties
{
	bLatentExecution=True
	OutputLinks(0)=(Links=(),LinkDesc="Finished",bHasImpulse=False,bDisabled=False,bDisabledPIE=False,LinkedOp=None,ActivateDelay=0,DrawY=0,bHidden=False)
	OutputLinks(1)=(Links=(),LinkDesc="Aborted",bHasImpulse=False,bDisabled=False,bDisabledPIE=False,LinkedOp=None,ActivateDelay=0,DrawY=0,bHidden=False)
	ObjName="Undefined Latent"
	ObjColor=(B=0,G=128,R=128,A=255)
}
