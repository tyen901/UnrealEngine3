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
	bShouldRegisterEvent=false
	bPropagateEvent=false
	ObjName="Handle Input"
}
