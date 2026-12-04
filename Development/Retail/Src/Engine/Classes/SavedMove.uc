class SavedMove extends Object
	native;

var SavedMove NextMove;
var float TimeStamp;
var float Delta;
var bool bRun;
var bool bDuck;
var bool bPressedJump;
var bool bDoubleJump;
var bool bPreciseDestination;
var bool bForceRMVelocity;
var EDoubleClickDir DoubleClickMove;
var EPhysics SavedPhysics;
var vector StartLocation;
var vector StartRelativeLocation;
var vector StartVelocity;
var vector StartFloor;
var vector SavedLocation;
var vector SavedVelocity;
var vector SavedRelativeLocation;
var vector RMVelocity;
var vector Acceleration;
var rotator Rotation;
var Actor StartBase;
var Actor EndBase;
var float CustomTimeDilation;
var float AccelDotThreshold;

function Clear()
{
	TimeStamp = 0;
	Delta = 0;
	DoubleClickMove = DCLICK_None;
	Acceleration = vect(0,0,0);
	StartVelocity = vect(0,0,0);
	bRun = false;
	bDuck = false;
	bPressedJump = false;
	bDoubleJump = false;
	bPreciseDestination = false;
	bForceRMVelocity = false;
	CustomTimeDilation = 1.0;
}

function PostUpdate(PlayerController P)
{
	bDoubleJump = P.bDoubleJump || bDoubleJump;
	if (P.Pawn != None)
	{
		RMVelocity = P.Pawn.RMVelocity;
		SavedLocation = P.Pawn.Location;
		SavedVelocity = P.Pawn.Velocity;
		EndBase = P.Pawn.Base;
		if (EndBase != None && !EndBase.bWorldGeometry)
			SavedRelativeLocation = P.Pawn.Location - EndBase.Location;
	}
	Rotation = P.Rotation;
}

function bool IsImportantMove(vector CompareAccel)
{
	local vector AccelNorm;

	if (bPressedJump || bDoubleJump
		|| (DoubleClickMove != DCLICK_None && DoubleClickMove != DCLICK_Active && DoubleClickMove != DCLICK_Done))
	{
		return true;
	}

	AccelNorm = Normal(Acceleration);
	return CompareAccel != AccelNorm && (CompareAccel dot AccelNorm) < AccelDotThreshold;
}

function vector GetStartLocation()
{
	if (StartBase != None && !StartBase.bWorldGeometry)
		return StartBase.Location + StartRelativeLocation;

	return StartLocation;
}

function SetInitialPosition(Pawn P)
{
	SavedPhysics = P.Physics;
	StartLocation = P.Location;
	StartVelocity = P.Velocity;
	StartBase = P.Base;
	StartFloor = P.Floor;
	CustomTimeDilation = P.CustomTimeDilation;
	if (StartBase != None && !StartBase.bWorldGeometry)
		StartRelativeLocation = P.Location - StartBase.Location;
}

function bool CanCombineWith(SavedMove NewMove, Pawn InPawn, float MaxDelta)
{
	if (InPawn == None)
		return false;

	if (NewMove.Acceleration == vect(0,0,0))
	{
		return Acceleration == vect(0,0,0)
			&& StartVelocity == vect(0,0,0)
			&& NewMove.StartVelocity == vect(0,0,0)
			&& SavedPhysics == InPawn.Physics
			&& !bPressedJump && !NewMove.bPressedJump
			&& bRun == NewMove.bRun
			&& bDuck == NewMove.bDuck
			&& bPreciseDestination == NewMove.bPreciseDestination
			&& bDoubleJump == NewMove.bDoubleJump
			&& (DoubleClickMove == DCLICK_None || DoubleClickMove == DCLICK_Active)
			&& NewMove.DoubleClickMove == DoubleClickMove
			&& !bForceRMVelocity && !NewMove.bForceRMVelocity
			&& CustomTimeDilation == NewMove.CustomTimeDilation;
	}

	return InPawn != None
		&& NewMove.Delta + Delta < MaxDelta
		&& SavedPhysics == InPawn.Physics
		&& !bPressedJump && !NewMove.bPressedJump
		&& bRun == NewMove.bRun
		&& bDuck == NewMove.bDuck
		&& bDoubleJump == NewMove.bDoubleJump
		&& bPreciseDestination == NewMove.bPreciseDestination
		&& (DoubleClickMove == DCLICK_None || DoubleClickMove == DCLICK_Active)
		&& NewMove.DoubleClickMove == DoubleClickMove
		&& (Normal(Acceleration) dot Normal(NewMove.Acceleration)) > 0.99
		&& !bForceRMVelocity && !NewMove.bForceRMVelocity
		&& CustomTimeDilation == NewMove.CustomTimeDilation;
}

function SetMoveFor(PlayerController P, float DeltaTime, vector NewAccel, EDoubleClickDir InDoubleClick)
{
	Delta = DeltaTime;
	if (VSize(NewAccel) > 26214.0)
		NewAccel = 26214.0 * Normal(NewAccel);
	if (P.Pawn != None)
		SetInitialPosition(P.Pawn);

	Acceleration = NewAccel;
	DoubleClickMove = InDoubleClick;
	bRun = P.bRun > 0;
	bDuck = P.bDuck > 0;
	bPressedJump = P.bPressedJump;
	bDoubleJump = P.bDoubleJump;
	bPreciseDestination = P.bPreciseDestination;
	bForceRMVelocity = P.bPreciseDestination
		|| (P.Pawn != None && P.Pawn.Mesh != None
			&& (P.Pawn.Mesh.RootMotionMode == RMM_Accel || P.Pawn.Mesh.RootMotionMode == RMM_Velocity));
	TimeStamp = P.WorldInfo.TimeSeconds;
}

function byte CompressedFlags()
{
	local byte Result;

	Result = DoubleClickMove;
	if (bRun)
		Result += 8;
	if (bDuck)
		Result += 16;
	if (bPressedJump)
		Result += 32;
	if (bDoubleJump)
		Result += 64;
	if (bPreciseDestination)
		Result += 128;
	return Result;
}

static function EDoubleClickDir SetFlags(byte Flags, PlayerController PC)
{
	if ((Flags & 8) != 0)
		PC.bRun = 1;
	else
		PC.bRun = 0;

	if ((Flags & 16) != 0)
		PC.bDuck = 1;
	else
		PC.bDuck = 0;

	PC.bPreciseDestination = (Flags & 128) != 0;
	PC.bDoubleJump = (Flags & 64) != 0;
	PC.bPressedJump = (Flags & 32) != 0;
	switch (Flags & 7)
	{
	case 0: return DCLICK_None;
	case 1: return DCLICK_Left;
	case 2: return DCLICK_Right;
	case 3: return DCLICK_Forward;
	case 4: return DCLICK_Back;
	}
	return DCLICK_None;
}

defaultproperties
{
	AccelDotThreshold=0.9
}
