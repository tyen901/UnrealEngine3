/*=============================================================================
   UnSequenceMusic.cpp: Gameplay Music Sequence native code
   Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineSequenceClassesProfile.h"
#include "EngineAudioDeviceClassesProfile.h"

IMPLEMENT_CLASS(UMusicTrackDataStructures);

#if defined(UE3_RETAIL_NATIVE_LOOKUP)

#include "UnCoreNative.h"
#if WITH_EDITOR
#include "EngineMaterialClasses.h"
#include "UnLinkedObjDrawUtils.h"
#endif

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

namespace
{
UBOOL SupportsMusicBankProperty(UProperty* Property)
{
	if (UArrayProperty* Array = Cast<UArrayProperty>(Property))
	{
		Property = Array->Inner;
	}

	const UStructProperty* Track = Cast<UStructProperty>(Property);
	static const FName MusicTrackBank(TEXT("MusicTrackBank"));
	return Track && Track->Struct->GetFName() == MusicTrackBank;
}

#if WITH_EDITOR
void DrawMusicVariable(FCanvas* Canvas, const FVector& CircleCenter, UMaterial* Material)
{
	if (GEngine->TickMaterial && GEngine->CrossMaterial)
	{
		constexpr FLOAT IconSize = 32.0f;
		const INT X = appTrunc(CircleCenter.X - 0.5f * IconSize);
		const INT Y = appTrunc(CircleCenter.Y - 0.5f * IconSize);
		FLinkedObjDrawUtils::DrawTile(Canvas, X, Y, IconSize, IconSize, 0.0f, 0.0f, 1.0f, 1.0f,
			Material->GetRenderProxy(FALSE));
	}
}
#endif

USequence* GetMusicSequence()
{
	if (USequence* GameSequence = GWorld->GetGameSequence(GWorld->PersistentLevel))
	{
		return GameSequence->GetRootSequence();
	}
	return NULL;
}

template <class TVariable>
TVariable* GetFirstMusicLink(const USequenceOp& Op, const TCHAR* Description)
{
	for (INT Index = 0; Index < Op.VariableLinks.Num(); ++Index)
	{
		const FSeqVarLink& Link = Op.VariableLinks(Index);
		if (Link.LinkedVariables.Num() && Link.LinkDesc == Description)
		{
			return Cast<TVariable>(Link.LinkedVariables(0));
		}
	}
	return NULL;
}

template <typename TParameters>
void BroadcastMusicEvent(FName EventName, TParameters& Parameters)
{
	for (AController* Controller = GWorld->GetFirstController(); Controller; Controller = Controller->NextController)
	{
		if (APlayerController* Player = Controller->GetAPlayerController())
		{
			Player->ProcessEvent(Player->FindFunctionChecked(EventName), &Parameters);
		}
	}
}
}

class USeqVar_MusicTrack : public USeqVar_Object
{
public:
	FMusicTrackStruct MusicTrack;

	UBOOL SupportsProperty(UProperty* Property) override { return SupportsMusicBankProperty(Property); }
	void PublishValue(USequenceOp*, UProperty*, FSeqVarLink&) override {}
	void PopulateValue(USequenceOp*, UProperty*, FSeqVarLink&) override {}

#if WITH_EDITOR
	void DrawExtraInfo(FCanvas* Canvas, const FVector& CircleCenter) override
	{
		DrawMusicVariable(Canvas, CircleCenter, GEngine->TickMaterial);
	}
#endif

	DECLARE_CLASS(USeqVar_MusicTrack, USeqVar_Object, 0, Engine)
};

class USeqVar_MusicTrackBank : public USeqVar_Object
{
public:
	TArrayNoInit<FMusicTrackStruct> MusicTrackBank;

	FMusicTrackStruct* FindTrack(FName TrackType)
	{
		for (INT Index = 0; Index < MusicTrackBank.Num(); ++Index)
		{
			FMusicTrackStruct& Track = MusicTrackBank(Index);
			if (Track.TrackType == TrackType)
			{
				return &Track;
			}
		}
		return NULL;
	}

	UBOOL SupportsProperty(UProperty* Property) override { return SupportsMusicBankProperty(Property); }
	void PublishValue(USequenceOp*, UProperty*, FSeqVarLink&) override {}
	void PopulateValue(USequenceOp*, UProperty*, FSeqVarLink&) override {}

#if WITH_EDITOR
	void DrawExtraInfo(FCanvas* Canvas, const FVector& CircleCenter) override
	{
		DrawMusicVariable(Canvas, CircleCenter, GEngine->CrossMaterial);
	}
#endif

	DECLARE_CLASS(USeqVar_MusicTrackBank, USeqVar_Object, 0, Engine)
};

namespace
{
USeqVar_MusicTrackBank* GetMusicTrackBank(const USequenceOp& Op, FName TrackBankName)
{
	if (USeqVar_MusicTrackBank* LinkedBank = GetFirstMusicLink<USeqVar_MusicTrackBank>(Op, TEXT("MusicTrackBank")))
	{
		return LinkedBank;
	}

	if (USequence* Root = GetMusicSequence())
	{
		TArray<USequenceVariable*> Variables;
		Root->FindNamedVariables(TrackBankName, FALSE, Variables, TRUE);
		if (Variables.Num() != 0)
		{
			return Cast<USeqVar_MusicTrackBank>(Variables(0));
		}
	}
	return NULL;
}
}

class USeqAct_CrossFadeMusicTracks : public USeqAct_Latent
{
public:
	FName TrackBankName;
	FName CurrTrackType;
	UAudioComponent* CurrPlayingTrack;
	FLOAT AdjustVolumeDuration;
	FLOAT AdjustVolumeLevel;
	FLOAT NextTrackToPlayAt;
	FMusicTrackStruct NextTrackToPlay;

	void CrossFadeTrack(const FMusicTrackStruct& TrackToPlay);
	void ClientSideCrossFadeTrackImmediately(const FMusicTrackStruct& TrackToPlay);
	static void StopAllMusicManagerSounds();

	DECLARE_FUNCTION(execCrossFadeTrack)
	{
		P_GET_STRUCT_REF(FMusicTrackStruct, TrackToPlay);
		P_FINISH;
		CrossFadeTrack(TrackToPlay);
	}

	DECLARE_FUNCTION(execClientSideCrossFadeTrackImmediately)
	{
		P_GET_STRUCT_REF(FMusicTrackStruct, TrackToPlay);
		P_FINISH;
		ClientSideCrossFadeTrackImmediately(TrackToPlay);
	}

	DECLARE_FUNCTION(execStopAllMusicManagerSounds)
	{
		P_FINISH;
		StopAllMusicManagerSounds();
	}

	void Activated() override;
	UBOOL UpdateOp(FLOAT DeltaTime) override;
	void UpdateObject() override;

	DECLARE_CLASS(USeqAct_CrossFadeMusicTracks, USeqAct_Latent, 0, Engine)

private:
	UBOOL IsCurrentCue(const USoundCue* Cue) const;
	void QueueTrack(const FMusicTrackStruct& Track, UBOOL bRememberTrack);
};

class USeqAct_SetMusicTrack : public USequenceAction
{
public:
	FName TrackBankName;

	void Activated() override;

	DECLARE_CLASS(USeqAct_SetMusicTrack, USequenceAction, 0, Engine)
};

#if _WINDOWS && !PLATFORM_64BITS
static_assert(sizeof(FMusicTrackStruct) == 0x24);
static_assert(sizeof(USeqVar_MusicTrack) == 0xc0);
static_assert(offsetof(USeqVar_MusicTrack, MusicTrack) == 0x9c);
static_assert(sizeof(USeqVar_MusicTrackBank) == 0xa8);
static_assert(offsetof(USeqVar_MusicTrackBank, MusicTrackBank) == 0x9c);
static_assert(sizeof(USeqAct_CrossFadeMusicTracks) == 0x130);
static_assert(offsetof(USeqAct_CrossFadeMusicTracks, TrackBankName) == 0xec);
static_assert(offsetof(USeqAct_CrossFadeMusicTracks, CurrPlayingTrack) == 0xfc);
static_assert(offsetof(USeqAct_CrossFadeMusicTracks, NextTrackToPlay) == 0x10c);
static_assert(sizeof(USeqAct_SetMusicTrack) == 0xe4);
static_assert(offsetof(USeqAct_SetMusicTrack, TrackBankName) == 0xdc);
#endif

IMPLEMENT_CLASS(USeqVar_MusicTrack);
IMPLEMENT_CLASS(USeqVar_MusicTrackBank);
IMPLEMENT_CLASS(USeqAct_CrossFadeMusicTracks);
IMPLEMENT_CLASS(USeqAct_SetMusicTrack);

UBOOL USeqAct_CrossFadeMusicTracks::IsCurrentCue(const USoundCue* Cue) const
{
	return CurrPlayingTrack && CurrPlayingTrack->SoundCue && Cue &&
		CurrPlayingTrack->SoundCue->GetPathName() == Cue->GetPathName();
}

void USeqAct_CrossFadeMusicTracks::QueueTrack(const FMusicTrackStruct& Track, UBOOL bRememberTrack)
{
	if (IsCurrentCue(Track.TheSoundCue))
	{
		return;
	}

	NextTrackToPlay = Track;
	NextTrackToPlayAt = GWorld->GetTimeSeconds();
	if (CurrPlayingTrack && CurrPlayingTrack->SoundCue)
	{
		NextTrackToPlayAt += Track.Params.DelayBetweenOldAndNewTrack;
	}

	if (bRememberTrack)
	{
		AWorldInfo* WorldInfo = GWorld->GetWorldInfo();
		WorldInfo->LastMusicAction = this;
		WorldInfo->LastMusicTrack = Track;
	}

	bLatentExecution = TRUE;
}

void USeqAct_CrossFadeMusicTracks::CrossFadeTrack(const FMusicTrackStruct& TrackToPlay)
{
	QueueTrack(TrackToPlay, FALSE);
}

void USeqAct_CrossFadeMusicTracks::ClientSideCrossFadeTrackImmediately(const FMusicTrackStruct& Track)
{
	if (Track.TheSoundCue && !IsCurrentCue(Track.TheSoundCue))
	{
		if (UAudioComponent* NewTrack = UAudioDevice::CreateComponent(Track.TheSoundCue, GWorld->Scene,
			NULL, FALSE, FALSE, NULL))
		{
			NewTrack->bAutoDestroy = TRUE;
			NewTrack->bShouldRemainActiveIfDropped = TRUE;
			NewTrack->bIsMusic = TRUE;
			NewTrack->bAutoPlay = Track.bAutoPlay;
			NewTrack->FadeIn(Track.Params.FadeInTime, Track.Params.FadeInVolumeLevel);

			if (CurrPlayingTrack)
			{
				CurrPlayingTrack->FadeOut(Track.Params.FadeOutTime, Track.Params.FadeOutVolumeLevel);
			}
			CurrPlayingTrack = NewTrack;
		}
	}

	CurrTrackType = Track.TrackType;
}

void USeqAct_CrossFadeMusicTracks::Activated()
{
	enum ETrackInput
	{
		TrackFromBank,
		CustomTrack,
		FadeOutTrack,
		AdjustTrackVolume
	};

	if (InputLinks.IsValidIndex(TrackFromBank) && InputLinks(TrackFromBank).bHasImpulse)
	{
		const USeqVar_String* TrackType = GetFirstMusicLink<USeqVar_String>(*this, TEXT("TrackTypeToFadeTo"));
		USeqVar_MusicTrackBank* Bank = GetMusicTrackBank(*this, TrackBankName);
		if (TrackType && Bank)
		{
			if (const FMusicTrackStruct* Track = Bank->FindTrack(FName(*TrackType->StrValue)))
			{
				QueueTrack(*Track, TRUE);
			}
		}
	}
	else if (InputLinks.IsValidIndex(CustomTrack) && InputLinks(CustomTrack).bHasImpulse)
	{
		if (const USeqVar_MusicTrack* Custom = GetFirstMusicLink<USeqVar_MusicTrack>(*this, TEXT("CustomMusicTrack")))
		{
			QueueTrack(Custom->MusicTrack, TRUE);
		}
	}
	else if (InputLinks.IsValidIndex(FadeOutTrack) && InputLinks(FadeOutTrack).bHasImpulse)
	{
		if (USeqVar_MusicTrackBank* Bank = GetMusicTrackBank(*this, TrackBankName))
		{
			if (const FMusicTrackStruct* Track = Bank->FindTrack(CurrTrackType))
			{
				struct
				{
					USeqAct_CrossFadeMusicTracks* Action;
					FLOAT Duration;
					FLOAT Volume;
				} Parameters = {this, Track->Params.FadeOutTime, Track->Params.FadeOutVolumeLevel};
				BroadcastMusicEvent(ENGINE_ClientFadeOutMusicTrack, Parameters);
			}
		}
	}
	else if (InputLinks.IsValidIndex(AdjustTrackVolume) && InputLinks(AdjustTrackVolume).bHasImpulse)
	{
		TArray<FLOAT*> Durations;
		GetFloatVars(Durations, TEXT("AdjustVolumeDuration"));
		AdjustVolumeDuration = Durations.Num() ? *Durations.Last() : 0.0f;

		TArray<FLOAT*> Volumes;
		GetFloatVars(Volumes, TEXT("AdjustVolumeLevel"));
		AdjustVolumeLevel = Volumes.Num() ? *Volumes.Last() : 0.0f;

		struct
		{
			USeqAct_CrossFadeMusicTracks* Action;
			FLOAT Duration;
			FLOAT Volume;
		} Parameters = {this, AdjustVolumeDuration, AdjustVolumeLevel};
		BroadcastMusicEvent(ENGINE_ClientAdjustMusicTrackVolume, Parameters);
	}

	Super::Activated();
}

UBOOL USeqAct_CrossFadeMusicTracks::UpdateOp(FLOAT DeltaTime)
{
	if (GWorld->GetTimeSeconds() <= NextTrackToPlayAt)
	{
		return FALSE;
	}

	struct
	{
		USeqAct_CrossFadeMusicTracks* Action;
		FMusicTrackStruct Track;
	} Parameters = {this, NextTrackToPlay};
	BroadcastMusicEvent(ENGINE_ClientCrossFadeMusicTrack_PlayTrack, Parameters);
	OutputLinks(0).bHasImpulse = TRUE;
	bLatentExecution = FALSE;
	return TRUE;
}

void USeqAct_CrossFadeMusicTracks::UpdateObject()
{
	Super::UpdateObject();
	if (ObjInstanceVersion == 2)
	{
		for (INT Index = 0; Index < VariableLinks.Num(); ++Index)
		{
			if (VariableLinks(Index).PropertyName == FName(TEXT("Targets")))
			{
				VariableLinks.Remove(Index--);
			}
		}
	}
}

namespace UE3::RetailEngine
{
void FinishMusicForLevelTransition(AWorldInfo* WorldInfo)
{
	if (WorldInfo)
	{
		USeqAct_CrossFadeMusicTracks* Action = WorldInfo->LastMusicAction;
		if (Action && Action->CurrPlayingTrack)
		{
			Action->CurrPlayingTrack->FadeOut(0.1f, 0.0f);
			Action->CurrPlayingTrack = NULL;
			WorldInfo->LastMusicAction = NULL;
		}
		WorldInfo->LastMusicTrack.TheSoundCue = NULL;
	}
}
}

void USeqAct_CrossFadeMusicTracks::StopAllMusicManagerSounds()
{
	if (USequence* Root = GetMusicSequence())
	{
		TArray<USequenceObject*> MusicActions;
		Root->FindSeqObjectsByClass(StaticClass(), MusicActions, FALSE);
		for (INT Index = 0; Index < MusicActions.Num(); ++Index)
		{
			USeqAct_CrossFadeMusicTracks* Action = CastChecked<USeqAct_CrossFadeMusicTracks>(MusicActions(Index));
			if (Action->CurrPlayingTrack)
			{
				Action->CurrPlayingTrack->FadeOut(0.1f, 0.0f);
				Action->CurrPlayingTrack = NULL;
			}
		}
	}
}

void USeqAct_SetMusicTrack::Activated()
{
	if (USeqVar_MusicTrackBank* Bank = GetMusicTrackBank(*this, TrackBankName))
	{
		if (const USeqVar_MusicTrack* Selected = GetFirstMusicLink<USeqVar_MusicTrack>(*this, TEXT("MusicTrack")))
		{
			if (FMusicTrackStruct* Existing = Bank->FindTrack(Selected->MusicTrack.TrackType))
			{
				Existing->Params = Selected->MusicTrack.Params;
				Existing->TheSoundCue = Selected->MusicTrack.TheSoundCue;
			}
			else
			{
				Bank->MusicTrackBank.AddItem(Selected->MusicTrack);
			}
		}
	}
}

namespace UE3::RetailEngine
{
UClass* StaticClassMusicTrackDataStructures() { return UMusicTrackDataStructures::StaticClass(); }
UClass* StaticClassSeqAct_SetMusicTrack() { return USeqAct_SetMusicTrack::StaticClass(); }
UClass* StaticClassSeqVar_MusicTrack() { return USeqVar_MusicTrack::StaticClass(); }
UClass* StaticClassSeqVar_MusicTrackBank() { return USeqVar_MusicTrackBank::StaticClass(); }
}

void InitializeRetailSeqAct_CrossFadeMusicTracksRegistrant(INT& Lookup)
{
	USeqAct_CrossFadeMusicTracks::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, [](const TCHAR* Name) -> const Native*
	{
		static const struct
		{
			const TCHAR* Name;
			Native Function;
		} Entries[] =
		{
			{ TEXT("intUSeqAct_CrossFadeMusicTracksexecStopAllMusicManagerSounds"),
				static_cast<Native>(&USeqAct_CrossFadeMusicTracks::execStopAllMusicManagerSounds) },
			{ TEXT("intUSeqAct_CrossFadeMusicTracksexecClientSideCrossFadeTrackImmediately"),
				static_cast<Native>(&USeqAct_CrossFadeMusicTracks::execClientSideCrossFadeTrackImmediately) },
			{ TEXT("intUSeqAct_CrossFadeMusicTracksexecCrossFadeTrack"),
				static_cast<Native>(&USeqAct_CrossFadeMusicTracks::execCrossFadeTrack) },
		};

		for (const auto& Entry : Entries)
		{
			if (appStrcmp(Entry.Name, Name) == 0)
			{
				return &Entry.Function;
			}
		}
		return NULL;
	});
}

#else
IMPLEMENT_CLASS(USeqAct_PlayMusicTrack);

void USeqAct_PlayMusicTrack::Activated()
{
	AWorldInfo *WorldInfo = GWorld->GetWorldInfo();
	if (WorldInfo != NULL)
	{
		WorldInfo->UpdateMusicTrack(MusicTrack);
	}
}

/**
 * Helper function to check if either the mobile build directory (ex: Game\Build\IPhone or Game\Build\Android)
 * exists, or if specified, the MP3 file within the Resources\Music folder of the mobile build directory
 *
 * @param MobileBuildDir - The mobile build directory to look for/in
 * @param MP3Filename - The name of the mp3 file to check for. If NULL, only check the directory
 *
 * @return - Whether or not the directory or file was found
 *
 * @note - The FString comparison is not case sensitive. If the MP3Filename is found, it will be renamed
 * to match the capitalization of the actual file name
 */
UBOOL MobileMP3Exists(FString MobileBuildDir, FString* MP3Filename=NULL)
{
	// list of FStrings to store the results of the GFileManager's FindFiles function
	TArray<FString> ResultFileList;
	FString BuildDirectory = FString("..\\..\\") + GGameName + FString("Game\\Build\\");

	// check if the mobile build directory exists
	if (MP3Filename == NULL)
	{
		GFileManager->FindFiles(ResultFileList, *(BuildDirectory + MobileBuildDir), FALSE, TRUE);
		return ResultFileList.Num() > 0;
	}
	
	// if the MP3Filename parameter is specified, check if it exists in the mobile build directory
	FString MP3FilePath = FString("\\Resources\\Music\\") + *MP3Filename + FString(".mp3");
	GFileManager->FindFiles(ResultFileList, *(BuildDirectory + MobileBuildDir + MP3FilePath), TRUE, FALSE);

	if (ResultFileList.Num() > 0)
	{
		// rename the MP3Filename parameter to match the capitalization of the actual file name that was found
		*MP3Filename = FFilename(ResultFileList(0)).GetBaseFilename();
		return TRUE;
	}

	return FALSE;
}

/**
 * Helper function to issue a warning about the MP3Filename
 *
 * @param MessageKey - The key in the localization file for the message to show
 * @param MP3Filename - The name of the mp3 file that this message is about
 * @param MobileBuildDir - The name of the build directory/directories where the mp3 file is (or should be) found
 * @param bUsePopup - Whether to show the warning using a pop-up message (TRUE) or through the logs (FALSE)
 */
void IssueMP3FileWarning(FString SeqPathName, FString MessageKey, FString MP3Filename, FString MobileBuildDir, UBOOL bUsePopup=FALSE)
{
	if (bUsePopup)
	{
		appMsgf(AMT_OK, LocalizeSecure(LocalizeUnrealEd(*MessageKey, TEXT("UnrealEd")), *MP3Filename, *MobileBuildDir));
	}
	else
	{
		GWarn->Logf(NAME_Warning, *(SeqPathName + FString(": ") + FString::Printf(LocalizeSecure(LocalizeUnrealEd(*MessageKey, TEXT("UnrealEd")), *MP3Filename, *MobileBuildDir))));
	}
}

/**
 * Issues a warning if the mp3 file is not found in the Resources\Music folder of any mobile build directories that exist for the game.
 * Also issues a warning if the mp3 file is found in multiple mobile build and the capitalization does not match between the file names in the different directories.
 * If the MP3Filename is found, it is renamed to match the capitalization of the actual file name since the mobile file systems are case sensitive.
 *
 * @param MP3Filename - The name of the mp3 file to look for
 * @param bPopupWarning - Whether to show the warning using a pop-up message (TRUE) or through the logs (FALSE)
 */
void VerifyMP3File(FString SeqPathName, FString* MP3Filename, UBOOL bPopupWarning=FALSE)
{
	// get copies of the MP3Filename for each platform so we can test the capitalizations between the two file names
	FString IPhoneMP3Filename = *MP3Filename;
	FString AndroidMP3Filename = *MP3Filename;
	UBOOL bIPhoneBuildDirExists = MobileMP3Exists(FString("IPhone"));
	UBOOL bAndroidBuildDirExists = MobileMP3Exists(FString("Android"));
	UBOOL bIPhoneFileFound = bIPhoneBuildDirExists ? MobileMP3Exists(FString("IPhone"), &IPhoneMP3Filename) : FALSE;
	UBOOL bAndroidFileFound = bAndroidBuildDirExists ? MobileMP3Exists(FString("Android"), &AndroidMP3Filename) : FALSE;

	// mp3 file was found in both mobile build directories ignoring capitalization
	if (bIPhoneFileFound && bAndroidFileFound)
	{
		// check if capitalization matches between the files in the different directories
		if (appStrcmp(*IPhoneMP3Filename, *AndroidMP3Filename) == 0)
		{
			*MP3Filename = IPhoneMP3Filename;
		}
		else
		{
			IssueMP3FileWarning(SeqPathName, FString("MobileMP3FileCapitalizationDoesNotMatch"), *MP3Filename, FString("IPhone and Android"), bPopupWarning);
		}
	}
	else
	{
		// only issue a warning if the file was not found but the mobile build directory for this platform DOES exist (therefore, the file SHOULD exist)
		if (bIPhoneFileFound)
		{
			*MP3Filename = IPhoneMP3Filename;
		}
		else if (bIPhoneBuildDirExists)
		{
			IssueMP3FileWarning(SeqPathName, FString("MobileMP3FileMissing"), *MP3Filename, FString("IPhone"), bPopupWarning);
		}
		
		if (bAndroidFileFound)
		{
			*MP3Filename = AndroidMP3Filename;
		}
		else if (bAndroidBuildDirExists)
		{
			IssueMP3FileWarning(SeqPathName, FString("MobileMP3FileMissing"), *MP3Filename, FString("Android"), bPopupWarning);
		}
	}
}

void USeqAct_PlayMusicTrack::PreSave()
{
#if WITH_EDITORONLY_DATA
	if (GIsCooking)
	{
		if (GCookingTarget & UE3::PLATFORM_Mobile)
		{
			if (MusicTrack.MP3Filename != FString("none") && !MusicTrack.MP3Filename.IsEmpty())
			{
				// Remove reference so it does not get cooked to save some space.
				MusicTrack.TheSoundCue = NULL;
				VerifyMP3File(GetPathName(), &MusicTrack.MP3Filename);
			}
			else if (MusicTrack.TheSoundCue != NULL)
			{
				GWarn->Logf(NAME_Warning, *FString::Printf(LocalizeSecure(LocalizeUnrealEd("MobileMP3FilenameEmpty", TEXT("UnrealEd")), *GetPathName())));
			}
		}
		else if (MusicTrack.TheSoundCue == NULL && (MusicTrack.MP3Filename != FString("none") || !MusicTrack.MP3Filename.IsEmpty()))
		{
			GWarn->Logf(NAME_Warning, *FString::Printf(LocalizeSecure(LocalizeUnrealEd("MP3SoundCueMissing", TEXT("UnrealEd")), *GetPathName())));
		}
	}
#endif // WITH_EDITORONLY_DATA
}

void USeqAct_PlayMusicTrack::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	if (MusicTrack.MP3Filename != FString("none") && !MusicTrack.MP3Filename.IsEmpty())
	{
		VerifyMP3File(GetPathName(), &MusicTrack.MP3Filename, TRUE);
	}
}

#endif
