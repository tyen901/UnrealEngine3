#include "MatineeAnimation.h"

#include "SeqActInterp.h"

#include <bit>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace UE3::Engine
{
namespace
{
constexpr float CropEndpointAllowance = 0.0001f;
constexpr float MinimumLoopLength = 0.01f;

float ClampTime(float Time, float Maximum) noexcept
{
    const float Nonnegative = Time >= 0.0f ? Time : 0.0f;
    return Nonnegative <= Maximum ? Nonnegative : Maximum;
}

float ReversePosition(const AnimControlTrackKey& Key, const MatineeAnimSequence* Clip, float Position)
{
    if (!Key.Reverse || !Clip)
        return Position;
    const float Length = Clip->Length - (Key.AnimEndOffset + Key.AnimStartOffset);
    return (Length - (Position - Key.AnimStartOffset)) + Key.AnimStartOffset;
}

float CropLength(const AnimControlTrackKey& Key, const MatineeAnimSequence& Clip)
{
    const float Length = Clip.Length - (Key.AnimEndOffset + Key.AnimStartOffset);
    return Length >= MinimumLoopLength ? Length : MinimumLoopLength;
}

std::int32_t FloorToInt(float Value)
{
    const auto Rounded = std::floor(Value);
    constexpr auto Min = static_cast<float>(std::numeric_limits<std::int32_t>::min());
    constexpr auto End = -Min;
    return Rounded >= Min && Rounded < End ? static_cast<std::int32_t>(Rounded) :
        std::numeric_limits<std::int32_t>::min();
}

std::ptrdiff_t KeyAt(const std::vector<AnimControlTrackKey>& Keys, float Time)
{
    std::ptrdiff_t Index = -1;
    while (Index + 1 < static_cast<std::ptrdiff_t>(Keys.size()) && Time >= Keys[Index + 1].StartTime)
        ++Index;
    return Index;
}
}

const MatineeAnimSequence* MatineeAnimSets::Find(Core::FName Name) const noexcept
{
    if (Name != Core::FName{})
        for (auto Set = Sets.rbegin(); Set != Sets.rend(); ++Set)
            for (const auto& Clip : *Set)
                if (Clip.Name == Name)
                    return &Clip;
    return nullptr;
}

void MatineeAnimNodeSequence::SetAnim(Core::FName Name, const MatineeAnimSets& Sets)
{
    AnimSeqName = Name;
    AnimSeq = Sets.Find(Name);
}

void MatineeAnimNodeSequence::SetPosition(float Position, bool FireNotifies)
{
    const float Length = AnimSeq ? AnimSeq->Length : 0.0f;
    const auto Time = ClampTime(Position, static_cast<float>(static_cast<double>(Length) + 0.0001));
    const auto Movement = Time - CurrentTime;
    if (FireNotifies && Movement > 0.0f && !NoNotifies && NodeTotalWeight >= NotifyWeightThreshold &&
        AnimSeq && AnimSeq->HasNotifies)
    {
        if (!NotifyDispatch)
            throw std::logic_error("Animation sequence has notifies but no runtime notify dispatcher");
        NotifyDispatch->IssueNotifies(*AnimSeq, CurrentTime, Movement, Looping);
    }
    CurrentTime = Time;
    if (!FireNotifies)
        PreviousTime = Time;
}

void SkeletalMeshActorAnimation::BeginAnimControl(const MatineeAnimSets& GroupSets)
{
    if (!SavedAnimSets || SavedAnimSets->Sets.empty())
        SavedAnimSets = ActiveAnimSets;
    ActiveAnimSets = &GroupSets;
    Animation.SetAnim({}, GroupSets);
}

void SkeletalMeshActorAnimation::FinishAnimControl() noexcept
{
    static const MatineeAnimSets Empty;
    ActiveAnimSets = SavedAnimSets && !SavedAnimSets->Sets.empty() ? SavedAnimSets : &Empty;
    SavedAnimSets = nullptr;
}

void SkeletalMeshActorAnimation::SetAnimPosition(Core::FName, std::size_t, Core::FName AnimName,
    float Position, bool FireNotifies, bool Looping)
{
    if (Animation.AnimSeqName != AnimName)
        Animation.SetAnim(AnimName, *ActiveAnimSets);
    Animation.Looping = Looping;
    Animation.SetPosition(Position, FireNotifies);
}

void InterpTrackAnimControl::UpdateTrack(float Position, InterpTrackInst& Instance,
    SeqActInterp&, bool Jump) const
{
    auto& State = static_cast<InterpTrackInstAnimControl&>(Instance);
    if (!State.Actor || State.Actor->Deleted)
        return;

    const auto Channel = State.Channel;
    const auto Send = [&](const AnimControlTrackKey& Key, float Time, bool Notifies)
    {
        if (Key.AnimSeqName != Core::FName{})
            State.Actor->SetAnimPosition(SlotName, Channel, Key.AnimSeqName, Time, Notifies, Key.Looping);
    };
    if (!AnimSeqs.empty() && (Jump || Position <= State.LastUpdatePosition))
    {
        const auto Index = KeyAt(AnimSeqs, Position);
        const auto& Key = AnimSeqs[Index < 0 ? 0 : Index];
        if (Index < 0 && !Key.Reverse && Key.AnimSeqName != Core::FName{})
            throw std::logic_error("Retail pre-key animation sample leaves the loop flag unwritten");
        const auto* Clip = State.GroupSets.Find(Key.AnimSeqName);
        float Time = Index < 0 ? Key.AnimStartOffset : (Position - Key.StartTime) * Key.AnimPlayRate;
        if (Index >= 0 && Clip)
        {
            if (Key.Looping)
                Time = static_cast<float>(std::fmod(static_cast<double>(Time), CropLength(Key, *Clip)) + Key.AnimStartOffset);
            else
                Time = ClampTime(Time + Key.AnimStartOffset, Clip->Length - Key.AnimEndOffset + CropEndpointAllowance);
        }
        Send(Key, ReversePosition(Key, Clip, Time), false);
    }
    else if (!AnimSeqs.empty())
    {
        const auto Start = KeyAt(AnimSeqs, State.LastUpdatePosition);
        const auto End = KeyAt(AnimSeqs, Position);
        for (auto I = Start; I <= End; ++I)
        {
            if (I < 0)
            {
                const auto& Key = AnimSeqs.front();
                Send(Key, ReversePosition(Key, State.GroupSets.Find(Key.AnimSeqName), Key.AnimStartOffset), false);
                continue;
            }
            const auto& Key = AnimSeqs[I];
            const auto* Clip = State.GroupSets.Find(Key.AnimSeqName);
            const auto To = I == End ? Position : AnimSeqs[I + 1].StartTime;
            const auto From = I == Start ? State.LastUpdatePosition : Key.StartTime;
            const float Incoming = (To - Key.StartTime) * Key.AnimPlayRate;
            float Time = Incoming + Key.AnimStartOffset;
            if (Clip && Key.Looping)
            {
                const auto Period = CropLength(Key, *Clip);
                if (!Key.Reverse)
                {
                    const float Scale = 1.0f / Period;
                    const float FromLoop = ((From - Key.StartTime) * Key.AnimPlayRate + Key.AnimStartOffset) * Scale;
                    const float ToLoop = Time * Scale;
                    const auto Count = std::bit_cast<std::uint32_t>(FloorToInt(ToLoop)) -
                        std::bit_cast<std::uint32_t>(FloorToInt(FromLoop));
                    const auto Loops = std::bit_cast<std::int32_t>(Count);
                    for (std::int32_t Loop = 0; Loop < Loops; ++Loop)
                    {
                        const auto AtEnd = static_cast<float>(static_cast<double>(Clip->Length - Key.AnimEndOffset) + 0.0001);
                        Send(Key, AtEnd, true);
                        Send(Key, Key.AnimStartOffset, false);
                    }
                }
                const double Elapsed = (static_cast<double>(To) - Key.StartTime) * Key.AnimPlayRate;
                Time = static_cast<float>(std::fmod(Elapsed, Period) + Key.AnimStartOffset);
            }
            else if (Clip)
                Time = ClampTime(Time, Clip->Length - Key.AnimEndOffset + CropEndpointAllowance);

            Send(Key, ReversePosition(Key, Clip, Time), true);
            if (I < End)
            {
                const auto& Next = AnimSeqs[I + 1];
                Send(Next, ReversePosition(Next, State.GroupSets.Find(Next.AnimSeqName), Next.AnimStartOffset), false);
            }
        }
    }
    State.LastUpdatePosition = Position;
}

void InterpTrackAnimControl::PreviewUpdateTrack(float, InterpTrackInst&, SeqActInterp&) const
{
    throw std::logic_error("Retail preview actor animation positioning is not bound");
}
}
