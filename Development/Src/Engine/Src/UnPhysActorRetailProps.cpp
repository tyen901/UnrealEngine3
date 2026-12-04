#include "EnginePrivate.h"
#include "EnginePhysicsClasses.h"
#include "EngineParticleClasses.h"
#include "UnCoreNative.h"
#include "UnLOI.h"

IMPLEMENT_CLASS(AKActor);
IMPLEMENT_CLASS(AKActorSpawnable);

static_assert(sizeof(ADynamicSMActor) == 0x1f8);
static_assert(STRUCT_OFFSET(ADynamicSMActor, StaticMeshComponent) == 0x1c0);
static_assert(STRUCT_OFFSET(ADynamicSMActor, LightEnvironment) == 0x1c4);
static_assert(STRUCT_OFFSET(ADynamicSMActor, ReplicatedMesh) == 0x1c8);
static_assert(STRUCT_OFFSET(ADynamicSMActor, ReplicatedMaterial) == 0x1cc);
static_assert(sizeof(AInterpActor) == 0x244);
static_assert(STRUCT_OFFSET(AInterpActor, MaxZVelocity) == 0x200);
static_assert(STRUCT_OFFSET(AInterpActor, TdLOIAddOn) == 0x240);
static_assert(sizeof(AKActor) == 0x298);
static_assert(STRUCT_OFFSET(AKActor, ImpactEffectComponent) == 0x1fc);
static_assert(STRUCT_OFFSET(AKActor, SlideEffectComponent) == 0x20c);
static_assert(STRUCT_OFFSET(AKActor, RBState) == 0x218);
static_assert(STRUCT_OFFSET(AKActor, AngErrorAccumulator) == 0x250);
static_assert(STRUCT_OFFSET(AKActor, TdLOIAddOn) == 0x294);
static_assert(sizeof(AKActorSpawnable) == sizeof(AKActor));

void AKActor::TickSpecial(FLOAT DeltaSeconds)
{
	Super::TickSpecial(DeltaSeconds);
	if (bLOIObject && TdLOIAddOn)
	{
		TdLOIAddOn->CachedLocation = Location;
	}
}

void AKActor::physRigidBody(FLOAT DeltaTime)
{
	if (GWorld->GetNetMode() != NM_Standalone)
	{
		if (Role == ROLE_Authority)
		{
			if (GetCurrentRBState(RBState))
			{
				RBState.bNewData |= UCONST_RB_NeedsUpdate;
			}
		}
		else if (RBState.bNewData & UCONST_RB_NeedsUpdate)
		{
			FVector DeltaPosition;
			ApplyNewRBState(RBState, &AngErrorAccumulator, DeltaPosition);
			RBState.bNewData = 0;
		}
	}

	Super::physRigidBody(DeltaTime);
	if (!bCurrentSlide && bSlideActive)
	{
		if (SlideEffectComponent)
		{
			SlideEffectComponent->DeactivateSystem();
		}
		if (SlideSoundComponent)
		{
			SlideSoundComponent->FadeOut(0.4f, 0.0f);
		}
		LastSlideTime = GWorld->GetTimeSeconds();
		bSlideActive = FALSE;
	}
	bCurrentSlide = FALSE;
}

void AKActor::ResolveRBState()
{
	if (GetCurrentRBState(RBState))
	{
		RBState.bNewData = UCONST_RB_NeedsUpdate;
		if (!bWakeOnLevelStart)
		{
			RBState.bNewData |= UCONST_RB_Sleeping;
		}
		bNetDirty = TRUE;
	}
}

UBOOL AKActor::ShouldTrace(UPrimitiveComponent* Primitive, AActor* SourceActor, DWORD TraceFlags)
{
	return ShouldTraceMover(Primitive, SourceActor, TraceFlags);
}

UPhysicalMaterial* AKActor::GetKActorPhysMaterial()
{
	if (StaticMeshComponent->PhysMaterialOverride)
	{
		return StaticMeshComponent->PhysMaterialOverride;
	}
	const UStaticMesh* Mesh = StaticMeshComponent->StaticMesh;
	if (Mesh && Mesh->BodySetup && Mesh->BodySetup->PhysMaterial)
	{
		return Mesh->BodySetup->PhysMaterial;
	}
	return GEngine->DefaultPhysMaterial;
}

void AKActor::OnRigidBodyCollision(const FRigidBodyCollisionInfo& MyInfo, const FRigidBodyCollisionInfo& OtherInfo, const FCollisionImpactData& RigidCollisionData)
{
	Super::OnRigidBodyCollision(MyInfo, OtherInfo, RigidCollisionData);
	const FRigidBodyContactInfo& Contact = RigidCollisionData.ContactInfos(0);
	auto GetMotion = [](const FRigidBodyCollisionInfo& Info, FVector& Velocity, FVector& AngularVelocity)
	{
		if (URB_BodyInstance* Instance = Info.Component ? Info.Component->GetRootBodyInstance() : NULL)
		{
			if (!Instance->PreviousVelocity.IsZero())
			{
				Velocity = Instance->PreviousVelocity;
			}
			AngularVelocity = Instance->GetUnrealWorldAngularVelocity();
		}
	};
	FVector Velocity0 = Contact.ContactVelocity[0];
	FVector Velocity1 = Contact.ContactVelocity[1];
	FVector AngularVelocity0(0.0f);
	FVector AngularVelocity1(0.0f);
	GetMotion(MyInfo, Velocity0, AngularVelocity0);
	GetMotion(OtherInfo, Velocity1, AngularVelocity1);

	const FVector RelativeVelocity = Velocity1 - Velocity0;
	const FLOAT NormalVelocity = RelativeVelocity | Contact.ContactNormal;
	const FLOAT SlideVelocity = (RelativeVelocity - Contact.ContactNormal * NormalVelocity).Size();
	const FLOAT ImpactVelocity = Max(Abs(NormalVelocity), (AngularVelocity1 - AngularVelocity0).Size() * 70.0f);
	const UPhysicalMaterial* Material = GetKActorPhysMaterial();
	const FLOAT TimeSinceImpact = GWorld->GetTimeSeconds() - LastImpactTime;
	const FMatrix WorldToLocal = LocalToWorld().Inverse();
	const FVector LocalContact = WorldToLocal.TransformFVector(Contact.ContactPosition);
	FVector LocalNormal = WorldToLocal.TransformNormal(Contact.ContactNormal).SafeNormal();
	if (MyInfo.Actor != this)
	{
		LocalNormal = -LocalNormal;
	}
	const FRotator ContactRotation = LocalNormal.Rotation();

	const UBOOL bDidImpact = ImpactVelocity > Material->ImpactThreshold
		&& TimeSinceImpact > Material->ImpactReFireDelay && !bSlideActive;
	if (bDidImpact)
	{
		if (ImpactEffectComponent)
		{
			ImpactEffectComponent->Translation = LocalContact;
			ImpactEffectComponent->Rotation = ContactRotation;
			ImpactEffectComponent->BeginDeferredUpdateTransform();
			ImpactEffectComponent->SetFloatParameter(NAME_ImpactVel, ImpactVelocity);
			ImpactEffectComponent->ActivateSystem(FALSE);
		}
		if (ImpactSoundComponent && ImpactSoundComponent2)
		{
			static UBOOL bFirstImpactSound = TRUE;
			UAudioComponent* Sound = bFirstImpactSound ? ImpactSoundComponent : ImpactSoundComponent2;
			Sound->SetFloatParameter(NAME_ImpactVel, ImpactVelocity);
			Sound->Play();
			bFirstImpactSound = !bFirstImpactSound;
		}
		LastImpactTime = GWorld->GetTimeSeconds();
	}

	bCurrentSlide = SlideVelocity > Material->SlideThreshold;
	const FLOAT TimeSinceSlide = GWorld->GetTimeSeconds() - LastSlideTime;
	if (!bSlideActive && bCurrentSlide && TimeSinceSlide > Material->SlideReFireDelay && !bDidImpact)
	{
		if (SlideEffectComponent)
		{
			SlideEffectComponent->SetFloatParameter(NAME_SlideVel, SlideVelocity);
			SlideEffectComponent->ActivateSystem(FALSE);
		}
		if (SlideSoundComponent)
		{
			SlideSoundComponent->SetFloatParameter(NAME_SlideVel, SlideVelocity);
			SlideSoundComponent->FadeIn(0.5f, 1.0f);
		}
		bSlideActive = TRUE;
	}

	if (bSlideActive)
	{
		if (SlideEffectComponent)
		{
			SlideEffectComponent->SetFloatParameter(NAME_SlideVel, SlideVelocity);
			SlideEffectComponent->Translation = LocalContact;
			SlideEffectComponent->Rotation = ContactRotation;
			SlideEffectComponent->BeginDeferredUpdateTransform();
		}
		if (SlideSoundComponent)
		{
			SlideSoundComponent->SetFloatParameter(NAME_SlideVel, SlideVelocity);
		}
	}
}

#if WITH_EDITOR
void AKActor::CheckForErrors()
{
	Super::CheckForErrors();
	if (!StaticMeshComponent || !StaticMeshComponent->StaticMesh)
	{
		return;
	}
	if (!StaticMeshComponent->StaticMesh->BodySetup)
	{
		GWarn->MapCheck_Add(MCTYPE_WARNING, this, *FString::Printf(
			*LocalizeUnrealEd("MapCheck_Message_StaticMeshWithNullBodySetup"), *GetName()), TEXT("StaticMeshWithNullBodySetup"));
	}
	if (!StaticMeshComponent->BlockRigidBody)
	{
		for (FActorIterator It; It; ++It)
		{
			ARB_ConstraintActor* Constraint = Cast<ARB_ConstraintActor>(*It);
			if (Constraint && (Constraint->ConstraintActor1 == this || Constraint->ConstraintActor2 == this))
			{
				return;
			}
		}
		GWarn->MapCheck_Add(MCTYPE_WARNING, this, *FString::Printf(
			*LocalizeUnrealEd("MapCheck_Message_KActorWithNoBlockRigidBodyAndNoJoints"), *GetName()), TEXT("KActorWithNoBlockRigidBodyAndNoJoints"));
	}
}
#endif

void AKActorSpawnable::ResetComponents()
{
	DetachComponent(LightEnvironment);
	LightEnvironment = NULL;
	ReplicatedMesh = NULL;
	ReplicatedMaterial = NULL;
	DetachComponent(ImpactEffectComponent);
	ImpactEffectComponent = NULL;
	DetachComponent(ImpactSoundComponent);
	ImpactSoundComponent = NULL;
	DetachComponent(ImpactSoundComponent2);
	ImpactSoundComponent2 = NULL;
	DetachComponent(SlideEffectComponent);
	SlideEffectComponent = NULL;
	DetachComponent(SlideSoundComponent);
	SlideSoundComponent = NULL;
}

void AKActor::execGetKActorPhysMaterial(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<UPhysicalMaterial**>(Result) = GetKActorPhysMaterial();
}

void AKActor::execResolveRBState(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	ResolveRBState();
}

void AKActorSpawnable::execResetComponents(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	ResetComponents();
}

namespace
{
const Native* FindKActorNative(const TCHAR* Name)
{
	static const Native Resolve = static_cast<Native>(&AKActor::execResolveRBState);
	static const Native GetMaterial = static_cast<Native>(&AKActor::execGetKActorPhysMaterial);
	if (appStrcmp(Name, TEXT("intAKActorexecResolveRBState")) == 0)
	{
		return &Resolve;
	}
	if (appStrcmp(Name, TEXT("intAKActorexecGetKActorPhysMaterial")) == 0)
	{
		return &GetMaterial;
	}
	return NULL;
}

const Native* FindKActorSpawnableNative(const TCHAR* Name)
{
	static const Native Reset = static_cast<Native>(&AKActorSpawnable::execResetComponents);
	return appStrcmp(Name, TEXT("intAKActorSpawnableexecResetComponents")) == 0 ? &Reset : NULL;
}
}

void InitializeRetailKActorRegistrant(INT& Lookup)
{
	AKActor::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindKActorNative);
}

void InitializeRetailKActorSpawnableRegistrant(INT& Lookup)
{
	AKActorSpawnable::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindKActorSpawnableNative);
}

namespace UE3::RetailEngine
{
UClass* StaticClassDynamicSMActor()
{
	return ADynamicSMActor::StaticClass();
}

UClass* StaticClassInterpActor()
{
	return AInterpActor::StaticClass();
}
}
