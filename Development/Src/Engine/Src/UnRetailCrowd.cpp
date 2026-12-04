#include "EnginePrivate.h"
#include "EngineCrowdClassesProfile.h"
#include "EngineAnimClasses.h"
#include "EngineCameraClassesProfile.h"
#include "UnCoreNative.h"
#include "UnNet.h"
#include "UnPath.h"

IMPLEMENT_CLASS(ACrowdAttractor);

static_assert(sizeof(ACrowdAttractor) == 0x1e4);
static_assert(offsetof(ACrowdAttractor, Attraction) == 0x1c0);
static_assert(offsetof(ACrowdAttractor, ActionRadiusScale) == 0x1c8);
static_assert(offsetof(ACrowdAttractor, CylinderComponent) == 0x1cc);
static_assert(offsetof(ACrowdAttractor, AttractionRadius) == 0x1d0);
static_assert(offsetof(ACrowdAttractor, AttractionHeight) == 0x1d4);
static_assert(offsetof(ACrowdAttractor, KillDist) == 0x1d8);
static_assert(offsetof(ACrowdAttractor, ActionTarget) == 0x1dc);
static_assert(offsetof(ACrowdAttractor, Mode) == 0x1e0);

void ACrowdAttractor::PostLoad()
{
	Super::PostLoad();
	if (CylinderComponent != NULL)
	{
		AttractionRadius = CylinderComponent->CollisionRadius;
		AttractionHeight = CylinderComponent->CollisionHeight;
	}
}

void ACrowdAttractor::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
	CylinderComponent->CylinderColor = Mode == ECAM_MoveTarget ? FColor(0, 255, 0) : FColor(255, 0, 0);
}

void ACrowdAttractor::EditorApplyScale(const FVector& DeltaScale, const FMatrix&, const FVector*,
	UBOOL, UBOOL, UBOOL bCtrlDown)
{
	const FVector Change = DeltaScale * 500.0f;
	if (bCtrlDown)
	{
		CylinderComponent->CollisionHeight = Max(CylinderComponent->CollisionHeight + Change.X, 0.0f);
		return;
	}

	CylinderComponent->CollisionRadius = Max(CylinderComponent->CollisionRadius + Change.X, 0.0f);
	// Uniform scaling only edits the radius; nonuniform scaling also adjusts height and the second radius axis.
	if (Abs(Change.X - Change.Y) >= KINDA_SMALL_NUMBER || Abs(Change.X - Change.Z) >= KINDA_SMALL_NUMBER ||
		Abs(Change.Y - Change.Z) >= KINDA_SMALL_NUMBER)
	{
		CylinderComponent->CollisionHeight = Max(CylinderComponent->CollisionHeight - Change.Z, 0.0f);
		CylinderComponent->CollisionRadius = Max(CylinderComponent->CollisionRadius + Change.Y, 0.0f);
	}
}

namespace UE3::RetailEngine
{
UClass* StaticClassCrowdAttractor() { return ACrowdAttractor::StaticClass(); }
}

IMPLEMENT_CLASS(ACrowdAgent);
IMPLEMENT_CLASS(ACrowdReplicationActor);
IMPLEMENT_CLASS(USeqAct_CrowdSpawner);

static_assert(sizeof(ACrowdAgent) == 0x23c);
static_assert(offsetof(ACrowdAgent, Spawner) == 0x1c0);
static_assert(offsetof(ACrowdAgent, AgentState) == 0x1c4);
static_assert(offsetof(ACrowdAgent, EndActionTime) == 0x1c8);
static_assert(offsetof(ACrowdAgent, NextActionTime) == 0x1cc);
static_assert(offsetof(ACrowdAgent, VelDamping) == 0x1d0);
static_assert(offsetof(ACrowdAgent, SkeletalMeshComponent) == 0x1f4);
static_assert(offsetof(ACrowdAgent, ActionBlendNode) == 0x1fc);
static_assert(offsetof(ACrowdAgent, ActionSeqNode) == 0x200);
static_assert(offsetof(ACrowdAgent, NearestPath) == 0x238);
static_assert(sizeof(ACrowdReplicationActor) == 0x1cc);
static_assert(offsetof(ACrowdReplicationActor, Spawner) == 0x1c0);
static_assert(offsetof(ACrowdReplicationActor, DestroyAllCount) == 0x1c8);
static_assert(sizeof(USeqAct_CrowdSpawner) == 0x2d4);
static_assert(offsetof(USeqAct_CrowdSpawner, AssignedMoveTargets) == 0x104);
static_assert(offsetof(USeqAct_CrowdSpawner, SpawnLocs) == 0x110);
static_assert(offsetof(USeqAct_CrowdSpawner, SafeSpawnLocs) == 0x11c);
static_assert(offsetof(USeqAct_CrowdSpawner, SpawnLocsHiddenTimes) == 0x138);
static_assert(offsetof(USeqAct_CrowdSpawner, CachedPC) == 0x144);
static_assert(offsetof(USeqAct_CrowdSpawner, SpawnRate) == 0x150);
static_assert(offsetof(USeqAct_CrowdSpawner, MinVelDamping) == 0x18c);
static_assert(offsetof(USeqAct_CrowdSpawner, ActionInterval) == 0x1b0);
static_assert(offsetof(USeqAct_CrowdSpawner, ActionAnimNames) == 0x1e8);
static_assert(offsetof(USeqAct_CrowdSpawner, SpawnAnimName) == 0x20c);
static_assert(offsetof(USeqAct_CrowdSpawner, DeathAnimNames) == 0x214);
static_assert(offsetof(USeqAct_CrowdSpawner, SpawnedList) == 0x2b4);
static_assert(offsetof(USeqAct_CrowdSpawner, RepActor) == 0x2d0);

void ACrowdAgent::TickSpecial(FLOAT DeltaSeconds)
{
	if (Spawner != NULL)
	{
		Spawner->UpdateAgentMovement(this, DeltaSeconds);
	}
	else
	{
		GWorld->DestroyActor(this, FALSE, TRUE);
	}
}

void ACrowdAgent::PlayDeath()
{
	AgentState = EAMS_Idle;
	if (Spawner->DeathAnimNames.Num() != 0 && ActionSeqNode != NULL && ActionBlendNode != NULL)
	{
		ActionSeqNode->SetAnim(Spawner->DeathAnimNames(appRand() % Spawner->DeathAnimNames.Num()));
		ActionSeqNode->PlayAnim(FALSE, 1.0f, 0.0f);
		ActionBlendNode->SetBlendTarget(1.0f, Spawner->ActionBlendTime);
	}
	bRotateToTargetRot = FALSE;
	EndActionTime = BIG_NUMBER;
}

UBOOL ACrowdAgent::ShouldTrace(UPrimitiveComponent* Primitive, AActor* SourceActor, DWORD TraceFlags)
{
	if (SourceActor != NULL && SourceActor->IsA(AWeapon::StaticClass()) && SourceActor->Instigator == NULL)
	{
		return FALSE;
	}
	return Super::ShouldTrace(Primitive, SourceActor, TraceFlags);
}

INT* ACrowdReplicationActor::GetOptimizedRepList(BYTE* Recent, FPropertyRetirement* Retire, INT* Ptr,
	UPackageMap* Map, UActorChannel* Channel)
{
	Ptr = Super::GetOptimizedRepList(Recent, Retire, Ptr, Map, Channel);
	DOREP(CrowdReplicationActor, Spawner);
	DOREP(CrowdReplicationActor, bSpawningActive);
	DOREP(CrowdReplicationActor, DestroyAllCount);
	return Ptr;
}

void USeqAct_CrowdSpawner::ApplySpawnInputs()
{
	if (InputLinks(0).bHasImpulse)
	{
		bSpawningActive = TRUE;
	}
	else if (InputLinks(1).bHasImpulse)
	{
		bSpawningActive = FALSE;
	}
	else if (InputLinks(2).bHasImpulse)
	{
		KillAgents();
		bSpawningActive = FALSE;
	}
}

void USeqAct_CrowdSpawner::Activated()
{
	ApplySpawnInputs();
	if (!InputLinks(0).bHasImpulse)
	{
		return;
	}

	TotalSpawnNum = 0;
	Remainder = appFrand();
	SpawnLocsHiddenTimes.Empty();
	SpawnLocs.Empty();
	TArray<UObject**> Values;
	GetObjectVars(Values, TEXT("Target"));
	for (INT Index = 0; Index < Values.Num(); ++Index)
	{
		AActor* SpawnLoc = Cast<AActor>(*Values(Index));
		if (SpawnLoc != NULL)
		{
			AController* Controller = Cast<AController>(SpawnLoc);
			if (Controller && Controller->Pawn)
			{
				SpawnLoc = Controller->Pawn;
			}
			SpawnLocs.AddItem(SpawnLoc);
			SpawnLocsHiddenTimes.AddItem(BIG_NUMBER);
		}
	}

	AssignedMoveTargets.Empty();
	Values.Empty();
	GetObjectVars(Values, TEXT("Attractors"));
	for (INT Index = 0; Index < Values.Num(); ++Index)
	{
		if (Values(Index) != NULL)
		{
			ACrowdAttractor* Attractor = Cast<ACrowdAttractor>(*Values(Index));
			if (Attractor && Attractor->Mode == ACrowdAttractor::ECAM_MoveTarget)
			{
				AssignedMoveTargets.AddItem(Attractor);
			}
		}
	}

	SafeSpawnLocs.Empty();
	Values.Empty();
	GetObjectVars(Values, TEXT("SafeLoc"));
	for (INT Index = 0; Index < Values.Num(); ++Index)
	{
		AActor* SpawnLoc = Cast<AActor>(*Values(Index));
		if (SpawnLoc != NULL)
		{
			AController* Controller = Cast<AController>(SpawnLoc);
			if (Controller && Controller->Pawn)
			{
				SpawnLoc = Controller->Pawn;
			}
			SafeSpawnLocs.AddItem(SpawnLoc);
		}
	}

	CachedPC = NULL;
	for (INT Index = 0; Index < GEngine->GamePlayers.Num(); ++Index)
	{
		ULocalPlayer* Player = GEngine->GamePlayers(Index);
		if (Player != NULL)
		{
			CachedPC = Cast<APlayerController>(Player->Actor);
			if (CachedPC != NULL)
			{
				HalfCameraFOVCosine = appCos(CachedPC->PlayerCamera->CameraCache.POV.FOV * (1.0f / 360.0f) * PI);
				break;
			}
		}
	}
}

void USeqAct_CrowdSpawner::KillAgents()
{
	for (INT Index = 0; Index < SpawnedList.Num(); ++Index)
	{
		if (ACrowdAgent* Agent = SpawnedList(Index))
		{
			GWorld->DestroyActor(Agent, FALSE, TRUE);
		}
	}

	SpawnedList.Empty();
	if (GWorld->GetNetMode() != NM_Client && RepActor != NULL)
	{
		++RepActor->DestroyAllCount;
		RepActor->bNetDirty = TRUE;
	}
}

void USeqAct_CrowdSpawner::CleanUp()
{
	if (RepActor != NULL)
	{
		GWorld->DestroyActor(RepActor, FALSE, TRUE);
		RepActor = NULL;
	}
	KillAgents();
}

void USeqAct_CrowdSpawner::UpdateSpawning(FLOAT DeltaSeconds)
{
	UpdateOp(DeltaSeconds);
}

ACrowdAgent* USeqAct_CrowdSpawner::eventSpawnAgent(AActor* SpawnLoc)
{
	struct FSpawnAgentParams
	{
		AActor* SpawnLoc;
		ACrowdAgent* ReturnValue;
	};
	FSpawnAgentParams Params = { SpawnLoc, NULL };
	ProcessEvent(FindFunctionChecked(FName(TEXT("SpawnAgent"), FNAME_Find)), &Params);
	return Params.ReturnValue;
}

void USeqAct_CrowdSpawner::InitializeSpawnedAgent(ACrowdAgent* Agent)
{
	if (SpawnAnimName != NAME_None && Agent->ActionSeqNode != NULL && Agent->ActionBlendNode != NULL)
	{
		Agent->AgentState = ACrowdAgent::EAMS_Idle;
		Agent->ActionSeqNode->SetAnim(SpawnAnimName);
		Agent->ActionSeqNode->PlayAnim(FALSE, 1.0f, 0.0f);
		Agent->bRotateToTargetRot = FALSE;
		Agent->ActionBlendNode->SetBlendTarget(1.0f, 0.0f);
		const FLOAT AnimTime = Agent->ActionSeqNode->GetAnimPlaybackLength();
		Agent->EndActionTime = GWorld->GetTimeSeconds() + AnimTime;
		Agent->ActionSeqNode->RootBoneOption[0] = RBA_Translate;
		Agent->ActionSeqNode->RootBoneOption[1] = RBA_Translate;
		Agent->ActionSeqNode->RootBoneOption[2] = RBA_Translate;
		Agent->SkeletalMeshComponent->RootMotionMode = RMM_Translate;
	}
	else if (ActionAnimNames.Num() > 0)
	{
		const FLOAT Interval = ActionInterval.GetValue(0.0f, NULL);
		Agent->NextActionTime = GWorld->GetTimeSeconds() + Interval;
	}

	if (VariableLinks.Num() > 1)
	{
		FSeqVarLink& CrowdLink = VariableLinks(1);
		for (INT Index = 0; Index < CrowdLink.LinkedVariables.Num(); ++Index)
		{
			if (USeqVar_Object* Variable = Cast<USeqVar_Object>(CrowdLink.LinkedVariables(Index)))
			{
				Variable->ObjValue = Agent;
			}
		}
	}
}

UBOOL USeqAct_CrowdSpawner::UpdateOp(FLOAT DeltaSeconds)
{
	ApplySpawnInputs();
	InputLinks(0).bHasImpulse = FALSE;
	InputLinks(1).bHasImpulse = FALSE;
	InputLinks(2).bHasImpulse = FALSE;

	if (GWorld->GetNetMode() != NM_Client)
	{
		if (RepActor == NULL)
		{
			RepActor = static_cast<ACrowdReplicationActor*>(GWorld->SpawnActor(ACrowdReplicationActor::StaticClass(),
				NAME_None, FVector(0.0f, 0.0f, 0.0f), FRotator(0, 0, 0)));
			RepActor->Spawner = this;
		}
		if (RepActor->bSpawningActive != bSpawningActive)
		{
			RepActor->bSpawningActive = bSpawningActive;
			RepActor->bNetDirty = TRUE;
		}
	}

	for (INT Index = 0; Index < SpawnedList.Num(); ++Index)
	{
		if (SpawnedList(Index) == NULL || SpawnedList(Index)->bDeleteMe)
		{
			SpawnedList.Remove(Index--);
		}
	}
	if (!bSpawningActive)
	{
		return TRUE;
	}
	if (SpawnedList.Num() >= SpawnNum)
	{
		return FALSE;
	}
	if (SpawnLocs.Num() == 0)
	{
		return TRUE;
	}

	UBOOL bUseSpawnLocs = TotalSpawnNum < SpawnNum;
	if (CachedPC != NULL)
	{
		const FTPOV& Camera = CachedPC->PlayerCamera->CameraCache.POV;
		const FVector ViewDirection = Camera.Rotation.Vector();
		for (INT Index = 0; Index < SpawnLocs.Num(); ++Index)
		{
			const FVector CameraToSpawn = SpawnLocs(Index)->Location - Camera.Location;
			const FVector Direction = CameraToSpawn / appSqrt(CameraToSpawn.SizeSquared());
			FLOAT& HiddenTime = SpawnLocsHiddenTimes(Index);
			if ((ViewDirection | Direction) <= HalfCameraFOVCosine)
			{
				HiddenTime = Clamp(HiddenTime + DeltaSeconds, 0.0f, BIG_NUMBER);
				if (HiddenTime >= RespawnHiddenTime)
				{
					bUseSpawnLocs = TRUE;
				}
			}
			else
			{
				HiddenTime = 0.0f;
			}
		}
	}

	Remainder += SpawnRate * DeltaSeconds;
	while (Remainder > 1.0f)
	{
		if (SpawnedList.Num() >= SpawnNum || HasDeferredRenderCommands())
		{
			return FALSE;
		}

		AActor* SpawnLoc;
		if (bUseSpawnLocs)
		{
			INT Index = appRand() % SpawnLocs.Num();
			const INT FirstIndex = Index;
			while (SpawnLocsHiddenTimes(Index) < RespawnHiddenTime && TotalSpawnNum >= SpawnNum)
			{
				Index = (Index + 1) % SpawnLocs.Num();
				if (Index == FirstIndex)
				{
					break;
				}
			}
			SpawnLoc = SpawnLocs(Index);
		}
		else
		{
			if (SafeSpawnLocs.Num() == 0)
			{
				Remainder = Min(Remainder, 0.99f);
				return FALSE;
			}
			SpawnLoc = SafeSpawnLocs(appRand() % SafeSpawnLocs.Num());
		}

		if (ACrowdAgent* Agent = eventSpawnAgent(SpawnLoc))
		{
			if (TotalSpawnNum < MAXINT)
			{
				++TotalSpawnNum;
			}
			SpawnedList.AddItem(Agent);
			InitializeSpawnedAgent(Agent);
		}
		Remainder -= 1.0f;
	}
	return FALSE;
}

void USeqAct_CrowdSpawner::SetVelDampingRange(FLOAT MinDamping, FLOAT MaxDamping)
{
	MaxVelDamping = MaxDamping;
	MinVelDamping = MinDamping;
	for (INT Index = 0; Index < SpawnedList.Num(); ++Index)
	{
		if (ACrowdAgent* Agent = SpawnedList(Index))
		{
			Agent->VelDamping = (MaxDamping - MinDamping) * appFrand() + MinDamping;
		}
	}
}

namespace
{
FVector ProjectOntoCrowdPath(const FVector& Location, const FVector& Start, const FVector& End)
{
	const FVector Segment = End - Start;
	const FLOAT Alpha = -((Start - Location) | Segment) / Segment.SizeSquared();
	// An unordered ratio on a degenerate path selects its start, as in the native clamp.
	return Start + Segment * (Alpha >= 0.0f ? Min(Alpha, 1.0f) : 0.0f);
}

UReachSpec* FindNearestCrowdPath(const FVector& Location, UClass* NodeClass, FLOAT PathDistance)
{
	TArray<FNavigationOctreeObject*> Objects;
	GWorld->NavigationOctree->RadiusCheck(Location, 2.0f * PathDistance, Objects);
	UReachSpec* BestPath = NULL;
	FLOAT BestDistanceSquared = BIG_NUMBER;
	for (INT Index = 0; Index < Objects.Num(); ++Index)
	{
		UReachSpec* Path = Objects(Index)->GetOwner<UReachSpec>();
		if (Path && Path->Start && Path->Start->IsA(NodeClass) && Path->End.Actor)
		{
			const FVector PathPoint = ProjectOntoCrowdPath(Location, Path->Start->Location, Path->End->Location);
			const FLOAT DistanceSquared = (PathPoint - Location).SizeSquared();
			if (DistanceSquared < BestDistanceSquared)
			{
				BestDistanceSquared = DistanceSquared;
				BestPath = Path;
			}
		}
	}
	return BestPath;
}

UBOOL GetCrowdPathCorrection(UReachSpec* Path, const FVector& Location, FLOAT PathDistance, FVector& Steering)
{
	Steering = FVector(0.0f, 0.0f, 0.0f);
	if (Path && Path->Start && Path->End.Actor)
	{
		const FVector& Start = Path->Start->Location;
		const FVector& End = Path->End->Location;
		Steering = ProjectOntoCrowdPath(Location, Start, End) - Location;
		if (Steering.Size() <= PathDistance)
		{
			Steering = (Start - End).SafeNormal();
			return FALSE;
		}
		Steering.Normalize();
	}
	return TRUE;
}

UBOOL ContainsCrowdMoveTarget(const TArray<FVector>& Targets, const FVector& CurrentTarget)
{
	for (INT Index = 0; Index < Targets.Num(); ++Index)
	{
		const FVector Delta = Targets(Index) - CurrentTarget;
		if (Abs(Delta.X) < 0.0001 && Abs(Delta.Y) < 0.0001 && Abs(Delta.Z) < 0.0001)
		{
			return TRUE;
		}
	}
	return FALSE;
}

INT CrowdYawDelta(INT TargetYaw, INT CurrentYaw)
{
	INT Delta = TargetYaw - CurrentYaw;
	if (Delta > 32768)
	{
		Delta -= 65536;
	}
	else if (Delta < -32768)
	{
		Delta += 65536;
	}
	return Delta;
}

UBOOL ConformCrowdDestination(const USeqAct_CrowdSpawner& Spawner, ACrowdAgent& Agent, const FVector& Destination)
{
	FLOAT BestTime = 1.0f;
	const FVector Extent(0.0f, 0.0f, Spawner.ConformTraceDist);
	const FLOAT TraceBottom = Destination.Z - Extent.Z;
	FLOAT BestZ = TraceBottom;
	APhysicsVolume* PainVolume = NULL;
	{
		FMemMark Mark(GMainThreadMemStack);
		const DWORD Flags = TRACE_Level | TRACE_Volumes | (Spawner.bConformToWorld ? TRACE_World : 0);
		for (FCheckResult* Hit = GWorld->MultiLineCheck(GMainThreadMemStack, Destination - Extent,
			Destination + Extent, FVector(0.0f, 0.0f, 0.0f), Flags, &Agent); Hit; Hit = Hit->GetNext())
		{
			if (!Hit->Actor)
			{
				continue;
			}
			if (AVolume* Volume = Hit->Actor->GetAVolume())
			{
				APhysicsVolume* PhysicsVolume = Cast<APhysicsVolume>(Volume);
				if (PhysicsVolume && PhysicsVolume->bPainCausing)
				{
					PainVolume = PhysicsVolume;
					break;
				}
			}
			else if (Hit->Time < BestTime)
			{
				BestTime = Hit->Time;
				BestZ = Hit->Location.Z;
			}
		}
	}

	if (PainVolume)
	{
		if (PainVolume->bCrowdAgentsPlayDeathAnim)
		{
			Agent.PlayDeath();
		}
		else
		{
			Agent.LifeSpan = 0.01f;
		}
		return FALSE;
	}
	if (BestTime < 0.0001)
	{
		Agent.LifeSpan = 0.01f;
		BestZ = Destination.Z;
	}
	Agent.bTargetZPosInitialized = TRUE;
	Agent.InterpZTranslation = (BestZ - Destination.Z) / FLOAT(Spawner.ConformTraceInterval);
	return TRUE;
}
}

void ACrowdAgent::eventSpawnActionEffect(FVector ActionTarget)
{
	struct FSpawnActionEffectParams
	{
		FVector ActionTarget;
	};
	FSpawnActionEffectParams Params = { ActionTarget };
	ProcessEvent(FindFunctionChecked(FName(TEXT("SpawnActionEffect"), FNAME_Find)), &Params);
}

void ACrowdAgent::PlayAction(UBOOL bHasTarget, const FVector& ActionTarget)
{
	AgentState = EAMS_Idle;
	if (ActionSeqNode)
	{
		if (bHasTarget)
		{
			if (Spawner->TargetActions.Num() > 0)
			{
				const INT Index = appRand() % Spawner->TargetActions.Num();
				ActionSeqNode->SetAnim(Spawner->TargetActions(Index).AnimName);
				ActionSeqNode->PlayAnim(FALSE, 1.0f, 0.0f);
				if (Spawner->TargetActions(Index).bFireEffects)
				{
					eventSpawnActionEffect(ActionTarget);
				}
			}
			ToTargetRot = (ActionTarget - Location).Rotation();
			ToTargetRot.Pitch = 0;
			bRotateToTargetRot = TRUE;
		}
		else
		{
			if (Spawner->ActionAnimNames.Num() > 0)
			{
				ActionSeqNode->SetAnim(Spawner->ActionAnimNames(appRand() % Spawner->ActionAnimNames.Num()));
				ActionSeqNode->PlayAnim(FALSE, 1.0f, 0.0f);
			}
			bRotateToTargetRot = FALSE;
		}
	}

	if (ActionBlendNode)
	{
		ActionBlendNode->SetBlendTarget(1.0f, Spawner->ActionBlendTime);
	}
	const FLOAT Duration = Spawner->ActionDuration.GetValue(0.0f, NULL);
	EndActionTime = GWorld->GetTimeSeconds() + Duration;
}

void ACrowdAgent::ResumeMovement()
{
	AgentState = EAMS_Move;
	if (ActionSeqNode)
	{
		ActionSeqNode->RootBoneOption[0] = RBA_Default;
		ActionSeqNode->RootBoneOption[1] = RBA_Default;
		ActionSeqNode->RootBoneOption[2] = RBA_Default;
		SkeletalMeshComponent->RootMotionMode = RMM_Ignore;
	}
}

void USeqAct_CrowdSpawner::UpdateAgentMovement(ACrowdAgent* Agent, FLOAT DeltaSeconds)
{
	DeltaSeconds = DeltaSeconds < 0.033f ? DeltaSeconds : 0.033f;
	if (++Agent->AwareUpdateFrameCount >= AwareUpdateInterval)
	{
		Agent->AwareUpdateFrameCount = 0;
		Agent->NearbyAgents.Reset();
		{
			FMemMark Mark(GMainThreadMemStack);
			for (FCheckResult* Hit = GWorld->Hash->ActorOverlapCheck(GMainThreadMemStack, Agent,
				Agent->Location, AwareRadius); Hit; Hit = Hit->GetNext())
			{
				if (ACrowdAgent* Neighbor = Cast<ACrowdAgent>(Hit->Actor))
				{
					Agent->NearbyAgents.AddItem(Neighbor);
				}
			}
		}
		Agent->NearestPath = FindNearestCrowdPath(Agent->Location, CrowdNodeClass, PathDistance);
	}

	FLOAT BestAttraction = -BIG_NUMBER;
	TArray<FVector> MoveTargets;
	FLOAT NearestActionDistance = BIG_NUMBER;
	FVector ActionTarget(0.0f, 0.0f, 0.0f);
	UBOOL bHasActionTarget = FALSE;
	for (INT Index = 0; Index < AssignedMoveTargets.Num(); ++Index)
	{
		const ACrowdAttractor* Attractor = AssignedMoveTargets(Index);
		if (!Attractor || !Attractor->bAttractorEnabled)
		{
			continue;
		}
		const FLOAT Distance = (Attractor->Location - Agent->Location).Size();
		const FLOAT Radius = Attractor->CylinderComponent->CollisionRadius;
		if (Attractor->bKillWhenReached && Distance < Attractor->KillDist)
		{
			Agent->LifeSpan = 0.01f;
		}
		if (Distance <= Radius)
		{
			const FLOAT Attraction = Abs(Attractor->bAttractionFalloff ?
				(1.0f - Distance / Radius) * Attractor->Attraction : Attractor->Attraction);
			if (Attraction > BestAttraction + 0.0001)
			{
				MoveTargets.Reset();
				MoveTargets.AddItem(Attractor->Location);
				BestAttraction = Attraction;
			}
			else if (Abs(Attraction - BestAttraction) < 0.0001)
			{
				MoveTargets.AddItem(Attractor->Location);
			}
		}
		if (Attractor->bActionAtThisAttractor && Distance < Radius / Attractor->ActionRadiusScale &&
			Distance < NearestActionDistance)
		{
			NearestActionDistance = Distance;
			ActionTarget = Attractor->ActionTarget ? Attractor->ActionTarget->Location : Attractor->Location;
			bHasActionTarget = TRUE;
		}
	}

	FVector NeighborVelocity(0.0f, 0.0f, 0.0f);
	FVector Acceleration(0.0f, 0.0f, 0.0f);
	INT NeighborCount = 0;
	for (INT Index = 0; Index < Agent->NearbyAgents.Num(); ++Index)
	{
		const ACrowdAgent* Neighbor = Agent->NearbyAgents(Index);
		if (!Neighbor)
		{
			continue;
		}
		++NeighborCount;
		NeighborVelocity.X += Neighbor->Velocity.X;
		NeighborVelocity.Y += Neighbor->Velocity.Y;
		const FVector Offset = Neighbor->Location - Agent->Location;
		const FLOAT Distance = Offset.Size();
		const FLOAT Separation = AvoidOtherRadius - Distance;
		if (Separation > 0.0f)
		{
			const FLOAT Weight = Separation / AvoidOtherRadius;
			const FVector Direction = Offset * (1.0f / Distance);
			Acceleration.X -= Direction.X * Weight * AvoidOtherStrength;
			Acceleration.Y -= Direction.Y * Weight * AvoidOtherStrength;
		}
	}
	if (NeighborCount > 0)
	{
		NeighborVelocity *= 1.0f / FLOAT(NeighborCount);
	}
	FVector Steering = (NeighborVelocity - Agent->Velocity) * MatchVelStrength;
	Steering.Z = 0.0f;
	FVector ToAttractor(0.0f, 0.0f, 0.0f);
	if (MoveTargets.Num() > 0)
	{
		if (!ContainsCrowdMoveTarget(MoveTargets, Agent->CurrentMoveTargetPos))
		{
			Agent->CurrentMoveTargetPos = MoveTargets(appRand() % MoveTargets.Num());
		}
		ToAttractor = (Agent->CurrentMoveTargetPos - Agent->Location).SafeNormal();
		Steering.X += ToAttractor.X * ToAttractorStrength;
		Steering.Y += ToAttractor.Y * ToAttractorStrength;
	}

	FVector PathSteering;
	if (GetCrowdPathCorrection(Agent->NearestPath, Agent->Location, PathDistance, PathSteering))
	{
		Acceleration.X += PathSteering.X * ToPathStrength;
		Acceleration.Y += PathSteering.Y * ToPathStrength;
	}
	else
	{
		const FLOAT Strength = (PathSteering | ToAttractor) > 0.0f ? FollowPathStrength : -FollowPathStrength;
		Steering.X += PathSteering.X * Strength;
		Steering.Y += PathSteering.Y * Strength;
	}

	// The same pre-integration speed drives damping and the authored speed blend.
	const FLOAT Speed = Agent->Velocity.Size();
	Acceleration.X -= Speed * Agent->Velocity.X * Agent->VelDamping;
	Acceleration.Y -= Speed * Agent->Velocity.Y * Agent->VelDamping;
	if (bHasActionTarget && !Agent->bHadNearbyTarget && TargetActions.Num() > 0)
	{
		const FLOAT Interval = TargetActionInterval.GetValue(0.0f, NULL);
		Agent->NextActionTime = GWorld->GetTimeSeconds() + Interval;
	}

	if (Agent->AgentState == ACrowdAgent::EAMS_Idle)
	{
		if (GWorld->GetTimeSeconds() > Agent->EndActionTime)
		{
			if (Agent->ActionBlendNode)
			{
				Agent->ActionBlendNode->SetBlendTarget(0.0f, ActionBlendTime);
			}
			Agent->ResumeMovement();
			if (bHasActionTarget ? TargetActions.Num() > 0 : ActionAnimNames.Num() > 0)
			{
				const FLOAT Interval = bHasActionTarget ? TargetActionInterval.GetValue(0.0f, NULL) :
					ActionInterval.GetValue(0.0f, NULL);
				Agent->NextActionTime = GWorld->GetTimeSeconds() + Interval;
			}
		}
	}
	else if (GWorld->GetTimeSeconds() - Agent->EndActionTime > ReActionDelay &&
		GWorld->GetTimeSeconds() > Agent->NextActionTime)
	{
		Agent->PlayAction(bHasActionTarget, ActionTarget);
	}
	else
	{
		Agent->ResumeMovement();
	}

	if (Agent->SpeedBlendNode)
	{
		const FLOAT Weight = (Speed - SpeedBlendStart) / (SpeedBlendEnd - SpeedBlendStart);
		Agent->SpeedBlendNode->SetBlendTarget(Weight >= 0.0f ? Min(Weight, 1.0f) : 0.0f, 0.0f);
	}

	if (Agent->AgentState == ACrowdAgent::EAMS_Idle)
	{
		Agent->Velocity = FVector(0.0f, 0.0f, 0.0f);
		if (Agent->bRotateToTargetRot)
		{
			FRotator NewRotation = Agent->Rotation;
			const INT Yaw = CrowdYawDelta(Agent->ToTargetRot.Yaw, NewRotation.Yaw);
			NewRotation.Yaw += _mm_cvt_ss2si(_mm_set_ss(FLOAT(Yaw) * RotateToTargetSpeed));
			Agent->SetRotation(NewRotation);
		}
	}
	else
	{
		Agent->Velocity += (Acceleration + Steering) * DeltaSeconds;
		FVector Destination = Agent->Location + Agent->Velocity * DeltaSeconds;
		if (++Agent->ConformTraceFrameCount >= ConformTraceInterval && (bConformToBSP || bConformToWorld))
		{
			Agent->ConformTraceFrameCount = 0;
			if (!ConformCrowdDestination(*this, *Agent, Destination))
			{
				return;
			}
		}
		if (bConformToBSP || bConformToWorld)
		{
			Destination.Z += Agent->InterpZTranslation;
		}

		const INT TargetYaw = Agent->Velocity.Rotation().Yaw;
		const INT Yaw = CrowdYawDelta(TargetYaw, Agent->Rotation.Yaw);
		const INT MaxYawStep = _mm_cvt_ss2si(_mm_set_ss(MaxYawRate * DeltaSeconds));
		const INT YawStep = Min(Max(Yaw, -MaxYawStep), MaxYawStep);
		const FRotator NewRotation(0, Agent->Rotation.Yaw + YawStep, 0);
		FCheckResult Hit(1.0f);
		GWorld->MoveActor(Agent, Destination - Agent->Location, NewRotation, 0, Hit);
	}

	Agent->bHadNearbyTarget = bHasActionTarget;
}

namespace
{
const Native* FindCrowdAgentNative(const TCHAR* Name)
{
	static const Native PlayDeath = static_cast<Native>(&ACrowdAgent::execPlayDeath);
	return appStrcmp(Name, TEXT("intACrowdAgentexecPlayDeath")) == 0 ? &PlayDeath : NULL;
}

const Native* FindCrowdSpawnerNative(const TCHAR* Name)
{
	static const Native KillAgents = static_cast<Native>(&USeqAct_CrowdSpawner::execKillAgents);
	static const Native UpdateSpawning = static_cast<Native>(&USeqAct_CrowdSpawner::execUpdateSpawning);
	if (appStrcmp(Name, TEXT("intUSeqAct_CrowdSpawnerexecKillAgents")) == 0)
	{
		return &KillAgents;
	}
	return appStrcmp(Name, TEXT("intUSeqAct_CrowdSpawnerexecUpdateSpawning")) == 0 ? &UpdateSpawning : NULL;
}
}

namespace UE3::RetailEngine
{
UClass* StaticClassCrowdReplicationActor() { return ACrowdReplicationActor::StaticClass(); }
}

void InitializeRetailCrowdAgentRegistrant(INT& Lookup)
{
	ACrowdAgent::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindCrowdAgentNative);
}

void InitializeRetailSeqAct_CrowdSpawnerRegistrant(INT& Lookup)
{
	USeqAct_CrowdSpawner::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindCrowdSpawnerNative);
}
