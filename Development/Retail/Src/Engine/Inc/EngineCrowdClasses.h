#pragma once

#include "EngineSequenceClassesProfile.h"

class UAnimNodeBlend;
class USeqAct_CrowdSpawner;

class ACrowdAttractor : public AActor
{
public:
	FLOAT Attraction;
	BITFIELD bAttractorEnabled : 1;
	BITFIELD bAttractionFalloff : 1;
	BITFIELD bActionAtThisAttractor : 1;
	BITFIELD bKillWhenReached : 1;
	FLOAT ActionRadiusScale;
	UCylinderComponent* CylinderComponent;
	FLOAT AttractionRadius;
	FLOAT AttractionHeight;
	FLOAT KillDist;
	AActor* ActionTarget;

	enum ECrowdAttractorMode
	{
		ECAM_MoveTarget,
		ECAM_Repulsor,
		ECAM_MAX,
	};
	BYTE Mode;

	void PostLoad() override;
	void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
	void EditorApplyScale(const FVector& DeltaScale, const FMatrix& ScaleMatrix, const FVector* PivotLocation,
		UBOOL bAltDown, UBOOL bShiftDown, UBOOL bCtrlDown) override;

	DECLARE_BASE_CLASS(ACrowdAttractor, AActor, CLASS_Placeable, CASTCLASS_None, Engine)
	DECLARE_SERIALIZER_AND_DTOR(ACrowdAttractor)
	enum { IsIntrinsic = 0 };
	static void InternalConstructor(void* Mem) { new (static_cast<EInternal*>(Mem)) ACrowdAttractor; }
	static const TCHAR* StaticConfigName() { return TEXT("Engine"); }
};

class ACrowdAgent : public AActor
{
public:
	enum EAgentMoveState
	{
		EAMS_Move,
		EAMS_Idle,
		EAMS_MAX,
	};

	USeqAct_CrowdSpawner* Spawner;
	BYTE AgentState;
	FLOAT EndActionTime;
	FLOAT NextActionTime;
	FLOAT VelDamping;
	FRotator ToTargetRot;
	BITFIELD bRotateToTargetRot : 1;
	BITFIELD bHadNearbyTarget : 1;
	BITFIELD bTargetZPosInitialized : 1;
	FVector CurrentMoveTargetPos;
	FLOAT InterpZTranslation;
	USkeletalMeshComponent* SkeletalMeshComponent;
	UAnimNodeBlend* SpeedBlendNode;
	UAnimNodeBlend* ActionBlendNode;
	UAnimNodeSequence* ActionSeqNode;
	UAnimNodeSequence* WalkSeqNode;
	UAnimNodeSequence* RunSeqNode;
	UAnimTree* AgentTree;
	INT Health;
	ULightEnvironmentComponent* LightEnvironment;
	INT ConformTraceFrameCount;
	INT AwareUpdateFrameCount;
	TArrayNoInit<ACrowdAgent*> NearbyAgents;
	TArrayNoInit<ACrowdAttractor*> RelevantAttractors;
	UReachSpec* NearestPath;

	void TickSpecial(FLOAT DeltaSeconds) override;
	UBOOL ShouldTrace(UPrimitiveComponent* Primitive, AActor* SourceActor, DWORD TraceFlags) override;
	virtual void PlayDeath();
	DECLARE_FUNCTION(execPlayDeath)
	{
		P_FINISH;
		PlayDeath();
	}

	DECLARE_BASE_CLASS(ACrowdAgent, AActor, CLASS_Placeable, CASTCLASS_None, Engine)
	DECLARE_SERIALIZER_AND_DTOR(ACrowdAgent)
	enum { IsIntrinsic = 0 };
	static void InternalConstructor(void* Mem) { new (static_cast<EInternal*>(Mem)) ACrowdAgent; }
	static const TCHAR* StaticConfigName() { return TEXT("Engine"); }
private:
	friend class USeqAct_CrowdSpawner;
	void PlayAction(UBOOL bHasTarget, const FVector& ActionTarget);
	void ResumeMovement();
	void eventSpawnActionEffect(FVector ActionTarget);
};

class ACrowdReplicationActor : public AActor
{
public:
	USeqAct_CrowdSpawner* Spawner;
	BITFIELD bSpawningActive : 1;
	INT DestroyAllCount;

	INT* GetOptimizedRepList(BYTE* Recent, FPropertyRetirement* Retire, INT* Ptr,
		UPackageMap* Map, UActorChannel* Channel) override;

	DECLARE_BASE_CLASS(ACrowdReplicationActor, AActor, CLASS_NativeReplication, CASTCLASS_None, Engine)
	DECLARE_SERIALIZER_AND_DTOR(ACrowdReplicationActor)
	enum { IsIntrinsic = 0 };
	static void InternalConstructor(void* Mem) { new (static_cast<EInternal*>(Mem)) ACrowdReplicationActor; }
	static const TCHAR* StaticConfigName() { return TEXT("Engine"); }
};

struct FRandomCrowdAgentData
{
	USkeletalMesh* FlockMesh;
	UAnimTree* FlockAnimTree;
	TArrayNoInit<UMaterialInterface*> RandomMaterials;
};

struct FCrowdTargetActionInfo
{
	FName AnimName;
	BITFIELD bFireEffects : 1;
};

struct FCrowdAttachmentInfo
{
	UStaticMesh* StaticMesh;
	FLOAT Chance;
	FVector Scale3D;
};

struct FCrowdAttachmentList
{
	FName SocketName;
	TArrayNoInit<FCrowdAttachmentInfo> List;
};

class USeqAct_CrowdSpawner : public USeqAct_Latent
{
public:
	BITFIELD bSpawningActive : 1;
	BITFIELD bConformToBSP : 1;
	BITFIELD bConformToWorld : 1;
	BITFIELD bLineSpawner : 1;
	BITFIELD bSpawnAtEdge : 1;
	BITFIELD bFlockScaleUniform : 1;
	BITFIELD bDrawDebugInfo : 1;
	BITFIELD bEnableCrowdLightEnvironment : 1;
	FLOAT ConformTraceDist;
	INT ConformTraceInterval;
	FVector CollisionBoxScaling;
	TArrayNoInit<ACrowdAttractor*> AssignedMoveTargets;
	TArrayNoInit<AActor*> SpawnLocs;
	TArrayNoInit<AActor*> SafeSpawnLocs;
	TArrayNoInit<FRandomCrowdAgentData> RandomAgents;
	FLOAT RespawnHiddenTime;
	TArrayNoInit<FLOAT> SpawnLocsHiddenTimes;
	APlayerController* CachedPC;
	FLOAT HalfCameraFOVCosine;
	INT TotalSpawnNum;
	FLOAT SpawnRate;
	INT SpawnNum;
	FLOAT Radius;
	FLOAT Remainder;
	UClass* AgentClass;
	UClass* CrowdNodeClass;
	FLOAT AwareRadius;
	INT AwareUpdateInterval;
	FLOAT AvoidOtherStrength;
	FLOAT AvoidOtherRadius;
	FLOAT MatchVelStrength;
	FLOAT ToPathStrength;
	FLOAT FollowPathStrength;
	FLOAT PathDistance;
	FLOAT ToAttractorStrength;
	FLOAT MinVelDamping;
	FLOAT MaxVelDamping;
	FRawDistributionFloat ActionDuration;
	FRawDistributionFloat ActionInterval;
	FRawDistributionFloat TargetActionInterval;
	TArrayNoInit<FName> ActionAnimNames;
	TArrayNoInit<FName> TargetActionAnimNames;
	TArrayNoInit<FCrowdTargetActionInfo> TargetActions;
	FName SpawnAnimName;
	TArrayNoInit<FName> DeathAnimNames;
	FLOAT ActionBlendTime;
	FLOAT ReActionDelay;
	FLOAT RotateToTargetSpeed;
	FLOAT SpeedBlendStart;
	FLOAT SpeedBlendEnd;
	FLOAT AnimVelRate;
	FLOAT MaxYawRate;
	USkeletalMesh* FlockMesh;
	TArrayNoInit<USkeletalMesh*> FlockMeshes;
	TArrayNoInit<UMaterialInterface*> RandomMaterials;
	FVector FlockMeshMinScale3D;
	FVector FlockMeshMaxScale3D;
	TArrayNoInit<UAnimSet*> FlockAnimSets;
	FName WalkAnimName;
	TArrayNoInit<FName> WalkAnimNames;
	FName RunAnimName;
	TArrayNoInit<FName> RunAnimNames;
	UAnimTree* FlockAnimTree;
	INT Health;
	UParticleSystem* ExplosiveDeathEffect;
	FLOAT ExplosiveDeathEffectScale;
	TArrayNoInit<ACrowdAgent*> SpawnedList;
	FLightingChannelContainer FlockLighting;
	TArrayNoInit<FCrowdAttachmentList> Attachments;
	ACrowdReplicationActor* RepActor;

	void Activated() override;
	UBOOL UpdateOp(FLOAT DeltaSeconds) override;
	void CleanUp() override;
	virtual void KillAgents();
	virtual void UpdateSpawning(FLOAT DeltaSeconds);

	DECLARE_FUNCTION(execKillAgents)
	{
		P_FINISH;
		KillAgents();
	}
	DECLARE_FUNCTION(execUpdateSpawning)
	{
		P_GET_FLOAT(DeltaSeconds);
		P_FINISH;
		UpdateSpawning(DeltaSeconds);
	}

	void SetVelDampingRange(FLOAT MinDamping, FLOAT MaxDamping);
	void UpdateAgentMovement(ACrowdAgent* Agent, FLOAT DeltaSeconds);

	DECLARE_BASE_CLASS(USeqAct_CrowdSpawner, USeqAct_Latent, 0, CASTCLASS_None, Engine)
	DECLARE_SERIALIZER_AND_DTOR(USeqAct_CrowdSpawner)
	enum { IsIntrinsic = 0 };
	static void InternalConstructor(void* Mem) { new (static_cast<EInternal*>(Mem)) USeqAct_CrowdSpawner; }
	static const TCHAR* StaticConfigName() { return TEXT("Engine"); }

private:
	ACrowdAgent* eventSpawnAgent(AActor* SpawnLoc);
	void ApplySpawnInputs();
	void InitializeSpawnedAgent(ACrowdAgent* Agent);
};
