#include "SeqActInterp.h"

namespace UE3::Engine
{
namespace
{
enum Input : std::size_t
{
    PlayInput,
    ReverseInput,
    StopInput,
    PauseInput,
    ChangeDirectionInput,
    InputCount
};

enum Output : std::size_t
{
    CompletedOutput,
    AbortedOutput
};
}

SeqActInterp::SeqActInterp(MatineeWorld& InWorld, const Core::NamePool& InNames, const Core::NameText& InNameText)
    : LatentSequenceAction(Class), World(InWorld), Names(InNames), NameText(InNameText)
{
    InputLinks.resize(InputCount);
    OutputLinks[CompletedOutput].LinkDesc = u"Completed";
    OutputLinks[AbortedOutput].LinkDesc = u"Aborted";
}

void SeqActInterp::Play()
{
    if (ForceStartPos && !IsPlaying)
        UpdateInterp(ForceStartPosition, false, true);
    else if (RewindOnPlay && (!IsPlaying || RewindIfAlreadyPlaying))
    {
        if (NoResetOnRewind)
            ResetMovementInitialTransforms();
        UpdateInterp(0.0f, false, true);
    }
    ReversePlayback = Paused = false;
    IsPlaying = true;
}

void SeqActInterp::Reverse() noexcept
{
    Paused = false;
    ReversePlayback = IsPlaying = true;
}

void SeqActInterp::Stop() noexcept
{
    IsPlaying = Paused = false;
}

void SeqActInterp::Pause() noexcept
{
    if (IsPlaying)
        Paused = !Paused;
}

void SeqActInterp::ChangeDirection() noexcept
{
    ReversePlayback = !ReversePlayback;
    Paused = false;
    IsPlaying = true;
}

void SeqActInterp::Activated(SequenceContext&)
{
    if (IsPlaying || (ClientSideOnly && World.NetMode() == MatineeNetMode::DedicatedServer) ||
        !(InputLinks[PlayInput].HasImpulse || InputLinks[ReverseInput].HasImpulse ||
            InputLinks[ChangeDirectionInput].HasImpulse))
        return;
    World.InitInterp(*this);
    if (InputLinks[PlayInput].HasImpulse)
        Play();
    else if (InputLinks[ReverseInput].HasImpulse)
        Reverse();
    else if (InputLinks[ChangeDirectionInput].HasImpulse)
        ChangeDirection();

    for (auto* Actor : World.GetObjectVarActors(*this))
    {
        if (!Actor)
            continue;
        LatentActors.push_back(Actor);
        Actor->AddLatentAction(*this);
        Actor->ForceNetRelevant(1.0f);
        Actor->InterpolationStarted(*this);
    }
    if (!ClientSideOnly && World.NetMode() != MatineeNetMode::Client)
    {
        if ((!ReplicatedActor || ReplicatedActor->IsDeleted()) && HasReplicatedActorClass)
            ReplicatedActor = World.SpawnReplicatedActor(*this);
        if (ReplicatedActor)
            ReplicatedActor->Update();
    }
}

bool SeqActInterp::UpdateOp(float DeltaTime, SequenceContext&)
{
    if (InputLinks[PlayInput].HasImpulse)
    {
        Play();
        NotifyActorsOfChange();
    }
    else if (InputLinks[ReverseInput].HasImpulse)
    {
        Reverse();
        NotifyActorsOfChange();
    }
    else if (InputLinks[StopInput].HasImpulse)
        Stop();
    else if (InputLinks[PauseInput].HasImpulse)
    {
        Pause();
        NotifyActorsOfChange();
    }
    else if (InputLinks[ChangeDirectionInput].HasImpulse)
    {
        ChangeDirection();
        NotifyActorsOfChange();
    }
    else if (!IsPlaying)
        return true;

    for (std::size_t Index = 0; Index < InputCount; ++Index)
        InputLinks[Index].HasImpulse = false;
    StepInterp(DeltaTime, false);
    return false;
}

void SeqActInterp::StepInterp(float DeltaSeconds, bool Preview)
{
    if (!IsPlaying || Paused || !Data)
        return;
    if (ClientSideOnly && SkipUpdateIfNotVisible)
    {
        bool Visible = false;
        for (const auto* Actor : World.GetObjectVarActors(*this))
            if (Actor && Actor->LastRenderTime() > Actor->WorldTimeSeconds() - 1.0f)
            {
                Visible = true;
                break;
            }
        if (!Visible)
            return;
    }

    const float Distance = DeltaSeconds * PlayRate;
    float NewPosition = ReversePlayback ? Position - Distance : Position + Distance;
    float End = ReversePlayback ? 0.0f : Data->InterpLength;
    bool Looped = false;
    if (ReversePlayback ? NewPosition < End : NewPosition > End)
    {
        if (Looping)
        {
            if (ReversePlayback)
            {
                UpdateInterp(0.0f, Preview, false);
                UpdateInterp(Data->InterpLength, Preview, true);
                const float Length = Data->InterpLength;
                do
                    NewPosition += Length;
                while (NewPosition < 0.0f);
            }
            else
            {
                UpdateInterp(End, Preview, false);
                if (NoResetOnRewind)
                    ResetMovementInitialTransforms();
                UpdateInterp(0.0f, Preview, true);
                const float Length = Data->InterpLength;
                while (NewPosition > Length)
                    NewPosition -= Length;
            }
            Looped = true;
        }
        else
        {
            IsPlaying = false;
            NewPosition = End;
        }
    }
    UpdateInterp(NewPosition, Preview, false);
    if (ReplicatedActor)
    {
        if (Looped)
            ReplicatedActor->PublishLoopedPosition();
        else
            ReplicatedActor->SetPosition(NewPosition);
    }
}

void SeqActInterp::UpdateInterp(float NewPosition, bool Preview, bool Jump)
{
    if (!Data)
        return;
    if (!(NewPosition >= 0.0f))
        NewPosition = 0.0f;
    if (NewPosition > Data->InterpLength)
        NewPosition = Data->InterpLength;
    for (std::size_t Index = 0; Index < GroupInst.size(); ++Index)
        GroupInst[Index]->UpdateGroup(*this, NewPosition, Preview, Jump);
    if (InterpForPathBuilding && Position <= Data->PathBuildTime && NewPosition > Data->PathBuildTime)
        World.AutoAdjustLinkedCover(*this);
    Position = NewPosition;
}

void SeqActInterp::ResetMovementInitialTransforms()
{
    if (Data)
        for (std::size_t Index = 0; Index < GroupInst.size(); ++Index)
            GroupInst[Index]->ResetMovementInitialTransforms();
}

void SeqActInterp::NotifyActorsOfChange()
{
    for (std::size_t Index = 0; Index < LatentActors.size(); ++Index)
        if (auto* Actor = static_cast<InterpBoundActor*>(LatentActors[Index]); Actor && !Actor->IsPendingKill())
            Actor->InterpolationChanged(*this);
    if (ReplicatedActor)
        ReplicatedActor->Update();
}

void SeqActInterp::TermInterp()
{
    for (std::size_t Index = 0; Index < GroupInst.size(); ++Index)
    {
        GroupInst[Index]->FinishDirectAnimation();
        GroupInst[Index]->Terminate(true);
    }
    GroupInst.clear();
    Data = nullptr;
}

void SeqActInterp::Deactivated(SequenceContext&)
{
    constexpr double EndTolerance = 0.0001;
    if (Data)
    {
        SequenceOutputLink* Output = nullptr;
        if (Position < EndTolerance)
            Output = &OutputLinks[AbortedOutput];
        else if (Position > static_cast<double>(Data->InterpLength) - EndTolerance)
            Output = &OutputLinks[CompletedOutput];
        if (Output && !Output->Disabled)
            Output->HasImpulse = true;
    }
    for (std::size_t Index = 0; Index < LatentActors.size(); ++Index)
    {
        auto* Actor = static_cast<InterpBoundActor*>(LatentActors[Index]);
        if (Actor && !Actor->IsPendingKill())
        {
            Actor->RemoveLatentAction(*this);
            Actor->InterpolationFinished(*this);
        }
    }
    if (ReplicatedActor)
        ReplicatedActor->Update();
    LatentActors.clear();
    TermInterp();
}

void SeqActInterp::SetPosition(float NewPosition, bool Jump)
{
    const bool Temporary = !Active;
    if (Temporary)
        World.InitInterp(*this);
    UpdateInterp(NewPosition, false, Jump);
    for (auto* Actor : World.GetObjectVarActors(*this))
    {
        if (Actor && !Actor->IsDeleted() && Actor->IsInterpolating())
        {
            const auto Slot = Actor->AddLatentAction(*this);
            Actor->PhysInterpolating(0.0f);
            Actor->RemoveLatentAction(Slot);
        }
    }
    if (Temporary)
        TermInterp();
    if (ReplicatedActor)
        ReplicatedActor->Update();
}

void SeqActInterp::Reset()
{
    SetPosition(0.0f, false);
    if (Active)
        InputLinks[StopInput].HasImpulse = true;
}

void SeqActInterp::ActivateNamedOutput(Core::FName EventName)
{
    const auto Name = Names.ToString(EventName);
    for (auto& Output : OutputLinks)
    {
        if (NameText.EqualInsensitive(Output.LinkDesc, Name))
        {
            Output.Activate(World.IsEditor());
            return;
        }
    }
}
}
