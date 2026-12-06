class PlayerInput extends Input
	within PlayerController
	native(UserInterface)
	config(Input)
	transient;

cpptext
{
	virtual void FlushPressedKeys();
	virtual UBOOL InputKey(INT ControllerId, FName Key, EInputEvent Event, FLOAT AmountDepressed = 1.f, UBOOL bGamepad = FALSE);
	virtual UBOOL InputAxis(INT ControllerId, FName Key, FLOAT Delta, FLOAT DeltaTime, UBOOL bGamepad = FALSE);
	virtual void UpdateAxisValue(FLOAT* Axis, FLOAT Delta);
}

var const bool bUsingGamepad;
var globalconfig bool bInvertMouse;
var globalconfig bool bInvertTurn;
var bool bWasForward, bWasBack, bWasLeft, bWasRight;
var bool bEdgeForward, bEdgeBack, bEdgeLeft, bEdgeRight;
var globalconfig bool bEnableMouseSmoothing;
var bool bEnableFOVScaling;
var const name LastAxisKeyName;
var float DoubleClickTimer;
var globalconfig float DoubleClickTime;
var globalconfig float MouseSensitivity;
var input float aBaseX, aBaseY, aBaseZ;
var input float aMouseX, aMouseY;
var input float aForward, aTurn, aStrafe, aUp, aLookUp;
var input float aPS3AccelX, aPS3AccelY, aPS3AccelZ, aPS3Gyro;
var transient float RawJoyUp, RawJoyRight, RawJoyLookRight, RawJoyLookUp;
var() config float MoveForwardSpeed, MoveStrafeSpeed, LookRightScale, LookUpScale;
var input byte bStrafe, bXAxis, bYAxis;
var float ZeroTime[2];
var float SmoothedMouse[2];
var int MouseSamples;
var float MouseSamplingTotal;

function float SmoothMouse(float aMouse, float DeltaTime, out byte SampleCount, int Index)
{
	local float MouseSamplingTime;

	if (DeltaTime < 0.25)
	{
		MouseSamplingTime = MouseSamplingTotal/MouseSamples;

		if ( aMouse == 0 )
		{
			ZeroTime[Index] += DeltaTime;
			if ( ZeroTime[Index] < MouseSamplingTime )
			{
				aMouse = SmoothedMouse[Index] * DeltaTime/MouseSamplingTime;
			}
			else
			{
				SmoothedMouse[Index] = 0;
			}
		}
		else
		{
			ZeroTime[Index] = 0;
			if ( SmoothedMouse[Index] != 0 )
			{
				if ( DeltaTime < MouseSamplingTime * (SampleCount + 1) )
				{
					aMouse = aMouse * DeltaTime/(MouseSamplingTime * SampleCount);
				}
				else
				{
					SampleCount = DeltaTime/MouseSamplingTime;
				}
			}
			SmoothedMouse[Index] = aMouse/SampleCount;
		}
	}
	else
	{
		ClearSmoothing();
	}
	SampleCount = 0;
	return aMouse;
}

exec function ClearSmoothing()
{
	local int i;

	for ( i=0; i<2; i++ )
	{
		ZeroTime[i] = 0;
		SmoothedMouse[i] = 0;
	}
    	MouseSamplingTotal = Default.MouseSamplingTotal;
	MouseSamples = Default.MouseSamples;
}

exec function SmartJump()
{
	Jump();
}

exec function Jump()
{
	if ( WorldInfo.Pauser == PlayerReplicationInfo )
		SetPause( False );
	else
		bPressedJump = true;
}

final function ProcessInputMatching(float DeltaTime)
{
	local float Value;
	local int I, MatchIdx;
	local bool bMatch;

	for (I = 0; I < InputRequests.Length; ++I)
	{
		if (InputRequests[I].MatchActor != None &&
			InputRequests[I].MatchIdx >= 0 &&
			InputRequests[I].MatchIdx < InputRequests[I].Inputs.Length)
		{
			MatchIdx = InputRequests[I].MatchIdx;
			if (MatchIdx != 0 &&
				WorldInfo.TimeSeconds - InputRequests[I].LastMatchTime >= InputRequests[I].Inputs[MatchIdx].TimeDelta)
			{
				InputRequests[I].LastMatchTime = 0.0;
				InputRequests[I].MatchIdx = 0;
				if (InputRequests[I].FailedFuncName != 'None')
				{
					InputRequests[I].MatchActor.SetTimer(0.01, false, InputRequests[I].FailedFuncName);
				}
			}
			else
			{
				Value = 0.0;
				switch (InputRequests[I].Inputs[MatchIdx].Type)
				{
				case IT_XAxis:
					Value = aStrafe;
					break;
				case IT_YAxis:
					Value = aBaseY;
					break;
				default:
					break;
				}
				switch (InputRequests[I].Inputs[MatchIdx].Action)
				{
				case IMA_GreaterThan:
					bMatch = Value >= InputRequests[I].Inputs[MatchIdx].Value;
					break;
				case IMA_LessThan:
					bMatch = Value <= InputRequests[I].Inputs[MatchIdx].Value;
					break;
				default:
					break;
				}
				if (bMatch)
				{
					InputRequests[I].LastMatchTime = WorldInfo.TimeSeconds;
					++InputRequests[I].MatchIdx;
					if (InputRequests[I].MatchIdx >= InputRequests[I].Inputs.Length)
					{
						if (InputRequests[I].MatchFuncName != 'None')
						{
							InputRequests[I].MatchActor.SetTimer(0.01, false, InputRequests[I].MatchFuncName);
						}
						InputRequests[I].LastMatchTime = 0.0;
						InputRequests[I].MatchIdx = 0;
					}
				}
			}
		}
	}
}

function Actor.EDoubleClickDir CheckForDoubleClickMove(float DeltaTime)
{
	local Actor.EDoubleClickDir DoubleClickMove, OldDoubleClick;

	if ( DoubleClickDir == DCLICK_Active )
		DoubleClickMove = DCLICK_Active;
	else
		DoubleClickMove = DCLICK_None;
	if (DoubleClickTime > 0.0)
	{
		if ( DoubleClickDir == DCLICK_Active )
		{
			if ( (Pawn != None) && (Pawn.Physics == PHYS_Walking) )
			{
				DoubleClickTimer = 0;
				DoubleClickDir = DCLICK_Done;
			}
		}
		else if ( DoubleClickDir != DCLICK_Done )
		{
			OldDoubleClick = DoubleClickDir;
			DoubleClickDir = DCLICK_None;

			if (bEdgeForward && bWasForward)
				DoubleClickDir = DCLICK_Forward;
			else if (bEdgeBack && bWasBack)
				DoubleClickDir = DCLICK_Back;
			else if (bEdgeLeft && bWasLeft)
				DoubleClickDir = DCLICK_Left;
			else if (bEdgeRight && bWasRight)
				DoubleClickDir = DCLICK_Right;

			if ( DoubleClickDir == DCLICK_None)
				DoubleClickDir = OldDoubleClick;
			else if ( DoubleClickDir != OldDoubleClick )
				DoubleClickTimer = DoubleClickTime + 0.5 * DeltaTime;
			else
				DoubleClickMove = DoubleClickDir;
		}

		if (DoubleClickDir == DCLICK_Done)
		{
			DoubleClickTimer = FMin(DoubleClickTimer-DeltaTime,0);
			if (DoubleClickTimer < -0.35)
			{
				DoubleClickDir = DCLICK_None;
				DoubleClickTimer = DoubleClickTime;
			}
		}
		else if ((DoubleClickDir != DCLICK_None) && (DoubleClickDir != DCLICK_Active))
		{
			DoubleClickTimer -= DeltaTime;
			if (DoubleClickTimer < 0)
			{
				DoubleClickDir = DCLICK_None;
				DoubleClickTimer = DoubleClickTime;
			}
		}
	}
	return DoubleClickMove;
}

function CatchDoubleClickInput()
{
	if (!IsMoveInputIgnored())
	{
		bEdgeForward	= (bWasForward	^^ (aBaseY	> 0));
		bEdgeBack		= (bWasBack		^^ (aBaseY	< 0));
		bEdgeLeft		= (bWasLeft		^^ (aStrafe < 0));
		bEdgeRight		= (bWasRight	^^ (aStrafe > 0));
		bWasForward		= (aBaseY	> 0);
		bWasBack		= (aBaseY	< 0);
		bWasLeft		= (aStrafe	< 0);
		bWasRight		= (aStrafe	> 0);
	}
}

event PlayerInput( float DeltaTime )
{
	local float FOVScale, TimeScale;
	RawJoyUp		= aBaseY;
	RawJoyRight		= aStrafe;
	RawJoyLookRight	= aTurn;
	RawJoyLookUp	= aLookUp;
	DeltaTime /= WorldInfo.TimeDilation;
	if (Outer.bDemoOwner && WorldInfo.NetMode == NM_Client)
	{
		DeltaTime /= WorldInfo.DemoPlayTimeDilation;
	}

	PreProcessInput( DeltaTime );
	TimeScale = 100.f*DeltaTime;
	aBaseY		*= TimeScale * MoveForwardSpeed;
	aStrafe		*= TimeScale * MoveStrafeSpeed;
	aUp			*= TimeScale * MoveStrafeSpeed;
	aTurn		*= TimeScale * LookRightScale;
	aLookUp		*= TimeScale * LookUpScale;

	PostProcessInput( DeltaTime );

	ProcessInputMatching(DeltaTime);
	CatchDoubleClickInput();

	if ( bEnableFOVScaling )
	{
		FOVScale = GetFOVAngle() * 0.01111;
	}
	else
	{
		FOVScale = 1.0;
	}

	AdjustMouseSensitivity(FOVScale);
	if ( bEnableMouseSmoothing )
	{
		aMouseX = SmoothMouse(aMouseX, DeltaTime,bXAxis,0);
		aMouseY = SmoothMouse(aMouseY, DeltaTime,bYAxis,1);
	}

	aLookUp			*= FOVScale;
	aTurn			*= FOVScale;
	if( bStrafe > 0 )
		aStrafe		+= aBaseX + aMouseX;
	else
		aTurn		+= aBaseX + aMouseX;
	aLookup += aMouseY;
	if (bInvertMouse)
	{
		aLookup *= -1.f;
	}

	if (bInvertTurn)
	{
		aTurn *= -1.f;
	}
	aForward		+= aBaseY;
	HandleWalking();
	if( IsMoveInputIgnored() )
	{
		aForward	= 0.f;
		aStrafe		= 0.f;
		aUp			= 0.f;
	}
	if( IsLookInputIgnored() )
	{
		aTurn		= 0.f;
		aLookup		= 0.f;
	}
}

function AdjustMouseSensitivity(float FOVScale)
{
	aMouseX			*= MouseSensitivity * FOVScale;
	aMouseY			*= MouseSensitivity * FOVScale;
}

function PostProcessInput(float DeltaTime);

function PreProcessInput(float DeltaTime);

function DrawHUD( HUD H );

exec function SetSensitivity(Float F)
{
	MouseSensitivity = F;
}

exec function bool InvertTurn()
{
	bInvertTurn = !bInvertTurn;
	SaveConfig();
	return bInvertTurn;
}

exec function bool InvertMouse()
{
	bInvertMouse = !bInvertMouse;
	SaveConfig();
	return bInvertMouse;
}

defaultproperties
{
	MouseSamples=1
	MouseSamplingTotal=0.0083
}
