#include "Sorting.h"

namespace
{
constexpr INT BytesPerMiB = 1024 * 1024;
constexpr INT TextureUpdatesPerSweep = 5;
constexpr INT CharacterStreamingHeadStart = 10;
constexpr INT TexturePoolRecoveryUpdates = 3;
constexpr INT StreamingBytesPerUpdate = 3 * BytesPerMiB;
constexpr FLOAT MinStreamingFudgeFactor = 0.1f;
constexpr FLOAT MaxStreamingFudgeFactor = 10.0f;
constexpr FLOAT MaxStreamingFudgeStepTime = 0.1f;

INT GetAllowedMipCount(const UTexture2D& Texture)
{
	return Max(1, Texture.Mips.Num() - Texture.GetCachedLODBias());
}

INT ClampWantedMipCount(const UTexture2D& Texture, INT WantedMips, INT AllowedMips)
{
	const INT MinMips = Min(AllowedMips, GMinTextureResidentMipCount);
	const INT MaxMips = Min(AllowedMips, GMaxTextureMipCount);
	const INT TailMips = Max(0, Texture.Mips.Num() - Texture.MipTailBaseIdx);
	return Max(TailMips, Clamp(WantedMips, MinMips, MaxMips));
}

UBOOL CanStreamTexture(UTexture2D& Texture)
{
	return Texture.bIsStreamable && !Texture.NeverStream &&
		Texture.Mips.Num() > GMinTextureResidentMipCount && Texture.IsReadyForStreaming();
}

INT GetLastRenderWantedMips(const UTexture2D& Texture, INT MaxMips)
{
	constexpr FLOAT FullyResidentRenderAge = 45.0f;
	constexpr FLOAT ReducedResidentRenderAge = 90.0f;
	const FLOAT Age = GCurrentTime - Texture.Resource->LastRenderTime;
	if (Age < FullyResidentRenderAge)
		return MaxMips;
	return Age < ReducedResidentRenderAge ? MaxMips - 1 : 0;
}

struct FRequestedMipOrder
{
	static INT Compare(const UTexture2D* A, const UTexture2D* B)
	{
		const INT Cache = A->TextureFileCacheName.GetIndex() - B->TextureFileCacheName.GetIndex();
		if (Cache)
			return Cache;
		const INT AMip = Max(0, A->Mips.Num() - A->CachedRequestedMips);
		const INT BMip = Max(0, B->Mips.Num() - B->CachedRequestedMips);
		return A->Mips(AMip).Data.GetBulkDataOffsetInFile() - B->Mips(BMip).Data.GetBulkDataOffsetInFile();
	}
};
}

TArray<FStreamingViewInfo> FStreamingManagerBase::CurrentViewInfos;
UBOOL FStreamingManagerBase::bPendingRemoveViews = FALSE;

void FStreamingManagerBase::AddViewInformation(const FVector& ViewOrigin, FLOAT ScreenSize,
	FLOAT FOVScreenSize, FLOAT, UBOOL, FLOAT)
{
	CurrentViewInfos.AddItem(FStreamingViewInfo(ViewOrigin, ScreenSize, FOVScreenSize, 1.0f, FALSE, 0.0f));
}

void FStreamingManagerBase::RemoveStreamingViews(ERemoveStreamingViews RemovalType)
{
	if (RemovalType == RemoveStreamingViews_All)
		bPendingRemoveViews = TRUE;
}

void FStreamingManagerBase::Tick(FLOAT DeltaTime, UBOOL bProcessEverything)
{
	UpdateResourceStreaming(DeltaTime, bProcessEverything);
}

FStreamingManagerCollection::FStreamingManagerCollection()
	: NumIterations(1)
	, DisableResourceStreamingCount(0)
{
}

void FStreamingManagerCollection::AddStreamingManager(FStreamingManagerBase* StreamingManager)
{
	StreamingManagers.AddItem(StreamingManager);
}

void FStreamingManagerCollection::RemoveStreamingManager(FStreamingManagerBase* StreamingManager)
{
	StreamingManagers.RemoveItem(StreamingManager);
}

void FStreamingManagerCollection::SetNumIterationsForNextFrame(INT Count)
{
	NumIterations = Count;
}

void FStreamingManagerCollection::UpdateResourceStreaming(FLOAT DeltaTime, UBOOL bProcessEverything)
{
	if (DisableResourceStreamingCount != 0)
		return;

	for (INT Iteration = 0; Iteration < NumIterations; ++Iteration)
	{
		if (Iteration > 0)
			FlushRenderingCommands();
		for (INT Index = 0; Index < StreamingManagers.Num(); ++Index)
			StreamingManagers(Index)->UpdateResourceStreaming(DeltaTime, bProcessEverything);
	}
	NumIterations = 1;

	if (bPendingRemoveViews)
	{
		bPendingRemoveViews = FALSE;
		CurrentViewInfos.Empty();
	}
	else
	{
		CurrentViewInfos.Reset();
	}
}

INT FStreamingManagerCollection::BlockTillAllRequestsFinished(FLOAT TimeLimit, UBOOL bLogResults)
{
	INT Pending = 0;
	for (INT Index = 0; Index < StreamingManagers.Num(); ++Index)
		Pending += StreamingManagers(Index)->BlockTillAllRequestsFinished(TimeLimit, bLogResults);
	return Pending;
}

void FStreamingManagerCollection::NotifyLevelChange()
{
	for (INT Index = 0; Index < StreamingManagers.Num(); ++Index)
		StreamingManagers(Index)->NotifyLevelChange();
}

void FStreamingManagerCollection::SetDisregardWorldResourcesForFrames(INT NumFrames)
{
	for (INT Index = 0; Index < StreamingManagers.Num(); ++Index)
		StreamingManagers(Index)->SetDisregardWorldResourcesForFrames(NumFrames);
}

FStreamingManagerTexture::FStreamingManagerTexture()
	: RemainingTicksToDisregardWorldTextures(0)
	, RemainingTicksToSuspendActivity(0)
	, FudgeFactor(1.0f)
	, FudgeFactorRateOfChange(0.0f)
	, LastLevelChangeTime(0.0)
	, bUseMinRequestLimit(FALSE)
	, LastFullIterationTime(0.0f)
	, CurrentFullIterationTime(0.0f)
	, MemoryHysteresisLimit(0)
	, MemoryDropMipLevelsLimit(0)
	, MemoryStopIncreasingLimit(0)
	, MemoryStopStreamingLimit(0)
	, MinFudgeFactor(0.0f)
	, FudgeFactorIncreaseRateOfChange(0.0f)
	, FudgeFactorDecreaseRateOfChange(0.0f)
	, MinRequestedMipsToConsider(0)
	, MinTimeToGuaranteeMinMipCount(0.0f)
	, MaxTimeToGuaranteeMinMipCount(0.0f)
{
	const TCHAR* Section = TEXT("TextureStreaming");
	GConfig->GetInt(Section, TEXT("HysteresisLimit"), MemoryHysteresisLimit, GEngineIni);
	GConfig->GetInt(Section, TEXT("DropMipLevelsLimit"), MemoryDropMipLevelsLimit, GEngineIni);
	GConfig->GetInt(Section, TEXT("StopIncreasingLimit"), MemoryStopIncreasingLimit, GEngineIni);
	GConfig->GetInt(Section, TEXT("StopStreamingLimit"), MemoryStopStreamingLimit, GEngineIni);
	GConfig->GetInt(Section, TEXT("MinRequestedMipsToConsider"), MinRequestedMipsToConsider, GEngineIni);
	GConfig->GetFloat(Section, TEXT("MinTimeToGuaranteeMinMipCount"), MinTimeToGuaranteeMinMipCount, GEngineIni);
	GConfig->GetFloat(Section, TEXT("MaxTimeToGuaranteeMinMipCount"), MaxTimeToGuaranteeMinMipCount, GEngineIni);
	GConfig->GetFloat(Section, TEXT("MinFudgeFactor"), MinFudgeFactor, GEngineIni);
	GConfig->GetFloat(Section, TEXT("FudgeFactorIncreaseRateOfChange"), FudgeFactorIncreaseRateOfChange, GEngineIni);
	GConfig->GetFloat(Section, TEXT("FudgeFactorDecreaseRateOfChange"), FudgeFactorDecreaseRateOfChange, GEngineIni);

	MemoryHysteresisLimit *= BytesPerMiB;
	MemoryDropMipLevelsLimit *= BytesPerMiB;
	MemoryStopIncreasingLimit *= BytesPerMiB;
	MemoryStopStreamingLimit *= BytesPerMiB;
}

INT FStreamingManagerTexture::BlockTillAllRequestsFinished(FLOAT, UBOOL)
{
	FlushRenderingCommands();
	for (TObjectIterator<UTexture2D> It; It; ++It)
		It->WaitForStreaming();
	return 0;
}

FStreamingManagerTexture& FStreamingManagerCollection::GetTextureStreamingManager()
{
	return *static_cast<FStreamingManagerTexture*>(StreamingManagers(0));
}

void FStreamingManagerTexture::BeginRequestedMipBatch()
{
	InitialRequestedMipCount = 0;
	RequestedMipBatch.Empty();
}

void FStreamingManagerTexture::QueueRequestedMipChange(UTexture2D& Texture)
{
	++InitialRequestedMipCount;
	RequestedMipBatch.AddItem(&Texture);
}

void FStreamingManagerTexture::NotifyLevelChange()
{
	SetDisregardWorldResourcesForFrames(CharacterStreamingHeadStart);
	LastLevelChangeTime = appSeconds();
	bUseMinRequestLimit = TRUE;
}

void FStreamingManagerTexture::SetDisregardWorldResourcesForFrames(INT NumFrames)
{
	RemainingTicksToDisregardWorldTextures = NumFrames;
}

void FStreamingManagerTexture::AddTextureStreamingHandler(FStreamingHandlerTextureBase* Handler)
{
	TextureStreamingHandlers.AddItem(Handler);
}

void FStreamingManagerTexture::RemoveTextureStreamingHandler(FStreamingHandlerTextureBase* Handler)
{
	TextureStreamingHandlers.RemoveItem(Handler);
}

INT FStreamingHandlerTextureStatic::GetWantedMips(UTexture2D& Texture,
	const TArray<FStreamingViewInfo>& Views, FLOAT FudgeFactor, INT MaxMips)
{
	if (!Views.Num())
		return INDEX_NONE;

	INT WantedMips = INDEX_NONE;
	const FLOAT SquaredFudgeFactor = Square(FudgeFactor);
	for (INT LevelIndex = 0; LevelIndex < GWorld->Levels.Num(); ++LevelIndex)
	{
		const ULevel& Level = *GWorld->Levels(LevelIndex);
		const TArray<FStreamableTextureInstance>* Instances = Level.TextureToInstancesMap.Find(&Texture);
		if (!Instances)
			continue;

		for (INT ViewIndex = 0; ViewIndex < Views.Num(); ++ViewIndex)
		{
			const FStreamingViewInfo& View = Views(ViewIndex);
			for (INT InstanceIndex = 0; InstanceIndex < Instances->Num(); ++InstanceIndex)
			{
				const FStreamableTextureInstance& Instance = (*Instances)(InstanceIndex);
				const FSphere& Sphere = Instance.BoundingSphere;
				const FVector Relative = Sphere.Center - View.ViewOrigin;
				const FLOAT DistanceSquared = (Square(Relative.Z) + Square(Relative.Y)) + Square(Relative.X);
				const FLOAT DistanceFromSurfaceSquared = DistanceSquared * SquaredFudgeFactor - Square(Sphere.W);
				if (DistanceFromSurfaceSquared > 1.0f)
				{
					const FLOAT ScreenTexels = (Instance.TexelFactor * View.ScreenSize) *
						appInvSqrtEst(DistanceFromSurfaceSquared);
					WantedMips = Max<INT>(WantedMips, 1 + appCeilLogTwo(appTrunc(ScreenTexels)));
				}
				else
				{
					WantedMips = Texture.Mips.Num();
				}
				if (WantedMips >= MaxMips)
					return WantedMips;
			}
		}
	}
	return WantedMips;
}

INT FStreamingHandlerTextureLevelForced::GetWantedMips(UTexture2D& Texture,
	const TArray<FStreamingViewInfo>&, FLOAT, INT MaxMips)
{
	for (INT LevelIndex = 0; LevelIndex < GWorld->Levels.Num(); ++LevelIndex)
	{
		if (GWorld->Levels(LevelIndex)->ForceStreamTextures.Find(&Texture))
			return MaxMips;
	}
	return INDEX_NONE;
}

void FStreamingManagerTexture::UpdateResourceStreaming(FLOAT DeltaTime, UBOOL)
{
	TLinkedList<UTexture2D*>*& Link = UTexture2D::GetCurrentStreamableLink();
	if (Link == UTexture2D::GetStreamableList())
	{
		LastFullIterationTime = CurrentFullIterationTime;
		CurrentFullIterationTime = 0.0f;
	}
	if (bPauseNormalStreaming)
		return;

	CurrentFullIterationTime += DeltaTime;
	if (RemainingTicksToDisregardWorldTextures > 0)
		--RemainingTicksToDisregardWorldTextures;

	INT AllocatedMemorySize = INDEX_NONE;
	INT AvailableMemorySize = INDEX_NONE;
	INT PendingMemoryAdjustment = 0;
	const UBOOL bHasPool = RHIGetTextureMemoryStats(AllocatedMemorySize, AvailableMemorySize, PendingMemoryAdjustment);
	if (RemainingTicksToSuspendActivity > 0)
		--RemainingTicksToSuspendActivity;

	MinFudgeFactor = Clamp(MinFudgeFactor, MinStreamingFudgeFactor, MaxStreamingFudgeFactor);
	FudgeFactor = Clamp(FudgeFactor + FudgeFactorRateOfChange * Min(MaxStreamingFudgeStepTime, DeltaTime),
		MinFudgeFactor, MaxStreamingFudgeFactor);

	INT TexturesRemaining = Max(1, UTexture2D::GetNumStreamableTextures() / TextureUpdatesPerSweep);
	INT BytesRequested = 0;
	INT IncreasesInFlight = 0;
	UBOOL bWithinRequestBudget = TRUE;
	while (Link && TexturesRemaining-- > 0)
	{
		UTexture2D& Texture = ***Link;
		Link = Link->Next();
		if (RemainingTicksToDisregardWorldTextures &&
			Texture.LODGroup != TEXTUREGROUP_Character &&
			Texture.LODGroup != TEXTUREGROUP_CharacterNormalMap &&
			Texture.LODGroup != TEXTUREGROUP_CharacterSpecular)
		{
			continue;
		}
		if (!CanStreamTexture(Texture))
			continue;

		const INT AllowedMips = GetAllowedMipCount(Texture);
		const UBOOL bForced = Texture.ShouldMipLevelsBeForcedResident() || Texture.LODGroup == TEXTUREGROUP_Skybox;
		if (Texture.TimeToForceMipLevelsToBeResident > 0.0f)
			Texture.TimeToForceMipLevelsToBeResident = Max(0.0f, Texture.TimeToForceMipLevelsToBeResident - LastFullIterationTime);

		INT WantedMips = AllowedMips;
		if (!bForced && GEngine->bUseTextureStreaming)
		{
			WantedMips = INDEX_NONE;
			for (INT HandlerIndex = 0; HandlerIndex < TextureStreamingHandlers.Num(); ++HandlerIndex)
			{
				WantedMips = Max(WantedMips, TextureStreamingHandlers(HandlerIndex)->GetWantedMips(
					Texture, CurrentViewInfos, FudgeFactor, AllowedMips));
			}
			if (WantedMips == INDEX_NONE)
				WantedMips = GetLastRenderWantedMips(Texture, AllowedMips);
		}
		WantedMips = ClampWantedMipCount(Texture, WantedMips, AllowedMips);

		if (bHasPool && AvailableMemorySize < MemoryStopStreamingLimit)
			RemainingTicksToSuspendActivity = TexturePoolRecoveryUpdates;

		if (Texture.UpdateStreamingStatus())
		{
			if (!Texture.bHasCancelationPending && WantedMips != Texture.RequestedMips &&
				((WantedMips < Texture.RequestedMips && WantedMips >= Texture.ResidentMips) ||
				 (WantedMips > Texture.RequestedMips && WantedMips <= Texture.ResidentMips)))
			{
				Texture.CancelPendingMipChangeRequest();
			}
			if (Texture.PendingMipChangeRequestStatus.GetValue() > 0 && Texture.RequestedMips > Texture.ResidentMips)
				++IncreasesInFlight;
			continue;
		}

		const UBOOL bAllowGrowth = (!bHasPool || AvailableMemorySize > MemoryStopIncreasingLimit) &&
			(!bUseMinRequestLimit || WantedMips >= MinRequestedMipsToConsider);
		if (RemainingTicksToSuspendActivity == 0 && bWithinRequestBudget && WantedMips != Texture.ResidentMips &&
			(WantedMips < Texture.ResidentMips || bAllowGrowth))
		{
			const INT RequestBytes = Texture.CalcTextureMemorySize(WantedMips);
			AvailableMemorySize -= RequestBytes;
			BytesRequested += RequestBytes;
			bWithinRequestBudget = BytesRequested <= StreamingBytesPerUpdate;
			Texture.RequestedMips = WantedMips;
			static_cast<FTexture2DResource*>(Texture.Resource)->BeginUpdateMipCount(FALSE);
		}
	}

	if (bHasPool)
	{
		if (AvailableMemorySize <= MemoryDropMipLevelsLimit)
			FudgeFactorRateOfChange = FudgeFactorIncreaseRateOfChange;
		else if (AvailableMemorySize > MemoryHysteresisLimit)
		{
			FudgeFactorRateOfChange = FudgeFactorDecreaseRateOfChange;
			if (FudgeFactor < 1.0f - FudgeFactorDecreaseRateOfChange)
				FudgeFactorRateOfChange *= MinFudgeFactor;
		}
		else
			FudgeFactorRateOfChange = 0.0f;
	}

	if (!Link && bUseMinRequestLimit)
	{
		const FLOAT TimeSinceLevelChange = appSeconds() - LastLevelChangeTime;
		if ((TimeSinceLevelChange > MinTimeToGuaranteeMinMipCount && !IncreasesInFlight) ||
			TimeSinceLevelChange > MaxTimeToGuaranteeMinMipCount)
		{
			bUseMinRequestLimit = FALSE;
		}
	}
}

void FStreamingManagerTexture::OrderRequestedMipBatch()
{
	::Sort<UTexture2D*, FRequestedMipOrder>(RequestedMipBatch.GetTypedData(), RequestedMipBatch.Num());
}

UBOOL FStreamingManagerTexture::ProcessRequestedMipBatch()
{
	INT AllocatedMemorySize = INDEX_NONE;
	INT AvailableMemorySize = INDEX_NONE;
	INT PendingMemoryAdjustment = 0;
	const UBOOL bHasPool = RHIGetTextureMemoryStats(AllocatedMemorySize, AvailableMemorySize, PendingMemoryAdjustment);

	constexpr INT BatchesPerLoad = 10;
	const INT BatchCount = Min(RequestedMipBatch.Num(), InitialRequestedMipCount / BatchesPerLoad);
	INT Processed = 0;
	UBOOL bPoolLimitReached = FALSE;
	for (; Processed < BatchCount; ++Processed)
	{
		UTexture2D& Texture = *RequestedMipBatch(Processed);
		if (!CanStreamTexture(Texture))
			continue;

		const INT WantedMips = ClampWantedMipCount(Texture, Texture.CachedRequestedMips, GetAllowedMipCount(Texture));
		if (bHasPool && AvailableMemorySize < MemoryStopStreamingLimit)
		{
			bPoolLimitReached = TRUE;
			Processed = Max(0, Processed - 1);
			break;
		}
		if (!Texture.UpdateStreamingStatus() && WantedMips != Texture.ResidentMips && WantedMips != Texture.RequestedMips)
		{
			AvailableMemorySize -= Texture.CalcTextureMemorySize(WantedMips);
			Texture.RequestedMips = WantedMips;
			static_cast<FTexture2DResource*>(Texture.Resource)->BeginUpdateMipCount(FALSE);
		}
	}

	if (Processed > 0)
		RequestedMipBatch.Remove(0, Processed);
	return bPoolLimitReached;
}

INT FStreamingManagerTexture::GetRequestedMipBatchRemaining() const
{
	return RequestedMipBatch.Num();
}

void FStreamingManagerTexture::SetPauseNormalStreaming(UBOOL bEnabled)
{
	bPauseNormalStreaming = bEnabled;
}
