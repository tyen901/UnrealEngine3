#include "EnginePrivate.h"
#include "EngineAnimClasses.h"
#include "EngineCameraClassesProfile.h"
#include "EngineSequenceClassesProfile.h"
#include "UnSelection.h"

#if UE3_RETAIL_NATIVE_LOOKUP

#if _WINDOWS && !PLATFORM_64BITS
static_assert(sizeof(UActorFactorySkeletalMesh) == 0x74);
static_assert(offsetof(UActorFactorySkeletalMesh, SkeletalMesh) == 0x64);
static_assert(offsetof(UActorFactorySkeletalMesh, AnimSequenceName) == 0x6c);
static_assert(sizeof(USeqAct_PlayCameraAnim) == 0x108);
static_assert(offsetof(USeqAct_PlayCameraAnim, CameraAnim) == 0xec);
static_assert(offsetof(USeqAct_PlayCameraAnim, AnimTimeRemaining) == 0x104);
#endif

IMPLEMENT_CLASS(UActorFactorySkeletalMesh);
IMPLEMENT_CLASS(USeqAct_PlayCameraAnim);

AActor* UActorFactorySkeletalMesh::CreateActor(const FVector* Location, const FRotator* Rotation, const USeqAct_ActorFactory* ActorFactoryData)
{
	ASkeletalMeshActor* Actor = static_cast<ASkeletalMeshActor*>(Super::CreateActor(Location, Rotation, ActorFactoryData));
	if (Actor && SkeletalMesh)
	{
		Actor->ClearComponents();
		USkeletalMeshComponent* Component = Actor->SkeletalMeshComponent;
		Component->SkeletalMesh = SkeletalMesh;
		Actor->ReplicatedMesh = SkeletalMesh;
		if (AnimSet)
		{
			Component->AnimSets.AddItem(AnimSet);
		}
		if (UAnimNodeSequence* Sequence = Cast<UAnimNodeSequence>(Component->Animations))
		{
			Sequence->AnimSeqName = AnimSequenceName;
		}
		Actor->ConditionalUpdateComponents();
		GObjectPropagator->PropagateActor(Actor);
	}
	return Actor;
}

UBOOL UActorFactorySkeletalMesh::CanCreateActor(FString& OutErrorMsg)
{
	if (SkeletalMesh)
	{
		return TRUE;
	}
	OutErrorMsg = TEXT("Error_CouldNotCreateActor_NoSkeletalMesh");
	return FALSE;
}

void UActorFactorySkeletalMesh::AutoFillFields(USelection* Selection)
{
	SkeletalMesh = Selection->GetTop<USkeletalMesh>();
}

FString UActorFactorySkeletalMesh::GetMenuName()
{
	return SkeletalMesh ? FString::Printf(TEXT("%s: %s"), *MenuName, *SkeletalMesh->GetPathName()) : MenuName;
}

void USeqAct_PlayCameraAnim::Activated()
{
	bStopped = FALSE;
	if (CameraAnim)
	{
		TArray<UObject**> TargetVariables;
		GetObjectVars(TargetVariables, TEXT("Target"));

		TArray<AAnimatedCamera*> Cameras;
		for (INT Index = 0; Index < TargetVariables.Num(); ++Index)
		{
			UObject* Target = *TargetVariables(Index);
			APlayerController* Player = Cast<APlayerController>(Target);
			if (!Player)
			{
				if (APawn* Pawn = Cast<APawn>(Target))
				{
					Player = Cast<APlayerController>(Pawn->Controller);
				}
			}
			if (Player)
			{
				if (AAnimatedCamera* Camera = Cast<AAnimatedCamera>(Player->PlayerCamera))
				{
					Cameras.AddItem(Camera);
				}
			}
		}

		if (InputLinks(0).bHasImpulse)
		{
			for (INT Index = 0; Index < Cameras.Num(); ++Index)
			{
				Cameras(Index)->PlayCameraAnim(CameraAnim, Rate, IntensityScale, BlendInTime, BlendOutTime, bLoop, bRandomStartTime);
			}
			AnimTimeRemaining = CameraAnim->AnimLength * Rate;
			InputLinks(0).bHasImpulse = FALSE;
		}
		else if (InputLinks(1).bHasImpulse)
		{
			for (INT Index = 0; Index < Cameras.Num(); ++Index)
			{
				Cameras(Index)->StopCameraAnim(CameraAnim);
			}
		}
	}
	ActivateOutputLink(0);
}

UBOOL USeqAct_PlayCameraAnim::UpdateOp(FLOAT DeltaTime)
{
	if (InputLinks(0).bHasImpulse)
	{
		Activated();
	}
	else if (InputLinks(1).bHasImpulse)
	{
		Activated();
		AnimTimeRemaining = 0.0f;
		InputLinks(1).bHasImpulse = FALSE;
		bStopped = TRUE;
	}
	else
	{
		AnimTimeRemaining -= DeltaTime;
	}
	return AnimTimeRemaining <= 0.0f;
}

void USeqAct_PlayCameraAnim::DeActivated()
{
	ActivateOutputLink(bStopped ? 2 : 1);
}

namespace UE3::RetailEngine
{
UClass* StaticClassActorFactorySkeletalMesh()
{
	return UActorFactorySkeletalMesh::StaticClass();
}

UClass* StaticClassSeqAct_PlayCameraAnim()
{
	return USeqAct_PlayCameraAnim::StaticClass();
}
}
#endif
