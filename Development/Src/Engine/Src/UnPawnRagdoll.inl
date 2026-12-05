UBOOL APawn::InitRagdoll()
{
	if (bDeleteMe)
	{
#if !UE3_RETAIL_NATIVE_LOOKUP
		debugf( TEXT("InitRagdoll: Pawn (%s) is deleted!"), *GetName() );
#endif
		return false;
	}
	else if (!Mesh || !Mesh->PhysicsAsset)
	{
		return false;
	}
	else if (Physics == PHYS_RigidBody && Mesh == CollisionComponent)
	{
		// we are already in ragdoll - do nothing and say we were successful
		return true;
	}
	else if (Mesh->GetOwner() != this)
	{
#if !UE3_RETAIL_NATIVE_LOOKUP
		debugf(TEXT("InitRagdoll: SkeletalMeshComponent.Owner (%x) is not the Pawn (%x)"), Mesh->GetOwner(), this);
#endif
		return false;
	}
	else
	{
		// if we had some other rigid body thing going on, cancel it
		if (Physics == PHYS_RigidBody)
		{
			//@note: Falling instead of None so Velocity/Acceleration don't get cleared
			setPhysics(PHYS_Falling);
		}

		// initialize physics/etc
		PreRagdollCollisionComponent = CollisionComponent;
		CollisionComponent = Mesh;
		Mesh->PhysicsWeight = 1.0f;
		Mesh->SetHasPhysicsAssetInstance(TRUE);

		// inherit velocity from moving bases
		FVector BaseLinearVel(0.f);
		if (Base && !Base->IsStatic())
		{
			BaseLinearVel = Base->Velocity;

			if (!Base->AngularVelocity.IsZero())
			{
				FVector BaseLinearVelFromAngularVel = Base->AngularVelocity ^ (Location - Base->Location);	//RelativeLocation;
				BaseLinearVel += BaseLinearVelFromAngularVel;
			}
		}

		setPhysics(PHYS_RigidBody);

		// You never want bodies fixed when in PHYS_RigidBody, otherwise you get feedback loop and character flies off!
		if(Mesh->PhysicsAssetInstance)
		{
			Mesh->PhysicsAssetInstance->SetAllBodiesFixed(FALSE);
		}

		Mesh->WakeRigidBody();

		if (!BaseLinearVel.IsZero())
		{
			Mesh->SetRBLinearVelocity(BaseLinearVel, TRUE);
		}

		return true;
	}
}

/** the opposite of InitRagdoll(); resets CollisionComponent to the default,
 * sets physics to PHYS_Falling, and calls TermArticulated() on the SkeletalMeshComponent
 * @return true on success, false if there is no Mesh, the Mesh is not in ragdoll, or we're otherwise not able to terminate the physics
 */
UBOOL APawn::TermRagdoll()
{
	if (bDeleteMe)
	{
#if !UE3_RETAIL_NATIVE_LOOKUP
		debugf( TEXT("TermRagdoll: Pawn (%s) is deleted!"), *GetName() );
#endif
		return false;
	}
	else if (Mesh == NULL || Mesh->PhysicsAsset == NULL || Mesh != CollisionComponent)
	{
		return false;
	}
	else
	{
		if (Mesh->GetOwner() != this)
		{
#if !UE3_RETAIL_NATIVE_LOOKUP
			debugf(TEXT("TermRagdoll: SkeletalMeshComponent.Owner (%x) is not the Pawn (%x)"), Mesh->GetOwner(), this);
#endif
			return false;
		}
		else
		{
			// reset physics/etc
			if (PreRagdollCollisionComponent != NULL && PreRagdollCollisionComponent->IsAttached() && PreRagdollCollisionComponent->GetOwner() == this)
			{
				CollisionComponent = PreRagdollCollisionComponent;
			}
			else
			{
				CollisionComponent = CylinderComponent;
			}
			PreRagdollCollisionComponent = NULL;
			Mesh->PhysicsWeight = 0.f;
			Mesh->SetHasPhysicsAssetInstance(FALSE);
			if (Physics == PHYS_RigidBody)
			{
				setPhysics(PHYS_Falling);
			}

			return true;
		}
	}
}
