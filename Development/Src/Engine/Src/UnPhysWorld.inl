/**
 * Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
 */

/** Create the physics scene for the world. */
void UWorld::InitWorldRBPhys()
{
#if UE3_GENERIC_EDITOR || WITH_NOVODEX
	if( !RBPhysScene )
	{
		// JTODO: How do we handle changing gravity on the fly?
		FVector Gravity = FVector( 0.f, 0.f, GWorld->GetRBGravityZ() );

		RBPhysScene			= CreateRBPhysScene(Gravity);

#if WITH_APEX && !UE3_GENERIC_EDITOR
		if ( (RBPhysScene != NULL) && (RBPhysScene->ApexScene != NULL) )
		{
			FIApexScene* Scene = RBPhysScene->ApexScene;
			NxApexScene* ApexScene = Scene->GetApexScene();
			if ( ApexScene != NULL )
			{
				AWorldInfo* WorldInfo = GetWorldInfo();
				if(WorldInfo!=NULL)
				{
					if ( WorldInfo->ApexLODResourceBudget >= 0.0f )
					{
						ApexScene->setLODResourceBudget( WorldInfo->ApexLODResourceBudget );
					}
					else
					{
						ApexScene->setLODResourceBudget( GSystemSettings.ApexLODResourceBudget );
					}
					if(GApexManager)
					{
						if(GApexManager->GetModuleDestructible())
						{
							GApexManager->GetModuleDestructible()->setLODBenefitValue(WorldInfo->ApexDestructionLODResourceValue);
						}
						if(GApexManager->GetModuleClothing())
						{
							GApexManager->GetModuleClothing()->setLODBenefitValue(WorldInfo->ApexClothingLODResourceValue);
						}
					}
				}
			}
		}
#endif
	}
#endif // WITH_NOVODEX
}

/** Destroy the physics engine scene. */
void UWorld::TermWorldRBPhys()
{
#if UE3_GENERIC_EDITOR || WITH_NOVODEX
	if(RBPhysScene)
	{
		WaitPhysCompartments(RBPhysScene);
		// Ensure all actors in the world are terminated before we clean up the scene.
		// If we don't do this, we'll have pointers to garbage NxActors and stuff.

		// We cannot iterate over the Levels array as we also need to deal with levels that are no longer associated
		// with the world but haven't been GC'ed before we change the world. The problem is TermWorldRBPhys destroying
		// the Novodex scene which is why we need to make sure all ULevel/ AActor objects have their physics terminated
		// before this happens.
		for( TObjectIterator<ULevel> It; It; ++It )
		{
			ULevel* Level = *It;

			for(INT j=0; j<Level->Actors.Num(); j++)
			{
				AActor* Actor = Level->Actors(j);
				if(Actor)
				{
					check(Actor->IsValid());
					Actor->TermRBPhys(RBPhysScene);
				}
			}

			// Ensure level is cleaned up too.
			Level->TermLevelRBPhys(RBPhysScene);
		}

		// Ensure that all primitive components had a chance to delete their BodyInstance data.
		for( TObjectIterator<UPrimitiveComponent> It; It; ++It )
		{
			UPrimitiveComponent* PrimitiveComponent = *It;
			PrimitiveComponent->TermComponentRBPhys(RBPhysScene);
		}

		// Make sure to release any deferred removals...
		DeferredRBResourceCleanup(RBPhysScene, FALSE);

		// Then release the scene itself.
		DestroyRBPhysScene(RBPhysScene);
		RBPhysScene = NULL;
	}
#endif // WITH_NOVODEX
}

/** Fire off physics engine thread. */
void UWorld::TickWorldRBPhys(FLOAT DeltaSeconds)
{

#if UE3_GENERIC_EDITOR || WITH_NOVODEX
	if (!RBPhysScene)
		return;

	FRBPhysScene* UseScene = RBPhysScene;

	// wait for any scenes that may still be running.
	WaitPhysCompartments(UseScene);

	// When ticking the main scene, clean up any physics engine resources (once a frame)
	DeferredRBResourceCleanup(UseScene, TRUE);

	FVector DefaultGravity( 0.f, 0.f, GWorld->GetRBGravityZ() );

	UseScene->SetGravity(DefaultGravity);

#if UE3_RETAIL_NATIVE_LOOKUP
	const AWorldInfo* Info = GetWorldInfo();
	const FPhysXTiming& Timing = Info->PhysicsTimings.PrimarySceneTiming;
	TickRBPhysScene(UseScene, Min(DeltaSeconds, Info->MaxPhysicsDeltaTime), Timing.TimeStep, Timing.bFixedTimeStep);
#else
	TickRBPhysScene(UseScene, DeltaSeconds);
#endif
#endif // WITH_NOVODEX
}

/**
 * Waits for the physics scene to be done processing - blocking the main game thread if necessary.
 */
void UWorld::WaitWorldRBPhys()
{
#if UE3_GENERIC_EDITOR || WITH_NOVODEX
	if (!RBPhysScene)
		return;


	WaitRBPhysScene(RBPhysScene);
#if UE3_GENERIC_EDITOR
	DispatchEditorConstraintBreaks(RBPhysScene);
	AddEditorPhysicsDebugLines(RBPhysScene, LineBatcher);
#elif WITH_NOVODEX && (UE3_RETAIL_NATIVE_LOOKUP || !FINAL_RELEASE || FINAL_RELEASE_DEBUGCONSOLE)
	if(!RBPhysScene->UsingBufferedScene)
	{
		RBPhysScene->AddNovodexDebugLines(GWorld->LineBatcher);
	}
#endif // !FINAL_RELEASE || FINAL_RELEASE_DEBUGCONSOLE

#endif // WITH_NOVODEX
}

/**
 *  Get a new BodyInstance from the pool, copying the values from the supplied BodyInstance.
 *	TemplateBody can by NULL, in which case the resulting BodyInstance will have the class default properties.
 */
URB_BodyInstance* UWorld::InstanceRBBody(URB_BodyInstance const * TemplateBody)
{
	URB_BodyInstance* NewBI = NULL;
	if(BodyInstancePool.Num() > 0)
	{
		NewBI = BodyInstancePool.Pop();
	}
	else
	{
		NewBI = ConstructObject<URB_BodyInstance>(URB_BodyInstance::StaticClass(), this, NAME_None);

		// If we _want_ class default objects for this body, we can just return now.
		if(!TemplateBody)
		{
			return NewBI;
		}
	}

	// Use passed in template (if present) or class default object otherwise
	URB_BodyInstance const * UseTemplate = TemplateBody ? TemplateBody : (URB_BodyInstance*)(URB_BodyInstance::StaticClass()->GetDefaultObject());

	// Check various instance pointers are NULL in the template - don't handle these
	check(UseTemplate->OwnerComponent == NULL);
	check(UseTemplate->BodyData == NULL);
	check(UseTemplate->BoneSpring == NULL);
	check(UseTemplate->BoneSpringKinActor == NULL);

	// We use appMemcpy to copy all the per instance properties from the default object.
	void* DestStartAddr = (void*)&(NewBI->OwnerComponent);
	// The size of data to copy is the distance between last and first property, plus the size of the last property.
	INT Size = ((BYTE*)&(NewBI->PhysMaterialOverride) - (BYTE*)&(NewBI->OwnerComponent)) + sizeof(NewBI->PhysMaterialOverride);

	void* SrcStartAddr = (void*)&(UseTemplate->OwnerComponent);

	// Do the copy
	appMemcpy(DestStartAddr, SrcStartAddr, Size);

	return NewBI;
}

/** Return an RB_BodyInstance to the pool - must not keep a reference to it after this! */
void UWorld::ReturnRBBody(URB_BodyInstance* ReturnBody)
{
	check(ReturnBody);
	check(!BodyInstancePool.ContainsItem(ReturnBody));

	// Clear refs
	ReturnBody->OwnerComponent = NULL;
	ReturnBody->BodyData = NULL;
	ReturnBody->BoneSpring = NULL;
	ReturnBody->BoneSpringKinActor = NULL;

#if !DISABLE_POOLED_RB_INSTANCES
	BodyInstancePool.Push(ReturnBody);
#endif
}

/** Get a new ConstraintInstance from the pool, copying the values from the supplied ConstraintInstance. */
URB_ConstraintInstance* UWorld::InstanceRBConstraint(URB_ConstraintInstance const * TemplateConstraint)
{
	URB_ConstraintInstance* NewCI = NULL;
	if(ConstraintInstancePool.Num() > 0)
	{
		NewCI = ConstraintInstancePool.Pop();
	}
	else
	{
		NewCI = ConstructObject<URB_ConstraintInstance>(URB_ConstraintInstance::StaticClass(), this, NAME_None);

		// If we _want_ class default objects for this constraint, we can just return now.
		if(!TemplateConstraint)
		{
			return NewCI;
		}
	}

	// Use passed in template (if present) or class default object otherwise
	URB_ConstraintInstance const * UseTemplate = TemplateConstraint ? TemplateConstraint : (URB_ConstraintInstance*)(URB_ConstraintInstance::StaticClass()->GetDefaultObject());

	// Check various instance pointers are NULL in the template - don't handle these
	check(UseTemplate->Owner == NULL);
	check(UseTemplate->OwnerComponent == NULL);
	check(UseTemplate->DummyKinActor == NULL);

	// We use appMemcpy to copy all the per instance properties from the default object.
	void* DestStartAddr = (void*)&(NewCI->Owner);
	// The size of data to copy is the distance between last and first property, plus the size of the last property.
	INT Size = ((BYTE*)&(NewCI->DummyKinActor) - (BYTE*)&(NewCI->Owner)) + sizeof(NewCI->DummyKinActor);

	void* SrcStartAddr = (void*)&(UseTemplate->Owner);

	// Do the copy
	appMemcpy(DestStartAddr, SrcStartAddr, Size);

	return NewCI;
}

/** Return an RB_ConstraintInstance to the pool - must not keep a reference to it after this! */
void UWorld::ReturnRBConstraint(URB_ConstraintInstance* ReturnConstraint)
{
	check(ReturnConstraint);
	check(!ConstraintInstancePool.ContainsItem(ReturnConstraint));

	// Clear refs
	ReturnConstraint->Owner = NULL;
	ReturnConstraint->OwnerComponent = NULL;
	ReturnConstraint->DummyKinActor = NULL;

#if !DISABLE_POOLED_RB_INSTANCES
	ConstraintInstancePool.Push(ReturnConstraint);
#endif
}

/**
* Tells the world to compact the world's object pools to return memory to general availability
*/
void AWorldInfo::ClearObjectPools()
{
	GWorld->ConstraintInstancePool.Empty();
	GWorld->BodyInstancePool.Empty();
#if !UE3_RETAIL_NATIVE_LOOKUP
	GWorld->AnimTreePool.Empty();
#endif
}

