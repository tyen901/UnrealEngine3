// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

#include "EnginePrivate.h"
#include "EngineAnimClasses.h"
#include "EngineAudioDeviceClassesProfile.h"

IMPLEMENT_CLASS(UAnimNotify);
IMPLEMENT_CLASS(UAnimNotify_Footstep);
IMPLEMENT_CLASS(UAnimNotify_Script);
IMPLEMENT_CLASS(UAnimNotify_Scripted);
IMPLEMENT_CLASS(UAnimNotify_Sound);

namespace
{
constexpr FLOAT AnimNotifySubtitlePriority = 10000.f;
}

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
static_assert(sizeof(UAnimNotify) == 0x3c);
static_assert(sizeof(UAnimNotify_Scripted) == 0x3c);
static_assert(sizeof(AnimNotify_Scripted_eventNotify_Parms) == 8);
static_assert(offsetof(AnimNotify_Scripted_eventNotify_Parms, AnimSeqInstigator) == 4);
static_assert(sizeof(UAnimNotify_Footstep) == 0x40);
static_assert(offsetof(UAnimNotify_Footstep, FootDown) == 0x3c);
static_assert(sizeof(UAnimNotify_Script) == 0x44);
static_assert(offsetof(UAnimNotify_Script, NotifyName) == 0x3c);
static_assert(sizeof(UAnimNotify_Sound) == 0x4c);
static_assert(offsetof(UAnimNotify_Sound, SoundCue) == 0x3c);
static_assert(offsetof(UAnimNotify_Sound, BoneName) == 0x44);

void UAnimNotify_Scripted::Notify(UAnimNodeSequence* NodeSeq)
{
	AActor* Owner = NodeSeq->SkelComponent->GetOwner();
	if (Owner && GWorld->HasBegunPlay())
	{
		eventNotify(Owner, NodeSeq);
	}
}

void UAnimNotify_Footstep::Notify(UAnimNodeSequence* NodeSeq)
{
	AActor* Owner = NodeSeq && NodeSeq->SkelComponent ? NodeSeq->SkelComponent->GetOwner() : NULL;
	if (!Owner)
	{
		GWorld->HasBegunPlay();
		return;
	}

	if (Owner->GetAPawn())
	{
		Owner->GetAPawn()->eventPlayFootStepSound(FootDown);
	}
}

void UAnimNotify_Script::Notify(UAnimNodeSequence* NodeSeq)
{
	AActor* Owner = NodeSeq->SkelComponent->GetOwner();
	if (!Owner || NotifyName == NAME_None || !GWorld->HasBegunPlay())
	{
		return;
	}

	UFunction* Function = Owner->FindFunction(NotifyName);
	if (!Function)
	{
		return;
	}

	if (Function->FunctionFlags & FUNC_Delegate)
	{
		const FString DelegateName = FString::Printf(TEXT("__%s__Delegate"), *NotifyName.ToString());
		const UDelegateProperty* Property = FindField<UDelegateProperty>(Owner->GetClass(), *DelegateName);
		const FScriptDelegate* Delegate = reinterpret_cast<const FScriptDelegate*>(
			reinterpret_cast<const BYTE*>(Owner) + Property->Offset);
		Owner->ProcessDelegate(NotifyName, Delegate, NULL);
	}
	else
	{
		Owner->ProcessEvent(Function, NULL);
	}
}

void UAnimNotify_Sound::Notify(UAnimNodeSequence* NodeSeq)
{
	USkeletalMeshComponent* SkelComp = NodeSeq->SkelComponent;
	AActor* Owner = SkelComp->GetOwner();
	UAudioComponent* Audio = UAudioDevice::CreateComponent(SoundCue, SkelComp->GetScene(), Owner, FALSE);
	if (!Audio)
	{
		return;
	}

	if (BoneName != NAME_None)
	{
		Audio->bUseOwnerLocation = FALSE;
		Audio->Location = SkelComp->GetBoneLocation(BoneName);
	}
	else if (!bFollowActor || !Owner)
	{
		Audio->bUseOwnerLocation = FALSE;
		Audio->Location = SkelComp->LocalToWorld.GetOrigin();
	}

	Audio->bAllowSpatialization &= GIsGame;
	Audio->SubtitlePriority = AnimNotifySubtitlePriority;
	Audio->bIsUISound = !GIsGame;
	Audio->bAutoDestroy = TRUE;
	Audio->Play();
}
#else
void UAnimNotify_Sound::Notify( UAnimNodeSequence* NodeSeq )
{
	USkeletalMeshComponent* SkelComp = NodeSeq->SkelComponent;
	check( SkelComp );

	AActor* Owner = SkelComp->GetOwner();
	const UBOOL bIsOwnerHidden = Owner != NULL && Owner->bHidden;

	if( !bIgnoreIfActorHidden || !bIsOwnerHidden )
	{
		if( ( PercentToPlay >= 1.0f ) || ( appFrand() < PercentToPlay ) )
		{
			UAudioComponent* AudioComponent = UAudioDevice::CreateComponent( SoundCue, SkelComp->GetScene(), Owner, 0 );
			if( AudioComponent )
			{
				if( BoneName != NAME_None )
				{
					AudioComponent->bUseOwnerLocation	= 0;
					AudioComponent->Location			= SkelComp->GetBoneLocation( BoneName );
				}
				else if( !(bFollowActor && Owner) )
				{
					AudioComponent->bUseOwnerLocation	= 0;
					AudioComponent->Location			= SkelComp->LocalToWorld.GetOrigin();
				}

				AudioComponent->VolumeMultiplier		= VolumeMultiplier;
				AudioComponent->PitchMultiplier			= PitchMultiplier;
				AudioComponent->bAllowSpatialization	&= GIsGame;
				AudioComponent->bIsUISound				= !GIsGame;
				AudioComponent->bAutoDestroy			= 1;
				AudioComponent->SubtitlePriority		= AnimNotifySubtitlePriority;
				AudioComponent->Play();
			}
		}
	}
}

struct FAnimNotifierHandler_Parms
{
	FLOAT	CurrentTime;
	FLOAT	TotalDuration;
	FAnimNotifierHandler_Parms(EEventParm)
	{
	}
};

void FindAndCallFunctionOnActor(AActor *Owner, FName NotifyName, FLOAT CurrentTime=0.f, FLOAT TotalDuration=0.f)
{
	if( Owner && NotifyName != NAME_None )
	{
		if( !GWorld->HasBegunPlay() )
		{
			//shhhhh... debugf( NAME_Log, TEXT("Editor: skipping AnimNotify_Script %s"), *NotifyName.ToString() );
		}
		else
		{
			//warnf( TEXT("UAnimNotify_Script: %s %s %s"), *NodeSeq->SkelComponent->GetDetailedInfo(), *NotifyName.ToString(), *Owner->GetName() );
			UFunction* Function = Owner->FindFunction( NotifyName );
			if( Function )
			{
				if( Function->FunctionFlags & FUNC_Delegate )
				{
					UDelegateProperty* DelegateProperty = FindField<UDelegateProperty>( Owner->GetClass(), *FString::Printf(TEXT("__%s__Delegate"),*NotifyName.ToString()) );
					FScriptDelegate* ScriptDelegate = (FScriptDelegate*)((BYTE*)Owner + DelegateProperty->Offset);
                    Owner->ProcessDelegate( NotifyName, ScriptDelegate, NULL );
				}
				else
				{
					// if parameter is none, add event
					if ( Function->NumParms == 0 )
					{
						Owner->ProcessEvent( Function, NULL );
					}
					// if parameter exists and are floats, send parameter
					else if ( Function->NumParms == 2 &&  // num parameter is 1
						Cast<UFloatProperty>(Function->PropertyLink) != NULL &&  // make sure that's animnotifi)
						Cast<UFloatProperty>(Function->PropertyLink->PropertyLinkNext) != NULL)
					{
						FAnimNotifierHandler_Parms Parms(EC_EventParm);
						Parms.CurrentTime = CurrentTime;
						Parms.TotalDuration = TotalDuration;
						Owner->ProcessEvent( Function, &Parms );
					}
					else
					{
						// Actor has event, but with different parameters. Print warning
						debugf(NAME_Warning, TEXT("Actor %s has a anim notifier named %s, but the parameter number does not match or not of the correct type (should have one or zero and if one, it should be AnimNotify_Script)"), *Owner->GetName(), *NotifyName.ToString());
					}
				}
			}
			else
			{
				debugf(NAME_Warning,TEXT("Failed to find notify %s on %s (%s)"),*NotifyName.ToString(),*Owner->GetName(),*Owner->GetDetailedInfo());
			}
		}
	}
}

void UAnimNotify_Script::Notify( UAnimNodeSequence* NodeSeq )
{
	FindAndCallFunctionOnActor(NodeSeq->SkelComponent->GetOwner(),NotifyName);
	//debugf(TEXT("%.4f %s begin"),GWorld->GetTimeSeconds(),*NotifyName.ToString());
}

void UAnimNotify_Script::NotifyTick( UAnimNodeSequence* NodeSeq, FLOAT AnimCurrentTime, FLOAT AnimTimeStep, FLOAT InTotalDuration )
{
	FindAndCallFunctionOnActor(NodeSeq->SkelComponent->GetOwner(),NotifyTickName, AnimCurrentTime, InTotalDuration);
	//debugf(TEXT("%.4f %s %.3f"),GWorld->GetTimeSeconds(),*NotifyTickName.ToString(),AnimTimeStep);
}

void UAnimNotify_Script::NotifyEnd( UAnimNodeSequence* NodeSeq, FLOAT AnimCurrentTime )
{
	FindAndCallFunctionOnActor(NodeSeq->SkelComponent->GetOwner(),NotifyEndName);
	//debugf(TEXT("%.4f %s end"),GWorld->GetTimeSeconds(),*NotifyEndName.ToString());
}

void UAnimNotify_Scripted::Notify( UAnimNodeSequence* NodeSeq )
{
	AActor* Owner = NodeSeq->SkelComponent->GetOwner();
	if( Owner )
	{
		if( !GWorld->HasBegunPlay() )
		{
			debugf( NAME_Log, TEXT("Editor: skipping AnimNotify_Scripted %s"), *GetName() );
		}
		else
		{
			eventNotify( Owner, NodeSeq );
		}
	}
}

void UAnimNotify_Scripted::NotifyEnd( class UAnimNodeSequence* NodeSeq, FLOAT AnimCurrentTime )
{
	AActor* Owner = NodeSeq->SkelComponent->GetOwner();
	if( Owner )
	{
		if( !GWorld->HasBegunPlay() )
		{
			debugf( NAME_Log, TEXT("Editor: skipping AnimNotify_Scripted %s"), *GetName() );
		}
		else
		{
			eventNotifyEnd( Owner, NodeSeq );
		}
	}
}

void UAnimNotify_Footstep::Notify( UAnimNodeSequence* NodeSeq )
{
	AActor* Owner = (NodeSeq && NodeSeq->SkelComponent) ? NodeSeq->SkelComponent->GetOwner() : NULL;

	if( !Owner )
	{
		// This should not be the case in the game, so generate a warning.
		if( GWorld->HasBegunPlay() )
		{
			debugf(TEXT("FOOTSTEP no owner"));
		}
	}
	else
	{
		//debugf(TEXT("FOOTSTEP for %s"),*Owner->GetName());

		// Act on footstep...  FootDown signifies which paw hits earth 0=left, 1=right, 2=left-hindleg etc.
		if( Owner->GetAPawn() )
		{
			Owner->GetAPawn()->eventPlayFootStepSound(FootDown);
		}
	}
}
#endif
