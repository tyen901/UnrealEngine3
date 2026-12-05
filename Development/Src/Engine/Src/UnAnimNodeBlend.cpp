#include "EnginePrivate.h"
#include "EngineAnimClasses.h"
#include "UnAnimTree.h"

IMPLEMENT_CLASS(UAnimNodeBlend);
IMPLEMENT_CLASS(UAnimNodeCrossfader);
IMPLEMENT_CLASS(UAnimNodePlayCustomAnim);

void UAnimNode::OnPaste()
{
	NodeTotalWeight = 0.f;

#if !UE3_RETAIL_NATIVE_LOOKUP
	Super::OnPaste();
#endif
}

/** A child connector has been added */
void UAnimNodeBlendBase::OnAddChild(INT ChildNum)
{
	// Make sure name matches position in array.
	RenameChildConnectors();
}

/** A child connector has been removed */
void UAnimNodeBlendBase::OnRemoveChild(INT ChildNum)
{
	// Make sure name matches position in array.
	RenameChildConnectors();
}

void UAnimNodeBlendBase::OnPaste()
{
	for (INT j=0; j<Children.Num(); ++j)
	{
		if (Children(j).Anim)
		{
			Children(j).Anim = FindObject<UAnimNode>(GetOuter(), *Children(j).Anim->GetName());
		}
	}

	Super::OnPaste();
}

///////////////////////////////////////
//////////// UAnimNodeBlend ///////////
///////////////////////////////////////

/** @see UAnimNode::TickAnim */
void UAnimNodeBlend::TickAnim(FLOAT DeltaSeconds)
{
	if( BlendTimeToGo > 0.f )
	{
		if( BlendTimeToGo > DeltaSeconds )
		{
			// Amount we want to change Child2Weight by.
			FLOAT const BlendDelta = Child2WeightTarget - Child2Weight;

			Child2Weight	+= (BlendDelta / BlendTimeToGo) * DeltaSeconds;
			BlendTimeToGo	-= DeltaSeconds;
		}
		else
		{
			Child2Weight	= Child2WeightTarget;
			BlendTimeToGo	= 0.f;
		}

		// debugf(TEXT("Blender: %s (%x) Child2Weight: %f BlendTimeToGo: %f"), *GetPathName(), (INT)this, Child2BoneWeights.ChannelWeight, BlendTimeToGo);
	}

	Children(0).Weight = 1.f - Child2Weight;
	Children(1).Weight = Child2Weight;

	// Call Super::TickAnim last, to set proper weights on children.
	Super::TickAnim(DeltaSeconds);
}


/**
 * Set desired balance of this blend.
 *
 * @param BlendTarget Target amount of weight to put on Children(1) (second child). Between 0.0 and 1.0. 1.0 means take all animation from second child.
 * @param BlendTime How long to take to get to BlendTarget.
 */
void UAnimNodeBlend::SetBlendTarget(FLOAT BlendTarget, FLOAT BlendTime)
{
	Child2WeightTarget = Clamp<FLOAT>(BlendTarget, 0.f, 1.f);

#if !UE3_RETAIL_NATIVE_LOOKUP
	if( bSkipBlendWhenNotRendered && !SkelComponent->bRecentlyRendered && !GIsEditor )
	{
		BlendTime = 0.f;
	}
#endif

	// If we want this weight NOW - update weights straight away (don't wait for TickAnim).
	if( BlendTime <= 0.0f )
	{
		Child2Weight		= Child2WeightTarget;
		Children(0).Weight	= 1.f - Child2Weight;
		Children(1).Weight	= Child2Weight;
	}

	BlendTimeToGo = BlendTime;
}


///////////////////////////////////////
///////////// AnimNodeCrossfader //////
///////////////////////////////////////

/** @see UAnimNode::InitAnim */
void UAnimNodeCrossfader::InitAnim( USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* Parent )
{
	START_INITANIM_TIMER
	{
		EXCLUDE_PARENT_TIME
		Super::InitAnim( meshComp, Parent );
	}

	UAnimNodeSequence	*ActiveChild = GetActiveChild();
	if( ActiveChild && ActiveChild->AnimSeqName == NAME_None )
	{
		SetAnim( DefaultAnimSeqName );
	}
}

/** @see UAnimNode::TickAnim */
void UAnimNodeCrossfader::TickAnim(FLOAT DeltaSeconds)
{
	if( !bDontBlendOutOneShot && PendingBlendOutTimeOneShot > 0.f )
	{
		UAnimNodeSequence	*ActiveChild = GetActiveChild();

		if( ActiveChild && ActiveChild->AnimSeq )
		{
			FLOAT	fCountDown = ActiveChild->AnimSeq->SequenceLength - ActiveChild->CurrentTime;

			// if playing a one shot anim, and it's time to blend back to previous animation, do so.
			if( fCountDown <= PendingBlendOutTimeOneShot )
			{
				SetBlendTarget( 1.f - Child2WeightTarget, PendingBlendOutTimeOneShot );
				PendingBlendOutTimeOneShot = 0.f;
			}
		}
	}

	// Call Super::TickAnim last to set proper children weights.
	Super::TickAnim(DeltaSeconds);
}

/** @see AnimCrossfader::GetAnimName */
FName UAnimNodeCrossfader::GetAnimName()
{
	UAnimNodeSequence	*ActiveChild = GetActiveChild();
	if( ActiveChild )
	{
		return ActiveChild->AnimSeqName;
	}
	else
	{
		return NAME_None;
	}
}

/**
 * Get active AnimNodeSequence child. To access animation properties and control functions.
 *
 * @return	AnimNodeSequence currently playing.
 */
UAnimNodeSequence *UAnimNodeCrossfader::GetActiveChild()
{
	// requirements for the crossfader. Just exit if not met, do not crash.
	if( Children.Num() != 2 ||	// needs 2 childs
		!Children(0).Anim ||	// properly connected
		!Children(1).Anim )
	{
		return NULL;
	}

	return Cast<UAnimNodeSequence>(Child2WeightTarget < 0.5f ? Children(0).Anim : Children(1).Anim);
}

/** @see AnimNodeCrossFader::PlayOneShotAnim */
void UAnimNodeCrossfader::execPlayOneShotAnim( FFrame& Stack, RESULT_DECL )
{
	P_GET_NAME(AnimSeqName);
	P_GET_FLOAT_OPTX(BlendInTime,0.f);
	P_GET_FLOAT_OPTX(BlendOutTime,0.f);
	P_GET_UBOOL_OPTX(bDontBlendOut,false);
	P_GET_FLOAT_OPTX(Rate,1.f);
	P_FINISH;

	// requirements for the crossfader. Just exit if not met, do not crash.
	if( Children.Num() != 2 ||	// needs 2 childs
		!Children(0).Anim ||	// properly connected
		!Children(1).Anim ||
		SkelComponent == NULL )
	{
		return;
	}

	// Make sure AnimSeqName exists
	if( SkelComponent->FindAnimSequence( AnimSeqName ) == NULL )
	{
#if !UE3_RETAIL_NATIVE_LOOKUP
		debugf( NAME_Warning,TEXT("%s - Failed to find animsequence '%s' on SkeletalMeshComponent: '%s' whose owner is: '%s' and is of type %s" ),
			*GetName(),
			*AnimSeqName.ToString(),
			*SkelComponent->GetName(),
			*SkelComponent->GetOwner()->GetName(),
			*SkelComponent->TemplateName.ToString()
			);
#endif
		return;
	}

	UAnimNodeSequence*	Child = Cast<UAnimNodeSequence>(Child2WeightTarget < 0.5f ? Children(1).Anim : Children(0).Anim);

	if( Child )
	{
		FLOAT	BlendTarget			= Child2WeightTarget < 0.5f ? 1.f : 0.f;

		bDontBlendOutOneShot		= bDontBlendOut;
		PendingBlendOutTimeOneShot	= BlendOutTime;

		Child->SetAnim(AnimSeqName);
		Child->PlayAnim(false, Rate);
		SetBlendTarget( BlendTarget, BlendInTime );
	}
}

/** @see AnimNodeCrossFader::BlendToLoopingAnim */
void UAnimNodeCrossfader::execBlendToLoopingAnim( FFrame& Stack, RESULT_DECL )
{
	P_GET_NAME(AnimSeqName);
	P_GET_FLOAT_OPTX(BlendInTime,0.f);
	P_GET_FLOAT_OPTX(Rate,1.f);
	P_FINISH;

	// requirements for the crossfader. Just exit if not met, do not crash.
	if( Children.Num() != 2 ||	// needs 2 childs
		!Children(0).Anim ||	// properly connected
		!Children(1).Anim ||
		SkelComponent == NULL )
	{
		return;
	}

	// Make sure AnimSeqName exists
	if( SkelComponent->FindAnimSequence( AnimSeqName ) == NULL )
	{
#if !UE3_RETAIL_NATIVE_LOOKUP
		debugf( NAME_Warning,TEXT("%s - Failed to find animsequence '%s' on SkeletalMeshComponent: '%s' whose owner is: '%s' and is of type %s" ),
			*GetName(),
			*AnimSeqName.ToString(),
			*SkelComponent->GetName(),
			*SkelComponent->GetOwner()->GetName(),
			*SkelComponent->TemplateName.ToString()
			);
#endif
		return;
	}

	UAnimNodeSequence*	Child = Cast<UAnimNodeSequence>(Child2WeightTarget < 0.5f ? Children(1).Anim : Children(0).Anim);

	if( Child )
	{
		FLOAT	BlendTarget			= Child2WeightTarget < 0.5f ? 1.f : 0.f;

		// One shot variables..
		bDontBlendOutOneShot		= true;
		PendingBlendOutTimeOneShot	= 0.f;

		Child->SetAnim(AnimSeqName);
		Child->PlayAnim(true, Rate);
		SetBlendTarget( BlendTarget, BlendInTime );
	}
}


/************************************************************************************
 * UAnimNodePlayCustomAnim
 ***********************************************************************************/

/**
 * Main tick
 */
void UAnimNodePlayCustomAnim::TickAnim(FLOAT DeltaSeconds)
{
	// check for custom animation timing, to blend out before it is over.
	if( bIsPlayingCustomAnim && CustomPendingBlendOutTime >= 0.f )
	{
		UAnimNodeSequence *ActiveChild = Cast<UAnimNodeSequence>(Children(1).Anim);
		if( ActiveChild && ActiveChild->AnimSeq )
		{
			const FLOAT TimeLeft = ActiveChild->AnimSeq->SequenceLength - ActiveChild->CurrentTime;

			// if it's time to blend back to previous animation, do so.
			if( TimeLeft <= CustomPendingBlendOutTime )
			{
				bIsPlayingCustomAnim = FALSE;
			}
		}
	}

	const FLOAT DesiredChild2Weight = bIsPlayingCustomAnim ? 1.f : 0.f;

	// Child needs to be updated
	if( DesiredChild2Weight != Child2WeightTarget )
	{
		FLOAT BlendInTime = 0.f;

		// if blending out from Custom animation node, use CustomPendingBlendOutTime
		if( Child2WeightTarget == 1.f && CustomPendingBlendOutTime >= 0 )
		{
			BlendInTime					= CustomPendingBlendOutTime;
			CustomPendingBlendOutTime	= -1;
		}
		SetBlendTarget(DesiredChild2Weight, BlendInTime);
	}

	// Call Super::TickAnim last to set proper children weights.
	Super::TickAnim(DeltaSeconds);
}


/**
 * Play a custom animation.
 * Supports many features, including blending in and out. *
 * @param	AnimName		Name of animation to play.
 * @param	Rate			Rate the animation should be played at.
 * @param	BlendInTime		Blend duration to play anim.
 * @param	BlendOutTime	Time before animation ends (in seconds) to blend out.
 *							-1.f means no blend out.
 *							0.f = instant switch, no blend.
 *							otherwise it's starting to blend out at AnimDuration - BlendOutTime seconds.
 * @param	bLooping		Should the anim loop? (and play forever until told to stop)
 * @param	bOverride		play same animation over again only if bOverride is set to true.
 */
FLOAT UAnimNodePlayCustomAnim::PlayCustomAnim(FName AnimName, FLOAT Rate, FLOAT BlendInTime, FLOAT BlendOutTime, UBOOL bLooping, UBOOL bOverride)
{
	// Pre requisites
#if UE3_RETAIL_NATIVE_LOOKUP
	if (AnimName == NAME_None || Rate == 0.f)
#else
	if( AnimName == NAME_None || Rate <= 0.f )
#endif
	{
		return 0.f;
	}

	UAnimNodeSequence* Child = Cast<UAnimNodeSequence>(Children(1).Anim);
	if( Child )
	{
		SetBlendTarget(1.f, BlendInTime);
		bIsPlayingCustomAnim = TRUE;

		// when looping an animation, blend out time is not supported
		CustomPendingBlendOutTime = bLooping ? -1.f : BlendOutTime;

		// if already playing the same anim, replay it again only if bOverride is set to true.
		if( Child->AnimSeqName == AnimName && Child->bPlaying && !bOverride && Child->bLooping == bLooping )
		{
			return 0.f;
		}

		if( Child->AnimSeqName != AnimName )
		{
			Child->SetAnim(AnimName);
		}
#if UE3_RETAIL_NATIVE_LOOKUP
		Child->PlayAnim(bLooping, Rate, Rate < 0.f ? Child->AnimSeq->SequenceLength : 0.f);
#else
		Child->PlayAnim(bLooping, Rate, 0.f);
#endif
		return Child->GetAnimPlaybackLength();
	}
	return 0.f;
}


/**
 * Play a custom animation.
 * Auto adjusts the animation's rate to match a given duration in seconds.
 * Supports many features, including blending in and out.
 *
 * @param	AnimName		Name of animation to play.
 * @param	Duration		duration in seconds the animation should be played.
 * @param	BlendInTime		Blend duration to play anim.
 * @param	BlendOutTime	Time before animation ends (in seconds) to blend out.
 *							-1.f means no blend out.
 *							0.f = instant switch, no blend.
 *							otherwise it's starting to blend out at AnimDuration - BlendOutTime seconds.
 * @param	bLooping		Should the anim loop? (and play forever until told to stop)
 * @param	bOverride		play same animation over again only if bOverride is set to true.
 */
void UAnimNodePlayCustomAnim::PlayCustomAnimByDuration(FName AnimName, FLOAT Duration, FLOAT BlendInTime, FLOAT BlendOutTime, UBOOL bLooping, UBOOL bOverride)
{
	// Pre requisites
	if( AnimName == NAME_None || Duration <= 0.f )
	{
		return;
	}

	UAnimSequence* AnimSeq = SkelComponent->FindAnimSequence(AnimName);
	if( AnimSeq )
	{
#if UE3_RETAIL_NATIVE_LOOKUP
		const FLOAT NewRate = AnimSeq->SequenceLength / Duration;
#else
		const FLOAT NewRate = AnimSeq->SequenceLength / (Duration * AnimSeq->RateScale);
#endif
		PlayCustomAnim(AnimName, NewRate, BlendInTime, BlendOutTime, bLooping, bOverride);
	}
	else
	{
		debugf(TEXT("UWarAnim_PlayCustomAnim::PlayAnim - AnimSequence for %s not found"), *AnimName.ToString());
	}
}


/**
 * Stop playing a custom animation.
 * Used for blending out of a looping custom animation.
 */
void UAnimNodePlayCustomAnim::StopCustomAnim(FLOAT BlendOutTime)
{
	if( bIsPlayingCustomAnim )
	{
		bIsPlayingCustomAnim		= FALSE;
		CustomPendingBlendOutTime	= BlendOutTime;
	}
}

#if UE3_RETAIL_NATIVE_LOOKUP
#include "UnCoreNative.h"

static_assert(sizeof(UAnimNodeBlend) == 0xd8);
static_assert(sizeof(UAnimNodeCrossfader) == 0xe8);
static_assert(sizeof(UAnimNodePlayCustomAnim) == 0xe0);
static_assert(offsetof(UAnimNodeBlend, Child2Weight) == 0xcc);
static_assert(offsetof(UAnimNodeCrossfader, PendingBlendOutTimeOneShot) == 0xe4);
static_assert(offsetof(UAnimNodePlayCustomAnim, CustomPendingBlendOutTime) == 0xdc);

namespace
{
struct FBlendBinding
{
    const TCHAR* Name;
    Native Function;
};

template <unsigned Count>
const Native* FindBlendBinding(const TCHAR* Name, const FBlendBinding (&Bindings)[Count])
{
    for (const FBlendBinding& Binding : Bindings)
    {
        if (appStrcmp(Name, Binding.Name) == 0)
        {
            return &Binding.Function;
        }
    }
    return NULL;
}

const Native* FindAnimNodeBlendNative(const TCHAR* Name)
{
    static const FBlendBinding Bindings[] = {
        { TEXT("intUAnimNodeBlendexecSetBlendTarget"), static_cast<Native>(&UAnimNodeBlend::execSetBlendTarget) },
    };
    return FindBlendBinding(Name, Bindings);
}

const Native* FindAnimNodeCrossfaderNative(const TCHAR* Name)
{
    static const FBlendBinding Bindings[] = {
        { TEXT("intUAnimNodeCrossfaderexecGetActiveChild"), static_cast<Native>(&UAnimNodeCrossfader::execGetActiveChild) },
        { TEXT("intUAnimNodeCrossfaderexecGetAnimName"), static_cast<Native>(&UAnimNodeCrossfader::execGetAnimName) },
        { TEXT("intUAnimNodeCrossfaderexecBlendToLoopingAnim"), static_cast<Native>(&UAnimNodeCrossfader::execBlendToLoopingAnim) },
        { TEXT("intUAnimNodeCrossfaderexecPlayOneShotAnim"), static_cast<Native>(&UAnimNodeCrossfader::execPlayOneShotAnim) },
    };
    return FindBlendBinding(Name, Bindings);
}

const Native* FindAnimNodePlayCustomAnimNative(const TCHAR* Name)
{
    static const FBlendBinding Bindings[] = {
        { TEXT("intUAnimNodePlayCustomAnimexecStopCustomAnim"), static_cast<Native>(&UAnimNodePlayCustomAnim::execStopCustomAnim) },
        { TEXT("intUAnimNodePlayCustomAnimexecPlayCustomAnimByDuration"), static_cast<Native>(&UAnimNodePlayCustomAnim::execPlayCustomAnimByDuration) },
        { TEXT("intUAnimNodePlayCustomAnimexecPlayCustomAnim"), static_cast<Native>(&UAnimNodePlayCustomAnim::execPlayCustomAnim) },
    };
    return FindBlendBinding(Name, Bindings);
}
}

void InitializeRetailAnimNodeBlendRegistrant(INT& Lookup)
{
    UAnimNodeBlend::StaticClass();
    RegisterRetailNativeLookupProvider(Lookup, FindAnimNodeBlendNative);
}

void InitializeRetailAnimNodeCrossfaderRegistrant(INT& Lookup)
{
    UAnimNodeCrossfader::StaticClass();
    RegisterRetailNativeLookupProvider(Lookup, FindAnimNodeCrossfaderNative);
}

void InitializeRetailAnimNodePlayCustomAnimRegistrant(INT& Lookup)
{
    UAnimNodePlayCustomAnim::StaticClass();
    RegisterRetailNativeLookupProvider(Lookup, FindAnimNodePlayCustomAnimNative);
}
#endif
