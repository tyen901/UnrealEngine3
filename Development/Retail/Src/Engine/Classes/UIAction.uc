class UIAction extends SequenceAction
	native
	abstract;

var transient noimport int GamepadID;
var() bool bAutoTargetOwner;

native final function UIScreenObject GetOwner();

native final function UIScene GetOwnerScene();

event bool IsValidLevelSequenceObject()
{
	return false;
}

event bool IsValidUISequenceObject(optional UIScreenObject TargetObject)
{
	return true;
}

defaultproperties
{
	GamepadID=-1
	VariableLinks(0)=(ExpectedType=class'SeqVar_Object',LinkedVariables=(),LinkDesc="Target",LinkVar=None,PropertyName=Targets,bWriteable=False,bHidden=False,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=None)
	VariableLinks(1)=(ExpectedType=class'SeqVar_Int',LinkedVariables=(),LinkDesc="Player Index",LinkVar=None,PropertyName=None,bWriteable=True,bHidden=True,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=None)
	VariableLinks(2)=(ExpectedType=class'SeqVar_Int',LinkedVariables=(),LinkDesc="Gamepad Id",LinkVar=None,PropertyName=GamepadID,bWriteable=True,bHidden=True,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=None)
	ObjClassVersion=4
	ObjCategory="UI"
}
