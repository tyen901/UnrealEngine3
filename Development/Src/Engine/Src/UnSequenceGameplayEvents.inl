UBOOL USeqEvent_SeeDeath::CheckActivate(AActor *InOriginator, AActor *InInstigator, UBOOL bTest, TArray<INT>* ActivateIndices, UBOOL bPushTop)
{
	UBOOL bResult = Super::CheckActivate(InOriginator, InInstigator, bTest, ActivateIndices, bPushTop);

	if( bResult && bEnabled && !bTest )
	{
		APawn* Victim = Cast<APawn>(InInstigator);
		if( Victim )
		{
			TArray<UObject**> VictimVars;
			GetObjectVars(VictimVars,TEXT("Victim"));
			for (INT Idx = 0; Idx < VictimVars.Num(); Idx++)
			{
				*(VictimVars(Idx)) = Victim;
			}

			TArray<UObject**> KillerVars;
			GetObjectVars(KillerVars,TEXT("Killer"));
			for (INT Idx = 0; Idx < KillerVars.Num(); Idx++)
			{
				if (Victim->LastHitBy != NULL)
				{
					*(KillerVars(Idx)) = Victim->LastHitBy->Pawn;
				}
				else
				{
					*(KillerVars(Idx)) = NULL;
				}
			}

			TArray<UObject**> WitnessVars;
			GetObjectVars(WitnessVars,TEXT("Witness"));
			for (INT Idx = 0; Idx < WitnessVars.Num(); Idx++)
			{
				*(WitnessVars(Idx)) = InOriginator;
			}
		}
	}

	return bResult;
}

UBOOL USeqEvent_ProjectileLanded::CheckActivate(AActor *InOriginator, AActor *InInstigator, UBOOL bTest, TArray<INT>* ActivateIndices, UBOOL bPushTop)
{
	UBOOL bResult = Super::CheckActivate(InOriginator, InInstigator, bTest, ActivateIndices, bPushTop);

	if( bResult && bEnabled && !bTest )
	{
		AProjectile* Proj = Cast<AProjectile>(InInstigator);
		if(  Proj &&
			(MaxDistance <= 0.f || (Proj->Location - Originator->Location).SizeSquared() <= (MaxDistance * MaxDistance)) )
		{
			TArray<UObject**> ProjVars;
			GetObjectVars(ProjVars,TEXT("Projectile"));
			for (INT Idx = 0; Idx < ProjVars.Num(); Idx++)
			{
				*(ProjVars(Idx)) = Proj;
			}

			TArray<UObject**> ShooterVars;
			GetObjectVars(ShooterVars,TEXT("Shooter"));
			for (INT Idx = 0; Idx < ShooterVars.Num(); Idx++)
			{
				*(ShooterVars(Idx)) = Proj->Instigator;
			}

			TArray<UObject**> WitnessVars;
			GetObjectVars(WitnessVars,TEXT("Witness"));
			for (INT Idx = 0; Idx < WitnessVars.Num(); Idx++)
			{
				*(WitnessVars(Idx)) = InOriginator;
			}
		}
		else
		{
			bResult = 0;
		}
	}

	return bResult;
}
