/*=============================================================================
	UnPortalTeleporter.cpp: Portal actor lifecycle and movement transforms.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineMaterialClasses.h"

#if UE3_RETAIL_NATIVE_LOOKUP
#include "UnCoreNative.h"
#endif

IMPLEMENT_CLASS(APortalTeleporter);

namespace
{
class FPortalDirectionTransform
{
public:
	FPortalDirectionTransform(const FRotator& SourceRotation, const FRotator& DestinationRotation)
		: SourceAxes(SourceRotation)
		, DestinationAxes(DestinationRotation)
	{
	}

	FVector TransformVector(const FVector& Direction) const
	{
		return (SourceAxes.GetAxis(0) | Direction) * DestinationAxes.GetAxis(0)
			+ (SourceAxes.GetAxis(1) | Direction) * DestinationAxes.GetAxis(1)
			+ (SourceAxes.GetAxis(2) | Direction) * DestinationAxes.GetAxis(2);
	}

	FRotator TransformRotation(const FRotator& Rotation) const
	{
		FRotator Result = TransformVector(Rotation.Vector()).Rotation();
		Result.Roll = Rotation.Roll;
		return Result;
	}

private:
	const FRotationMatrix SourceAxes;
	const FRotationMatrix DestinationAxes;
};

FVector TransformPortalPoint(APortalTeleporter& Source, APortalTeleporter& Destination, const FVector& Point)
{
	const FMatrix WorldToSource = Source.WorldToLocal();
	const FMatrix DestinationToWorld = Destination.LocalToWorld();
	FVector SourcePoint = WorldToSource.TransformFVector(Point);
	SourcePoint.X = -SourcePoint.X;
	return DestinationToWorld.TransformFVector(SourcePoint);
}
}

/*-----------------------------------------------------------------------------
APortalTeleporter
-----------------------------------------------------------------------------*/

void APortalTeleporter::Spawned()
{
	// create a render to texture target for the portal
	USceneCapturePortalComponent* PortalComponent = Cast<USceneCapturePortalComponent>(SceneCapture);
	if (PortalComponent != NULL)
	{
		PortalComponent->TextureTarget = CreatePortalTexture();
	}
	Super::Spawned();
}

void APortalTeleporter::PostLoad()
{
	// create a render to texture target for the portal
	USceneCapturePortalComponent* PortalComponent = Cast<USceneCapturePortalComponent>(SceneCapture);
	if (PortalComponent != NULL)
	{
		PortalComponent->TextureTarget = CreatePortalTexture();
		// also make sure destination is correct
		PortalComponent->ViewDestination = SisterPortal;
	}
	Super::PostLoad();
}

void APortalTeleporter::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	USceneCapturePortalComponent* PortalComponent = Cast<USceneCapturePortalComponent>(SceneCapture);
	UProperty* PropertyThatChanged = PropertyChangedEvent.Property;
	if (PropertyThatChanged != NULL)
	{
		if (PropertyThatChanged->GetFName() == FName(TEXT("TextureResolutionX")) || PropertyThatChanged->GetFName() == FName(TEXT("TextureResolutionY")))
		{
			// enforce valid positive power of 2 values for resolution
			if (TextureResolutionX <= 2)
			{
				TextureResolutionX = 2;
			}
			else
			{
				TextureResolutionX = appRoundUpToPowerOfTwo(TextureResolutionX);
			}
			if (TextureResolutionY <= 2)
			{
				TextureResolutionY = 2;
			}
			else
			{
				TextureResolutionY = appRoundUpToPowerOfTwo(TextureResolutionY);
			}
			if (PortalComponent != NULL)
			{
				if (PortalComponent->TextureTarget == NULL)
				{
					PortalComponent->TextureTarget = CreatePortalTexture();
				}
				else
				{
					// update the size of the texture
					PortalComponent->TextureTarget->Init(
						TextureResolutionX,TextureResolutionY,(EPixelFormat)PortalComponent->TextureTarget->Format);
				}
			}
		}
	}

	// propagate bMovable
	if (bMovablePortal != bMovable)
	{
		bMovable = bMovablePortal;
		// bMovable affects static shadows, so lightning must be rebuilt if this flag is changed
		GWorld->GetWorldInfo()->SetMapNeedsLightingFullyRebuilt( TRUE );
	}

	if (PortalComponent != NULL)
	{
		if(PropertyThatChanged)
		{
			// try to update the sister portal if the view destination was set
			if (PropertyThatChanged->GetFName() == FName(TEXT("ViewDestination")))
			{
				SisterPortal = Cast<APortalTeleporter>(PortalComponent->ViewDestination);
			}
			// make sure the component has the proper view destination
			if (PropertyThatChanged->GetFName() == FName(TEXT("SisterPortal")))
			{
				PortalComponent->ViewDestination = SisterPortal;
			}
		}
	}

	Super::PostEditChangeProperty(PropertyChangedEvent);
}

UTextureRenderTarget2D* APortalTeleporter::CreatePortalTexture()
{
	if (TextureResolutionX <= 2 || TextureResolutionY <= 2)
	{
#if !UE3_RETAIL_NATIVE_LOOKUP
		debugf(NAME_Warning, TEXT("%s cannot create portal texture because invalid resolution specified"), *GetName());
#endif
		return NULL;
	}
	else
	{
		// make sure resolution is a power of 2
		TextureResolutionX = appRoundUpToPowerOfTwo(TextureResolutionX);
		TextureResolutionY = appRoundUpToPowerOfTwo(TextureResolutionY);
		// create and initialize the texture
		UTextureRenderTarget2D* PortalTexture = CastChecked<UTextureRenderTarget2D>(StaticConstructObject(UTextureRenderTarget2D::StaticClass(), GetOuter(), NAME_None, RF_Transient));
		PortalTexture->Init(TextureResolutionX, TextureResolutionY, PF_A8R8G8B8);
		return PortalTexture;
	}
}

UBOOL APortalTeleporter::TransformActor(AActor* Actor)
{
	USceneCapturePortalComponent* PortalComponent = Cast<USceneCapturePortalComponent>(SceneCapture);
	if (!SisterPortal || !PortalComponent || !CanTeleport(Actor))
	{
		return FALSE;
	}

	const FVector WorldLocation = TransformPortalPoint(*this, *SisterPortal, Actor->Location);
	if (!GWorld->FarMoveActor(Actor, WorldLocation, FALSE, FALSE, FALSE))
	{
		return FALSE;
	}

	const FPortalDirectionTransform DirectionTransform(Rotation, SisterPortal->Rotation);
	Actor->Velocity = DirectionTransform.TransformVector(Actor->Velocity);
	Actor->Acceleration = DirectionTransform.TransformVector(Actor->Acceleration);

	FCheckResult Hit(1.f);
	const FRotator NewRotation = DirectionTransform.TransformRotation(Actor->Rotation);
	GWorld->MoveActor(Actor, FVector::ZeroVector, NewRotation, 0, Hit);

	APawn* Pawn = Actor->GetAPawn();
	if (Pawn && Pawn->Controller)
	{
		const FRotator ControllerRotation = DirectionTransform.TransformRotation(Pawn->Controller->Rotation);
		GWorld->MoveActor(Pawn->Controller, FVector::ZeroVector, ControllerRotation, 0, Hit);

		Pawn->Anchor = MyMarker;
		Pawn->Controller->MoveTimer = -1.f;
	}

	return TRUE;
}

FVector APortalTeleporter::TransformVectorDir(FVector Direction)
{
	const USceneCapturePortalComponent* PortalComponent = Cast<USceneCapturePortalComponent>(SceneCapture);
	if (!SisterPortal || !PortalComponent)
	{
		return Direction;
	}

	return FPortalDirectionTransform(Rotation, SisterPortal->Rotation).TransformVector(Direction);
}

FVector APortalTeleporter::TransformHitLocation(FVector HitLocation)
{
	const USceneCapturePortalComponent* PortalComponent = Cast<USceneCapturePortalComponent>(SceneCapture);
	if (!SisterPortal || !PortalComponent)
	{
		return HitLocation;
	}

	return TransformPortalPoint(*this, *SisterPortal, HitLocation);
}

void APortalTeleporter::TickSpecial(FLOAT DeltaTime)
{
	Super::TickSpecial(DeltaTime);

	if (SisterPortal != NULL)
	{
		// update ourselves in Controllers' VisiblePortals array
		FVisiblePortalInfo PortalInfo(this, SisterPortal);
		for (AController* C = WorldInfo->ControllerList; C != NULL; C = C->NextController)
		{
			if (C->SightCounter < 0.0f)
			{
				FCheckResult Hit(1.0f);
				if (GWorld->SingleLineCheck(Hit, this, Location, C->GetViewTarget()->Location, TRACE_World | TRACE_StopAtAnyHit | TRACE_ComplexCollision))
				{
					// we are visible to C
					C->VisiblePortals.AddUniqueItem(PortalInfo);
				}
				else
				{
					C->VisiblePortals.RemoveItem(PortalInfo);
				}
			}
		}
	}
}

UBOOL APortalTeleporter::CanTeleport(AActor* A)
{
	if (A == NULL)
	{
		return FALSE;
	}
	else if (bAlwaysTeleportNonPawns && A->GetAPawn() == NULL)
	{
		return TRUE;
	}
	else
	{
		return (A->bCanTeleport && (bCanTeleportVehicles || Cast<AVehicle>(A) == NULL));
	}
}

#if UE3_RETAIL_NATIVE_LOOKUP
static_assert(sizeof(ASceneCaptureActor) == 0x1c4);
static_assert(offsetof(ASceneCaptureActor, SceneCapture) == 0x1c0);
static_assert(sizeof(ASceneCaptureReflectActor) == 0x1d0);
static_assert(offsetof(ASceneCaptureReflectActor, ReflectionVolume) == 0x1cc);
static_assert(sizeof(ASceneCapturePortalActor) == 0x1d0);
static_assert(sizeof(USceneCapturePortalComponent) == 0x8c);
static_assert(offsetof(USceneCapturePortalComponent, TextureTarget) == 0x80);
static_assert(offsetof(USceneCapturePortalComponent, ViewDestination) == 0x88);
static_assert(sizeof(APortalTeleporter) == 0x1e4);
static_assert(offsetof(APortalTeleporter, SisterPortal) == 0x1d0);
static_assert(offsetof(APortalTeleporter, MyMarker) == 0x1dc);

namespace
{
const Native* FindPortalTeleporterNative(const TCHAR* Name)
{
	static const struct
	{
		const TCHAR* Name;
		Native Function;
	} Functions[] =
	{
		{ TEXT("intAPortalTeleporterexecTransformActor"), static_cast<Native>(&APortalTeleporter::execTransformActor) },
		{ TEXT("intAPortalTeleporterexecTransformVectorDir"), static_cast<Native>(&APortalTeleporter::execTransformVectorDir) },
		{ TEXT("intAPortalTeleporterexecTransformHitLocation"), static_cast<Native>(&APortalTeleporter::execTransformHitLocation) },
		{ TEXT("intAPortalTeleporterexecCreatePortalTexture"), static_cast<Native>(&APortalTeleporter::execCreatePortalTexture) },
	};
	for (const auto& Function : Functions)
	{
		if (appStrcmp(Name, Function.Name) == 0)
		{
			return &Function.Function;
		}
	}
	return NULL;
}
}

void InitializeRetailPortalTeleporterRegistrant(INT& Lookup)
{
	APortalTeleporter::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindPortalTeleporterNative);
}
#endif
