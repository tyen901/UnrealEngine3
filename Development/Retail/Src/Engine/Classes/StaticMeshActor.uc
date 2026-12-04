class StaticMeshActor extends StaticMeshActorBase
	native
	placeable;

var() const editconst editinline StaticMeshComponent StaticMeshComponent;
var(Interaction) const float LOIProximityDelay;
var(Interaction) const float LOILookAtDelay;
var(Interaction) const float LOIMinDuration;
var(Interaction) const float LOIDistance;
var(Interaction) const vector LOIDirection;
var(Interaction) const float LOIAngle;
var(Interaction) const vector LOIOffset;
var(Interaction) const bool LOIUse2DDistance;
var(Baker) const bool bForceSlowGIForAlpha;
var(Interaction) const array<name> LOIGroups;
var TdLOIAddOnStaticMeshActor TdLOIAddOn;

cpptext
{
	virtual void PreBeginPlay();
	virtual void EditorApplyTranslation(const FVector& DeltaTranslation, UBOOL bAltDown, UBOOL bShiftDown, UBOOL bCtrlDown);
	virtual void EditorApplyRotation(const FRotator& DeltaRotation, UBOOL bAltDown, UBOOL bShiftDown, UBOOL bCtrlDown);
	virtual void EditorApplyScale(const FVector& DeltaScale, const FMatrix& ScaleMatrix, const FVector* PivotLocation, UBOOL bAltDown, UBOOL bShiftDown, UBOOL bCtrlDown);

#if WITH_EDITOR
	virtual void CheckForErrors();
#endif
}

event PreBeginPlay()
{
	if (bLOIObject && WorldInfo.IsLOIEnabled())
	{
		InitLOI();
	}

	if (bPhysXMutatable)
	{
		if (!WorldInfo.Game.CheckRelevance(self))
		{
			SetHidden(true);
			SetCollisionType(COLLIDE_NoCollision);
		}
	}
}

function AssignPlayerToLOI(Actor Player)
{
	if (TdLOIAddOn == None)
	{
		TdLOIAddOn = new(self) class'TdLOIAddOnStaticMeshActor';
	}
	TdLOIAddOn.InitLOI(Player);
}

event ActivateLOI()
{
	if (TdLOIAddOn == None)
	{
		InitLOI();
	}
	TdLOIAddOn.LookAtActivationAttempt();
}

function OnDeactivateLOI(SeqAct_DeactivateLOI Sender)
{
	if (!bLOIObject || !WorldInfo.IsLOIEnabled())
	{
		return;
	}

	if (TdLOIAddOn != None)
	{
		TdLOIAddOn.OnDeactivateLOI(Sender);
	}
}

function OnActivateLOI(SeqAct_ActivateLOI Sender)
{
	if (!bLOIObject || !WorldInfo.IsLOIEnabled())
	{
		return;
	}

	if (TdLOIAddOn == None)
	{
		InitLOI();
	}

	if (TdLOIAddOn != None)
	{
		TdLOIAddOn.OnActivateLOI(Sender);
	}
}

defaultproperties
{
	LOILookAtDelay=-1.0
	LOIMinDuration=1.5
	LOIDistance=1500.0
	LOIDirection=(X=0,Y=1,Z=0)

	Begin Object Class=StaticMeshComponent Name=StaticMeshComponent0
		bAllowApproximateOcclusion=True
		bForceDirectLightMap=True
		bCastDynamicShadow=False
	End Object
	StaticMeshComponent=StaticMeshComponent0
	CollisionComponent=StaticMeshComponent0
	Components.Add(StaticMeshComponent0)

	Begin Object Class=TdLOIRenderingComponent Name=LOIRenderer
		AlwaysLoadOnClient=False
		AlwaysLoadOnServer=False
	End Object
	Components.Add(LOIRenderer)
}
