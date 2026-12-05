#if WITH_NOVODEX
void AActor::SyncActorToClothPhysics()
{
	USkeletalMeshComponent* SkelComp = Cast<USkeletalMeshComponent>(CollisionComponent);

#if WITH_NOVODEX && !defined(NX_DISABLE_CLOTH)
	if(SkelComp && SkelComp->bEnableClothSimulation && (SkelComp->ClothSim != NULL))
	{
		NxCloth* Cloth = (NxCloth *)SkelComp->ClothSim;

		if(!SkelComp->SkeletalMesh || !SkelComp->SkeletalMesh->bEnableClothLineChecks || Cloth->isSleeping())
		{
			return;
		}

#if UE3_RETAIL_NATIVE_LOOKUP
		UE3::RetailEngine::UntouchNonOverlappingActors(*this);
#endif
		FindTouchingActors();
	}
#endif
}

#endif // WITH_NOVODEX

void AActor::physSoftBody(FLOAT DeltaTime)
{
#if WITH_NOVODEX
	if (!bNoEncroachCheck)
	{
		SyncActorToRBPhysics();
		SyncActorToClothPhysics();
	}
#endif
}
