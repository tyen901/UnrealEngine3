class UISequence extends Sequence
	native(UserInterface)
	implements(UIEventContainer);

var const transient init noimport array<UIEvent> UIEvents;

native function UIScreenObject GetOwner();
native function GetUIEvents(out array<UIEvent> out_Events, optional class<UIEvent> LimitClass);
native function bool AddSequenceObject(SequenceObject NewObj, optional bool bRecurse);
native function RemoveSequenceObject(SequenceObject ObjectToRemove);
native function RemoveSequenceObjects(const out array<SequenceObject> ObjectsToRemove);

defaultproperties
{
	ObjPosX=904
	ObjPosY=64
	ObjName="Widget Events"
}
