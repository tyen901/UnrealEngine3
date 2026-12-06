class SeqAct_Interp extends SeqAct_Latent
	native
	hidecategories(Object);

struct native export SavedTransform
{
	var Vector Location;
	var Rotator Rotation;

	structdefaultproperties
	{
		Location=(X=0.0000000,Y=0.0000000,Z=0.0000000)
		Rotation=(Pitch=0,Yaw=0,Roll=0)
	}
};

var private noimport editoronly native const transient map{VOID,VOID} SavedActorTransforms;
var() float PlayRate;
var float Position;
var() float ForceStartPosition;
var bool bIsPlaying;
var bool bPaused;
var transient bool bIsBeingEdited;
var() bool bLooping;
var() bool bRewindOnPlay;
var() bool bNoResetOnRewind;
var() bool bRewindIfAlreadyPlaying;
var bool bReversePlayback;
var() bool bInterpForPathBuilding;
var() bool bForceStartPos;
var() bool bClientSideOnly;
var() bool bSkipUpdateIfNotVisible;
var() bool bIsSkippable;
var() array<CoverLink> LinkedCover;
var export InterpData InterpData;
var array<InterpGroupInst> GroupInst;
var const Class<MatineeActor> ReplicatedActorClass;
var const MatineeActor ReplicatedActor;

native final function SetPosition(float NewPosition, optional bool bJump);

native final function Stop();

native final function AddPlayerToDirectorTracks(PlayerController PC);

function Reset()
{
	SetPosition(0.0000000, false);
	if(bActive)
	{
		InputLinks[2].bHasImpulse = true;
	}
}

defaultproperties
{
	PlayRate=1.0000000
	ReplicatedActorClass=Class'Engine.MatineeActor'
	InputLinks(0)=(LinkDesc="Play",bHasImpulse=false,bDisabled=false,bDisabledPIE=false,LinkedOp=none,DrawY=0,bHidden=false,ActivateDelay=0.0000000)
	InputLinks(1)=(LinkDesc="Reverse",bHasImpulse=false,bDisabled=false,bDisabledPIE=false,LinkedOp=none,DrawY=0,bHidden=false,ActivateDelay=0.0000000)
	InputLinks(2)=(LinkDesc="Stop",bHasImpulse=false,bDisabled=false,bDisabledPIE=false,LinkedOp=none,DrawY=0,bHidden=false,ActivateDelay=0.0000000)
	InputLinks(3)=(LinkDesc="Pause",bHasImpulse=false,bDisabled=false,bDisabledPIE=false,LinkedOp=none,DrawY=0,bHidden=false,ActivateDelay=0.0000000)
	InputLinks(4)=(LinkDesc="Change Dir",bHasImpulse=false,bDisabled=false,bDisabledPIE=false,LinkedOp=none,DrawY=0,bHidden=false,ActivateDelay=0.0000000)
	OutputLinks(0)=(Links=none,LinkDesc="Completed",bHasImpulse=false,bDisabled=false,bDisabledPIE=false,LinkedOp=none,ActivateDelay=0.0000000,DrawY=0,bHidden=false)
	OutputLinks(1)=(Links=none,LinkDesc="Aborted",bHasImpulse=false,bDisabled=false,bDisabledPIE=false,LinkedOp=none,ActivateDelay=0.0000000,DrawY=0,bHidden=false)
	VariableLinks(0)=(ExpectedType=Class'Engine.InterpData',LinkedVariables=none,LinkDesc="Data",LinkVar="None",PropertyName="None",bWriteable=false,bHidden=false,MinVars=1,MaxVars=1,DrawX=0,CachedProperty=none)
	ObjName="Matinee"
}
