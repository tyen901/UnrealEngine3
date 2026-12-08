/*=============================================================================
	UnWorldInfo.cpp: WorldInfo lifecycle and native registration.
=============================================================================*/

#include "EnginePrivate.h"

#if UE3_RETAIL_TD
void AWorldInfo::SetMapNeedsLightingFullyRebuilt(UBOOL bNeedsRebuild)
{
	check(IsInGameThread());
	if (bMapNeedsLightingFullyRebuilt != bNeedsRebuild)
	{
		Modify();
		bMapNeedsLightingFullyRebuilt = bNeedsRebuild;
	}
}
#endif

void AWorldInfo::SetZone( UBOOL bTest, UBOOL bForceRefresh )
{
}

void AWorldInfo::SetVolumes(const TArray<AVolume*>& Volumes)
{
}

void AWorldInfo::SetVolumes()
{
}

FLOAT AWorldInfo::GetGravityZ()
{
	if ( WorldGravityZ == 0.f )
	{
		// initialize
		if ( GlobalGravityZ != 0.f )
			WorldGravityZ = GlobalGravityZ;
		else
			WorldGravityZ = DefaultGravityZ;
	}
	return WorldGravityZ;
}

FLOAT AWorldInfo::GetRBGravityZ()
{
	return GetGravityZ() * RBPhysicsGravityScaling;
}

void AWorldInfo::ForceGarbageCollection( UBOOL bForcePurge/*=FALSE*/ )
{
	GWorld->TimeSinceLastPendingKillPurge = 1.f + GEngine->TimeBetweenPurgingPendingKillObjects;
	GWorld->FullPurgeTriggered = GWorld->FullPurgeTriggered || bForcePurge;
}

void AWorldInfo::VerifyNavList()
{
#if !FINAL_RELEASE && !defined(UE3_RETAIL_NATIVE_LOOKUP)
	UWorld::VerifyNavList( *FString::Printf(TEXT("From script...")) );
#endif
}

void AWorldInfo::SetLevelRBGravity(FVector NewGrav)
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP) || UE3_GENERIC_EDITOR || WITH_NOVODEX
	if(GWorld->RBPhysScene)
	{
		GWorld->RBPhysScene->SetGravity(NewGrav);
	}
#endif
}

APhysicsVolume* AWorldInfo::GetDefaultPhysicsVolume()
{
	if ( !PhysicsVolume )
	{
		PhysicsVolume = CastChecked<APhysicsVolume>(GWorld->SpawnActor(ADefaultPhysicsVolume::StaticClass()));
		PhysicsVolume->Priority = -1000000;
		PhysicsVolume->bNoDelete = true;
	}
	return PhysicsVolume;
}

APhysicsVolume* AWorldInfo::GetPhysicsVolume(const FVector& Loc, AActor* A, UBOOL bUseTouch)
{
	APhysicsVolume *NewVolume = GWorld->GetDefaultPhysicsVolume();
	if (A != NULL)
	{
		// use the base physics volume if possible for skeletal attachments
		if (A->Base != NULL && A->BaseSkelComponent != NULL)
		{
			return A->Base->PhysicsVolume ? A->Base->PhysicsVolume : NewVolume;
		}
		// if this actor has no collision
		if ( !A->bCollideActors && !A->bCollideWorld && GIsGame )
		{
			// use base's physics volume if possible
			if (A->Base != NULL)
			{
				return A->Base->PhysicsVolume ? A->Base->PhysicsVolume : NewVolume;
			}
			else
			{
				// otherwise use the default one
				return NewVolume;
			}
		}
		// check touching array for volumes if possible
		if ( bUseTouch )
		{
			for ( INT Idx = 0; Idx < A->Touching.Num(); Idx++ )
			{
				APhysicsVolume* const V = Cast<APhysicsVolume>(A->Touching(Idx));
				if ( V && (V->Priority > NewVolume->Priority) && (V->bPhysicsOnContact || V->Encompasses(Loc)) )
				{
					NewVolume = V;
				}
			}
			return NewVolume;
		}
	}
	// check for all volumes at that point
	FMemMark Mark(GMainThreadMemStack);
	for( FCheckResult* Link=GWorld->Hash->ActorPointCheck( GMainThreadMemStack, Loc, FVector(0.f,0.f,0.f), TRACE_PhysicsVolumes); Link; Link=Link->GetNext() )
	{
		APhysicsVolume* const V = (APhysicsVolume*)(Link->Actor);
		if ( V && (V->Priority > NewVolume->Priority) )
		{
			NewVolume = V;
		}
	}
	Mark.Pop();

	return NewVolume;
}

void AWorldInfo::LoadSecondaryLevels()
{
	check(GIsEditor);
	if (GIsUCC || GIsAsyncLoading)
	{
		return;
	}

	for (INT LevelIndex = 0; LevelIndex < StreamingLevels.Num(); ++LevelIndex)
	{
		ULevelStreaming* StreamingLevel = StreamingLevels(LevelIndex);
		UPackage* LevelPackage = StreamingLevel
			? UObject::LoadPackage(NULL, *StreamingLevel->PackageName.ToString(), LOAD_None)
			: NULL;
		if (LevelPackage)
		{
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
			if ((LevelPackage->PackageFlags & PKG_PlayInEditor) &&
				!(GetOutermost()->PackageFlags & PKG_PlayInEditor))
			{
				appErrorf(*LocalizeUnrealEd("CannotOpenPIEMapsForEditing"));
			}
#endif
			UWorld* LoadedWorld = FindObjectChecked<UWorld>(LevelPackage, TEXT("TheWorld"));
			check(LoadedWorld->GetLinker());
			LoadedWorld->GetLinker()->Preload(LoadedWorld);
			check(LoadedWorld->PersistentLevel);
			StreamingLevel->LoadedLevel = LoadedWorld->PersistentLevel;
		}
		else
		{
			StreamingLevels.Remove(LevelIndex--);
			MarkPackageDirty();
		}
	}
}

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
void AWorldInfo::PostLoad()
{
	Super::PostLoad();
	bBlockActors = TRUE;
	DefaultPostProcessSettings.Scene_Desaturation =
		Clamp(DefaultPostProcessSettings.Scene_Desaturation, -1.f, 1.f);
}

void AWorldInfo::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	// Refresh the live editor preview, not the streaming world while authoring its descriptors.
	if (GIsEditor && !(GIsUCC && GIsImportingT3D))
	{
		GWorld->FlushLevelStreaming();
		for (INT LevelIndex = 0; LevelIndex < StreamingLevels.Num(); ++LevelIndex)
		{
			ULevelStreaming* Level = StreamingLevels(LevelIndex);
			if (Level && Level->LoadedLevel && Level->bIsVisible)
			{
				GWorld->RemoveFromWorld(Level);
			}
		}
		GWorld->FlushLevelStreaming();
		if (GCallbackEvent)
		{
			GCallbackEvent->Send(CALLBACK_WorldChange);
		}
	}
	DefaultPostProcessSettings.Scene_Desaturation =
		Clamp(DefaultPostProcessSettings.Scene_Desaturation, -1.f, 1.f);
	PackedLightAndShadowMapTextureSize =
		Clamp<UINT>(appRoundUpToPowerOfTwo(PackedLightAndShadowMapTextureSize), 512, 4096);
	Super::PostEditChangeProperty(PropertyChangedEvent);
}

namespace
{
FORCEINLINE UBOOL IsUnsetPostProcessModifier(FLOAT Value)
{
	return Value == 0.f;
}

FORCEINLINE UBOOL IsUnsetPostProcessModifier(const FVector& Value)
{
	return Value.IsZero();
}
}

void FTdPostProcessModifier::Apply(
	const FPostProcessSettings& Base,
	FPostProcessSettings& Result,
	const FTdPostProcessModifier* Fallback,
	UBOOL bOverrideCurves) const
{
	const auto Select = [this, Fallback](auto Field) -> const auto&
	{
		const auto& Value = this->*Field;
		return Fallback && IsUnsetPostProcessModifier(Value) ? Fallback->*Field : Value;
	};
	Result.Bloom_Scale = Base.Bloom_Scale + Select(&FTdPostProcessModifier::Bloom_Scale);
	Result.DOF_FalloffExponent = Base.DOF_FalloffExponent + Select(&FTdPostProcessModifier::DOF_FalloffExponent);
	Result.DOF_BlurKernelSize = Base.DOF_BlurKernelSize + Select(&FTdPostProcessModifier::DOF_BlurKernelSize);
	Result.DOF_MaxNearBlurAmount = Base.DOF_MaxNearBlurAmount + Select(&FTdPostProcessModifier::DOF_MaxNearBlurAmount);
	Result.DOF_MaxFarBlurAmount = Base.DOF_MaxFarBlurAmount + Select(&FTdPostProcessModifier::DOF_MaxFarBlurAmount);
	Result.DOF_FocusInnerRadius = Base.DOF_FocusInnerRadius + Select(&FTdPostProcessModifier::DOF_FocusInnerRadius);
	Result.DOF_FocusDistance = Base.DOF_FocusDistance + Select(&FTdPostProcessModifier::DOF_FocusDistance);
	Result.DOF_AutofocusMaxDistance = Base.DOF_AutofocusMaxDistance + Select(&FTdPostProcessModifier::DOF_AutofocusMaxDistance);
	Result.DOF_AutofocusSpeed = Base.DOF_AutofocusSpeed + Select(&FTdPostProcessModifier::DOF_AutofocusSpeed);
	Result.MotionBlur_MaxVelocity = Base.MotionBlur_MaxVelocity + Select(&FTdPostProcessModifier::MotionBlur_MaxVelocity);
	Result.MotionBlur_Amount = Base.MotionBlur_Amount + Select(&FTdPostProcessModifier::MotionBlur_Amount);
	Result.MotionBlur_CameraRotationThreshold = Base.MotionBlur_CameraRotationThreshold + Select(&FTdPostProcessModifier::MotionBlur_CameraRotationThreshold);
	Result.MotionBlur_CameraTranslationThreshold = Base.MotionBlur_CameraTranslationThreshold + Select(&FTdPostProcessModifier::MotionBlur_CameraTranslationThreshold);
	Result.Scene_Desaturation = Base.Scene_Desaturation + Select(&FTdPostProcessModifier::Scene_Desaturation);
	Result.Scene_HighLights = Base.Scene_HighLights + Select(&FTdPostProcessModifier::Scene_HighLights);
	Result.Scene_MidTones = Base.Scene_MidTones + Select(&FTdPostProcessModifier::Scene_MidTones);
	Result.Scene_Shadows = Base.Scene_Shadows + Select(&FTdPostProcessModifier::Scene_Shadows);
	Result.HazeColor = Base.HazeColor + Select(&FTdPostProcessModifier::HazeColor);
	Result.HazeAngleCurve = Base.HazeAngleCurve + Select(&FTdPostProcessModifier::HazeAngleCurve);
	Result.HazeAngleStart = Base.HazeAngleStart + Select(&FTdPostProcessModifier::HazeAngleStart);
	Result.HazeDistanceCurve = Base.HazeDistanceCurve + Select(&FTdPostProcessModifier::HazeDistanceCurve);
	Result.HazeDistanceDivider = Base.HazeDistanceDivider + Select(&FTdPostProcessModifier::HazeDistanceDivider);
	Result.HazeAngleClampHigh = Base.HazeAngleClampHigh + Select(&FTdPostProcessModifier::HazeAngleClampHigh);
	Result.HazeTotalClampCloseHigh = Base.HazeTotalClampCloseHigh + Select(&FTdPostProcessModifier::HazeTotalClampCloseHigh);
	Result.HazeTotalClampFarHigh = Base.HazeTotalClampFarHigh + Select(&FTdPostProcessModifier::HazeTotalClampFarHigh);
	Result.HazeTotalClampFarDistance = Base.HazeTotalClampFarDistance + Select(&FTdPostProcessModifier::HazeTotalClampFarDistance);
	Result.HazeMultiplier = Base.HazeMultiplier + Select(&FTdPostProcessModifier::HazeMultiplier);
	Result.HazeTotalClampLow = Base.HazeTotalClampLow + Select(&FTdPostProcessModifier::HazeTotalClampLow);
	Result.Scene_ExposureManual = Base.Scene_ExposureManual + Select(&FTdPostProcessModifier::Scene_ExposureManual);
	Result.Scene_ExposureSpeedUp = Base.Scene_ExposureSpeedUp + Select(&FTdPostProcessModifier::Scene_ExposureSpeedUp);
	Result.Scene_ExposureSpeedDown = Base.Scene_ExposureSpeedDown + Select(&FTdPostProcessModifier::Scene_ExposureSpeedDown);
	Result.Scene_ExposureHigh = Base.Scene_ExposureHigh + Select(&FTdPostProcessModifier::Scene_ExposureHigh);
	Result.Scene_ExposureLow = Base.Scene_ExposureLow + Select(&FTdPostProcessModifier::Scene_ExposureLow);
	Result.TdMotionBlurAmount = Base.TdMotionBlurAmount + Select(&FTdPostProcessModifier::TdMotionBlurAmount);
	Result.TdMotionBlurStartPlayerSpeed = Base.TdMotionBlurStartPlayerSpeed + Select(&FTdPostProcessModifier::TdMotionBlurStartPlayerSpeed);

	const FCurveInfo& CurveModifier = Fallback && !bOverrideCurves ? Fallback->Curves : Curves;
	for (INT Index = 0; Index < ARRAY_COUNT(CurveModifier.Ms); ++Index)
	{
		Result.Curves.Ms[Index] = CurveModifier.Ms[Index] + Base.Curves.Ms[Index] - FVector(1.f, 1.f, 1.f);
		Result.Curves.Bs[Index] = CurveModifier.Bs[Index] + Base.Curves.Bs[Index];
	}
}

static_assert(offsetof(AWorldInfo, DefaultReverbSettings) == 0xbd0);
static_assert(offsetof(AWorldInfo, HighestPriorityReverbVolume) == 0xbdc);
static_assert(offsetof(AWorldInfo, StreamingLevels) == 0xbec);

AReverbVolume* AWorldInfo::GetReverbVolume(const FVector& Location) const
{
	for (AReverbVolume* Volume = HighestPriorityReverbVolume; Volume; Volume = Volume->NextLowerPriorityVolume)
	{
		if (Volume->Encompasses(Location))
		{
			return Volume;
		}
	}
	return NULL;
}

AReverbVolume* AWorldInfo::GetReverbSettings(const FVector& ViewLocation, UBOOL bUseVolumes, FReverbSettings* OutSettings)
{
	if (AReverbVolume* Volume = bUseVolumes ? GetReverbVolume(ViewLocation) : NULL)
	{
		*OutSettings = Volume->Settings;
		return Volume;
	}

	const AWorldInfo* SettingsWorld = this;
	if (StreamingLevels.Num() > 0)
	{
		ULevelStreaming* First = StreamingLevels(0);
		if (First && First->LoadedLevel && First->IsA(ULevelStreamingPersistent::StaticClass()))
		{
			SettingsWorld = First->LoadedLevel->GetWorldInfo();
		}
	}

	*OutSettings = SettingsWorld->DefaultReverbSettings;
	return NULL;
}

APostProcessVolume* AWorldInfo::GetPostProcessSettings(
	const FVector& ViewLocation,
	UBOOL bUseVolumes,
	FPostProcessSettings& OutPostProcessSettings)
{
	APostProcessVolume* Volume = bUseVolumes ? HighestPriorityPostProcessVolume : NULL;
	while (Volume && (!Volume->bEnabled || !Volume->Encompasses(ViewLocation)))
	{
		Volume = Volume->NextLowerPriorityVolume;
	}

	const AWorldInfo* SettingsWorld = this;
	if (StreamingLevels.Num() > 0)
	{
		ULevelStreaming* First = StreamingLevels(0);
		if (First && First->LoadedLevel && First->IsA(ULevelStreamingPersistent::StaticClass()))
		{
			SettingsWorld = First->LoadedLevel->GetWorldInfo();
		}
	}

	const FTdPostProcessModifier& WorldModifier = SettingsWorld->DefaultPostProcessSettingsModifierPC;
	if (Volume)
	{
		OutPostProcessSettings = Volume->Settings;
		Volume->PostProcessSettingsModifierPC.Apply(Volume->Settings, OutPostProcessSettings,
			&WorldModifier, Volume->bOverrideSKUSpecificCurveModifier);
	}
	else
	{
		OutPostProcessSettings = SettingsWorld->DefaultPostProcessSettings;
		WorldModifier.Apply(SettingsWorld->DefaultPostProcessSettings, OutPostProcessSettings);
	}

	return Volume;
}

FPostProcessSettings AWorldInfo::GetModifiedPostProcessSettings()
{
	// The script getter returns the fields written by the modifier, not the volume sample.
	FPostProcessSettings Settings{};
	Settings.DOF_ModulateBlurColor = FColor(0u);
	Settings.DOF_FocusPosition = FVector(0.f);
	Settings.HazeSunLocation = FVector(0.f);
	Settings.TdMotionBlurForcedDirection = FVector(0.f);
	DefaultPostProcessSettingsModifierPC.Apply(DefaultPostProcessSettings, Settings);
	return Settings;
}

namespace
{
const Native* FindWorldInfoNative(const TCHAR* Name)
{
	static const struct
	{
		const TCHAR* Name;
		Native Function;
	} Entries[] =
	{
#define WORLD_INFO_NATIVE(Function) { TEXT("intAWorldInfoexec" #Function), static_cast<Native>(&AWorldInfo::exec##Function) },
		WORLD_INFO_NATIVE(DoMemoryTracking)
		WORLD_INFO_NATIVE(IsPlayingDemo)
		WORLD_INFO_NATIVE(IsRecordingDemo)
		WORLD_INFO_NATIVE(GetDetailMode)
		WORLD_INFO_NATIVE(GetMapName)
		WORLD_INFO_NATIVE(SetMapInfo)
		WORLD_INFO_NATIVE(GetMapInfo)
		WORLD_INFO_NATIVE(SetSeamlessTravelMidpointPause)
		WORLD_INFO_NATIVE(IsInSeamlessTravel)
		WORLD_INFO_NATIVE(SeamlessTravel)
		WORLD_INFO_NATIVE(CommitMapChange)
		WORLD_INFO_NATIVE(IsMapChangeReady)
		WORLD_INFO_NATIVE(IsPreparingMapChange)
		WORLD_INFO_NATIVE(PrepareMapChange)
		WORLD_INFO_NATIVE(NotifyMatchStarted)
		WORLD_INFO_NATIVE(AllPawns)
		WORLD_INFO_NATIVE(AllControllers)
		WORLD_INFO_NATIVE(NavigationPointCheck)
		WORLD_INFO_NATIVE(RadiusNavigationPoints)
		WORLD_INFO_NATIVE(AllNavigationPoints)
		WORLD_INFO_NATIVE(GetAddressURL)
		WORLD_INFO_NATIVE(VerifyNavList)
		WORLD_INFO_NATIVE(ForceGarbageCollection)
		WORLD_INFO_NATIVE(IsPlayInEditor)
		WORLD_INFO_NATIVE(IsConsoleBuild)
		WORLD_INFO_NATIVE(IsDemoBuild)
		WORLD_INFO_NATIVE(GetLocalURL)
		WORLD_INFO_NATIVE(SetLevelRBGravity)
		WORLD_INFO_NATIVE(GetGameSequence)
		WORLD_INFO_NATIVE(GetGravityZ)
		WORLD_INFO_NATIVE(GetModifiedPostProcessSettings)
#undef WORLD_INFO_NATIVE
	};

	for (const auto& Entry : Entries)
	{
		if (appStrcmp(Name, Entry.Name) == 0)
		{
			return &Entry.Function;
		}
	}
	return NULL;
}
}

void InitializeRetailWorldInfoRegistrant(INT& Lookup)
{
	AWorldInfo::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindWorldInfoNative);
}
#endif
