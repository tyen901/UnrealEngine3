interface UIEventContainer
	native(UserInterface);

native function GetUIEvents(out array<UIEvent> out_Events, optional class<UIEvent> LimitClass);
native function bool AddSequenceObject(SequenceObject NewObj, optional bool bRecurse);
native function RemoveSequenceObject(SequenceObject ObjectToRemove);
native function RemoveSequenceObjects(array<SequenceObject> ObjectsToRemove);
