class SeqAct_SetParticleSysParam extends SequenceAction
	dependson(ParticleSystemComponent)
	hidecategories(Object);

var() export editinline array<export editinline ParticleSystemComponent.ParticleSysParam> InstanceParameters;
var() bool bOverrideScalar;
var() float ScalarValue;

defaultproperties
{
	bOverrideScalar=true
	VariableLinks(0)=(ExpectedType=Class'Engine.SeqVar_Object',LinkedVariables=(),LinkDesc="Target",LinkVar="None",PropertyName="Targets",bWriteable=false,bHidden=false,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=none)
	VariableLinks(1)=(ExpectedType=Class'Engine.SeqVar_Float',LinkedVariables=(),LinkDesc="Scalar Value",LinkVar="None",PropertyName="ScalarValue",bWriteable=false,bHidden=false,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=none)
	ObjName="Set Particle Param"
	ObjCategory="Particles"
}
