class SeqAct_HealDamage extends SequenceAction
	hidecategories(Object);

var() Class<DamageType> DamageType;
var() int HealAmount;
var Actor Instigator;

defaultproperties
{
	VariableLinks(0)=(ExpectedType=Class'Engine.SeqVar_Object',LinkedVariables=(),LinkDesc="Target",LinkVar="None",PropertyName="Targets",bWriteable=false,bHidden=false,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=none)
	VariableLinks(1)=(ExpectedType=Class'Engine.SeqVar_Int',LinkedVariables=(),LinkDesc="Amount",LinkVar="None",PropertyName="HealAmount",bWriteable=false,bHidden=false,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=none)
	VariableLinks(2)=(ExpectedType=Class'Engine.SeqVar_Object',LinkedVariables=(),LinkDesc="Instigator",LinkVar="None",PropertyName="Instigator",bWriteable=false,bHidden=false,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=none)
	ObjName="Heal Damage"
	ObjCategory="Actor"
}
