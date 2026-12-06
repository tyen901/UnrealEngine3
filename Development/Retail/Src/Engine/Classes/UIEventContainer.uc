interface UIEventContainer
	native(UserInterface);

native final function GetUIEvents(out array<UIEvent> out_Events, optional class<UIEvent> LimitClass);
native final function bool AddSequenceObject(SequenceObject NewObj, optional bool bRecurse);
native final function RemoveSequenceObject(SequenceObject ObjectToRemove);
native final function RemoveSequenceObjects(array<SequenceObject> ObjectsToRemove);
