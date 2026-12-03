#include "EnginePrivate.h"
#include "EngineUserInterfaceClasses.h"
#include "EngineUIPrivateClasses.h"
#include "EngineCameraClasses.h"
#include "UnNet.h"

#if defined(UE3_RETAIL_NATIVE_LOOKUP)

#if PLATFORM_32BITS
static_assert(sizeof(FCurrentPostProcessVolumeInfo) == 0x2c8);
static_assert(offsetof(FPostProcessSettings, DOF_InterpolationDuration) == 0x38);
static_assert(offsetof(FPostProcessSettings, Scene_InterpolationDuration) == 0x88);
static_assert(offsetof(FPostProcessSettings, Curves) == 0x10c);
static_assert(offsetof(AActor, AllComponents) == 0x54);
static_assert(offsetof(AWorldInfo, RealTimeSeconds) == 0xc38);
#endif


UBOOL ULocalPlayer::bOverrideView = FALSE;
FVector ULocalPlayer::OverrideLocation(0.f);
FRotator ULocalPlayer::OverrideRotation(0,0,0);

ULocalPlayer::ULocalPlayer()
{
#if PLATFORM_32BITS
	static_assert(offsetof(UEngine, DefaultPostProcess) == 0x214);
#endif
	if (!IsTemplate())
	{
		ViewState = AllocateViewState();
		if (!PlayerPostProcess)
		{
			InsertPostProcessingChain(GEngine->DefaultPostProcess, 0, TRUE);
		}
		ActorVisibilityHistory.Init();
	}
}

void ULocalPlayer::FinishDestroy()
{
	if (!IsTemplate())
	{
		ViewState->Destroy();
		ViewState = NULL;
	}
	Super::FinishDestroy();
}

UBOOL ULocalPlayer::SpawnPlayActor(const FString& URL, FString& OutError)
{
	if (GWorld->IsServer())
	{
		const FURL PlayerURL(NULL, *URL, TRAVEL_Absolute);
		Actor = GWorld->SpawnPlayActor(this, ROLE_SimulatedProxy, PlayerURL, OutError, 0);
	}
	else
	{
		Actor = static_cast<APlayerController*>(GWorld->SpawnActor(APlayerController::StaticClass()));
	}

	return Actor != NULL;
}

void ULocalPlayer::SendSplitJoin()
{
	UNetDriver* Driver = GWorld ? GWorld->GetNetDriver() : NULL;
	UNetConnection* Server = Driver ? Driver->ServerConnection : NULL;
	if (!Server || Server->State != USOCK_Open || bSentSplitJoin)
	{
		return;
	}

	if (Actor)
	{
		if (Server->Actor == Actor)
		{
			return;
		}
		for (INT Index = 0; Index < Server->Children.Num(); ++Index)
		{
			if (Server->Children(Index)->Actor == Actor)
			{
				return;
			}
		}
	}

	if (UChannel* Channel = Server->Channels[0])
	{
		if (!Channel->Closing)
		{
			static_cast<UControlChannel*>(Channel)->SendControlText(TEXT("JOINSPLIT"));
		}
	}
	bSentSplitJoin = TRUE;
}

UBOOL ULocalPlayer::GetActorVisibility(AActor* TestActor) const
{
	return ActorVisibilityHistory.GetActorVisibility(TestActor);
}

UBOOL ULocalPlayer::InsertPostProcessingChain(UPostProcessChain* InChain, INT InIndex, UBOOL)
{
	if (!InChain)
	{
		return FALSE;
	}

	UPostProcessChain* Copy = Cast<UPostProcessChain>(StaticDuplicateObject(InChain, InChain,
		UObject::GetTransientPackage(), TEXT("None"), RF_AllFlags & ~RF_Standalone));
	if (!Copy)
	{
		return FALSE;
	}

	const INT Index = InIndex == INDEX_NONE ? PlayerPostProcessChains.Num() : Min(InIndex, PlayerPostProcessChains.Num());
	PlayerPostProcessChains.InsertItem(Copy, Index);
	RebuildPlayerPostProcessChain();
	return TRUE;
}

UBOOL ULocalPlayer::RemovePostProcessingChain(INT InIndex)
{
	if (!PlayerPostProcessChains.IsValidIndex(InIndex))
	{
		return FALSE;
	}

	PlayerPostProcessChains.Remove(InIndex);
	RebuildPlayerPostProcessChain();
	return TRUE;
}

UBOOL ULocalPlayer::RemoveAllPostProcessingChains()
{
	PlayerPostProcessChains.Empty();
	RebuildPlayerPostProcessChain();
	return TRUE;
}

UPostProcessChain* ULocalPlayer::GetPostProcessChain(INT InIndex)
{
	return PlayerPostProcessChains.IsValidIndex(InIndex) ? PlayerPostProcessChains(InIndex) : NULL;
}

void ULocalPlayer::TouchPlayerPostProcessChain()
{
	RebuildPlayerPostProcessChain();
}

void ULocalPlayer::RebuildPlayerPostProcessChain()
{
	PlayerPostProcess = NULL;
	if (!PlayerPostProcessChains.Num())
	{
		return;
	}

	PlayerPostProcess = ConstructObject<UPostProcessChain>(UPostProcessChain::StaticClass(), UObject::GetTransientPackage());
	UBOOL bUberEffectInserted = FALSE;
	for (INT ChainIndex = 0; ChainIndex < PlayerPostProcessChains.Num(); ++ChainIndex)
	{
		const UPostProcessChain* Chain = PlayerPostProcessChains(ChainIndex);
		if (!Chain)
		{
			continue;
		}

		for (INT EffectIndex = 0; EffectIndex < Chain->Effects.Num(); ++EffectIndex)
		{
			UPostProcessEffect* Effect = Chain->Effects(EffectIndex);
			if (!Effect)
			{
				continue;
			}

			if (Effect->IsA(UUberPostProcessEffect::StaticClass()))
			{
				if (bUberEffectInserted)
				{
					continue;
				}
				bUberEffectInserted = TRUE;
			}
			PlayerPostProcess->Effects.AddItem(Effect);
		}
	}
}

namespace
{
	FLOAT PostProcessBlendAlpha(FLOAT Duration, FLOAT Elapsed, FLOAT Delta)
	{
		const FLOAT Remaining = Max(Duration - Elapsed, 0.f);
		return Remaining > Delta ? Clamp(Delta / Remaining, 0.f, 1.f) : 1.f;
	}
}

void ULocalPlayer::UpdatePostProcessSettings(const FVector& ViewLocation)
{
	APostProcessVolume* Volume = NULL;
	FPostProcessSettings Target{};
	if (bOverridePostProcessSettings)
	{
		Target = PostProcessSettingsOverride;
		CurrentPPInfo.BlendStartTime = PPSettingsOverrideStartBlend;
	}
	else
	{
		if (Actor && Actor->PlayerCamera && Actor->PlayerCamera->bCamOverridePostProcess)
		{
			CurrentPPInfo.LastSettings = Actor->PlayerCamera->CamPostProcessSettings;
			return;
		}

		Volume = GWorld->GetWorldInfo()->GetPostProcessSettings(ViewLocation, TRUE, Target);
	}

	if (Actor)
	{
		Actor->ModifyPostProcessSettings(Target);
	}

	const FLOAT Time = GWorld->GetRealTimeSeconds();
	if (CurrentPPInfo.LastVolumeUsed != Volume)
	{
		CurrentPPInfo.LastVolumeUsed = Volume;
		CurrentPPInfo.BlendStartTime = Time;
	}

	const FLOAT Delta = Max(Time - CurrentPPInfo.LastBlendTime, 0.f);
	const FLOAT Elapsed = Max(CurrentPPInfo.LastBlendTime - CurrentPPInfo.BlendStartTime, 0.f);
	const FPostProcessSettings& Previous = CurrentPPInfo.LastSettings;

	FPostProcessSettings Blended{};
	Blended.bEnableBloom = Target.bEnableBloom;
	Blended.bEnableDOF = Target.bEnableDOF;
	Blended.bEnableMotionBlur = Target.bEnableMotionBlur;
	Blended.bEnableSceneEffect = Target.bEnableSceneEffect;

	const FLOAT Bloom = PostProcessBlendAlpha(Target.Bloom_InterpolationDuration, Elapsed, Delta);
	Blended.Bloom_Scale = Lerp(Previous.Bloom_Scale, Target.Bloom_Scale, Bloom);

	const FLOAT DOF = PostProcessBlendAlpha(Target.DOF_InterpolationDuration, Elapsed, Delta);
	Blended.DOF_FalloffExponent = Lerp(Previous.DOF_FalloffExponent, Target.DOF_FalloffExponent, DOF);
	Blended.DOF_BlurKernelSize = Lerp(Previous.DOF_BlurKernelSize, Target.DOF_BlurKernelSize, DOF);
	Blended.DOF_MaxNearBlurAmount = Lerp(Previous.DOF_MaxNearBlurAmount, Target.DOF_MaxNearBlurAmount, DOF);
	Blended.DOF_MaxFarBlurAmount = Lerp(Previous.DOF_MaxFarBlurAmount, Target.DOF_MaxFarBlurAmount, DOF);
	Blended.DOF_ModulateBlurColor = FColor(Lerp(FLinearColor(Previous.DOF_ModulateBlurColor),
		FLinearColor(Target.DOF_ModulateBlurColor), DOF));
	Blended.DOF_FocusType = Target.DOF_FocusType;
	Blended.DOF_FocusInnerRadius = Lerp(Previous.DOF_FocusInnerRadius, Target.DOF_FocusInnerRadius, DOF);
	Blended.DOF_FocusDistance = Lerp(Previous.DOF_FocusDistance, Target.DOF_FocusDistance, DOF);
	Blended.DOF_FocusPosition = Lerp(Previous.DOF_FocusPosition, Target.DOF_FocusPosition, DOF);

	const FLOAT MotionBlur = PostProcessBlendAlpha(Target.MotionBlur_InterpolationDuration, Elapsed, Delta);
	Blended.MotionBlur_MaxVelocity = Lerp(Previous.MotionBlur_MaxVelocity, Target.MotionBlur_MaxVelocity, MotionBlur);
	Blended.MotionBlur_Amount = Lerp(Previous.MotionBlur_Amount, Target.MotionBlur_Amount, MotionBlur);
	Blended.MotionBlur_FullMotionBlur = Target.MotionBlur_FullMotionBlur;
	Blended.MotionBlur_CameraRotationThreshold = Lerp(Previous.MotionBlur_CameraRotationThreshold,
		Target.MotionBlur_CameraRotationThreshold, MotionBlur);
	Blended.MotionBlur_CameraTranslationThreshold = Lerp(Previous.MotionBlur_CameraTranslationThreshold,
		Target.MotionBlur_CameraTranslationThreshold, MotionBlur);

	const FLOAT Scene = PostProcessBlendAlpha(Target.Scene_InterpolationDuration, Elapsed, Delta);
	Blended.Scene_Desaturation = Clamp(Lerp(Previous.Scene_Desaturation,
		Target.Scene_Desaturation * PP_DesaturationMultiplier, Scene), 0.f, 1.f);
	Blended.Scene_HighLights = Lerp(Previous.Scene_HighLights, Target.Scene_HighLights * PP_HighlightsMultiplier, Scene);
	Blended.Scene_MidTones = Lerp(Previous.Scene_MidTones, Target.Scene_MidTones * PP_MidTonesMultiplier, Scene);
	Blended.Scene_Shadows = Lerp(Previous.Scene_Shadows, Target.Scene_Shadows * PP_ShadowsMultiplier, Scene);
	Blended.Scene_ExposureManual = Lerp(Previous.Scene_ExposureManual, Target.Scene_ExposureManual, Scene);
	Blended.Scene_ExposureSpeedUp = Lerp(Previous.Scene_ExposureSpeedUp, Target.Scene_ExposureSpeedUp, Scene);
	Blended.Scene_ExposureSpeedDown = Lerp(Previous.Scene_ExposureSpeedDown, Target.Scene_ExposureSpeedDown, Scene);
	Blended.Scene_ExposureHigh = Lerp(Previous.Scene_ExposureHigh, Target.Scene_ExposureHigh, Scene);
	Blended.Scene_ExposureLow = Lerp(Previous.Scene_ExposureLow, Target.Scene_ExposureLow, Scene);
	Blended.Scene_ExposureReset = FALSE;

	Blended.HazeColor = Lerp(Previous.HazeColor, Target.HazeColor, Scene);
	Blended.HazeAngleCurve = Lerp(Previous.HazeAngleCurve, Target.HazeAngleCurve, Scene);
	Blended.HazeAngleStart = Lerp(Previous.HazeAngleStart, Target.HazeAngleStart, Scene);
	Blended.HazeDistanceCurve = Lerp(Previous.HazeDistanceCurve, Target.HazeDistanceCurve, Scene);
	Blended.HazeDistanceDivider = Lerp(Previous.HazeDistanceDivider, Target.HazeDistanceDivider, Scene);
	Blended.HazeAngleClampHigh = Lerp(Previous.HazeAngleClampHigh, Target.HazeAngleClampHigh, Scene);
	Blended.HazeTotalClampCloseHigh = Lerp(Previous.HazeTotalClampCloseHigh, Target.HazeTotalClampCloseHigh, Scene);
	Blended.HazeTotalClampFarHigh = Lerp(Previous.HazeTotalClampFarHigh, Target.HazeTotalClampFarHigh, Scene);
	Blended.HazeTotalClampFarDistance = Lerp(Previous.HazeTotalClampFarDistance, Target.HazeTotalClampFarDistance, Scene);
	Blended.HazeMultiplier = Lerp(Previous.HazeMultiplier, Target.HazeMultiplier, Scene);
	Blended.HazeTotalClampLow = Lerp(Previous.HazeTotalClampLow, Target.HazeTotalClampLow, Scene);
	Blended.HazeEnabled = Target.HazeEnabled;
	Blended.HazeSunLocation = Target.HazeSunLocation;
	Blended.TdMotionBlurAmount = Lerp(Previous.TdMotionBlurAmount, Target.TdMotionBlurAmount, Scene);
	Blended.TdMotionBlurStartPlayerSpeed = Lerp(Previous.TdMotionBlurStartPlayerSpeed, Target.TdMotionBlurStartPlayerSpeed, Scene);
	Blended.TdMotionBlurEnabled = Target.TdMotionBlurEnabled;
	Blended.TdMotionBlurUseDistance = Target.TdMotionBlurUseDistance;
	Blended.TdMotionBlurUseDirection = Target.TdMotionBlurUseDirection;
	Blended.TdMotionBlurMask = Target.TdMotionBlurMask;
	Blended.SaturationMask = Target.SaturationMask;

	for (INT Index = 0; Index < ARRAY_COUNT(Blended.Curves.Ms); ++Index)
	{
		Blended.Curves.Ms[Index] = Lerp(Previous.Curves.Ms[Index], Target.Curves.Ms[Index], Scene);
		Blended.Curves.Bs[Index] = Lerp(Previous.Curves.Bs[Index], Target.Curves.Bs[Index], Scene);
	}

	if (Blended.bEnableSceneEffect && Blended.Scene_Desaturation == 0.f &&
		Blended.Scene_HighLights.Equals(FVector(1.f), KINDA_SMALL_NUMBER) &&
		Blended.Scene_MidTones.Equals(FVector(1.f), KINDA_SMALL_NUMBER) &&
		Blended.Scene_Shadows.Equals(FVector(0.f), KINDA_SMALL_NUMBER))
	{
		Blended.bEnableSceneEffect = FALSE;
	}

	CurrentPPInfo.LastSettings = Blended;
	CurrentPPInfo.LastBlendTime = Time;
}

FSceneView* ULocalPlayer::CalcSceneView(FSceneViewFamily* ViewFamily, FVector& ViewLocation, FRotator& ViewRotation, FViewport* Viewport)
{
	if (!Actor || Size.X <= 0.f || Size.Y <= 0.f)
	{
		return NULL;
	}

	INT X = appTrunc(Origin.X * Viewport->GetSizeX());
	INT Y = appTrunc(Origin.Y * Viewport->GetSizeY());
	UINT SizeX = appTrunc(Size.X * Viewport->GetSizeX());
	UINT SizeY = appTrunc(Size.Y * Viewport->GetSizeY());

	if (bOverrideView)
	{
		ViewLocation = OverrideLocation;
		ViewRotation = OverrideRotation;
	}
	else
	{
		Actor->eventGetPlayerViewPoint(ViewLocation, ViewRotation);
	}

	const FLOAT FOV = Actor->eventGetFOVAngle();
	const ACamera* Camera = Actor->PlayerCamera;
	Actor->LODDistanceFactor = FOV / Max(0.01f, Camera ? Camera->DefaultFOV : Actor->DefaultFOV);

	const FMatrix ViewMatrix = FTranslationMatrix(-ViewLocation) * FInverseRotationMatrix(ViewRotation) *
		FMatrix(FPlane(0,0,1,0), FPlane(1,0,0,0), FPlane(0,1,0,0), FPlane(0,0,0,1));

	const UGameUISceneClient* SceneClient = UUIRoot::GetSceneClient();
	const FLOAT HalfFOV = FOV * (FLOAT)PI / 360.f;
	FMatrix ProjectionMatrix;
	if (Camera && Camera->bConstrainAspectRatio && !SceneClient->IsUIActive(UUISceneClient::SCENEFILTER_None))
	{
		ProjectionMatrix = FPerspectiveMatrix(HalfFOV, Camera->ConstrainedAspectRatio, 1.f, GNearClippingPlane);
		Viewport->CalculateViewExtents(Camera->ConstrainedAspectRatio, X, Y, SizeX, SizeY);
	}
	else
	{
		const FLOAT ActualViewportAspect = Viewport->GetSizeX() / (FLOAT)Viewport->GetSizeY();
		ProjectionMatrix = FPerspectiveMatrix(HalfFOV,
			SizeX * Viewport->GetDesiredAspectRatio() / ActualViewportAspect, SizeY, GNearClippingPlane);
	}

	GSystemSettings.ScaleScreenCoords(X, Y, SizeX, SizeY);

	FLinearColor OverlayColor(0.f, 0.f, 0.f, 0.f);
	FLinearColor ColorScale(FLinearColor::White);
	if (Camera && !SceneClient->IsUIActive(UUISceneClient::SCENEFILTER_None))
	{
		if (Camera->bEnableFading)
		{
			OverlayColor = Camera->FadeColor.ReinterpretAsLinear();
			OverlayColor.A = Clamp(Camera->FadeAmount, 0.f, 1.f);
		}
		if (Camera->bEnableColorScaling)
		{
			ColorScale = FLinearColor(Camera->ColorScale.X, Camera->ColorScale.Y, Camera->ColorScale.Z);
		}
	}

	UpdatePostProcessSettings(ViewLocation);

	TArray<FPrimitiveSceneInfo*> HiddenPrimitives;
	Actor->UpdateHiddenActors(ViewLocation);
	for (INT ActorIndex = 0; ActorIndex < Actor->HiddenActors.Num(); ++ActorIndex)
	{
		const AActor* HiddenActor = Actor->HiddenActors(ActorIndex);
		if (!HiddenActor)
		{
			continue;
		}

		for (INT ComponentIndex = 0; ComponentIndex < HiddenActor->AllComponents.Num(); ++ComponentIndex)
		{
			const UPrimitiveComponent* Primitive = Cast<UPrimitiveComponent>(HiddenActor->AllComponents(ComponentIndex));
			if (Primitive && Primitive->SceneInfo && !Primitive->bIgnoreHiddenActorsMembership)
			{
				HiddenPrimitives.AddItem(Primitive->SceneInfo);
			}
		}
	}

	FSceneView* View = new FSceneView(ViewFamily, ViewState, INDEX_NONE, NULL, &ActorVisibilityHistory,
		Actor->GetViewTarget(), PlayerPostProcess, &CurrentPPInfo.LastSettings, NULL,
		X, Y, SizeX, SizeY, ViewMatrix, ProjectionMatrix, FLinearColor::Black, OverlayColor, ColorScale,
		HiddenPrimitives, Actor->LODDistanceFactor);
	ViewFamily->Views.AddItem(View);
	return View;
}

#endif
