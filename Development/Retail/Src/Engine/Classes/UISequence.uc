class UISequence extends Sequence
	native(UserInterface)
	implements(UIEventContainer);

var const transient init noimport array<UIEvent> UIEvents;

native final function UIScreenObject GetOwner();
native final function GetUIEvents(out array<UIEvent> out_Events, optional class<UIEvent> LimitClass);
native final function bool AddSequenceObject(SequenceObject NewObj, optional bool bRecurse);
native final function RemoveSequenceObject(SequenceObject ObjectToRemove);
native final function RemoveSequenceObjects(const out array<SequenceObject> ObjectsToRemove);

defaultproperties
{
	ObjPosX=904
	ObjPosY=64
	ObjName="Widget Events"
}
