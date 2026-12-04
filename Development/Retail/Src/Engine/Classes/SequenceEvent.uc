class SequenceEvent extends SequenceOp
	native(Sequence)
	abstract
	hidecategories(Object);

struct native QueuedActivationInfo
{
	var Actor InOriginator;
	var Actor InInstigator;
	var array<int> ActivateIndices;
	var bool bPushTop;
};

var Actor Originator;
var transient Actor Instigator;
var transient float ActivationTime;
var transient int TriggerCount;
var() int MaxTriggerCount;
var() float ReTriggerDelay;
var() bool bEnabled;
var() bool bPlayerOnly;
var transient bool bRegistered;
var() const bool bClientSideOnly;
var() byte Priority;
var int MaxWidth;
var array<QueuedActivationInfo> QueuedActivations;

event RegisterEvent();

native final function bool CheckActivate(
	Actor InOriginator,
	Actor InInstigator,
	optional bool bTest,
	const optional out array<int> ActivateIndices,
	optional bool bPushTop
);

function Reset()
{
	ActivationTime = 0.0;
	TriggerCount = 0;
	Instigator = None;
}

event Toggled();

defaultproperties
{
	MaxTriggerCount=1
	bEnabled=True
	bPlayerOnly=True
	InputLinks.Empty
	VariableLinks(0)=(ExpectedType=class'SeqVar_Object',LinkedVariables=(),LinkDesc="Instigator",LinkVar=None,PropertyName=None,bWriteable=True,bHidden=False,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=None)
	ObjColor=(B=0,G=0,R=255,A=255)
}
