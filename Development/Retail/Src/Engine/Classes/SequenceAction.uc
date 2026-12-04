class SequenceAction extends SequenceOp
	native(Sequence)
	abstract
	hidecategories(Object);

var name HandlerName;
var bool bCallHandler;
var() array<Object> Targets;

cpptext
{
	virtual void Activated();
	virtual void PreActorHandle(AActor* Actor) {}
}

defaultproperties
{
	bCallHandler=True
	VariableLinks(0)=(ExpectedType=class'SeqVar_Object',LinkedVariables=(),LinkDesc="Target",LinkVar=None,PropertyName=Targets,bWriteable=False,bHidden=False,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=None)
	ObjName="Unknown Action"
	ObjColor=(B=255,G=0,R=255,A=255)
}
