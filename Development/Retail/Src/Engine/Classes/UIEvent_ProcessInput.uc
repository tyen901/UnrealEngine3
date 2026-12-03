class UIEvent_ProcessInput extends UIEvent
	native(UserInterface)
	transient
	placeable
	hidecategories(Object);

var native transient MultiMap_Mirror ActionMap{TMultiMap<FName,FInputKeyAction>};

event bool IsValidUISequenceObject(optional UIScreenObject TargetObject)
{
	return false;
}

defaultproperties
{
	Description="Executes actions in response to an input event, such as a keypress or mouse movement"
	bShouldRegisterEvent=false
	bPropagateEvent=false
	ObjName="Handle Input"
}
