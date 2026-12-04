#if WITH_NOVODEX
/** Utility for ensuring that Vec has a magnitude no larger than MaxMag. */
static NxVec3 ClampVecMag(NxVec3& Vec, FLOAT MaxMag)
{
	if(Vec.magnitudeSquared() > MaxMag * MaxMag)
	{
		Vec *= (MaxMag / Vec.magnitude());
	}

	return Vec;
}
#endif // WITH_NOVODEX

/** Utility to add extra forces necessary for rigid-body gravity and damping to the collision component. */
void AActor::AddRBGravAndDamping()
{
#if WITH_NOVODEX
	FLOAT RigidBodyDamping = 0.f;
	FMatrix BrushMatrix;
	FVector BrushScale3D;
	if(PhysicsVolume)
	{
		// Ensure damping is always positive.
		RigidBodyDamping = ::Max(PhysicsVolume->RigidBodyDamping, 0.f);

		if(PhysicsVolume->BrushComponent)
		{
			PhysicsVolume->BrushComponent->GetTransformAndScale(BrushMatrix, BrushScale3D);
		}
	}

	// See if we are not in the default physics volume, or we have some damping in this volume.

	// Gravity for this Actor.
	FLOAT GravZ = GetGravityZ();

	// See InitWorldRBPhys - this is the PhysX default 'scene' gravity.
	FLOAT RBGravZ = GWorld->GetRBGravityZ();

	NxVec3 nZoneVel(0,0,0);
	if(PhysicsVolume)
	{
		nZoneVel = U2NPosition(PhysicsVolume->ZoneVelocity);
	}

	if(CollisionComponent)
	{
		// In articulated skeletal case, we have to iterate over all bodies applying the necessary force to each one.
		USkeletalMeshComponent* SkelComp = Cast<USkeletalMeshComponent>(CollisionComponent);
		if(SkelComp && !SkelComp->bUseSingleBodyPhysics)
		{
			FVector Scale3D = DrawScale3D * DrawScale * SkelComp->Scale * SkelComp->Scale3D;

			if(SkelComp->PhysicsAssetInstance)
			{
				for(INT i=0; i<SkelComp->PhysicsAssetInstance->Bodies.Num(); i++)
				{
					URB_BodyInstance* BodyInst = SkelComp->PhysicsAssetInstance->Bodies(i);
					check(BodyInst);

					FLOAT const DeltaGravZ = (GravZ * BodyInst->CustomGravityFactor) - RBGravZ;
					if( Abs(DeltaGravZ) > KINDA_SMALL_NUMBER || RigidBodyDamping > 0.f )
					{
						NxVec3 nDeltaGrav = U2NPosition( FVector(0.f, 0.f, DeltaGravZ) );

						NxActor* nActor = BodyInst->GetNxActor();
						if(nActor && nActor->isDynamic() && !nActor->readBodyFlag(NX_BF_KINEMATIC))
						{
							UBOOL bSkipBody = FALSE;
							// If desired, see if this bone is actually within the physics volume before applying effects.
							if(PhysicsVolume && PhysicsVolume->BrushComponent && SkelComp->bPerBoneVolumeEffects)
							{
								// We need to get the AABB for this bone
								check(SkelComp->PhysicsAsset);
								URB_BodySetup* BodySetup = SkelComp->PhysicsAsset->BodySetup(i);
								check(BodySetup);

								// Use transform from physics body - graphics matrices may not be up to date
								FMatrix BodyTM = BodyInst->GetUnrealWorldTM();

								FBox BodyBox = BodySetup->AggGeom.CalcAABB( BodyTM, Scale3D );
								FVector BodyCenter, BodyExtent;
								BodyBox.GetCenterAndExtents(BodyCenter, BodyExtent);

								// Then test against the brush of the physics volume.
								FCheckResult Dummy;
								UBOOL bHit = !PhysicsVolume->BrushComponent->BrushAggGeom.PointCheck(Dummy, BrushMatrix, BrushScale3D, BodyCenter, BodyExtent);

								// If we are not overlapping the volume - skip the body.
								if(!bHit)
								{
									bSkipBody = TRUE;
								}
							}

							if(!bSkipBody)
							{
								// Apply gravity force.
								AddForceNoWake( nActor, nActor->getMass() * nDeltaGrav );

								// If we have a physics volume, apply damping between objects velocity and the zone velocity.
								if(RigidBodyDamping > 0.f)
								{
									NxVec3 nRelVel = nActor->getLinearVelocity() - nZoneVel;
									NxVec3 nDampForce = -RigidBodyDamping * nRelVel * nActor->getMass();
									AddForceZeroCheck( nActor, ClampVecMag(nDampForce, PhysicsVolume->MaxDampingForce) );
								}
							}
						}
					}
				}
			}
		}
		// In the single-body case, we just use GetNxActor to get the one body and apply the force to it.
		else
		{
			URB_BodyInstance* BodyInst = CollisionComponent->BodyInstance;
			if (BodyInst)
			{
				FLOAT const DeltaGravZ = (GravZ * BodyInst->CustomGravityFactor) - RBGravZ;
				if( Abs(DeltaGravZ) > KINDA_SMALL_NUMBER || RigidBodyDamping > 0.f )
				{
					NxVec3 nDeltaGrav = U2NPosition( FVector(0.f, 0.f, DeltaGravZ) );

					NxActor* nActor = BodyInst->GetNxActor();

					if(nActor && nActor->isDynamic() && !nActor->readBodyFlag(NX_BF_KINEMATIC))
					{
						AddForceNoWake( nActor, nActor->getMass() * nDeltaGrav );

						if(RigidBodyDamping > 0.f)
						{
							NxVec3 nRelVel = nActor->getLinearVelocity() - nZoneVel;
							NxVec3 nDampForce = -RigidBodyDamping * nRelVel * nActor->getMass();
							AddForceZeroCheck( nActor, ClampVecMag(nDampForce, PhysicsVolume->MaxDampingForce) );
						}
					}
				}
			}
		}
	}
#endif // WITH_NOVODEX
}

