class UIState_Disabled extends UIState
	native(UserInterface);

event bool ActivateState(UIScreenObject Target, int PlayerIndex)
{
	local bool bResult;
	local int EnabledIndex, I;

	bResult = Super.ActivateState(Target, PlayerIndex);
	if (Target != None && bResult && Target.HasActiveStateOfClass(class'UIState_Enabled', PlayerIndex, EnabledIndex))
	{
		for (I = Target.StateStack.Length - 1; I > EnabledIndex; --I)
		{
			if (!Target.DeactivateState(Target.StateStack[I], PlayerIndex))
			{
				break;
			}
		}
	}
	return bResult;
}

event bool IsStateAllowed(UIScreenObject Target, UIState NewState, int PlayerIndex)
{
	if (Super.IsStateAllowed(Target, NewState, PlayerIndex))
	{
		return NewState.Class == class'UIState_Enabled';
	}
	return false;
}

defaultproperties
{
	StackPriority=5
}
