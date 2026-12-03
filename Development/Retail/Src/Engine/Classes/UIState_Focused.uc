class UIState_Focused extends UIState
	native(UserInterface)
	editinlinenew
	hidedropdown;

event bool ActivateState(UIScreenObject Target, int PlayerIndex)
{
	local bool bResult;

	bResult = Super.ActivateState(Target, PlayerIndex);
	if (Target != None)
	{
		bResult = Target.HasActiveStateOfClass(class'UIState_Enabled', PlayerIndex);
	}
	return bResult;
}

defaultproperties
{
	StackPriority=10
}
