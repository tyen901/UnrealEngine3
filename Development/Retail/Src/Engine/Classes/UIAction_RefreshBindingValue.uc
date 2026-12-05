class UIAction_RefreshBindingValue extends UIAction_DataStore
	native;

event bool IsValidUISequenceObject(optional UIScreenObject TargetObject)
{
	if (!Super.IsValidUISequenceObject(TargetObject))
	{
		return false;
	}
	if (TargetObject != None)
	{
		return UIDataStoreSubscriber(TargetObject) != None;
	}
	return true;
}

defaultproperties
{
	ObjName="Refresh Value"
}
