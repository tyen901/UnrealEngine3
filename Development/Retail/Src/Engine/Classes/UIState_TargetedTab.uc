class UIState_TargetedTab extends UIState
	native(UserInterface)
	editinlinenew;

public event bool IsWidgetClassSupported(class<UIScreenObject> WidgetClass)
{
	return ClassIsChildOf(WidgetClass, class'UITabButton');
}

defaultproperties
{
	StackPriority=11
}
