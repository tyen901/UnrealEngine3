// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

IMPLEMENT_CLASS(USeqAct_CommitMapChange);
IMPLEMENT_CLASS(USeqAct_PrepareMapChange);
IMPLEMENT_CLASS(USeqAct_WaitForLevelsVisible);

UBOOL USeqAct_WaitForLevelsVisible::CheckLevelsVisible()
{
	for (INT Index = 0; Index < LevelNames.Num(); ++Index)
	{
#if UE3_RETAIL_NATIVE_LOOKUP
		const FName LevelName = GIsPlayInEditorWorld
			? FName(*(FString(PLAYWORLD_PACKAGE_PREFIX) + LevelNames(Index).ToString()))
			: LevelNames(Index);
#else
		const FName LevelName = MakeSafeLevelName(LevelNames(Index));
#endif
		if (LevelName == NAME_None)
			continue;

		UPackage* Package = Cast<UPackage>(StaticFindObjectFast(UPackage::StaticClass(), NULL, LevelName));
		UWorld* World = Package
			? Cast<UWorld>(StaticFindObjectFast(UWorld::StaticClass(), Package, NAME_TheWorld))
			: NULL;
		if (!World)
		{
			if (bShouldBlockOnLoad)
				GWorld->GetWorldInfo()->bRequestedBlockOnAsyncLoading = TRUE;
			return FALSE;
		}

		check(World->PersistentLevel);
		if (GWorld->Levels.FindItemIndex(World->PersistentLevel) == INDEX_NONE
			|| World->PersistentLevel->bHasVisibilityRequestPending)
			return FALSE;
	}
	return TRUE;
}

UBOOL USeqAct_WaitForLevelsVisible::UpdateOp(FLOAT)
{
	return CheckLevelsVisible();
}

#if !UE3_RETAIL_NATIVE_LOOKUP
void USeqAct_PrepareMapChange::PostLoad()
{
	Super::PostLoad();
	if (GIsEditor && MainLevelName != NAME_None)
		UpdateStatus();
}
#endif

void USeqAct_PrepareMapChange::Activated()
{
#if !UE3_RETAIL_NATIVE_LOOKUP
	USequenceOp::Activated();
#endif

	AWorldInfo* WorldInfo = GetWorldInfo();
	if (WorldInfo->NetMode == NM_Client)
	{
#if !UE3_RETAIL_NATIVE_LOOKUP
		KISMET_WARN(TEXT("PrepareMapChange action only works on servers"));
#endif
		return;
	}
	if (WorldInfo->IsPreparingMapChange())
	{
#if !UE3_RETAIL_NATIVE_LOOKUP
		KISMET_WARN(TEXT("PrepareMapChange already pending"));
#endif
		return;
	}
	if (MainLevelName == NAME_None)
	{
#if !UE3_RETAIL_NATIVE_LOOKUP
		KISMET_WARN(TEXT("%s being activated without a level to load"), *GetFullName());
#endif
		return;
	}

	TArray<FName> LevelNames;
#if UE3_RETAIL_NATIVE_LOOKUP
	LevelNames.AddItem(MainLevelName);
	LevelNames.Append(InitiallyLoadedSecondaryLevelNames);
#else
	LevelNames.AddItem(MakeSafeLevelName(MainLevelName));
	for (INT Index = 0; Index < InitiallyLoadedSecondaryLevelNames.Num(); ++Index)
		LevelNames.AddItem(MakeSafeLevelName(InitiallyLoadedSecondaryLevelNames(Index)));
#endif

	UBOOL bFoundLocalPlayer = FALSE;
	for (AController* C = GetWorldInfo()->ControllerList; C; C = C->NextController)
	{
		if (APlayerController* PC = C->GetAPlayerController())
		{
			bFoundLocalPlayer = (bFoundLocalPlayer || PC->IsLocalPlayerController());
			for (INT Index = 0; Index < LevelNames.Num(); ++Index)
				PC->eventClientPrepareMapChange(LevelNames(Index), Index == 0, Index == LevelNames.Num() - 1);
		}
	}
	if (!bFoundLocalPlayer)
		WorldInfo->PrepareMapChange(LevelNames);

	if (bIsHighPriority)
	{
		WorldInfo->bHighPriorityLoading = TRUE;
		WorldInfo->bNetDirty = TRUE;
		WorldInfo->bForceNetUpdate = TRUE;
	}
}

UBOOL USeqAct_PrepareMapChange::UpdateOp(FLOAT)
{
	UGameEngine* GameEngine = Cast<UGameEngine>(GEngine);
	return GameEngine && GameEngine->IsReadyForMapChange();
}

void USeqAct_PrepareMapChange::DeActivated()
{
	Super::DeActivated();
	if (bIsHighPriority)
	{
		AWorldInfo* WorldInfo = GetWorldInfo();
		WorldInfo->bHighPriorityLoading = FALSE;
		WorldInfo->bNetDirty = TRUE;
		WorldInfo->bForceNetUpdate = TRUE;
	}
}

void USeqAct_PrepareMapChange::UpdateStatus()
{
	FString PackageFilename;
	const auto HasPackage = [&PackageFilename](FName LevelName)
	{
#if !UE3_RETAIL_NATIVE_LOOKUP
		LevelName = MakeSafeLevelName(LevelName);
#endif
		return GPackageFileCache->FindPackageFile(*LevelName.ToString(), NULL, PackageFilename);
	};
	bStatusIsOk = HasPackage(MainLevelName);
	for (INT Index = 0; bStatusIsOk && Index < InitiallyLoadedSecondaryLevelNames.Num(); ++Index)
		bStatusIsOk = HasPackage(InitiallyLoadedSecondaryLevelNames(Index));
}

void USeqAct_PrepareMapChange::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	if (UProperty* Property = PropertyChangedEvent.Property)
	{
		const FName Name = Property->GetFName();
		if (Name == FName(TEXT("MainLevelName")) || Name == FName(TEXT("InitiallyLoadedSecondaryLevelNames")))
			UpdateStatus();
	}
	Super::PostEditChangeProperty(PropertyChangedEvent);
}

void USeqAct_CommitMapChange::Activated()
{
#if !UE3_RETAIL_NATIVE_LOOKUP
	USequenceOp::Activated();
#endif
	AWorldInfo* WorldInfo = GetWorldInfo();
	if (WorldInfo->NetMode == NM_Client)
	{
#if !UE3_RETAIL_NATIVE_LOOKUP
		KISMET_WARN(TEXT("PrepareMapChange action only works on servers"));
#endif
		return;
	}

	UBOOL bFoundLocalPlayer = FALSE;
	for (AController* Controller = WorldInfo->ControllerList; Controller; Controller = Controller->NextController)
	{
		if (APlayerController* Player = Controller->GetAPlayerController())
		{
			bFoundLocalPlayer = bFoundLocalPlayer || Player->IsLocalPlayerController();
			Player->eventClientCommitMapChange();
		}
	}
	if (!bFoundLocalPlayer)
		WorldInfo->CommitMapChange();
}
