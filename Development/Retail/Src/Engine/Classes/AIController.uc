// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

class AIController extends Controller
	native(AI)
	hidecategories(Navigation);

var bool bHunting, bAdjustFromWalls, bReverseScriptedRoute;
var float Skill;
var Actor ScriptedMoveTarget;
var Route ScriptedRoute;
var int ScriptedRouteIndex;
var Actor ScriptedFocus;

cpptext
{
	INT AcceptNearbyPath(AActor* Goal);
	void AdjustFromWall(FVector HitNormal, AActor* HitActor);
	virtual void SetAdjustLocation(FVector NewLoc, UBOOL bAdjust, UBOOL bOffsetFromBase = FALSE);
	virtual FVector DesiredDirection();
	virtual void PostScriptDestroyed();
}

event PreBeginPlay()
{
	Super.PreBeginPlay();
	if (bDeleteMe)
	{
		return;
	}
	if (WorldInfo.Game != None)
	{
		Skill += WorldInfo.Game.GameDifficulty;
	}
	Skill = FClamp(Skill, 0.0, 3.0);
}

function Reset()
{
	bHunting = false;
	Super.Reset();
}

simulated function DisplayDebug(HUD HUD, out float out_YL, out float out_YPos)
{
	local int I;
	local string T;
	local Canvas Canvas;

	Canvas = HUD.Canvas;
	Super.DisplayDebug(HUD, out_YL, out_YPos);
	if (HUD.ShouldDisplayDebug('AI'))
	{
		Canvas.DrawColor.B = 255;
		if (Pawn != None && MoveTarget != None && Pawn.ReachedDestination(MoveTarget))
		{
			Canvas.DrawText("     Skill " $ Skill $ " NAVIGATION MoveTarget " $
				GetItemName(string(MoveTarget)) $ "(REACHED) MoveTimer " $ MoveTimer, false);
		}
		else
		{
			Canvas.DrawText("     Skill " $ Skill $ " NAVIGATION MoveTarget " $
				GetItemName(string(MoveTarget)) $ " MoveTimer " $ MoveTimer, false);
		}
		out_YPos += out_YL;
		Canvas.SetPos(4.0, out_YPos);
		Canvas.DrawText("      Destination " $ Destination $ " Focus " $
			GetItemName(string(Focus)) $ " Preparing Move " $ bPreparingMove, false);
		out_YPos += out_YL;
		Canvas.SetPos(4.0, out_YPos);
		Canvas.DrawText("     RouteGoal " $ GetItemName(string(RouteGoal)) $ " RouteDist " $ RouteDist, false);
		out_YPos += out_YL;
		Canvas.SetPos(4.0, out_YPos);
		for (I = 0; I < RouteCache.Length; I++)
		{
			if (RouteCache[I] == None)
			{
				if (I > 5)
				{
					T = T $ "--" $ GetItemName(string(RouteCache[I - 1]));
				}
				break;
			}
			else if (I < 5)
			{
				T = T $ GetItemName(string(RouteCache[I])) $ "-";
			}
		}
		Canvas.DrawText("     RouteCache: " $ T, false);
		out_YPos += out_YL;
		Canvas.SetPos(4.0, out_YPos);
	}
}

function SetOrders(name NewOrders, Controller OrderGiver);

function Actor GetOrderObject()
{
	return None;
}

function name GetOrders()
{
	return 'None';
}

function bool PriorityObjective()
{
	return false;
}

event SetTeam(int inTeamIdx)
{
	WorldInfo.Game.ChangeTeam(self, inTeamIdx, true);
}

simulated event GetPlayerViewPoint(out Vector out_Location, out Rotator out_Rotation)
{
	if (Pawn != None)
	{
		out_Location = Pawn.Location;
		out_Rotation = Pawn.Rotation;
	}
	else
	{
		Super.GetPlayerViewPoint(out_Location, out_Rotation);
	}
}

function OnAIMoveToActor(SeqAct_AIMoveToActor Action)
{
	local Actor destActor;
	local SeqVar_Object ObjVar;

	ClearLatentAction(class'SeqAct_AIMoveToActor', true, Action);
	foreach Action.LinkedVariables(class'SeqVar_Object', ObjVar, "Destination")
	{
		destActor = Actor(ObjVar.GetObjectValue());
		if (destActor != None)
		{
			break;
		}
	}
	if (destActor != None)
	{
		ScriptedRoute = Route(destActor);
		if (ScriptedRoute != None)
		{
			if (ScriptedRoute.NavList.Length != 0)
			{
				ScriptedRouteIndex = 0;
				if (!IsInState('ScriptedRouteMove'))
				{
					PushState('ScriptedRouteMove');
				}
			}
		}
		else
		{
			ScriptedMoveTarget = destActor;
			if (!IsInState('ScriptedMove'))
			{
				PushState('ScriptedMove');
			}
		}

		ScriptedFocus = None;
		foreach Action.LinkedVariables(class'SeqVar_Object', ObjVar, "Look At")
		{
			ScriptedFocus = Actor(ObjVar.GetObjectValue());
			if (ScriptedFocus != None)
			{
				break;
			}
		}
	}
}

state ScriptedMove
{
	event PoppedState()
	{
		if (ScriptedRoute == None)
		{
			ClearLatentAction(class'SeqAct_AIMoveToActor', ScriptedMoveTarget == None);
		}
		ScriptedMoveTarget = None;
	}

	event PushedState()
	{
		if (Pawn != None)
		{
			Pawn.SetMovementPhysics();
		}
	}

Begin:
	while (Pawn != None && ScriptedMoveTarget != None && !Pawn.ReachedDestination(ScriptedMoveTarget))
	{
		if (ActorReachable(ScriptedMoveTarget))
		{
			MoveToward(ScriptedMoveTarget, ScriptedFocus);
		}
		else
		{
			MoveTarget = FindPathToward(ScriptedMoveTarget);
			if (MoveTarget != None)
			{
				MoveToward(MoveTarget, ScriptedFocus);
			}
			else
			{
				ScriptedMoveTarget = None;
			}
		}
	}
	PopState();
	stop;
}

state ScriptedRouteMove
{
	event PoppedState()
	{
		ClearLatentAction(class'SeqAct_AIMoveToActor', ScriptedRoute == None);
		ScriptedRoute = None;
	}

Begin:
	while (Pawn != None && ScriptedRoute != None &&
		ScriptedRouteIndex < ScriptedRoute.NavList.Length && ScriptedRouteIndex >= 0)
	{
		ScriptedMoveTarget = ScriptedRoute.NavList[ScriptedRouteIndex].Nav;
		if (ScriptedMoveTarget != None)
		{
			PushState('ScriptedMove');
		}
		if (Pawn != None && Pawn.ReachedDestination(ScriptedRoute.NavList[ScriptedRouteIndex].Nav))
		{
			if (bReverseScriptedRoute)
			{
				ScriptedRouteIndex--;
			}
			else
			{
				ScriptedRouteIndex++;
			}
		}
		else
		{
			ScriptedRoute = None;
			PopState();
		}
	}

	if (Pawn != None && ScriptedRoute != None && ScriptedRoute.NavList.Length > 0)
	{
		switch (ScriptedRoute.RouteType)
		{
			case ERT_Linear:
				PopState();
				break;
			case ERT_Loop:
				bReverseScriptedRoute = !bReverseScriptedRoute;
				if (bReverseScriptedRoute)
				{
					ScriptedRouteIndex--;
				}
				else
				{
					ScriptedRouteIndex++;
				}
				goto 'Begin';
				break;
			case ERT_Circle:
				ScriptedRouteIndex = 0;
				goto 'Begin';
				break;
			default:
				ScriptedRoute = None;
				PopState();
				break;
		}
	}
	else
	{
		ScriptedRoute = None;
		PopState();
	}

	ScriptedRoute = None;
	PopState();
	stop;
}

function NotifyWeaponFired(Weapon W, byte FireMode);
function NotifyWeaponFinishedFiring(Weapon W, byte FireMode);
function bool ShouldRefire();
function bool ShouldAutoReload();

function bool CanFireWeapon(Weapon Wpn, byte FireModeNum)
{
	return true;
}

defaultproperties
{
	Begin Object Name=Sprite
	End Object

	bAdjustFromWalls=True
	bCanDoSpecial=True
	MinHitWall=-0.5
	Components(0)=Sprite
}
