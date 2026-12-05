/*=============================================================================
	UnFaceFXAsset.cpp: Code for managing FaceFX Assets
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "UnFaceFXSupport.h"
#include "EngineAnimClasses.h"

#if WITH_FACEFX_SDK

#include "FxArchiveStoreNull.h"

using namespace OC3Ent;
using namespace Face;
#endif

IMPLEMENT_CLASS(UFaceFXAsset);

#if UE3_RETAIL_NATIVE_LOOKUP
#include "UnCoreNative.h"

static_assert(sizeof(UFaceFXAsset) == 0x84);
static_assert(offsetof(UFaceFXAsset, FaceFXActor) == 0x40);
static_assert(offsetof(UFaceFXAsset, MountedFaceFXAnimSets) == 0x68);
static_assert(offsetof(UFaceFXAsset, ReferencedSoundCues) == 0x74);

namespace
{
const Native* FindFaceFXAssetNative(const TCHAR* Name)
{
	static const struct
	{
		const TCHAR* Name;
		Native Function;
	} Functions[] = {
		{ TEXT("intUFaceFXAssetexecUnmountFaceFXAnimSet"), static_cast<Native>(&UFaceFXAsset::execUnmountFaceFXAnimSet) },
		{ TEXT("intUFaceFXAssetexecMountFaceFXAnimSet"), static_cast<Native>(&UFaceFXAsset::execMountFaceFXAnimSet) },
	};
	for (const auto& Entry : Functions)
	{
		if (appStrcmp(Name, Entry.Name) == 0)
		{
			return &Entry.Function;
		}
	}
	return NULL;
}
}

void InitializeRetailFaceFXAssetRegistrant(INT& Lookup)
{
	UFaceFXAsset::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindFaceFXAssetNative);
}
#endif

#if UE3_RETAIL_OPEN_FACEFX
#include "UnRetailFaceFX.h"

const UE3::FaceFX::FActor* UE3::FaceFX::GetRetailActor(const UFaceFXAsset& Asset)
{
	return static_cast<const FActor*>(Asset.FaceFXActor);
}

void UE3::FaceFX::InvalidateBoneLinks(UFaceFXAsset& Asset)
{
	if (FActor* Actor = static_cast<FActor*>(Asset.FaceFXActor))
	{
		++Actor->BoneLinkRevision;
	}
}

const UE3::FaceFX::FAnim* UE3::FaceFX::FindRetailAnim(const UFaceFXAsset& Asset, const FActor& Actor, std::string_view Group,
	std::string_view Name, UFaceFXAnimSet*& AnimSet)
{
	AnimSet = NULL;
	if (Actor.Group.Name == Group)
	{
		return Actor.Group.FindAnim(Name);
	}
	for (INT Index = 0; Index < Asset.MountedFaceFXAnimSets.Num(); ++Index)
	{
		UFaceFXAnimSet* Mounted = Asset.MountedFaceFXAnimSets(Index);
		const FAnimSet* Set = GetRetailAnimSet(*Mounted);
		if (Set && Set->Group.Name == Group)
		{
			AnimSet = Mounted;
			return Set->Group.FindAnim(Name);
		}
	}
	return nullptr;
}
#endif


#if WITH_FACEFX_SDK
/** Map of all the FaceFXAssets to which a FaceFXAnimSet is mounted. */
extern TMultiMap<UFaceFXAnimSet*, UFaceFXAsset*> GFaceFXAnimSetToAssetMap;

/** Map of all the FaceFXAnimSets which are mounted to a particular FaceFXAsset. */
extern TMultiMap<UFaceFXAsset*, UFaceFXAnimSet*> GFaceFXAssetToAnimSetMap;
#endif

void UFaceFXAsset::MountFaceFXAnimSet( UFaceFXAnimSet* AnimSet )
{
#if UE3_RETAIL_OPEN_FACEFX
	using namespace UE3::FaceFX;
	const FActor* Actor = GetRetailActor(*this);
	const FAnimSet* Set = AnimSet == NULL ? nullptr : GetRetailAnimSet(*AnimSet);
	if (Actor == nullptr || Set == nullptr)
	{
		return;
	}
	if (Actor->Group.Name == Set->Group.Name)
	{
		return;
	}
	for (INT Index = 0; Index < MountedFaceFXAnimSets.Num(); ++Index)
	{
		const FAnimSet* Mounted = GetRetailAnimSet(*MountedFaceFXAnimSets(Index));
		if (Mounted && Mounted->Group.Name == Set->Group.Name)
		{
			return;
		}
	}
	MountedFaceFXAnimSets.AddItem(AnimSet);
#elif WITH_FACEFX_SDK
#if LOG_FACEFX_PERF
	DWORD StartMount = appCycles();
#endif
	SCOPE_CYCLE_COUNTER(STAT_FaceFX_Mount);
	FxActor* InternalActor = GetFxActor();
	if( InternalActor && AnimSet )
	{
		FxAnimSet* InternalAnimSet = AnimSet->GetFxAnimSet();
		if( InternalAnimSet )
		{
			if( InternalActor->MountAnimSet(*InternalAnimSet) )
			{
				// Only track mounted AnimSets in the editor (or when cooking) - in the game this prevents them from being GC'd
				if((GIsEditor && !GIsGame) || GIsUCC || GIsCooking)
				{
					MountedFaceFXAnimSets.AddUniqueItem(AnimSet);
				}

				// Update maps between AnimSet and Asset.
				check( !GFaceFXAnimSetToAssetMap.FindPair(AnimSet, this) );
				GFaceFXAnimSetToAssetMap.Add(AnimSet, this);

				check( !GFaceFXAssetToAnimSetMap.FindPair(this, AnimSet) );
				GFaceFXAssetToAnimSetMap.Add(this, AnimSet);
			}
		}
	}
#if LOG_FACEFX_PERF
	DWORD EndMount = appCycles();
	debugf(TEXT("DevFaceFX_Perf: Mounting %s in %s: %f ms"), 
		*GetPathName(),
		*AnimSet->GetPathName(),
		(EndMount-StartMount)*GSecondsPerCycle*1000.0f);
#endif
#endif
}

void UFaceFXAsset::UnmountFaceFXAnimSet( UFaceFXAnimSet* AnimSet )
{
#if UE3_RETAIL_OPEN_FACEFX
	MountedFaceFXAnimSets.RemoveItem(AnimSet);
#elif WITH_FACEFX_SDK
#if LOG_FACEFX_PERF
	DWORD StartUnmount = appCycles();
#endif
	SCOPE_CYCLE_COUNTER(STAT_FaceFX_UnMount);
	FxActor* InternalActor = GetFxActor();
	FxBool bUnmountResult = FxFalse;
	if( InternalActor && AnimSet )
	{
		FxAnimSet* InternalAnimSet = AnimSet->GetFxAnimSet();
		if( InternalAnimSet )
		{
			FxName SetName = InternalAnimSet->GetAnimGroup().GetName();
			bUnmountResult = InternalActor->UnmountAnimSet(SetName);
		}
	}

	if (bUnmountResult)
	{
		MountedFaceFXAnimSets.RemoveItem(AnimSet);

		// Update maps between AnimSet and Asset.
		check( GFaceFXAnimSetToAssetMap.FindPair(AnimSet, this) );
		GFaceFXAnimSetToAssetMap.RemovePair(AnimSet, this);

		check( GFaceFXAssetToAnimSetMap.FindPair(this, AnimSet) );
		GFaceFXAssetToAnimSetMap.RemovePair(this, AnimSet);
	}

#if LOG_FACEFX_PERF
	DWORD EndUnmount = appCycles();
	debugf(TEXT("DevFaceFX_Perf: Unmounting %s from %s: %f ms"), 
		*GetPathName(),
		*AnimSet->GetPathName(),
		(EndUnmount-StartUnmount)*GSecondsPerCycle*1000.0f);
#endif
#endif
}

void UFaceFXAsset::CreateFxActor( USkeletalMesh* SkelMesh )
{
#if WITH_EDITORONLY_DATA
	DefaultSkelMesh = SkelMesh;

#if WITH_FACEFX_SDK
	if( DefaultSkelMesh && !FaceFXActor )
	{
		FxName ActorName(TCHAR_TO_ANSI(*GetName()));
		FxActor* Actor = FxActor::FindActor(ActorName);
		if( Actor )
		{
			warnf(NAME_DevFaceFX, TEXT("FaceFX: Duplicate Actor Detected -> %s"), *GetName());
		}
		else
		{
			Actor = new FxActor();
			Actor->SetName(ActorName);
			Actor->SetShouldClientRelink(FxTrue);
			FxActor::AddActor(Actor);
			FaceFXActor = Actor;
			DefaultSkelMesh->FaceFXAsset = this;
		}
	}
#endif
#endif // WITH_EDITORONLY_DATA
}

#if WITH_FACEFX_SDK
class FxActor* UFaceFXAsset::GetFxActor( void )
{
	if( !FaceFXActor )
		return NULL;
	
	FxActor* Actor = (FxActor*)FaceFXActor;
	return Actor;
}
#endif

void UFaceFXAsset::FixupReferencedSoundCues()
{
#if WITH_EDITORONLY_DATA
#if WITH_FACEFX_SDK
	NumLoadErrors = 0;
	FxActor* Actor = GetFxActor();
	if( Actor )
	{
		FxSize NumAnimGroups = Actor->GetNumAnimGroups();

		FxSize NumTotalAnims = 0;  
		for( FxSize i = 0; i < NumAnimGroups; ++i )  
		{  
			if( !Actor->IsAnimGroupMounted(Actor->GetAnimGroup(i).GetName()) )  
			{  
				NumTotalAnims += Actor->GetAnimGroup(i).GetNumAnims();  
			}  
		}

		// If ReferencedSoundCues is empty and there are Anims to add we need to build it first.
		if( 0 == ReferencedSoundCues.Num() && NumTotalAnims > 0 )
		{
#if CONSOLE
			debugf(NAME_Warning,TEXT("%s has %i anims but no referenced sound cues."), *GetFullName(), NumTotalAnims);
#else
			// Build the ReferencedSoundCues array and set the indices in each
			// animation.
			ReferencedSoundCues.Reserve(NumTotalAnims);
			for( FxSize i = 0; i < NumAnimGroups; ++i )
			{
				FxAnimGroup& AnimGroup = Actor->GetAnimGroup(i);
				if( !Actor->IsAnimGroupMounted(AnimGroup.GetName()) )  
				{  
					FxSize NumAnims = AnimGroup.GetNumAnims();  
					for( FxSize j = 0; j < NumAnims; ++j )
					{
						FxAnim* Anim = AnimGroup.GetAnimPtr(j);
						if( Anim )
						{
							Anim->SetSoundCueIndex(FxInvalidIndex);
							FxString SoundCuePath = Anim->GetSoundCuePath();
							if( SoundCuePath.Length() > 0 )
							{
								USoundCue* SoundCue = LoadObject<USoundCue>(NULL, ANSI_TO_TCHAR(SoundCuePath.GetData()), NULL, LOAD_NoWarn, NULL);
								if( SoundCue )
								{
									ReferencedSoundCues.AddItem(SoundCue);
									Anim->SetSoundCueIndex(ReferencedSoundCues.Num()-1);
									Anim->SetSoundCuePointer(SoundCue);
								}
								else
								{
									NumLoadErrors++;
									FString ExpectedPath(ANSI_TO_TCHAR(SoundCuePath.GetData()));
									debugf(NAME_Warning, TEXT("FaceFX: Found lost sound cue in FaceFXAsset %s for animation %s.%s.%s (expected path %s)"),
										*GetFullName(),
										ANSI_TO_TCHAR(Actor->GetNameAsCstr()), 
										ANSI_TO_TCHAR(AnimGroup.GetNameAsCstr()), 
										ANSI_TO_TCHAR(Anim->GetNameAsCstr()), 
										*ExpectedPath);
								}
							}
						}
					}
				}
			}

			if( ReferencedSoundCues.Num() > 0 )
			{
				// Update the RawFaceFXActorBytes (checking for cooking and byte ordering here is
				// probably a little overkill).
				FxArchive::FxArchiveByteOrder ByteOrder = FxArchive::ABO_LittleEndian;
				// If cooking, save the data in Big Endian format.
				if( GCookingTarget & UE3::PLATFORM_Console )
				{
#if __INTEL_BYTE_ORDER__
					ByteOrder = FxArchive::ABO_BigEndian;
#else
					ByteOrder = FxArchive::ABO_LittleEndian;
#endif
				}
				FxByte* ActorMemory = NULL;
				FxSize  NumActorMemoryBytes = 0;
				if( !FxSaveActorToMemory(*Actor, ActorMemory, NumActorMemoryBytes, ByteOrder) )
				{
					warnf(TEXT("FaceFX: Failed to save actor for %s"), *GetPathName());
				}
				RawFaceFXActorBytes.Empty();
				RawFaceFXActorBytes.Add(NumActorMemoryBytes);
				appMemcpy(RawFaceFXActorBytes.GetData(), ActorMemory, NumActorMemoryBytes);
				FxFree(ActorMemory, NumActorMemoryBytes);

				// Mark the package as dirty.
				MarkPackageDirty();
			}
#endif
		}
		else
		{
			// ReferencedSoundCues was valid so link up each animation.
			UBOOL bMadeCorrections = FALSE;
			for( FxSize i = 0; i < NumAnimGroups; ++i )
			{
				FxAnimGroup& AnimGroup = Actor->GetAnimGroup(i);
				if( !Actor->IsAnimGroupMounted(AnimGroup.GetName()) )  
				{
					FxSize NumAnims = AnimGroup.GetNumAnims();
					for( FxSize j = 0; j < NumAnims; ++j )
					{
						FxAnim* Anim = AnimGroup.GetAnimPtr(j);
						if( Anim )
						{
							FxSize SoundCueIndex = Anim->GetSoundCueIndex();
							const FxString& SoundCuePath = Anim->GetSoundCuePath();
							if( FxInvalidIndex != SoundCueIndex)
							{
								if( SoundCueIndex < static_cast<FxSize>(ReferencedSoundCues.Num()) )  
								{  
									USoundCue* SoundCue = ReferencedSoundCues(SoundCueIndex);
									Anim->SetSoundCuePointer(SoundCue);
#if !CONSOLE
									if( SoundCue && SoundCuePath.Length() > 0 )
									{
										FString ExpectedPath(ANSI_TO_TCHAR(SoundCuePath.GetData()));
										FString ActualPath = SoundCue->GetPathName();
										if( ExpectedPath != ActualPath )
										{
											bMadeCorrections = TRUE;
											Anim->SetSoundCuePath(FxString(TCHAR_TO_ANSI(*ActualPath)));
											debugf(NAME_Warning, TEXT("FaceFX: Corrected inconsistent sound cue linkage in FaceFXAsset %s for animation %s.%s.%s (expected path %s -> actual path %s)"),
												*GetFullName(),
												ANSI_TO_TCHAR(Actor->GetNameAsCstr()), 
												ANSI_TO_TCHAR(AnimGroup.GetNameAsCstr()), 
												ANSI_TO_TCHAR(Anim->GetNameAsCstr()), 
												*ExpectedPath, 
												*ActualPath);
										}
									}
									else if( !SoundCue && SoundCuePath.Length() > 0 )
									{
										NumLoadErrors++;
										FString ExpectedPath(ANSI_TO_TCHAR(SoundCuePath.GetData()));
										debugf(NAME_Warning, TEXT("FaceFX: Found lost sound cue in FaceFXAsset %s for animation %s.%s.%s (expected path %s)"),
											*GetFullName(),
											ANSI_TO_TCHAR(Actor->GetNameAsCstr()), 
											ANSI_TO_TCHAR(AnimGroup.GetNameAsCstr()), 
											ANSI_TO_TCHAR(Anim->GetNameAsCstr()), 
											*ExpectedPath);
									}
#endif
								}  
								else  
								{  
									Anim->SetSoundCueIndex(FxInvalidIndex);  
									Anim->SetSoundCuePointer(NULL);  
									GWarn->Logf( TEXT("Error finding SoundCue for FaceFX Anim: %s.%s.%s. Open and resave FaceFXAsset (%s)."), 
										ANSI_TO_TCHAR(Actor->GetNameAsCstr()), 
										ANSI_TO_TCHAR(AnimGroup.GetNameAsCstr()), 
										ANSI_TO_TCHAR(Anim->GetNameAsCstr()),
										*GetFullName());
								} 
							}
							else if(SoundCuePath.Length() > 0)
							{
								NumLoadErrors++;
								FString ExpectedPath(ANSI_TO_TCHAR(SoundCuePath.GetData()));
								debugf(NAME_Warning, TEXT("FaceFX: Found lost sound cue in FaceFXAsset %s for animation %s.%s.%s (expected path %s)"),
									*GetFullName(),
									ANSI_TO_TCHAR(Actor->GetNameAsCstr()), 
									ANSI_TO_TCHAR(AnimGroup.GetNameAsCstr()), 
									ANSI_TO_TCHAR(Anim->GetNameAsCstr()), 
									*ExpectedPath);
							}
						}
					}
				}
			}
#if !CONSOLE
			if( bMadeCorrections )
			{
				// Update the RawFaceFXActorBytes (checking for cooking and byte ordering here is
				// probably a little overkill).
				FxArchive::FxArchiveByteOrder ByteOrder = FxArchive::ABO_LittleEndian;
				// If cooking, save the data in Big Endian format.
				if( GCookingTarget & UE3::PLATFORM_Console )
				{
#if __INTEL_BYTE_ORDER__
					ByteOrder = FxArchive::ABO_BigEndian;
#else
					ByteOrder = FxArchive::ABO_LittleEndian;
#endif
				}
				FxByte* ActorMemory = NULL;
				FxSize  NumActorMemoryBytes = 0;
				if( !FxSaveActorToMemory(*Actor, ActorMemory, NumActorMemoryBytes, ByteOrder) )
				{
					warnf(TEXT("FaceFX: Failed to save actor for %s"), *GetPathName());
				}
				RawFaceFXActorBytes.Empty();
				RawFaceFXActorBytes.Add(NumActorMemoryBytes);
				appMemcpy(RawFaceFXActorBytes.GetData(), ActorMemory, NumActorMemoryBytes);
				FxFree(ActorMemory, NumActorMemoryBytes);

				// Mark the package as dirty.
				MarkPackageDirty();
			}
#endif
		}
	}
#endif
#endif // WITH_EDITORONLY_DATA
}

FString UFaceFXAsset::GetDesc()
{
	INT NumFaceGraphNodes = 0;
	INT NumRefBones = 0;
	INT NumAnimGroups = 0;
	INT NumAnims = 0;
	FString ActorName;
#if WITH_FACEFX_SDK
	FxActor* Actor = GetFxActor();
	if( Actor )
	{
		NumFaceGraphNodes = static_cast<INT>(Actor->GetCompiledFaceGraph().nodes.Length());
		NumRefBones = static_cast<INT>(Actor->GetMasterBoneList().GetNumRefBones());
		NumAnimGroups = static_cast<INT>(Actor->GetNumAnimGroups());
		INT NumTotalAnimGroups = NumAnimGroups;
		for( INT i = 0 ; i < NumTotalAnimGroups; ++i )
		{
			// Ignore mounted animation groups to prevent confusion.
			if( Actor->IsAnimGroupMounted(Actor->GetAnimGroup(i).GetName()) )
			{
				NumAnimGroups--;
			}
			else
			{
				NumAnims += Actor->GetAnimGroup(i).GetNumAnims();
			}
		}
		ActorName = ANSI_TO_TCHAR(Actor->GetNameAsCstr());
	}
#endif
	return FString::Printf(TEXT("%d FG Nodes, %d Ref. Bones, %d Anim Groups, %d Anims, FaceFX Actor Name: %s"), 
		NumFaceGraphNodes, NumRefBones, NumAnimGroups, NumAnims, *ActorName);
}

void UFaceFXAsset::PostLoad()
{
    Super::PostLoad();

	if( ( GIsEditor == TRUE ) && ( GIsCooking == FALSE ) && ( GIsUCC == FALSE ) )
	{
		FixupReferencedSoundCues();
	}
}

void UFaceFXAsset::FinishDestroy()
{
	// Clean up FaceFX stuff when the asset gets garbage collected.
#if UE3_RETAIL_OPEN_FACEFX
	delete static_cast<UE3::FaceFX::FActor*>(FaceFXActor);
	FaceFXActor = NULL;
#elif WITH_FACEFX_SDK
	// Clean up GFaceFXAnimSetToAssetMap of any refs to this Asset.
	// We don't need to explicitly unmount AnimSets here - we just update the map so we dont have pointer to bogus Assets.
	TArray<UFaceFXAnimSet*> OutAnimSets;
	GFaceFXAssetToAnimSetMap.MultiFind(this, OutAnimSets);
	for(INT i=0; i<OutAnimSets.Num(); i++)
	{
		UFaceFXAnimSet* AnimSet = OutAnimSets(i);
		check(AnimSet);

		check(GFaceFXAnimSetToAssetMap.FindPair(AnimSet, this));
		GFaceFXAnimSetToAssetMap.RemovePair(AnimSet, this);

		check(GFaceFXAssetToAnimSetMap.FindPair(this, AnimSet));
		GFaceFXAssetToAnimSetMap.RemovePair(this, AnimSet);
	}

	FxActor* Actor = GetFxActor();
	if( Actor )
	{
        FxActor::RemoveActor(Actor);
		FaceFXActor = NULL;
	}
#endif
	
	Super::FinishDestroy();
}

void UFaceFXAsset::Serialize(FArchive& Ar)
{
	Super::Serialize(Ar);

#if UE3_RETAIL_OPEN_FACEFX
	if (Ar.IsLoading())
	{
		MountedFaceFXAnimSets.Empty();
	}
	using namespace UE3::FaceFX;
	SerializeRetailFaceFX<FActor>(*this, Ar, RawFaceFXActorBytes, RawFaceFXSessionBytes, FaceFXActor, NumLoadErrors, ReadActor);
#else

#if WITH_FACEFX_SDK
	FxActor* Actor = GetFxActor();
#endif

    // FaceFX data is embedded as raw bytes straight into packages.
	if( Ar.IsSaving() )
	{
		RawFaceFXActorBytes.Empty();

#if WITH_FACEFX_SDK
        if( Actor )
		{
			FxArchive::FxArchiveByteOrder ByteOrder = FxArchive::ABO_LittleEndian;
			// If cooking, save the data in Big Endian format.
			if( GCookingTarget & UE3::PLATFORM_Console )
			{
#if __INTEL_BYTE_ORDER__
				ByteOrder = FxArchive::ABO_BigEndian;
#else
				ByteOrder = FxArchive::ABO_LittleEndian;
#endif
			}
			FxByte* ActorMemory = NULL;
			FxSize  NumActorMemoryBytes = 0;
			if( !FxSaveActorToMemory(*Actor, ActorMemory, NumActorMemoryBytes, ByteOrder) )
			{
				warnf(TEXT("FaceFX: Failed to save actor for %s"), *GetPathName());
			}
			RawFaceFXActorBytes.Add(NumActorMemoryBytes);
			appMemcpy(RawFaceFXActorBytes.GetData(), ActorMemory, NumActorMemoryBytes);
			FxFree(ActorMemory, NumActorMemoryBytes);
		}
#endif

		Ar << RawFaceFXActorBytes;
		Ar << RawFaceFXSessionBytes;
	}
	else if( Ar.IsLoading() )
	{
		MountedFaceFXAnimSets.Empty();
		RawFaceFXActorBytes.Empty();
		RawFaceFXSessionBytes.Empty();
	
		Ar << RawFaceFXActorBytes;
		Ar << RawFaceFXSessionBytes;

#if WITH_FACEFX_SDK
		if( Actor )
		{
			FxActor::RemoveActor(Actor);
		}
		Actor = new FxActor();
		FaceFXActor = Actor;

#if LOG_FACEFX_PERF
		DWORD StartSerialization = appCycles();
#endif
		if( !FxLoadActorFromMemory(*Actor, static_cast<FxByte*>(RawFaceFXActorBytes.GetData()), RawFaceFXActorBytes.Num()) )
		{
			warnf(TEXT("FaceFX: Failed to load actor for %s"), *GetPathName());
		}
#if LOG_FACEFX_PERF
		DWORD EndSerialization = appCycles();
#endif

		// this can be optional, but is probably a better idea than leaving "NewActor" named assets around
		if( Actor->GetName() == FxActor::NewActor ) // FxActor::NewActor is a static so you don't need to hardcode "NewActor" strings
		{
			// issue warning here, noting the name change and need to resave package

			FxName ActorName(TCHAR_TO_ANSI(*GetName()));
			Actor->SetName(ActorName);

			// mark package dirty for resave 
		}

		Actor->SetShouldClientRelink(FxTrue);

		// will return FxFalse if actor couldn't be added, meaning there was a duplicate
		if( !FxActor::AddActor(Actor) )
		{
			FaceFXActor = NULL;
			// issue duplicate actor warning here, just like in the code
			warnf(TEXT("FaceFX: Failed to add actor for %s."), *GetPathName());
			// free the memory allocated during load and make sure the actor is set to null
			delete Actor;
			Actor = NULL;
		}

#endif
#if LOG_FACEFX_PERF
		FxSize NumBytes = RawFaceFXActorBytes.Num();
#endif

		// Flush raw bytes that are only needed in the editor and ucc.
		if( !GIsEditor && !GIsUCC )
		{
			RawFaceFXActorBytes.Empty();
			RawFaceFXSessionBytes.Empty();
		}

#if LOG_FACEFX_PERF
		debugf(TEXT("DevFaceFX_Perf: Loading asset %s : (Total Bytes: %d) Serialization: %f ms"), 
			*GetPathName(),
			NumBytes,
			(EndSerialization-StartSerialization)*GSecondsPerCycle*1000.0f);
#endif
	}
	else if( Ar.IsCountingMemory() )
	{
		//TODO: Implement without actually going through the save code
		//Ar << FaceFXActor;
		//Ar << RawFaceFXActorBytes;
		//Ar << RawFaceFXSessionBytes;
	}
#endif
}

/**
 * Used by various commandlets to purge editor only and platform-specific data from various objects
 * 
 * @param PlatformsToKeep Platforms for which to keep platform-specific data
 * @param bStripLargeEditorData If TRUE, data used in the editor, but large enough to bloat download sizes, will be removed
 */
void UFaceFXAsset::StripData(UE3::EPlatformType PlatformsToKeep, UBOOL bStripLargeEditorData)
{
	Super::StripData(PlatformsToKeep, bStripLargeEditorData); 

#if WITH_EDITORONLY_DATA
	// if we aren't keeping any non-stripped platforms, we can toss the data
	if (!(PlatformsToKeep & ~UE3::PLATFORM_Stripped))
	{
//		RawFaceFXActorBytes.Empty();
		RawFaceFXSessionBytes.Empty();
	}
#endif // WITH_EDITORONLY_DATA
}

/** 
 *	Get list of FaceFX animations in this Asset. Names are in the form GroupName.AnimName.
 *	@param bExcludeMountedGroups	If true, do not show animations that are in separate FaceFXAnimSets currently mounted to the Asset.
 */
void UFaceFXAsset::GetSequenceNames(UBOOL bExcludeMountedGroups, TArray<FString>& OutNames)
{
#if UE3_RETAIL_OPEN_FACEFX
	using namespace UE3::FaceFX;
	const auto AddNames = [&](const UE3::FaceFX::FAnimGroup& Group)
	{
		for (const FAnim& Anim : Group.Anims)
		{
			OutNames.AddItem(FString::Printf(TEXT("%s.%s"), ANSI_TO_TCHAR(Group.Name.c_str()), ANSI_TO_TCHAR(Anim.Name.c_str())));
		}
	};
	if (const FActor* Actor = GetRetailActor(*this))
	{
		AddNames(Actor->Group);
	}
	if (!bExcludeMountedGroups)
	{
		for (INT Index = 0; Index < MountedFaceFXAnimSets.Num(); ++Index)
		{
			if (const FAnimSet* AnimSet = GetRetailAnimSet(*MountedFaceFXAnimSets(Index)))
			{
				AddNames(AnimSet->Group);
			}
		}
	}
#elif WITH_FACEFX_SDK
	FxActor* fActor = GetFxActor();
	check(fActor);

	// Iterate over all groups mounted in this FxActor.
	INT NumGroups = fActor->GetNumAnimGroups();
	for(INT i=0; i<NumGroups; ++i)
	{
		const FxAnimGroup& fGroup = fActor->GetAnimGroup(i);
		const FxChar* fGroupName = fGroup.GetNameAsCstr();

		if( !bExcludeMountedGroups || !fActor->IsAnimGroupMounted(fGroupName) )
		{
			INT NumAnims = static_cast<INT>(fGroup.GetNumAnims());
			for(INT j=0; j<NumAnims; ++j)
			{
				const FxAnim& fAnim = fGroup.GetAnim(j);
				const FxChar* fAnimName = fAnim.GetNameAsCstr();

				FString SeqFullName = FString::Printf( TEXT("%s.%s"), ANSI_TO_TCHAR(fGroupName), ANSI_TO_TCHAR(fAnimName) );
				OutNames.AddItem(SeqFullName);
			}
		}
	}
#endif
}

/**
 * Returns the size of the object/ resource for display to artists/ LDs in the Editor.
 *
 * @return size of resource as to be displayed to artists/ LDs in the Editor.
 */
INT UFaceFXAsset::GetResourceSize()
{
#if WITH_FACEFX_SDK
	UINT ResourceSize = 0;
	if ( !GExclusiveResourceSizeMode )
	{
		FArchiveCountMem CountBytesSize( this );
		CountBytesSize << RawFaceFXActorBytes;
#if WITH_EDITORONLY_DATA || UE3_RETAIL_NATIVE_LOOKUP
		CountBytesSize << ReferencedSoundCues;
#endif // WITH_EDITORONLY_DATA
		ResourceSize += CountBytesSize.GetNum();
	}

	if (!GIsEditor && FaceFXActor)
	{
		//@todo: FaceFX crashes if this code is used in debug builds
#if !_DEBUG
		// This is an approximation of RawFaceFXActorBytes that works outside the editor
		FxArchive directoryCreater(FxArchiveStoreNull::Create(), FxArchive::AM_CreateDirectory);
		directoryCreater.Open();
		directoryCreater << *(FxActor*)FaceFXActor;
		FxArchiveStoreNull* pStore = FxArchiveStoreNull::Create();
		FxArchive actorArchive(pStore, FxArchive::AM_ApproximateMemoryUsage);
		actorArchive.Open();
		if( actorArchive.IsValid() )
		{
			actorArchive.SetInternalDataState(directoryCreater.GetInternalData());
			actorArchive << *(FxActor*)FaceFXActor;
			ResourceSize += pStore->GetSize();
		}
#endif
		// Each asset makes a copy of any mounted animsets, so we need to include those sizes
		TArray<UFaceFXAnimSet*> OutAnimSets;
		GFaceFXAssetToAnimSetMap.MultiFind(this, OutAnimSets);
		for(INT i=0; i<OutAnimSets.Num(); i++)
		{
			UFaceFXAnimSet* AnimSet = OutAnimSets(i);
			if (AnimSet)
			{			
				ResourceSize += AnimSet->GetResourceSize();
			}
		}
	}
	return ResourceSize;
#else
	return 0;
#endif
}

