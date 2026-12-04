#include "EnginePrivate.h"
#include "UnRenderUtils.h"

#include "UnPhysContactValidity.inl"

static_assert(sizeof(FCollisionNotifyInfo) == 0x44);
static_assert(STRUCT_OFFSET(FCollisionNotifyInfo, Info0) == 0x08);
static_assert(STRUCT_OFFSET(FCollisionNotifyInfo, Info1) == 0x14);
static_assert(STRUCT_OFFSET(FCollisionNotifyInfo, RigidCollisionData) == 0x20);
static_assert(sizeof(FPushNotifyInfo) == 0x1c);
static_assert(STRUCT_OFFSET(FPushNotifyInfo, PushedInfo) == 0x04);
static_assert(STRUCT_OFFSET(FPushNotifyInfo, ContactInfos) == 0x10);
static_assert(STRUCT_OFFSET(APawn, RBPushStrength) == 0x370);

void DispatchRBCollisionNotifies(FRBPhysScene* Scene)
{
	for (INT Index = 0; Index < Scene->PendingCollisionNotifies.Num(); ++Index)
	{
		FCollisionNotifyInfo& Notify = Scene->PendingCollisionNotifies(Index);
		if (Notify.RigidCollisionData.ContactInfos.Num() > 0)
		{
			if (Notify.bCallEvent0 && Notify.Info0.Actor && Notify.IsValidForNotify())
			{
				Notify.Info0.Actor->OnRigidBodyCollision(Notify.Info0, Notify.Info1, Notify.RigidCollisionData);
			}

			// Either actor may have been deleted by the first callback.
			if (Notify.bCallEvent1 && Notify.Info1.Actor && Notify.IsValidForNotify())
			{
				Notify.Info1.Actor->OnRigidBodyCollision(Notify.Info0, Notify.Info1, Notify.RigidCollisionData);
			}
		}
	}
	Scene->PendingCollisionNotifies.Empty();

	for (INT Index = 0; Index < Scene->PendingPushNotifies.Num(); ++Index)
	{
		FPushNotifyInfo& Notify = Scene->PendingPushNotifies(Index);
		if (Notify.Pusher && !Notify.Pusher->bDeleteMe)
		{
			Notify.Pusher->ProcessPushNotify(Notify.PushedInfo, Notify.ContactInfos);
		}
	}
	Scene->PendingPushNotifies.Empty();
}

void APawn::ProcessPushNotify(const FRigidBodyCollisionInfo& PushedInfo, const TArray<FRigidBodyContactInfo>& ContactInfos)
{
	const FColor Color(0, 255, 255);
	for (INT Index = 0; Index < ContactInfos.Num(); ++Index)
	{
		const FVector& Position = ContactInfos(Index).ContactPosition;
		FVector ToContact = Position - Location;
		ToContact.Z = 0.0f;
		ToContact.Normalize();

		PushedInfo.Component->AddForce(ToContact * RBPushStrength, Position, NAME_None);

		DrawWireStar(GWorld->LineBatcher, Position, 5.0f, Color, SDPG_World);
		GWorld->LineBatcher->DrawLine(Position, Position + 50.0f * ToContact, Color, SDPG_World);
	}
}

#if WITH_NOVODEX
void UWorld::TickWorldRBPhys(FLOAT DeltaSeconds)
{
	FRBPhysScene* Scene = RBPhysScene;
	if (!Scene)
	{
		return;
	}

	WaitPhysCompartments(Scene);
	DeferredRBResourceCleanup(Scene, TRUE);
	Scene->SetGravity(FVector(0.0f, 0.0f, GWorld->GetRBGravityZ()));

	const AWorldInfo* Info = GWorld->GetWorldInfo();
	const FPhysXTiming& Timing = Info->PhysicsTimings.PrimarySceneTiming;
	TickRBPhysScene(Scene, Min(DeltaSeconds, Info->MaxPhysicsDeltaTime), Timing.TimeStep, Timing.bFixedTimeStep);
}

void UWorld::WaitWorldRBPhys()
{
	if (!RBPhysScene)
	{
		return;
	}

	WaitRBPhysScene(RBPhysScene);
	if (!RBPhysScene->UsingBufferedScene)
	{
		RBPhysScene->AddNovodexDebugLines(GWorld->LineBatcher);
	}
}
#endif
