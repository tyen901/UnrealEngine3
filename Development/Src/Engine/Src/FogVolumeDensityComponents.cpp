/*=============================================================================
	FogVolumeDensityComponents.cpp: Native implementations of fog volume components.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "ScenePrivate.h"
#include "EngineFogVolumeClasses.h"
#include "EngineMaterialClasses.h"
#if UE3_RETAIL_NATIVE_LOOKUP
#include "UnCoreNative.h"
#endif

IMPLEMENT_CLASS(AFogVolumeDensityInfo);

#if !UE3_RETAIL_NATIVE_LOOKUP
void AFogVolumeDensityInfo::Serialize(FArchive& Ar)
{
	Super::Serialize(Ar);
	if (Ar.Ver() < VER_AUTOMATIC_FOGVOLUME_COMPONENT)
	{
		// Remove the reference to AutomaticMeshComponent for fog volume actors that were added before the automatic component change
		AutomaticMeshComponent = NULL;
	}
}

void AFogVolumeDensityInfo::PostLoad()
{
	Super::PostLoad();

	// AutomaticMeshComponent can be NULL if the user cleared it or if the Fog Volume actor was placed in a level before the automatic component change
	if (AutomaticMeshComponent == NULL)
	{
		// if AutomaticMeshComponent is NULL, make sure there are no static meshes in the Components array
		UStaticMeshComponent* AutomaticComponent;
		INT AutomaticComponentIndex = INDEX_NONE;
		if (Components.FindItemByClass<UStaticMeshComponent>(&AutomaticComponent, &AutomaticComponentIndex))
		{
			Components.Remove(AutomaticComponentIndex);
		}
	}
}

/** Post edit import to make sure our Fog Material is not set to null after moving */
void AFogVolumeDensityInfo::PostEditImport()
{
	Super::PostEditImport();
	
	// If there was a problem with the import, FogMaterial might be null. if this is the case, set up the default fog volume
	if(DensityComponent && DensityComponent->FogMaterial == NULL)
	{
		SetupDefaultFogVolume();
	}
}
#endif

IMPLEMENT_CLASS(UFogVolumeDensityComponent);

/** Adds the fog volume components to the scene */
void UFogVolumeDensityComponent::AddFogVolumeComponents()
{
	for (INT ActorIndex = 0; ActorIndex < FogVolumeActors.Num(); ActorIndex++)
	{
		AActor* CurrentActor = FogVolumeActors(ActorIndex);
		if (CurrentActor)
		{
			for (INT ComponentIndex = 0; ComponentIndex < CurrentActor->Components.Num(); ComponentIndex++)
			{
				// AActor::Components can contain NULL entries in game
				if (CurrentActor->Components(ComponentIndex) != NULL && CurrentActor->Components(ComponentIndex)->IsA(UPrimitiveComponent::StaticClass()))
				{
					UPrimitiveComponent* CurrentComponent = Cast<UPrimitiveComponent>(CurrentActor->Components(ComponentIndex));
					Scene->AddFogVolume(this, CurrentComponent);
					CurrentComponent->FogVolumeComponent = this;
				}
			}
		}
	}
}

/** Removes the fog volume components from the scene */
void UFogVolumeDensityComponent::RemoveFogVolumeComponents()
{
	for (INT ActorIndex = 0; ActorIndex < FogVolumeActors.Num(); ActorIndex++)
	{
		AActor* CurrentActor = FogVolumeActors(ActorIndex);
		if (CurrentActor)
		{
			for (INT ComponentIndex = 0; ComponentIndex < CurrentActor->Components.Num(); ComponentIndex++)
			{
				if (CurrentActor->Components(ComponentIndex) != NULL && CurrentActor->Components(ComponentIndex)->IsA(UPrimitiveComponent::StaticClass()))
				{
					UPrimitiveComponent* CurrentComponent = Cast<UPrimitiveComponent>(CurrentActor->Components(ComponentIndex));
					Scene->RemoveFogVolume(CurrentComponent);
					CurrentComponent->FogVolumeComponent = NULL;
				}
			}
		}
	}
}

/** 
 * Sets up FogVolumeActors's mesh components to defaults that are common usage with fog volumes.  
 * Collision is disabled for the actor, each component gets assigned the default fog volume material,
 * lighting, shadowing, decal accepting, and occluding are disabled.
 */
#if UE3_RETAIL_NATIVE_LOOKUP
void UFogVolumeDensityComponent::SetFogActorDefaults()
{
	for (INT FogActorIndex = 0; FogActorIndex < FogVolumeActors.Num(); ++FogActorIndex)
#else
void UFogVolumeDensityComponent::SetFogActorDefaults(const INT FogActorIndex)
{
	if (IsWithin<INT>(FogActorIndex, 0, FogVolumeActors.Num()))
#endif
	{
		AActor* CurrentActor = FogVolumeActors(FogActorIndex);
		if (CurrentActor)
		{
			CurrentActor->CollisionType = COLLIDE_NoCollision;
			CurrentActor->BlockRigidBody = FALSE;
			CurrentActor->bNoEncroachCheck = TRUE;
			for (INT ComponentIndex = 0; ComponentIndex < CurrentActor->Components.Num(); ComponentIndex++)
			{
				UMeshComponent* CurrentComponent = Cast<UMeshComponent>(CurrentActor->Components(ComponentIndex));
				if (CurrentComponent)
				{
					if (GEngine->DefaultFogVolumeMaterial)
					{
						CurrentComponent->SetMaterial(0, GEngine->DefaultFogVolumeMaterial);
					}

					CurrentComponent->BlockRigidBody = FALSE;
					CurrentComponent->bForceDirectLightMap = FALSE;
					CurrentComponent->bAcceptsDynamicLights = FALSE;
					CurrentComponent->bAcceptsLights = FALSE;
					CurrentComponent->bCastDynamicShadow = FALSE;
					CurrentComponent->CastShadow = FALSE;
					CurrentComponent->bUsePrecomputedShadows = FALSE;
#if UE3_RETAIL_NATIVE_LOOKUP
					CurrentComponent->bAcceptsDecals = FALSE;
					CurrentComponent->bAcceptsDecalsDuringGameplay = FALSE;
#else
					CurrentComponent->bAcceptsStaticDecals = FALSE;
					CurrentComponent->bAcceptsDynamicDecals = FALSE;
#endif
					CurrentComponent->bUseAsOccluder = FALSE;
				}

				UStaticMeshComponent* CurrentStaticMeshComponent = Cast<UStaticMeshComponent>(CurrentActor->Components(ComponentIndex));
#if !UE3_RETAIL_NATIVE_LOOKUP
				USkeletalMeshComponent* CurrentSkeletalMeshComponent = Cast<USkeletalMeshComponent>(CurrentActor->Components(ComponentIndex));
#endif

				if (CurrentStaticMeshComponent)
				{
					CurrentStaticMeshComponent->WireframeColor = FColor(100,100,200,255);
				}
#if !UE3_RETAIL_NATIVE_LOOKUP
				else if (CurrentSkeletalMeshComponent)
				{
					CurrentSkeletalMeshComponent->WireframeColor = FColor(100,100,200,255);
				}
#endif
			}
		}
	}
}

void UFogVolumeDensityComponent::Attach()
{
	Super::Attach();

	if(bEnabled)
	{
#if !UE3_RETAIL_NATIVE_LOOKUP
		AFogVolumeDensityInfo* FogOwner = CastChecked<AFogVolumeDensityInfo>(Owner);
		// Setup the AutomaticMeshComponent
		if (FogOwner->AutomaticMeshComponent)
		{
			// Use the default fog volume material if none has been set
			if (FogMaterial == NULL)
			{
				FogOwner->AutomaticMeshComponent->SetMaterial(0, DefaultFogVolumeMaterial);
			}
			else
			{
				UMaterialInstance* FogMI = Cast<UMaterialInstance>(FogMaterial);
				if (FogMI)
				{
					// If FogMaterial is a UMaterialInstance, set its EmissiveColor parameter to be SimpleLightColor
					static FName SimpleColorParam = FName(TEXT("EmissiveColor"));
					FogMI->SetVectorParameterValue(SimpleColorParam, SimpleLightColor);
				}
				FogOwner->AutomaticMeshComponent->SetMaterial(0, FogMaterial);
			}

			FogOwner->AutomaticMeshComponent->FogVolumeComponent = this;
			Scene->AddFogVolume(this, FogOwner->AutomaticMeshComponent);
		}

#endif
		AddFogVolumeComponents();
	}
}

void UFogVolumeDensityComponent::UpdateTransform()
{
	Super::UpdateTransform();
	RemoveFogVolumeComponents();

#if !UE3_RETAIL_NATIVE_LOOKUP
	AFogVolumeDensityInfo* FogOwner = CastChecked<AFogVolumeDensityInfo>(Owner);
	if (FogOwner->AutomaticMeshComponent)
	{
		Scene->RemoveFogVolume(FogOwner->AutomaticMeshComponent);
		FogOwner->AutomaticMeshComponent->FogVolumeComponent = NULL;
	}
#endif
	if (bEnabled)
	{
#if !UE3_RETAIL_NATIVE_LOOKUP
		if (FogOwner->AutomaticMeshComponent)
		{
			FogOwner->AutomaticMeshComponent->FogVolumeComponent = this;
			Scene->AddFogVolume(this, FogOwner->AutomaticMeshComponent);
		}
#endif
		AddFogVolumeComponents();
	}
}

void UFogVolumeDensityComponent::Detach( UBOOL bWillReattach )
{
	Super::Detach( bWillReattach );

#if !UE3_RETAIL_NATIVE_LOOKUP
	AFogVolumeDensityInfo* FogOwner = CastChecked<AFogVolumeDensityInfo>(Owner);
	if (FogOwner->AutomaticMeshComponent)
	{
		Scene->RemoveFogVolume(FogOwner->AutomaticMeshComponent);
		FogOwner->AutomaticMeshComponent->FogVolumeComponent = NULL;
	}
#endif
	RemoveFogVolumeComponents();
}

void UFogVolumeDensityComponent::SetEnabled(UBOOL bSetEnabled)
{
	if(bEnabled != bSetEnabled)
	{
		// Update bEnabled, and begin a deferred component reattach.
		bEnabled = bSetEnabled;
		BeginDeferredReattach();
	}
}

/** 
 * Sets defaults on all FogVolumeActors when one of the changes
 */
void UFogVolumeDensityComponent::PostEditChangeChainProperty(FPropertyChangedChainEvent& PropertyChangedEvent)
{
	if ( PropertyChangedEvent.PropertyChain.Num() > 0)
	{
		UProperty* MemberProperty = PropertyChangedEvent.PropertyChain.GetActiveMemberNode()->GetValue();
		if ( MemberProperty != NULL )
		{
			FName PropertyName = MemberProperty->GetFName();
			if (PropertyName == TEXT("FogVolumeActors"))
			{
#if UE3_RETAIL_NATIVE_LOOKUP
				SetFogActorDefaults();
#else
				if (PropertyChangedEvent.ChangeType == EPropertyChangeType::ValueSet)
				{
					INT FogActorIndex = PropertyChangedEvent.GetArrayIndex(TEXT("FogVolumeActors"));
					SetFogActorDefaults(FogActorIndex);
				}
#endif
			}
		}
	}

	Super::PostEditChangeChainProperty(PropertyChangedEvent);
}

/** 
 * Checks for partial fog volume setup that will not render anything.
 */
#if WITH_EDITOR
void UFogVolumeDensityComponent::CheckForErrors()
{
	Super::CheckForErrors();

	for (INT ActorIndex = 0; ActorIndex < FogVolumeActors.Num(); ActorIndex++)
	{
		AActor* CurrentActor = FogVolumeActors(ActorIndex);
		if (CurrentActor)
		{
			for (INT ComponentIndex = 0; ComponentIndex < CurrentActor->Components.Num(); ComponentIndex++)
			{
				UMeshComponent* CurrentComponent = Cast<UMeshComponent>(CurrentActor->Components(ComponentIndex));
				if (CurrentComponent && CurrentComponent->Materials.Num() > 0 && CurrentComponent->Materials(0) != NULL)
				{
					UMaterial* BaseMaterial = CurrentComponent->Materials(0)->GetMaterial();
					if (BaseMaterial)
					{
						if (!BaseMaterial->bUsedWithFogVolumes
							|| (BaseMaterial->LightingModel != MLM_Unlit)
							|| ((BaseMaterial->BlendMode != BLEND_Translucent) && (BaseMaterial->BlendMode != BLEND_Additive) && (BaseMaterial->BlendMode != BLEND_Modulate) && (BaseMaterial->BlendMode != BLEND_ModulateAndAdd))
							|| (!BaseMaterial->EmissiveColor.UseConstant && (BaseMaterial->EmissiveColor.Expression == NULL)))
						{
							GWarn->MapCheck_Add( MCTYPE_WARNING, CurrentActor, *FString( LocalizeUnrealEd( "MapCheck_Message_FogVolumeMaterialNotSetupCorrectly" ) ), TEXT( "FogVolumeMaterialNotSetupCorrectly" ) );
						}
					}
					
				}
			}
		}
	}
}
#endif

#if !UE3_RETAIL_NATIVE_LOOKUP
UMaterialInterface*	UFogVolumeDensityComponent::GetMaterial() const
{
	if (FogMaterial == NULL)
	{
		return DefaultFogVolumeMaterial;
	}
	else
	{
		return FogMaterial;
	}
}
#endif

IMPLEMENT_CLASS(AFogVolumeConstantDensityInfo);
IMPLEMENT_CLASS(UFogVolumeConstantDensityComponent);

/** 
* Creates a copy of the data stored in this component to be used by the rendering thread. 
* This memory is released in FScene::RemoveFogVolume by the rendering thread. 
*/
FFogVolumeDensitySceneInfo* UFogVolumeConstantDensityComponent::CreateFogVolumeDensityInfo(const UPrimitiveComponent* MeshComponent) const
{
#if UE3_RETAIL_NATIVE_LOOKUP
	return new FFogVolumeConstantDensitySceneInfo(this, MeshComponent->Bounds.GetBox());
#else
	// Only create a density info if there is work to be done.
	if( Density > 0 )
	{
		return new FFogVolumeConstantDensitySceneInfo(this, MeshComponent->Bounds.GetBox(), MeshComponent->GetStaticDepthPriorityGroup());
	}
	else
	{
		return NULL;
	}
#endif
}

IMPLEMENT_CLASS(AFogVolumeLinearHalfspaceDensityInfo);
IMPLEMENT_CLASS(UFogVolumeLinearHalfspaceDensityComponent);

void UFogVolumeLinearHalfspaceDensityComponent::SetParentToWorld(const FMatrix& ParentToWorld)
{
	Super::SetParentToWorld(ParentToWorld);
	//get the plane height
	FLOAT W = -ParentToWorld.GetOrigin().Z;
	//get the plane normal
	FVector4 T = ParentToWorld.TransformNormal(FVector(0.0f,0.0f,1.0f));
	FVector PlaneNormal = FVector(T);
	PlaneNormal.Normalize();
	HalfspacePlane = FPlane(PlaneNormal, W);
}

/** 
* Creates a copy of the data stored in this component to be used by the rendering thread. 
* This memory is released in FScene::RemoveFogVolume by the rendering thread. 
*/
FFogVolumeDensitySceneInfo* UFogVolumeLinearHalfspaceDensityComponent::CreateFogVolumeDensityInfo(const UPrimitiveComponent* MeshComponent) const
{
#if UE3_RETAIL_NATIVE_LOOKUP
	return new FFogVolumeLinearHalfspaceDensitySceneInfo(this, MeshComponent->Bounds.GetBox());
#else
	// Only create a density info if there is work to be done.
	if( PlaneDistanceFactor > 0 )
	{
		return new FFogVolumeLinearHalfspaceDensitySceneInfo(this, MeshComponent->Bounds.GetBox(), MeshComponent->GetStaticDepthPriorityGroup());
	}
	else
	{
		return NULL;
	}
#endif
}


IMPLEMENT_CLASS(AFogVolumeSphericalDensityInfo);
IMPLEMENT_CLASS(UFogVolumeSphericalDensityComponent);

void UFogVolumeSphericalDensityComponent::SetParentToWorld(const FMatrix& ParentToWorld)
{
	Super::SetParentToWorld(ParentToWorld);
	SphereCenter = ParentToWorld.GetOrigin();
}

void UFogVolumeSphericalDensityComponent::Attach()
{
#if !UE3_RETAIL_NATIVE_LOOKUP
	// Use the owner's scale to calculate SphereRadius
	SphereRadius = 600.0f * Owner->DrawScale * (Owner->DrawScale3D.X + Owner->DrawScale3D.Y + Owner->DrawScale3D.Z) / 3.0f;
#endif
	Super::Attach();

	if ( PreviewSphereRadius )
	{
		PreviewSphereRadius->SphereRadius = SphereRadius;
	}
}

/** 
* Creates a copy of the data stored in this component to be used by the rendering thread. 
* This memory is released in FScene::RemoveFogVolume by the rendering thread. 
*/
FFogVolumeDensitySceneInfo* UFogVolumeSphericalDensityComponent::CreateFogVolumeDensityInfo(const UPrimitiveComponent* MeshComponent) const
{
#if UE3_RETAIL_NATIVE_LOOKUP
	return new FFogVolumeSphericalDensitySceneInfo(this, MeshComponent->Bounds.GetBox());
#else
	// Only create a density info if there is work to be done.
	if( MaxDensity > 0 )
	{
		return new FFogVolumeSphericalDensitySceneInfo(this, MeshComponent->Bounds.GetBox(), MeshComponent->GetStaticDepthPriorityGroup());
	}
	else
	{
		return NULL;
	}
#endif
}

IMPLEMENT_CLASS(AFogVolumeConeDensityInfo);

#if WITH_EDITOR
void AFogVolumeConeDensityInfo::EditorApplyScale(const FVector& DeltaScale, const FMatrix& ScaleMatrix, const FVector* PivotLocation, UBOOL bAltDown, UBOOL bShiftDown, UBOOL bCtrlDown)
{
	UFogVolumeConeDensityComponent* FogDensityComponent = Cast<UFogVolumeConeDensityComponent>( DensityComponent );
	check( FogDensityComponent );
	
	if (bCtrlDown || bAltDown)
	{
		const FVector ModifiedScale = DeltaScale;
		const FLOAT Multiplier = ( ModifiedScale.X > 0.0f || ModifiedScale.Y > 0.0f || ModifiedScale.Z > 0.0f ) ? 1.0f : -1.0f;
		FogDensityComponent->ConeMaxAngle += Multiplier * ModifiedScale.Size();
		FogDensityComponent->ConeMaxAngle = Max( 0.0f, FogDensityComponent->ConeMaxAngle );
		FogDensityComponent->ConeMaxAngle = Min( 89.0f, FogDensityComponent->ConeMaxAngle );
	}
	else
	{
		const FVector ModifiedScale = DeltaScale * 500.0f;
		const FLOAT Multiplier = ( ModifiedScale.X > 0.0f || ModifiedScale.Y > 0.0f || ModifiedScale.Z > 0.0f ) ? 1.0f : -1.0f;
		FogDensityComponent->ConeRadius += Multiplier * ModifiedScale.Size();
		FogDensityComponent->ConeRadius = Max( 0.0f, FogDensityComponent->ConeRadius );
	}
	PostEditChange();
}
#endif

IMPLEMENT_CLASS(UFogVolumeConeDensityComponent);

void UFogVolumeConeDensityComponent::SetParentToWorld(const FMatrix& ParentToWorld)
{
	Super::SetParentToWorld(ParentToWorld);
	ConeVertex = ParentToWorld.GetOrigin();
	FVector4 T = ParentToWorld.TransformNormal(FVector(1.0f,0.0f,0.0f));
	ConeAxis = FVector(T);
	ConeAxis.Normalize();
}

void UFogVolumeConeDensityComponent::Attach()
{
	Super::Attach();
	if ( PreviewCone )
	{
		PreviewCone->ConeRadius = ConeRadius;
	}
}

/** 
* Creates a copy of the data stored in this component to be used by the rendering thread. 
* This memory is released in FScene::RemoveFogVolume by the rendering thread. 
*/
FFogVolumeDensitySceneInfo* UFogVolumeConeDensityComponent::CreateFogVolumeDensityInfo(const UPrimitiveComponent* MeshComponent) const
{
#if UE3_RETAIL_NATIVE_LOOKUP
	return new FFogVolumeConeDensitySceneInfo(this, MeshComponent->Bounds.GetBox());
#else
	// Only create a density info if there is work to be done.
	if( MaxDensity > 0 )
	{
		return new FFogVolumeConeDensitySceneInfo(this, MeshComponent->Bounds.GetBox(), MeshComponent->GetStaticDepthPriorityGroup());
	}
	else
	{
		return NULL;
	}
#endif
}



#if UE3_RETAIL_NATIVE_LOOKUP
static_assert(sizeof(UFogVolumeDensityComponent) == 0x7c);
static_assert(offsetof(UFogVolumeDensityComponent, ApproxFogLightColor) == 0x5c);
static_assert(offsetof(UFogVolumeDensityComponent, StartDistance) == 0x6c);
static_assert(offsetof(UFogVolumeDensityComponent, FogVolumeActors) == 0x70);
static_assert(sizeof(UFogVolumeConstantDensityComponent) == 0x80);
static_assert(sizeof(UFogVolumeLinearHalfspaceDensityComponent) == 0x90);
static_assert(sizeof(UFogVolumeSphericalDensityComponent) == 0x94);
static_assert(sizeof(UFogVolumeConeDensityComponent) == 0xa4);
static_assert(sizeof(AFogVolumeDensityInfo) == 0x1c8);
static_assert(offsetof(AFogVolumeDensityInfo, DensityComponent) == 0x1c0);
static_assert(sizeof(AFogVolumeConstantDensityInfo) == 0x1c8);
static_assert(sizeof(AFogVolumeLinearHalfspaceDensityInfo) == 0x1c8);
static_assert(sizeof(AFogVolumeSphericalDensityInfo) == 0x1c8);
static_assert(sizeof(AFogVolumeConeDensityInfo) == 0x1c8);

namespace UE3::RetailEngine
{
UClass* StaticClassFogVolumeConeDensityComponent()
{
	return UFogVolumeConeDensityComponent::StaticClass();
}

UClass* StaticClassFogVolumeConeDensityInfo()
{
	return AFogVolumeConeDensityInfo::StaticClass();
}

UClass* StaticClassFogVolumeConstantDensityComponent()
{
	return UFogVolumeConstantDensityComponent::StaticClass();
}

UClass* StaticClassFogVolumeConstantDensityInfo()
{
	return AFogVolumeConstantDensityInfo::StaticClass();
}

UClass* StaticClassFogVolumeDensityInfo()
{
	return AFogVolumeDensityInfo::StaticClass();
}

UClass* StaticClassFogVolumeLinearHalfspaceDensityComponent()
{
	return UFogVolumeLinearHalfspaceDensityComponent::StaticClass();
}

UClass* StaticClassFogVolumeLinearHalfspaceDensityInfo()
{
	return AFogVolumeLinearHalfspaceDensityInfo::StaticClass();
}

UClass* StaticClassFogVolumeSphericalDensityComponent()
{
	return UFogVolumeSphericalDensityComponent::StaticClass();
}

UClass* StaticClassFogVolumeSphericalDensityInfo()
{
	return AFogVolumeSphericalDensityInfo::StaticClass();
}

}

namespace
{
const Native* FindFogVolumeDensityComponentNative(const TCHAR* FunctionName)
{
	if (appStrcmp(FunctionName, TEXT("intUFogVolumeDensityComponentexecSetEnabled")) == 0)
	{
		static const Native SetEnabled = static_cast<Native>(&UFogVolumeDensityComponent::execSetEnabled);
		return &SetEnabled;
	}
	return NULL;
}
}

void InitializeRetailFogVolumeDensityComponentRegistrant(INT& Lookup)
{
	UFogVolumeDensityComponent::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindFogVolumeDensityComponentNative);
}
#endif
