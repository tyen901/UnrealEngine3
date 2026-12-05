static_assert(offsetof(APawn, PhysicsPushBody) == 0x3bc);

void APawn::SetPushesRigidBodies(UBOOL NewPushes)
{
	bPushesRigidBodies = NewPushes;

#if WITH_NOVODEX
	if (!bPushesRigidBodies)
	{
		if (PhysicsPushBody && GWorld->RBPhysScene)
		{
			NxScene* Scene = GWorld->RBPhysScene->GetNovodexPrimaryScene();
			if (Scene)
			{
				NxActor* Sensor = PhysicsPushBody;
				PhysicsPushBody = NULL;
				Scene->releaseActor(*Sensor);
			}
		}
		return;
	}

	if (PhysicsPushBody || !CollisionComponent || !CollisionComponent->IsAttached() || !GWorld->RBPhysScene)
	{
		return;
	}

	NxActorDesc Sensor;
	Sensor.globalPose = U2NTransform(FTranslationMatrix(CollisionComponent->LocalToWorld.GetOrigin()));
	Sensor.density = 1.0f;
	Sensor.flags |= NX_AF_DISABLE_RESPONSE;

	FVector Extent = GetCylinderExtent();
	Extent.X += RBPushRadius;
	Extent.Y += RBPushRadius;

	NxBoxShapeDesc Box;
	Box.dimensions = U2NPosition(Extent);
	FRBCollisionChannelContainer Channels(0);
	Channels.SetChannel(RBCC_Default, TRUE);
	Channels.SetChannel(RBCC_EffectPhysics, TRUE);
	Channels.SetChannel(RBCC_GameplayPhysics, TRUE);
	Box.groupsMask = CreateGroupsMask(RBCC_Pawn, &Channels);
	Sensor.shapes.push_back(&Box);

	NxBodyDesc Body;
	Body.flags |= NX_BF_KINEMATIC | NX_BF_ENERGY_SLEEP_TEST;
	Sensor.body = &Body;

	NxScene* Scene = GWorld->RBPhysScene->GetNovodexPrimaryScene();
	if (Scene)
	{
		PhysicsPushBody = Scene->createActor(Sensor);
		if (PhysicsPushBody)
		{
			PhysicsPushBody->setGroup(UNX_GROUP_NOTIFYCOLLIDE);
			PhysicsPushBody->userData = this;
		}
	}
#endif
}

void APawn::UpdatePushBody()
{
#if WITH_NOVODEX
	if (CollisionComponent && CollisionComponent->IsAttached() && PhysicsPushBody)
	{
		const FTranslationMatrix Transform(CollisionComponent->LocalToWorld.GetOrigin());
		PhysicsPushBody->moveGlobalPose(U2NTransform(Transform));
	}
#endif
}
