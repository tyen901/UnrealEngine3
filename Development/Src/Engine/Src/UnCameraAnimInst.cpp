#include "EnginePrivate.h"
#include "EngineSequenceClassesProfile.h"
#include "EngineInterpolationClasses.h"

#if defined(UE3_RETAIL_NATIVE_LOOKUP)

#include "UnCoreNative.h"

IMPLEMENT_CLASS(UCameraAnim);
IMPLEMENT_CLASS(UCameraAnimInst);

static_assert(sizeof(UCameraAnim) == 0x44);
static_assert(alignof(UCameraAnim) == 4);

namespace
{
	const Native* FindCameraAnimInstNative(const TCHAR* Name)
	{
		static const struct
		{
			const TCHAR* Name;
			Native Function;
		} Entries[] =
		{
			{ TEXT("intUCameraAnimInstexecStop"), static_cast<Native>(&UCameraAnimInst::execStop) },
			{ TEXT("intUCameraAnimInstexecAdvanceAnim"), static_cast<Native>(&UCameraAnimInst::execAdvanceAnim) },
			{ TEXT("intUCameraAnimInstexecPlay"), static_cast<Native>(&UCameraAnimInst::execPlay) },
		};

		for (const auto& Entry : Entries)
		{
			if (appStrcmp(Name, Entry.Name) == 0)
			{
				return &Entry.Function;
			}
		}
		return nullptr;
	}
}

void InitializeRetailCameraAnimRegistrants(INT& Lookup)
{
	UCameraAnim::StaticClass();
	UCameraAnimInst::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindCameraAnimInstNative);
}

static_assert(sizeof(UCameraAnimInst) == 0x74);
static_assert(alignof(UCameraAnimInst) == 4);

void UCameraAnimInst::Play(UCameraAnim* Anim, AActor* CamActor, FLOAT InRate, FLOAT InScale,
    FLOAT InBlendInTime, FLOAT InBlendOutTime, UBOOL bInLooping, UBOOL bRandomStartTime, FLOAT Duration)
{
    if (!Anim || !Anim->CameraInterpGroup)
    {
        return;
    }

    Stop(TRUE);
    constexpr FLOAT RandScale = 1.f / static_cast<FLOAT>(RAND_MAX);
    CurTime = bRandomStartTime ? (static_cast<FLOAT>(appRand()) * RandScale) * Anim->AnimLength : 0.f;
    PlayRate = InRate;
    PlayScale = InScale;
    BlendInTime = InBlendInTime;
    BlendOutTime = InBlendOutTime;
    bLooping = bInLooping;
    bFinished = FALSE;
    bBlendingIn = TRUE;
    bBlendingOut = FALSE;
    CurBlendInTime = 0.f;
    CurBlendOutTime = 0.f;
    CamAnim = Anim;
    RemainingTime = Duration > 0.f ? Duration - BlendOutTime : 0.f;

    InterpGroupInst->InitGroupInst(CamAnim->CameraInterpGroup, CamActor);
    for (INT Index = 0; Index < InterpGroupInst->TrackInst.Num(); ++Index)
    {
        MoveTrack = Cast<UInterpTrackMove>(CamAnim->CameraInterpGroup->InterpTracks(Index));
        if (MoveTrack)
        {
            MoveInst = static_cast<UInterpTrackInstMove*>(InterpGroupInst->TrackInst(Index));
            break;
        }
    }
}

void UCameraAnimInst::AdvanceAnim(FLOAT DeltaTime, UBOOL bJump)
{
    if (!CamAnim || bFinished)
    {
        return;
    }

    CurTime += DeltaTime * PlayRate;
    if (bBlendingIn)
    {
        CurBlendInTime += DeltaTime;
    }
    if (bBlendingOut)
    {
        CurBlendOutTime += DeltaTime;
    }

    UBOOL bFinishedThisFrame = FALSE;
    if (CurTime > CamAnim->AnimLength)
    {
        if (bLooping)
        {
            CurTime -= CamAnim->AnimLength;
        }
        else
        {
            bFinishedThisFrame = TRUE;
        }
    }
    else if (!bLooping && CurTime > CamAnim->AnimLength - BlendOutTime)
    {
        bBlendingOut = TRUE;
        CurBlendOutTime = CurTime - (CamAnim->AnimLength - BlendOutTime);
    }

    if (bBlendingIn && CurBlendInTime > BlendInTime)
    {
        bBlendingIn = FALSE;
    }
    if (bBlendingOut && CurBlendOutTime > BlendOutTime)
    {
        CurBlendOutTime = BlendOutTime;
        bFinishedThisFrame = TRUE;
    }

    const FLOAT BlendInWeight = bBlendingIn ? CurBlendInTime / BlendInTime : 1.f;
    const FLOAT BlendOutWeight = bBlendingOut ? 1.f - CurBlendOutTime / BlendOutTime : 1.f;
    CurrentBlendWeight = ::Min(BlendInWeight, BlendOutWeight) * PlayScale;

    InterpGroupInst->Group->UpdateGroup(CurTime, InterpGroupInst, FALSE, bJump);
    AActor* GroupActor = InterpGroupInst->GetGroupActor();
    if (GroupActor && MoveTrack && MoveInst)
    {
        GroupActor->MoveWithInterpMoveTrack(MoveTrack, MoveInst, CurTime, DeltaTime);
    }

    if (bFinishedThisFrame)
    {
        Stop(TRUE);
    }
    else if (RemainingTime > 0.f)
    {
        RemainingTime -= DeltaTime;
        if (RemainingTime <= 0.f)
        {
            Stop();
        }
    }
}

void UCameraAnimInst::Stop(UBOOL bImmediate)
{
    if (bImmediate || BlendOutTime <= 0.f)
    {
        if (InterpGroupInst->Group)
        {
            InterpGroupInst->TermGroupInst(TRUE);
        }
        bFinished = TRUE;
        MoveTrack = NULL;
        MoveInst = NULL;
    }
    else
    {
        bBlendingOut = TRUE;
        CurBlendOutTime = 0.f;
    }
}

#endif
