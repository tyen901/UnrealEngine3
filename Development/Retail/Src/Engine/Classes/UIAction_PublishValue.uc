class UIAction_PublishValue extends UIAction_DataStore
	native;

event bool IsValidUISequenceObject(optional UIScreenObject TargetObject)
{
	if (!Super.IsValidUISequenceObject(TargetObject))
	{
		return false;
	}
	if (TargetObject != None)
	{
		return UIDataStorePublisher(TargetObject) != None;
	}
	return true;
}

defaultproperties
{
	ObjName="Save Value"
}
