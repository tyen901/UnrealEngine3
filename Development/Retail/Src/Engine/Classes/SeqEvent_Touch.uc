class SeqEvent_Touch extends SequenceEvent
	native(Sequence);

var(TouchTypes) array<class<Actor> > ClassProximityTypes;
var(TouchTypes) array<class<Actor> > IgnoredClassProximityTypes;
var() bool bForceOverlapping;
var() bool bUseInstigator;
var() bool bAllowDeadPawns;
var array<Actor> TouchedList;

cpptext
{
	virtual UBOOL CheckTouchActivate(AActor* InOriginator, AActor* InInstigator, UBOOL bTest = FALSE);
	virtual UBOOL CheckUnTouchActivate(AActor* InOriginator, AActor* InInstigator, UBOOL bTest = FALSE);

protected:
	virtual UBOOL CheckActivate(AActor* InOriginator, AActor* InInstigator, UBOOL bTest = FALSE,
		TArray<INT>* ActivateIndices = NULL, UBOOL bPushTop = FALSE) override;
}

native noexport final function bool CheckTouchActivate(Actor InOriginator, Actor InInstigator, optional bool bTest);
native noexport final function bool CheckUnTouchActivate(Actor InOriginator, Actor InInstigator, optional bool bTest);

event Toggled()
{
	local int Idx;

	if (bEnabled)
	{
		if (Originator != None)
		{
			for (Idx = 0; Idx < Originator.Touching.Length; Idx++)
			{
				CheckTouchActivate(Originator, Originator.Touching[Idx]);
			}
		}
	}
	else
	{
		TouchedList.Length = 0;
	}
}

function NotifyTouchingPawnDied(Pawn P)
{
	if (!bAllowDeadPawns)
	{
		CheckUnTouchActivate(Originator, P);
	}
}

defaultproperties
{
	ObjName="Touch"
	ObjCategory="Physics"
	ClassProximityTypes(0)=class'Pawn'
	bForceOverlapping=True
	ReTriggerDelay=0.1
	OutputLinks(0)=(LinkDesc="Touched")
	OutputLinks(1)=(LinkDesc="UnTouched")
}
