class UIState extends UIRoot
	native(UserInterface)
	abstract
	editinlinenew
	implements(UIEventContainer);

var export editinline noimport UIStateSequence StateSequence;
var array<InputKeyAction> StateInputActions, DisabledInputActions;
var() name MouseCursorName;
var transient byte PlayerIndexMask;
var transient const byte StackPriority;

event bool IsWidgetClassSupported(class<UIScreenObject> WidgetClass)
{
	return WidgetClass != None;
}

native function bool IsActiveForPlayer(int PlayerIndex);

event bool ActivateState(UIScreenObject Target, int PlayerIndex)
{
	return true;
}

event bool DeactivateState(UIScreenObject Target, int PlayerIndex)
{
	return true;
}

event OnActivate(UIScreenObject Target, int PlayerIndex, bool bPushedState);
event OnDeactivate(UIScreenObject Target, int PlayerIndex, bool bPoppedState);

event bool IsStateAllowed(UIScreenObject Target, UIState NewState, int PlayerIndex)
{
	return true;
}

native function GetUIEvents(out array<UIEvent> out_Events, optional class<UIEvent> LimitClass);
native function bool AddSequenceObject(SequenceObject NewObj, optional bool bRecurse);
native function RemoveSequenceObject(SequenceObject ObjectToRemove);
native function RemoveSequenceObjects(const out array<SequenceObject> ObjectsToRemove);

defaultproperties
{
	MouseCursorName=Arrow
}
