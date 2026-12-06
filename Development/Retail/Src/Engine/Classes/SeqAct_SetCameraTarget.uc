class SeqAct_SetCameraTarget extends SequenceAction
	native
	hidecategories(Object)
	dependson(Camera);

var transient Actor CameraTarget;
var() const Camera.ViewTargetTransitionParams TransitionParams;

defaultproperties
{
	TransitionParams=(BlendTime=0.0000000,BlendFunction=VTBlend_Cubic,BlendExp=2.0000000)
	VariableLinks(0)=(ExpectedType=Class'Engine.SeqVar_Object',LinkedVariables=(),LinkDesc="Target",LinkVar="None",PropertyName="Targets",bWriteable=false,bHidden=false,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=none)
	VariableLinks(1)=(ExpectedType=Class'Engine.SeqVar_Object',LinkedVariables=(),LinkDesc="Cam Target",LinkVar="None",PropertyName="None",bWriteable=false,bHidden=false,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=none)
	ObjClassVersion=2
	ObjName="Set Camera Target"
	ObjCategory="Camera"
}
