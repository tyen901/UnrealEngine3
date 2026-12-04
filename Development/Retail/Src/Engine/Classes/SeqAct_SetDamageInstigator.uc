class SeqAct_SetDamageInstigator extends SequenceAction
	notplaceable
	hidecategories(Object);

var Actor DamageInstigator;

defaultproperties
{
	VariableLinks(0)=(ExpectedType=class'SeqVar_Object',LinkedVariables=(),LinkDesc="Target",LinkVar=None,PropertyName=Targets,bWriteable=False,bHidden=False,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=None)
	VariableLinks(1)=(ExpectedType=class'SeqVar_Object',LinkedVariables=(),LinkDesc="Damage Instigator",LinkVar=None,PropertyName=DamageInstigator,bWriteable=False,bHidden=False,MinVars=1,MaxVars=1,DrawX=0,CachedProperty=None)
	ObjName="Set Damage Instigator"
	ObjCategory="Actor"
}
