class SequenceOp extends SequenceObject
	native(Sequence)
	abstract
	hidecategories(Object);

struct native SeqOpInputLink
{
	var string LinkDesc;
	var bool bHasImpulse;
	var bool bDisabled;
	var bool bDisabledPIE;
	var SequenceOp LinkedOp;
	var int DrawY;
	var bool bHidden;
	var float ActivateDelay;

	structdefaultproperties
	{
		LinkDesc=""
	}
};

struct native SeqOpOutputInputLink
{
	var SequenceOp LinkedOp;
	var int InputLinkIdx;
};

struct native SeqOpOutputLink
{
	var array<SeqOpOutputInputLink> Links;
	var string LinkDesc;
	var bool bHasImpulse;
	var bool bDisabled;
	var bool bDisabledPIE;
	var SequenceOp LinkedOp;
	var float ActivateDelay;
	var int DrawY;
	var bool bHidden;

	structdefaultproperties
	{
		LinkDesc=""
	}
};

struct native SeqVarLink
{
	var class<SequenceVariable> ExpectedType;
	var array<SequenceVariable> LinkedVariables;
	var string LinkDesc;
	var name LinkVar;
	var name PropertyName;
	var bool bWriteable;
	var bool bHidden;
	var int MinVars;
	var int MaxVars;
	var int DrawX;
	var const transient Property CachedProperty;

	structdefaultproperties
	{
		ExpectedType=class'SequenceVariable'
		LinkDesc=""
		MinVars=1
		MaxVars=255
	}
};

struct native SeqEventLink
{
	var class<SequenceEvent> ExpectedType;
	var array<SequenceEvent> LinkedEvents;
	var string LinkDesc;
	var int DrawX;
	var bool bHidden;

	structdefaultproperties
	{
		ExpectedType=class'SequenceEvent'
		LinkDesc=""
	}
};

var bool bActive;
var const bool bLatentExecution;
var bool bAutoActivateOutputLinks;
var array<SeqOpInputLink> InputLinks;
var array<SeqOpOutputLink> OutputLinks;
var array<SeqVarLink> VariableLinks;
var array<SeqEventLink> EventLinks;
var transient noimport int PlayerIndex;
var transient int ActivateCount;
var const transient duplicatetransient int SearchTag;

native final function bool HasLinkedOps(optional bool bConsiderInputLinks);

native final function GetLinkedObjects(
	out array<SequenceObject> out_Objects,
	optional class<SequenceObject> ObjectType,
	optional bool bRecurse
);

native final function GetObjectVars(out array<Object> objVars, optional string inDesc);

native final function GetBoolVars(out array<byte> boolVars, optional string inDesc);

native final iterator function LinkedVariables(
	class<SequenceVariable> VarClass,
	out SequenceVariable OutVariable,
	optional string inDesc
);

event Activated();

event Deactivated();

event VersionUpdated(int OldVersion, int NewVersion);

native final function PopulateLinkedVariableValues();

native final function PublishLinkedVariableValues();

function Reset();

function Pawn GetPawn(Actor TheActor)
{
	local Pawn P;
	local Controller C;

	P = Pawn(TheActor);
	if (P != None)
	{
		return P;
	}
	else
	{
		C = Controller(TheActor);
		return (C != None) ? C.Pawn : None;
	}
}

function Controller GetController(Actor TheActor)
{
	local Pawn P;
	local Controller C;

	C = Controller(TheActor);
	if (C != None)
	{
		return C;
	}
	else
	{
		P = Pawn(TheActor);
		return (P != None) ? P.Controller : None;
	}
}

defaultproperties
{
	bAutoActivateOutputLinks=True
	InputLinks(0)=(LinkDesc="In",bHasImpulse=False,bDisabled=False,bDisabledPIE=False,LinkedOp=None,DrawY=0,bHidden=False,ActivateDelay=0)
	OutputLinks(0)=(Links=(),LinkDesc="Out",bHasImpulse=False,bDisabled=False,bDisabledPIE=False,LinkedOp=None,ActivateDelay=0,DrawY=0,bHidden=False)
	PlayerIndex=-1
}
