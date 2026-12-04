class UIEvent_SceneActivated extends UIEvent_Scene
	placeable
	localized
	hidecategories(Object);

var bool bInitialActivation;

event Deactivated()
{
	local int I;
	local UIScene OwnerScene;

	Super.Deactivated();
	OwnerScene = GetOwnerScene();
	if (OwnerScene == None || !OwnerScene.IsSceneActive())
	{
		for (I = 0; I < OutputLinks.Length; ++I)
		{
			OutputLinks[I].bHasImpulse = false;
		}
		if (OwnerScene == None)
		{
			ScriptLog("Disabling" @ Class.Name @ PathName(self) @ "because containing scene is None");
		}
		else
		{
			ScriptLog("Disabling" @ Class.Name @ PathName(self) @ "because containing scene" @ OwnerScene.SceneTag @ "is no longer active");
		}
	}
}

defaultproperties
{
	VariableLinks(0)=(ExpectedType=class'SeqVar_Object',LinkDesc="Activator",bWriteable=true,MinVars=1,MaxVars=255)
	VariableLinks(1)=(ExpectedType=class'SeqVar_Int',LinkDesc="Player Index",bWriteable=true,bHidden=true,MinVars=1,MaxVars=255)
	VariableLinks(2)=(ExpectedType=class'SeqVar_Int',LinkDesc="Gamepad Id",bWriteable=true,bHidden=true,MinVars=1,MaxVars=255)
	VariableLinks(3)=(ExpectedType=class'SeqVar_Bool',LinkDesc="Initial Activation",PropertyName=bInitialActivation,bWriteable=true,bHidden=true,MinVars=1,MaxVars=255)
	ObjClassVersion=3
	ObjPosX=48
	ObjPosY=216
	ObjName="Scene Opened"
}
