class UIAction_CreateOnlineGame extends UIAction
	native;

var() name DataStoreName;
var() string MapName;

defaultproperties
{
	bAutoTargetOwner=True
	bAutoActivateOutputLinks=False
	OutputLinks(0)=(Links=(),LinkDesc="Failure",bHasImpulse=False,bDisabled=False,bDisabledPIE=False,LinkedOp=None,ActivateDelay=0,DrawY=0,bHidden=False)
	OutputLinks(1)=(Links=(),LinkDesc="Success",bHasImpulse=False,bDisabled=False,bDisabledPIE=False,LinkedOp=None,ActivateDelay=0,DrawY=0,bHidden=False)
	VariableLinks(0)=(ExpectedType=class'SeqVar_Object',LinkedVariables=(),LinkDesc="Target",LinkVar=None,PropertyName=Targets,bWriteable=False,bHidden=False,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=None)
	VariableLinks(1)=(ExpectedType=class'SeqVar_Int',LinkedVariables=(),LinkDesc="Player Index",LinkVar=None,PropertyName=None,bWriteable=True,bHidden=True,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=None)
	VariableLinks(2)=(ExpectedType=class'SeqVar_Int',LinkedVariables=(),LinkDesc="Gamepad Id",LinkVar=None,PropertyName=GamepadID,bWriteable=True,bHidden=True,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=None)
	VariableLinks(3)=(ExpectedType=class'SeqVar_String',LinkedVariables=(),LinkDesc="Map Name",LinkVar=None,PropertyName=MapName,bWriteable=False,bHidden=False,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=None)
	ObjName="Create Online Game"
	ObjCategory="Online"
}
