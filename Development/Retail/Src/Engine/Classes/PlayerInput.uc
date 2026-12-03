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
	bEnableMouseSmoothing=true
	DoubleClickTime=0.25
	MouseSensitivity=18
	MoveForwardSpeed=1200
	MoveStrafeSpeed=1200
	LookRightScale=12000
	LookUpScale=-12000
	MouseSamples=1
	MouseSamplingTotal=0.0083
	Bindings(0)=(Name="D",Command="GBA_StrafeRight")
	Bindings(1)=(Name="A",Command="GBA_StrafeLeft")
	Bindings(2)=(Name="S",Command="GBA_MoveBackward")
	Bindings(3)=(Name="W",Command="GBA_MoveForward")
	Bindings(4)=(Name="SpaceBar",Command="GBA_Jump | SkipCutscene")
	Bindings(5)=(Name="SIXAXIS_AccelZ",Command="Axis aPS3AccelZ")
	Bindings(6)=(Name="SIXAXIS_AccelY",Command="Axis aPS3AccelY")
	Bindings(7)=(Name="SIXAXIS_AccelX",Command="Axis aPS3AccelX")
	Bindings(8)=(Name="XboxTypeS_DPad_Right",Command="SwitchToItemInSlot 4 | DropMe | TriggerEmoteMessage 0")
	Bindings(9)=(Name="Duck",Command="Button bDuck | Axis aUp Speed=-1.0  AbsoluteAxis=100")
	Bindings(10)=(Name="Look",Command="Button bLook")
	Bindings(11)=(Name="Pause",Command="Pause")
	Bindings(12)=(Name="LookToggle",Command="Toggle bLook")
	Bindings(13)=(Name="LookUp",Command="Axis aLookUp Speed=+25.0 AbsoluteAxis=100")
	Bindings(14)=(Name="LookDown",Command="Axis aLookUp Speed=-25.0 AbsoluteAxis=100")
	Bindings(15)=(Name="CenterView",Command="Button bSnapLevel")
	Bindings(16)=(Name="Walking",Command="Button bRun")
	Bindings(17)=(Name="Strafe",Command="Button bStrafe")
	Bindings(18)=(Name="NextWeapon",Command="NextWeapon")
	Bindings(19)=(Name="ViewTeam",Command="ViewClass Pawn")
	Bindings(20)=(Name="TurnToNearest",Command="Button bTurnToNearest")
	Bindings(21)=(Name="Turn180",Command="Button bTurn180")
	Bindings(22)=(Name="GBA_Strafe_Gamepad",Command="Axis aStrafe Speed=1.0 DeadZone=0.3")
	Bindings(23)=(Name="GBA_Pause",Command="OnRelease PauseGame")
	Bindings(24)=(Name="GBA_LookDown",Command="")
	Bindings(25)=(Name="GBA_LookUp",Command="")
	Bindings(26)=(Name="GBA_TurnRight",Command="Axis aBaseX Speed=+1500.0 AbsoluteAxis=100")
	Bindings(27)=(Name="MouseX",Command="Count bXAxis | Axis aMouseX")
	Bindings(28)=(Name="MouseY",Command="Count bYAxis | Axis aMouseY")
	Bindings(29)=(Name="GBA_Look_Gamepad",Command="Axis aLookup Speed=1.0 DeadZone=0.3")
	Bindings(30)=(Name="GBA_TurnLeft",Command="Axis aBaseX Speed=-1500.0 AbsoluteAxis=100")
	Bindings(31)=(Name="GBA_Look_MouseY",Command="Count bYAxis | Axis aMouseY")
	Bindings(32)=(Name="GBA_Look_MouseX",Command="Count bXAxis | Axis aMouseX")
	Bindings(33)=(Name="GBA_WalkMod",Command="WalkMod | OnRelease StopWalkMod")
	Bindings(34)=(Name="XboxTypeS_Start",Command="GBA_Pause")
	Bindings(35)=(Name="GBA_Move_Gamepad",Command="Axis aBaseY Speed=1.0 DeadZone=0.3")
	Bindings(36)=(Name="GBA_ZoomWeapon",Command="ZoomWeapon")
	Bindings(37)=(Name="GBA_SwitchWeapon",Command="PressedSwitchWeapon | OnRelease ReleasedSwitchWeapon")
	Bindings(38)=(Name="GBA_Turn_Gamepad",Command="Axis aTurn Speed=1.0 DeadZone=0.3")
	Bindings(39)=(Name="P",Command="TogglePhysicsMode")
	Bindings(40)=(Name="GBA_StrafeRight",Command="Axis aStrafe Speed=+1.0")
	Bindings(41)=(Name="GBA_StrafeLeft",Command="Axis aStrafe Speed=-1.0")
	Bindings(42)=(Name="GBA_MoveBackward",Command="Axis aBaseY Speed=-1.0")
	Bindings(43)=(Name="GBA_MoveForward",Command="Axis aBaseY Speed=1.0")
	Bindings(44)=(Name="LeftShift",Command="Walking")
	Bindings(45)=(Name="GBA_ReactionTime",Command="AttemptReactionTime")
	Bindings(46)=(Name="GBA_LookBehind",Command="LookBehind ")
	Bindings(47)=(Name="GBA_InGameMenu",Command="OnRelease SkipCutscene | OnRelease OpenIngameMenu")
	Bindings(48)=(Name="F5",Command="quicksave")
	Bindings(49)=(Name="F6",Command="quickload")
	Bindings(50)=(Name="F7",Command="set D3DRenderDevice bUsePostProcessEffects False")
	Bindings(51)=(Name="F8",Command="set D3DRenderDevice bUsePostProcessEffects True")
	Bindings(52)=(Name="F9",Command="shot")
	Bindings(53)=(Name="F10",Command="dumpdynamicshadowstats")
	Bindings(54)=(Name="GBA_LookAt",Command="LookAtPress | OnRelease LookAtRelease")
	Bindings(55)=(Name="End",Command="Camera FirstPerson")
	Bindings(56)=(Name="GBA_Use",Command="UsePress | OnRelease UseRelease")
	Bindings(57)=(Name="GBA_Crouch",Command="Crouch | OnRelease StopCrouch | PrevViewTarget")
	Bindings(58)=(Name="GBA_Jump",Command="Jump | OnRelease StopJump | Axis aUp Speed=1.0  AbsoluteAxis=100 | PrevStaticViewTarget")
	Bindings(59)=(Name="GBA_Fire",Command="AttackPress | OnRelease AttackRelease | NextViewTarget")
	Bindings(60)=(Name="XboxTypeS_DPad_Left",Command="SwitchToItemInSlot 3 | InvertMouseCheat | TriggerEmoteMessage 2")
	Bindings(61)=(Name="XboxTypeS_DPad_Down",Command="SwitchToItemInSlot 2 | Jesus | TriggerEmoteMessage 1")
	Bindings(62)=(Name="XboxTypeS_DPad_Up",Command="SwitchToItemInSlot 1 | God")
	Bindings(63)=(Name="XboxTypeS_Back",Command="GBA_InGameMenu")
	Bindings(64)=(Name="XboxTypeS_X",Command="GBA_ReactionTime")
	Bindings(65)=(Name="XboxTypeS_Y",Command="GBA_SwitchWeapon")
	Bindings(66)=(Name="XboxTypeS_B",Command="GBA_LookAt")
	Bindings(67)=(Name="XboxTypeS_A",Command="GBA_Use")
	Bindings(68)=(Name="XboxTypeS_LeftThumbstick",Command="")
	Bindings(69)=(Name="XboxTypeS_RightThumbstick",Command="GBA_ZoomWeapon")
	Bindings(70)=(Name="XboxTypeS_LeftTrigger",Command="GBA_Crouch")
	Bindings(71)=(Name="XboxTypeS_LeftShoulder",Command="GBA_Jump")
	Bindings(72)=(Name="XboxTypeS_RightTrigger",Command="GBA_Fire")
	Bindings(73)=(Name="XboxTypeS_RightShoulder",Command="GBA_LookBehind")
	Bindings(74)=(Name="XboxTypeS_RightY",Command="GBA_Look_Gamepad")
	Bindings(75)=(Name="XboxTypeS_RightX",Command="GBA_Turn_Gamepad")
	Bindings(76)=(Name="XboxTypeS_LeftY",Command="GBA_Move_Gamepad")
	Bindings(77)=(Name="XboxTypeS_LeftX",Command="GBA_Strafe_Gamepad")
	Bindings(78)=(Name="E",Command="GBA_Use")
	Bindings(79)=(Name="LeftMouseButton",Command="GBA_Fire")
	Bindings(80)=(Name="RightMouseButton",Command="GBA_SwitchWeapon")
	Bindings(81)=(Name="F",Command="GBA_ZoomWeapon")
	Bindings(82)=(Name="LeftShift",Command="GBA_Crouch")
	Bindings(83)=(Name="TAB",Command="GBA_InGameMenu")
	Bindings(84)=(Name="Q",Command="GBA_LookBehind")
	Bindings(85)=(Name="R",Command="GBA_ReactionTime")
	Bindings(86)=(Name="LeftAlt",Command="GBA_LookAt")
	Bindings(87)=(Name="LeftControl",Command="GBA_WalkMod")
	Bindings(88)=(Name="MouseX",Command="GBA_Look_MouseX")
	Bindings(89)=(Name="MouseY",Command="GBA_Look_MouseY")
	Bindings(90)=(Name="Escape",Command="OnRelease PauseGame")
	OverrideBindings(0)=(Key="FRA",Binding=(Name="Z",Command="GBA_MoveForward"))
	OverrideBindings(1)=(Key="FRA",Binding=(Name="S",Command="GBA_MoveBackward"))
	OverrideBindings(2)=(Key="FRA",Binding=(Name="Q",Command="GBA_StrafeLeft"))
	OverrideBindings(3)=(Key="FRA",Binding=(Name="D",Command="GBA_StrafeRight"))
	OverrideBindings(4)=(Key="FRA",Binding=(Name="A",Command="GBA_LookBehind"))
}
