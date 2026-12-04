class Sequence extends SequenceOp
	native(Sequence)
	hidecategories(Object);

struct native ActivateOp
{
	var SequenceOp ActivatorOp;
	var SequenceOp Op;
	var int InputIdx;
	var float RemainingDelay;
};

var const Pointer LogFile;
var const export array<SequenceObject> SequenceObjects;
var const array<SequenceOp> ActiveSequenceOps;
var const transient array<Sequence> NestedSequences;
var const array<SequenceEvent> UnregisteredEvents;
var const array<ActivateOp> DelayedActivatedOps;
var() bool bEnabled;
var int DefaultViewX;
var int DefaultViewY;
var float DefaultViewZoom;

native final function FindSeqObjectsByClass(
	class<SequenceObject> DesiredClass,
	bool bRecursive,
	out array<SequenceObject> OutputObjects
);

function Reset()
{
	local int I;
	local SequenceOp Op;

	I = 0;
	while (I < SequenceObjects.Length)
	{
		Op = SequenceOp(SequenceObjects[I]);
		if (Op != None)
		{
			Op.Reset();
		}
		I++;
	}
}

native final function SetEnabled(bool bInEnabled);

defaultproperties
{
	bEnabled=True
	DefaultViewZoom=1
	InputLinks.Empty
	OutputLinks.Empty
	ObjName="Sequence"
}
