#include "EnginePrivate.h"
#include "EnginePhysicsClasses.h"
#include "EngineSequenceClassesProfile.h"
#include "UnActorRigidBodyContact.h"
#include "UnActorClothPhysics.h"

#if WITH_NOVODEX
#include "UnNovodexSupport.h"

static_assert(NX_SDK_VERSION_MAJOR == 2 && NX_SDK_VERSION_MINOR == 8 && NX_SDK_VERSION_BUGFIX == 0,
	"The retail rigid-body force path requires the PhysX 2.8.0 SDK.");

#include "UnActorRigidBodyForces.inl"
#endif

#include "UnActorClothPhysics.inl"
#include "UnPawnRagdoll.inl"
#include "UnPawnPushPhysics.inl"

IMPLEMENT_CLASS(USeqEvent_RigidBodyCollision);

static_assert(sizeof(FRigidBodyCollisionInfo) == 0x0c);
static_assert(sizeof(FRigidBodyContactInfo) == 0x3c);
static_assert(offsetof(FRigidBodyContactInfo, ContactVelocity) == 0x1c);
static_assert(sizeof(FCollisionImpactData) == 0x24);
static_assert(sizeof(Actor_eventRigidBodyCollision_Parms) == 0x30);
static_assert(offsetof(UPrimitiveComponent, ScriptRigidBodyCollisionThreshold) == 0x1b8);
static_assert(offsetof(URB_BodyInstance, PreviousVelocity) == 0x50);
static_assert(sizeof(USeqEvent_RigidBodyCollision) == 0xf8);
static_assert(offsetof(USeqEvent_RigidBodyCollision, MinCollisionVelocity) == 0xf4);

namespace UE3::RetailEngine
{
UClass* StaticClassSeqEvent_RigidBodyCollision()
{
	return USeqEvent_RigidBodyCollision::StaticClass();
}
}

URB_BodyInstance* UPrimitiveComponent::GetRootBodyInstance()
{
	return BodyInstance && BodyInstance->IsValidBodyInstance() ? BodyInstance : NULL;
}

URB_BodyInstance* USkeletalMeshComponent::GetRootBodyInstance()
{
	if (bUseSingleBodyPhysics)
	{
		return Super::GetRootBodyInstance();
	}
	if (PhysicsAssetInstance && PhysicsAssetInstance->Bodies.IsValidIndex(PhysicsAssetInstance->RootBodyIndex))
	{
		URB_BodyInstance* Root = PhysicsAssetInstance->Bodies(PhysicsAssetInstance->RootBodyIndex);
		return Root->IsValidBodyInstance() ? Root : NULL;
	}
	return NULL;
}

FRetailRigidBodyContactMotion ReadRetailRigidBodyContactMotion(const FRigidBodyCollisionInfo& Side, const FVector& ContactVelocity)
{
	URB_BodyInstance* Body = Side.Component ? Side.Component->GetRootBodyInstance() : NULL;
	return {Body, Body && !Body->PreviousVelocity.IsZero() ? Body->PreviousVelocity : ContactVelocity};
}

void AActor::OnRigidBodyCollision(const FRigidBodyCollisionInfo& MyInfo, const FRigidBodyCollisionInfo& OtherInfo, const FCollisionImpactData& RigidCollisionData)
{
	const FRigidBodyContactInfo& Contact = RigidCollisionData.ContactInfos(0);
	const FVector FirstVelocity = ReadRetailRigidBodyContactMotion(MyInfo, Contact.ContactVelocity[0]).Velocity;
	const FVector SecondVelocity = ReadRetailRigidBodyContactMotion(OtherInfo, Contact.ContactVelocity[1]).Velocity;
	const FLOAT ImpactVelocity = Abs((SecondVelocity - FirstVelocity) | Contact.ContactNormal);

	const UBOOL bFirstSide = MyInfo.Actor == this;
	const FRigidBodyCollisionInfo& Originator = bFirstSide ? MyInfo : OtherInfo;
	const FRigidBodyCollisionInfo& Instigator = bFirstSide ? OtherInfo : MyInfo;
	if (Originator.Actor == this && Originator.Component)
	{
		const FLOAT Threshold = Originator.Component->ScriptRigidBodyCollisionThreshold;
		if (Threshold > 0.0f && ImpactVelocity >= Threshold)
		{
			eventRigidBodyCollision(Originator.Component, Instigator.Component, RigidCollisionData, bFirstSide ? 0 : 1);
		}
	}

	for (INT Index = 0; Index < GeneratedEvents.Num(); ++Index)
	{
		if (USeqEvent_RigidBodyCollision* Event = Cast<USeqEvent_RigidBodyCollision>(GeneratedEvents(Index)))
		{
			Event->CheckRBCollisionActivate(Originator, Instigator, RigidCollisionData.ContactInfos, ImpactVelocity);
		}
	}
}

#include "UnSequenceRigidBodyCollision.inl"

void AActor::SyncActorToRBPhysics()
{
	if (!CollisionComponent)
	{
		return;
	}

	URB_BodyInstance* Instance = NULL;
	FMatrix ComponentTM;
	if (USkeletalMeshComponent* SkelComp = Cast<USkeletalMeshComponent>(CollisionComponent);
		SkelComp && !SkelComp->bUseSingleBodyPhysics)
	{
		if (!SkelComp->bSyncActorLocationToRootRigidBody)
		{
			Velocity = AngularVelocity = FVector(0.0f);
			return;
		}
		UPhysicsAssetInstance* Asset = SkelComp->PhysicsAssetInstance;
		if (!Asset || Asset->RootBodyIndex == INDEX_NONE)
		{
			return;
		}
		Instance = Asset->Bodies(Asset->RootBodyIndex);
		if (!Instance->IsValidBodyInstance())
		{
			return;
		}
		ComponentTM = FTranslationMatrix(Instance->GetUnrealWorldTM().GetOrigin());
	}
	else
	{
		Instance = CollisionComponent->BodyInstance;
		if (!Instance || !Instance->IsValidBodyInstance())
		{
			return;
		}
		ComponentTM = Instance->GetUnrealWorldTM();
	}

	Instance->PreviousVelocity = Instance->Velocity;
	Instance->Velocity = Instance->GetUnrealWorldVelocity();
	Velocity = Instance->Velocity;
	AngularVelocity = Instance->GetUnrealWorldAngularVelocity();

	const FMatrix RelativeComponentTM = CollisionComponent->LocalToWorld * LocalToWorld().Inverse();
	const FMatrix NewActorTM = RelativeComponentTM.Inverse() * ComponentTM;
	const FVector NewLocation = NewActorTM.GetOrigin();
	const FVector Delta = NewLocation - Location;

	CheckStillInWorld();
	if (bDeleteMe || Physics != PHYS_RigidBody)
	{
		return;
	}

	if (bPhysRigidBodyOutOfWorldCheck)
	{
		FCheckResult Hit(1.0f);
		if (!GWorld->SingleLineCheck(Hit, this, NewLocation, Location, TRACE_World))
		{
			eventFellOutOfWorld(WorldInfo->KillZDamageType);
			if (bDeleteMe || Physics != PHYS_RigidBody)
			{
				return;
			}
		}
	}

	const FRotator NewRotation = NewActorTM.Rotator();
	if (bAlwaysEncroachCheck || Delta.SizeSquared() > 0.0001f || NewRotation != Rotation)
	{
		FCheckResult Hit(1.0f);
		GWorld->MoveActor(this, Delta, NewRotation, 0, Hit);
		bIsMoving = TRUE;
	}
	else if (bIsMoving)
	{
		ForceUpdateComponents(FALSE, TRUE);
		bIsMoving = FALSE;
	}
}

void AActor::physRigidBody(FLOAT DeltaTime)
{
	SyncActorToRBPhysics();
	if (!IsPendingKill())
	{
		AddRBGravAndDamping();
	}
}
