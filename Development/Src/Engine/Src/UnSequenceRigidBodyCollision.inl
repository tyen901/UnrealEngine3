void USeqEvent_RigidBodyCollision::CheckRBCollisionActivate(const FRigidBodyCollisionInfo& OriginatorInfo,
															const FRigidBodyCollisionInfo& InstigatorInfo,
															const TArray<FRigidBodyContactInfo>& ContactInfos,
															FLOAT VelMag)
{
	// If it is above threshold, call back CheckActive function. This should take care of re-triggering etc.
	if(VelMag > MinCollisionVelocity)
	{
		UBOOL bActivated = CheckActivate(OriginatorInfo.Actor, InstigatorInfo.Actor, FALSE);
		if(bActivated)
		{
			// Set the impact velocity output.
			TArray<FLOAT*> FloatVars;
			GetFloatVars(FloatVars,TEXT("ImpactVelocity"));
			if (FloatVars.Num() > 0)
			{
				for (INT Idx = 0; Idx < FloatVars.Num(); Idx++)
				{
					*(FloatVars(Idx)) = VelMag;
				}
			}

			// Set the impact location output.
			FVector ContactPos = (ContactInfos.Num() > 0) ? ContactInfos(0).ContactPosition : FVector(0.f, 0.f, 0.f);
			TArray<FVector*> VectorVars;
			GetVectorVars(VectorVars,TEXT("ImpactLocation"));
			if (VectorVars.Num() > 0)
			{
				for (INT Idx = 0; Idx < VectorVars.Num(); Idx++)
				{
					*(VectorVars(Idx)) = ContactPos;
				}
			}
		}
	}
}
