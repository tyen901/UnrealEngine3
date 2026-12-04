class CoverLink extends NavigationPoint
	native
	placeable
	hidecategories(Navigation, Lighting, LightColor, Force);

const COVERLINK_ExposureDot = 0.4f;

const COVERLINK_EdgeCheckDot = 0.25f;

const COVERLINK_EdgeExposureDot = 0.85f;

const COVERLINK_DangerDist = 1536.f;

struct native CoverReference extends NavReference
{
	var() int SlotIdx;
	var() int Direction;
};

struct native CoverInfo
{
	var() editconst CoverLink Link;
	var() editconst int SlotIdx;
};

struct native TargetInfo
{
	var Actor Target;
	var int SlotIdx;
	var int Direction;
};

struct native CovPosInfo
{
	var CoverLink Link;
	var int LtSlotIdx;
	var int RtSlotIdx;
	var float LtToRtPct;
	var Vector Location;
	var Vector Normal;
	var Vector Tangent;

	structdefaultproperties
	{
		LtSlotIdx=-1
		RtSlotIdx=-1
	}
};

enum ECoverAction
{
	CA_Default,
	CA_BlindLeft,
	CA_BlindRight,
	CA_LeanLeft,
	CA_LeanRight,
	CA_StepLeft,
	CA_StepRight,
	CA_PopUp,
	CA_BlindUp,
	CA_PeekLeft,
	CA_PeekRight,
	CA_PeekUp
};

enum ECoverDirection
{
	CD_Default,
	CD_Left,
	CD_Right,
	CD_Up
};

enum ECoverType
{
	CT_None,
	CT_Standing,
	CT_MidLevel,
	CT_Low
};

struct native FireLinkItem
{
	var ECoverType SrcType;
	var ECoverAction SrcAction;
	var ECoverType DestType;
	var ECoverAction DestAction;
};

struct native FireLink
{
	var() const editconst Actor.NavReference TargetMarker;
	var array<FireLinkItem> Items;
	var Vector LastMarkerLocation;
	var bool bFallbackLink;
};

struct native ExposedLink
{
	var() const editconst Actor.NavReference TargetMarker;
	var() float ExposedScale;
};

struct native DangerLink
{
	var() const editconst Actor.NavReference DangerNav;
	var() int DangerCost;
};

struct native CoverSlot
{
	var Controller SlotOwner;
	var() ECoverType ForceCoverType;
	var(Auto) editconst ECoverType CoverType;
	var Vector LocationOffset;
	var Vector FireLeftPos;
	var Vector FireRightPos;
	var Rotator RotationOffset;
	var duplicatetransient array<ECoverAction> Actions;
	var duplicatetransient array<FireLink> FireLinks;
	var duplicatetransient array<FireLink> ForcedFireLinks;
	var duplicatetransient array<CoverInfo> RejectedFireLinks;
	var duplicatetransient array<ExposedLink> ExposedFireLinks;
	var duplicatetransient array<DangerLink> DangerLinks;
	var duplicatetransient CoverReference MantleTarget;
	var duplicatetransient array<CoverReference> TurnTarget;
	var duplicatetransient array<CoverReference> SlipTarget;
	var(Auto) editconst duplicatetransient array<CoverReference> OverlapClaims;
	var(Auto) bool bLeanLeft;
	var(Auto) bool bLeanRight;
	var(Auto) bool bCanPopUp;
	var(Auto) float FireLeftOffset;
	var(Auto) float FireRightOffset;
	var editconst bool bCanMantle;
	var editconst bool bCanClimbUp;
	var editconst bool bCanCoverSlip_Left;
	var editconst bool bCanCoverSlip_Right;
	var editconst bool bCanSwatTurn_Left;
	var editconst bool bCanSwatTurn_Right;
	var() bool bEnabled;
	var() bool bAllowPopup;
	var bool bAllowMantle;
	var bool bAllowCoverSlip;
	var bool bAllowClimbUp;
	var bool bAllowSwatTurn;
	var transient bool bSelected;
	var float LeanTraceDist;
	var() editconst duplicatetransient CoverSlotMarker SlotMarker;

	structdefaultproperties
	{
		bCanMantle=True
		bCanCoverSlip_Left=True
		bCanCoverSlip_Right=True
		bCanSwatTurn_Left=True
		bCanSwatTurn_Right=True
		bEnabled=True
		bAllowPopup=True
		bAllowMantle=True
		bAllowSwatTurn=True
		LeanTraceDist=200
	}
};

struct native CoverRange
{
	var int Low;
	var int High;
};

var() editinline array<CoverSlot> Slots;
var array<Controller> Claims;
var() bool bDisabled;
var() bool bClaimAllSlots;
var bool bAutoSort;
var() bool bAutoAdjust;
var() bool bForceCoverActions;
var bool bCircular;
var bool bLooped;
var bool bPlayerOnly;
var bool bDynamicCover;
var transient bool bInvalidCover;
var(Debug) bool bDebug_FireLinks;
var(Debug) bool bDebug_ExposedLinks;
var(Debug) bool bDebug_DangerLinks;
var float MaxFireLinkDist;
var const Vector CircularOrigin;
var const float CircularRadius;
var const float AlignDist;
var const float StandHeight;
var const float MidHeight;
var const float LowHeight;
var const CoverRange LowCover;
var const CoverRange MediumCover;
var const int SideOffsetTraceHeight;
var transient float IvalidUntilThisTime;
var const float CornerDist;
var const float FireFromCornerDist;
var const Vector StandingLeanOffset;
var const Vector CrouchLeanOffset;
var const Vector PopupOffset;
var const float SlipDist;
var const float TurnDist;
var float DangerScale;
var const CoverLink NextCoverLink;

native final simulated function Vector GetSlotLocation(int SlotIdx, optional bool bForceUseOffset);

native final simulated function Rotator GetSlotRotation(int SlotIdx, optional bool bForceUseOffset);

native final simulated function Vector GetSlotViewPoint(
	int SlotIdx,
	optional ECoverType Type,
	optional ECoverAction Action
);

native final simulated function CoverSlotMarker GetSlotMarker(int SlotIdx);

native final simulated function Vector GetSlotFireLocation(int SlotIdx, ECoverAction Action);

native final simulated function bool IsExposedTo(int SlotIdx, CoverInfo ChkSlot, out float out_ExposedScale);

final event bool Claim(Controller NewClaim, int SlotIdx)
{
	local int Idx;
	local bool bResult;
	local bool bDoClaim;
	local PlayerController PC;
	local Controller PreviousOwner;

	bDoClaim = true;
	if (Slots[SlotIdx].SlotOwner != None)
	{
		bResult = (Slots[SlotIdx].SlotOwner == NewClaim);
		bDoClaim = false;
		if (!bResult)
		{
			PC = PlayerController(NewClaim);
			if (PC != None)
			{
				PreviousOwner = Slots[SlotIdx].SlotOwner;
				bDoClaim = true;
			}
		}
	}
	if (bDoClaim)
	{
		if (bClaimAllSlots)
		{
			Idx = 0;
			while (Idx < Slots.Length)
			{
				if (Slots[Idx].SlotOwner == None)
				{
					Claims[Claims.Length] = NewClaim;
					Slots[Idx].SlotOwner = NewClaim;
					bResult = true;
				}
				Idx++;
			}
		}
		else
		{
			Claims[Claims.Length] = NewClaim;
			Slots[SlotIdx].SlotOwner = NewClaim;
			bResult = true;
		}
		if (PreviousOwner != None)
		{
			PreviousOwner.NotifyCoverClaimViolation(NewClaim, self, SlotIdx);
		}
	}
	return bResult;
}

final event bool UnClaim(Controller OldClaim, int SlotIdx, bool bUnclaimAll)
{
	local int Idx;
	local int NumReleased;
	local bool bResult;

	if (bUnclaimAll)
	{
		Idx = 0;
		while (Idx < Slots.Length)
		{
			if (Slots[Idx].SlotOwner == OldClaim)
			{
				Slots[Idx].SlotOwner = None;
				NumReleased++;
				bResult = true;
			}
			Idx++;
		}
	}
	else if ((!bClaimAllSlots) && (Slots[SlotIdx].SlotOwner == OldClaim))
	{
		Slots[SlotIdx].SlotOwner = None;
		NumReleased++;
		bResult = true;
	}
	while (NumReleased > 0)
	{
		Idx = Claims.Find(OldClaim);
		if (Idx < 0)
		{
			break;
		}
		Claims.Remove(Idx, 1);
		NumReleased--;
	}
	return bResult;
}

native final function bool IsValidClaim(
	Controller ChkClaim,
	int SlotIdx,
	optional bool bSkipTeamCheck,
	optional bool bSkipOverlapCheck
);

final simulated function bool IsStationarySlot(int SlotIdx)
{
	return !bCircular;
}

native final simulated function bool FindSlots(
	Vector CheckLocation,
	float MaxDistance,
	out int LeftSlotIdx,
	out int RightSlotIdx
);

native final simulated function bool IsEdgeSlot(int SlotIdx, optional bool bIgnoreLeans);

native final simulated function bool IsLeftEdgeSlot(int SlotIdx, bool bIgnoreLeans);

native final simulated function bool IsRightEdgeSlot(int SlotIdx, bool bIgnoreLeans);

final simulated function bool AllowRightTransition(int SlotIdx)
{
	local int NextSlotIdx;

	NextSlotIdx = (SlotIdx + 1);
	if (bLooped)
	{
		if (NextSlotIdx >= Slots.Length)
		{
			NextSlotIdx -= Slots.Length;
		}
		return Slots[NextSlotIdx].bEnabled;
	}
	return (SlotIdx < (Slots.Length - 1)) && Slots[NextSlotIdx].bEnabled;
}

final simulated function bool AllowLeftTransition(int SlotIdx)
{
	local int NextSlotIdx;

	NextSlotIdx = (SlotIdx - 1);
	if (bLooped)
	{
		if (NextSlotIdx < 0)
		{
			NextSlotIdx += Slots.Length;
		}
		return Slots[NextSlotIdx].bEnabled;
	}
	return (SlotIdx > 0) && Slots[NextSlotIdx].bEnabled;
}

native function bool GetFireLinkTo(
	int SlotIdx,
	CoverInfo ChkCover,
	ECoverAction ChkAction,
	ECoverType ChkType,
	out int out_FireLinkIdx,
	out array<int> out_Items
);

native function bool HasFireLinkTo(int SlotIdx, CoverInfo ChkCover, optional bool bAllowFallbackLinks);

native final function GetSlotActions(int SlotIdx, out array<ECoverAction> Actions);

simulated event SetDisabled(bool bNewDisabled)
{
	local int SlotIdx;

	bDisabled = bNewDisabled;
	if (bDisabled)
	{
		SlotIdx = 0;
		while (SlotIdx < Slots.Length)
		{
			if (Slots[SlotIdx].SlotOwner != None)
			{
				Slots[SlotIdx].SlotOwner.NotifyCoverDisabled(self, SlotIdx);
			}
			SlotIdx++;
		}
	}
}

simulated event SetSlotEnabled(int SlotIdx, bool bEnable)
{
	Slots[SlotIdx].bEnabled = bEnable;
	if ((bEnable == false) && (Slots[SlotIdx].SlotOwner != None))
	{
		Slots[SlotIdx].SlotOwner.NotifyCoverDisabled(self, SlotIdx);
	}
}

function OnModifyCover(SeqAct_ModifyCover Action)
{
	local array<int> SlotIndices;
	local int Idx;
	local int SlotIdx;
	local CoverReplicator CoverReplicator;

	if (Action.Slots.Length > 0)
	{
		SlotIndices = Action.Slots;
	}
	else
	{
		Idx = 0;
		while (Idx < Slots.Length)
		{
			SlotIndices[SlotIndices.Length] = Idx;
			Idx++;
		}
	}
	Idx = 0;
	while (Idx < SlotIndices.Length)
	{
		SlotIdx = SlotIndices[Idx];
		if ((SlotIdx >= 0) && (SlotIdx < Slots.Length))
		{
			if (Action.InputLinks[0].bHasImpulse)
			{
				SetSlotEnabled(SlotIdx, true);
			}
			else if (Action.InputLinks[1].bHasImpulse)
			{
				SetSlotEnabled(SlotIdx, false);
			}
			else if (Action.InputLinks[2].bHasImpulse)
			{
				if (AutoAdjustSlot(SlotIdx, false) && (Slots[SlotIdx].SlotOwner != None))
				{
					Slots[SlotIdx].SlotOwner.NotifyCoverAdjusted();
				}
			}
			else if (Action.InputLinks[3].bHasImpulse)
			{
				Slots[SlotIdx].CoverType = Action.ManualCoverType;
				if (Slots[SlotIdx].SlotOwner != None)
				{
					Slots[SlotIdx].SlotOwner.NotifyCoverAdjusted();
				}
			}
		}
		Idx++;
	}
	CoverReplicator = WorldInfo.Game.GetCoverReplicator();
	if (CoverReplicator != None)
	{
		if (Action.InputLinks[0].bHasImpulse)
		{
			CoverReplicator.NotifyEnabledSlots(self, SlotIndices);
		}
		else if (Action.InputLinks[1].bHasImpulse)
		{
			CoverReplicator.NotifyDisabledSlots(self, SlotIndices);
		}
		else if (Action.InputLinks[2].bHasImpulse)
		{
			CoverReplicator.NotifyAutoAdjustSlots(self, SlotIndices);
		}
		else if (Action.InputLinks[3].bHasImpulse)
		{
			CoverReplicator.NotifySetManualCoverTypeForSlots(self, SlotIndices, Action.ManualCoverType);
		}
	}
}

native final function bool AutoAdjustSlot(int SlotIdx, bool bOnlyCheckLeans);

native final function bool IsEnabled();

function OnToggle(SeqAct_Toggle inAction)
{
	local int SlotIdx;

	Super.OnToggle(inAction);
	if (inAction.InputLinks[0].bHasImpulse)
	{
		bDisabled = false;
	}
	else if (inAction.InputLinks[1].bHasImpulse)
	{
		bDisabled = true;
	}
	else
	{
		bDisabled = (!bDisabled);
	}
	SlotIdx = 0;
	while (SlotIdx < Slots.Length)
	{
		if (Slots[SlotIdx].SlotMarker != None)
		{
			Slots[SlotIdx].SlotMarker.OnToggle(inAction);
		}
		SlotIdx++;
	}
}

simulated function bool GetSwatTurnTarget(int SlotIdx, int Direction, out CoverReference out_Info)
{
	local int TurnIdx;
	local int Num;

	Num = Slots[SlotIdx].TurnTarget.Length;
	TurnIdx = 0;
	while (TurnIdx < Num)
	{
		if (Slots[SlotIdx].TurnTarget[TurnIdx].Direction == Direction)
		{
			out_Info.Nav = Slots[SlotIdx].TurnTarget[TurnIdx].Nav;
			out_Info.SlotIdx = Slots[SlotIdx].TurnTarget[TurnIdx].SlotIdx;
			out_Info.Direction = Slots[SlotIdx].TurnTarget[TurnIdx].Direction;
			break;
		}
		TurnIdx++;
	}
	return out_Info.Nav != None;
}

native final function int AddCoverSlot(
	Vector SlotLocation,
	Rotator SlotRotation,
	optional int SlotIdx,
	optional bool bForceSlotUpdate
);

simulated function string GetDebugString(int SlotIdx)
{
	return (((("L:" $ GetRightMost(string(self))) @ "S:") $ string(SlotIdx)) @ "M:") $ GetRightMost(string(GetSlotMarker(SlotIdx)));
}

defaultproperties
{
	Begin Object Class=CoverMeshComponent Name=CoverMesh
		bUseAsOccluder=False
		bUsePrecomputedShadows=False
	End Object

	Begin Object Name=CollisionCylinder
		CollisionHeight=58
		CollisionRadius=48
	End Object

	Begin Object Name=Sprite
		Sprite=Texture2D'EngineResources.CoverNodeNone'
	End Object

	Slots(0)=(LocationOffset=(X=64,Y=0,Z=0))
	bAutoSort=True
	bAutoAdjust=True
	bDebug_FireLinks=True
	MaxFireLinkDist=2048
	AlignDist=30
	StandHeight=180
	MidHeight=144
	LowHeight=88
	LowCover=(Low=50,High=85)
	MediumCover=(Low=110,High=150)
	SideOffsetTraceHeight=110
	CornerDist=120
	FireFromCornerDist=50
	StandingLeanOffset=(X=0,Y=88,Z=69)
	CrouchLeanOffset=(X=0,Y=80,Z=19)
	PopupOffset=(X=0,Y=0,Z=100)
	SlipDist=152
	TurnDist=512
	DangerScale=2
	bSpecialMove=True
	CylinderComponent=CollisionCylinder
	GoodSprite=Sprite
	BadSprite=Sprite2
	Abbrev="CL"
	Components.Empty
	Components.Add(Sprite)
	Components.Add(Sprite2)
	Components.Add(Arrow)
	Components.Add(CollisionCylinder)
	Components.Add(CoverMesh)
	CollisionComponent=CollisionCylinder
}
