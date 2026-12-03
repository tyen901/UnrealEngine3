#include "Sorting.h"

namespace
{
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

FStreamingManagerTexture::FStreamingManagerTexture()
	: FudgeFactor(1.0f)
	, MinFudgeFactor(0.0f)
	, FudgeFactorIncreaseRateOfChange(0.0f)
	, FudgeFactorDecreaseRateOfChange(0.0f)
	, MinRequestedMipsToConsider(0)
	, MinTimeToGuaranteeMinMipCount(0.0f)
	, MaxTimeToGuaranteeMinMipCount(0.0f)
{
	constexpr INT BytesPerMiB = 1024 * 1024;
	const TCHAR* Section = TEXT("TextureStreaming");
	GConfig->GetInt(Section, TEXT("HysteresisLimit"), HysteresisLimit, GEngineIni);
	GConfig->GetInt(Section, TEXT("DropMipLevelsLimit"), DropMipLevelsLimit, GEngineIni);
	GConfig->GetInt(Section, TEXT("StopIncreasingLimit"), StopIncreasingLimit, GEngineIni);
	GConfig->GetInt(Section, TEXT("StopStreamingLimit"), StopStreamingLimit, GEngineIni);
	GConfig->GetInt(Section, TEXT("MinRequestedMipsToConsider"), MinRequestedMipsToConsider, GEngineIni);
	GConfig->GetFloat(Section, TEXT("MinTimeToGuaranteeMinMipCount"), MinTimeToGuaranteeMinMipCount, GEngineIni);
	GConfig->GetFloat(Section, TEXT("MaxTimeToGuaranteeMinMipCount"), MaxTimeToGuaranteeMinMipCount, GEngineIni);
	GConfig->GetFloat(Section, TEXT("MinFudgeFactor"), MinFudgeFactor, GEngineIni);
	GConfig->GetFloat(Section, TEXT("FudgeFactorIncreaseRateOfChange"), FudgeFactorIncreaseRateOfChange, GEngineIni);
	GConfig->GetFloat(Section, TEXT("FudgeFactorDecreaseRateOfChange"), FudgeFactorDecreaseRateOfChange, GEngineIni);

	HysteresisLimit *= BytesPerMiB;
	DropMipLevelsLimit *= BytesPerMiB;
	StopIncreasingLimit *= BytesPerMiB;
	StopStreamingLimit *= BytesPerMiB;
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
		const INT MipCount = Texture.Mips.Num();
		if (!Texture.bIsStreamable || Texture.NeverStream || MipCount <= GMinTextureResidentMipCount ||
			Texture.PendingMipChangeRequestStatus.GetValue() == TexState_InProgress_Initialization)
		{
			continue;
		}

		const INT AllowedMips = Max(1, MipCount - Texture.GetCachedLODBias());
		const INT MinMips = Min(AllowedMips, GMinTextureResidentMipCount);
		const INT MaxMips = Min(AllowedMips, GMaxTextureMipCount);
		const INT TailMips = Max(0, MipCount - Texture.MipTailBaseIdx);
		const INT WantedMips = Max(TailMips, Clamp(Texture.CachedRequestedMips, MinMips, MaxMips));

		if (bHasPool && AvailableMemorySize < StopStreamingLimit)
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
