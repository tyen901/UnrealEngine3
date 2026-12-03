#include "CookedMatinee.h"

#include <algorithm>
#include <array>
#include <stdexcept>

namespace UE3::Engine
{
namespace
{
using Core::PackageObjectPropertyLayers;
using Core::PackageObjectScalar;
using Core::PackagePropertyMember;

template <class T>
T Value(const std::optional<PackageObjectScalar>& Scalar, T Default = {})
{
    return Scalar ? std::get<T>(Scalar->Value) : Default;
}

PackagePropertyMember At(std::u16string_view Name, std::size_t Index)
{
    return {Name, 0, 0, Index};
}
}

bool CookedMatineeReader::IsA(const PackageObjectPropertyLayers& Layers, std::u16string_view Name) const
{
    return std::ranges::any_of(Layers.ClassDefaults, [&](const Core::PackageClassDefaultLayer& Class)
    {
        const auto& Source = Sources[Class.Archive];
        return Source.Name == u"Engine" &&
            Source.Package.ObjectPath(static_cast<std::int32_t>(Class.ClassExport + 1)) == Name;
    });
}

CookedInterpTrack CookedMatineeReader::ReadInterpTrack(Core::PackageCatalogExport Object) const
{
    const auto Layers = Properties.Read(Object.Archive, Object.Export);
    if (!IsA(Layers, u"InterpTrack"))
        throw std::runtime_error("Cooked Matinee track reference is not an InterpTrack");
    CookedInterpTrack Result{Object, std::nullopt, std::nullopt};
    if (IsA(Layers, u"InterpTrackEvent"))
    {
        auto& Event = Result.Event.emplace();
        Event.Disabled = Value<bool>(Properties.FindScalar(Layers, u"bDisableTrack"));
        Event.NeedsAnimControl = Value<bool>(Properties.FindScalar(Layers, u"bIsAnimControlTrack"));
        Event.FireEventsWhenForwards = Value<bool>(Properties.FindScalar(Layers, u"bFireEventsWhenForwards"));
        Event.FireEventsWhenBackwards = Value<bool>(Properties.FindScalar(Layers, u"bFireEventsWhenBackwards"));
        Event.FireEventsWhenJumpingForwards = Value<bool>(Properties.FindScalar(Layers, u"bFireEventsWhenJumpingForwards"));
        const auto Times = Properties.FindArrayScalars(Layers, std::array{
            PackagePropertyMember{u"EventTrack"}, PackagePropertyMember{u"Time"}});
        if (Times)
            for (std::size_t Index = 0; Index < Times->size(); ++Index)
            {
                const auto Name = Properties.FindScalar(Layers, std::array{
                    At(u"EventTrack", Index), PackagePropertyMember{u"EventName"}});
                Event.EventTrack.push_back({Value<float>((*Times)[Index]), SequenceFields.ReadName(Name)});
            }
    }
    else if (IsA(Layers, u"InterpTrackAnimControl"))
    {
        auto& Track = Result.AnimControl.emplace();
        Track.Disabled = Value<bool>(Properties.FindScalar(Layers, u"bDisableTrack"));
        Track.NeedsAnimControl = Value<bool>(Properties.FindScalar(Layers, u"bIsAnimControlTrack"));
        Track.SlotName = SequenceFields.ReadName(Properties.FindScalar(Layers, u"SlotName"));
        if (const auto Starts = Properties.FindArrayScalars(Layers, std::array{
            PackagePropertyMember{u"AnimSeqs"}, PackagePropertyMember{u"StartTime"}}))
            for (std::size_t Index = 0; Index < Starts->size(); ++Index)
            {
                const auto Find = [&](std::u16string_view Name) {
                    return Properties.FindScalar(Layers, std::array{At(u"AnimSeqs", Index), PackagePropertyMember{Name}});
                };
                Track.AnimSeqs.push_back({Value<float>((*Starts)[Index]), SequenceFields.ReadName(Find(u"AnimSeqName")),
                    Value<float>(Find(u"AnimStartOffset")), Value<float>(Find(u"AnimEndOffset")),
                    Value<float>(Find(u"AnimPlayRate")), Value<bool>(Find(u"bLooping")), Value<bool>(Find(u"bReverse"))});
            }
    }
    return Result;
}

CookedInterpGroup CookedMatineeReader::ReadInterpGroup(Core::PackageCatalogExport Object) const
{
    const auto Layers = Properties.Read(Object.Archive, Object.Export);
    if (!IsA(Layers, u"InterpGroup"))
        throw std::runtime_error("Cooked Matinee group reference is not an InterpGroup");
    CookedInterpGroup Result{Object, SequenceFields.ReadName(Properties.FindScalar(Layers, u"GroupName")),
        Value<bool>(Properties.FindScalar(Layers, u"bIsFolder")),
        Value<bool>(Properties.FindScalar(Layers, u"bIsParented")), {}, {}};
    if (const auto Sets = Properties.FindArrayScalars(Layers, std::array{PackagePropertyMember{u"GroupAnimSets"}}))
        for (const auto& Item : *Sets)
            Result.AnimSets.push_back(SequenceFields.ResolveReference(Item));
    if (const auto Tracks = Properties.FindArrayScalars(Layers, std::array{PackagePropertyMember{u"InterpTracks"}}))
        for (const auto& Item : *Tracks)
        {
            const auto Track = SequenceFields.ResolveReference(Item);
            if (!Track)
                throw std::runtime_error("Cooked Matinee contains a null track");
            Result.Tracks.push_back(ReadInterpTrack(*Track));
        }
    return Result;
}

CookedInterpData CookedMatineeReader::ReadInterpData(Core::PackageCatalogExport Object,
    const PackageObjectPropertyLayers& Layers) const
{
    CookedInterpData Result{Object, {}, {}};
    Result.Values.InterpLength = Value<float>(Properties.FindScalar(Layers, u"InterpLength"), Result.Values.InterpLength);
    Result.Values.PathBuildTime = Value<float>(Properties.FindScalar(Layers, u"PathBuildTime"));
    if (const auto Groups = Properties.FindArrayScalars(Layers, std::array{PackagePropertyMember{u"InterpGroups"}}))
        for (const auto& Item : *Groups)
        {
            const auto Group = SequenceFields.ResolveReference(Item);
            if (!Group)
                throw std::runtime_error("Cooked Matinee contains a null group");
            Result.Groups.push_back(ReadInterpGroup(*Group));
        }
    return Result;
}

CookedInterpAction CookedMatineeReader::Read(std::size_t Archive, std::size_t Export) const
{
    const auto Object = Catalog.ResolveExport(Sources[Archive].Package, Archive, static_cast<std::int32_t>(Export + 1));
    const auto Layers = Properties.Read(Object.Archive, Object.Export);
    if (!IsA(Layers, u"SeqAct_Interp"))
        throw std::runtime_error("Cooked Matinee action is not a SeqAct_Interp");

    CookedInterpAction Result{Object, SequenceFields.ResolveReference(Properties.FindScalar(Layers, u"ParentSequence")),
        {}, {}, {}, {}, {}, {}};
    auto& State = Result.Settings;
    State.PlayRate = Value<float>(Properties.FindScalar(Layers, u"PlayRate"), State.PlayRate);
    State.Position = Value<float>(Properties.FindScalar(Layers, u"Position"));
    State.ForceStartPosition = Value<float>(Properties.FindScalar(Layers, u"ForceStartPosition"));
    constexpr std::pair<std::u16string_view, bool SeqActInterpSettings::*> Flags[] = {
        {u"bIsPlaying", &SeqActInterpSettings::IsPlaying}, {u"bPaused", &SeqActInterpSettings::Paused},
        {u"bLooping", &SeqActInterpSettings::Looping}, {u"bRewindOnPlay", &SeqActInterpSettings::RewindOnPlay},
        {u"bNoResetOnRewind", &SeqActInterpSettings::NoResetOnRewind},
        {u"bRewindIfAlreadyPlaying", &SeqActInterpSettings::RewindIfAlreadyPlaying},
        {u"bReversePlayback", &SeqActInterpSettings::ReversePlayback}, {u"bForceStartPos", &SeqActInterpSettings::ForceStartPos},
        {u"bInterpForPathBuilding", &SeqActInterpSettings::InterpForPathBuilding},
        {u"bClientSideOnly", &SeqActInterpSettings::ClientSideOnly},
        {u"bSkipUpdateIfNotVisible", &SeqActInterpSettings::SkipUpdateIfNotVisible}
    };
    for (auto [Name, Field] : Flags)
        State.*Field = Value<bool>(Properties.FindScalar(Layers, Name));
    Result.ReplicatedActorClass = SequenceFields.ResolveReference(Properties.FindScalar(Layers, u"ReplicatedActorClass"));

    auto Links = SequenceFields.ReadLinks(Layers);
    Result.Inputs = std::move(Links.Inputs);
    Result.Outputs = std::move(Links.Outputs);

    if (const auto Variables = Properties.FindArrayScalars(Layers, std::array{
        PackagePropertyMember{u"VariableLinks"}, PackagePropertyMember{u"LinkDesc"}}))
        for (std::size_t Index = 0; Index < Variables->size(); ++Index)
        {
            const auto Member = At(u"VariableLinks", Index);
            CookedInterpVariable Item{Value<std::u16string>((*Variables)[Index]),
                SequenceFields.ResolveReference(Properties.FindScalar(Layers, std::array{Member, PackagePropertyMember{u"ExpectedType"}})), {}};
            if (const auto Linked = Properties.FindArrayScalars(Layers, std::array{
                Member, PackagePropertyMember{u"LinkedVariables"}}))
                for (const auto& Variable : *Linked)
                    Item.LinkedVariables.push_back(SequenceFields.ResolveReference(Variable));
            Result.Variables.push_back(std::move(Item));
        }

    if (!Result.Variables.empty())
    {
        const auto& First = Result.Variables.front();
        const auto& Expected = First.ExpectedType;
        if (Expected && Sources[Expected->Archive].Name == u"Engine" &&
            Sources[Expected->Archive].Package.ObjectPath(static_cast<std::int32_t>(Expected->Export + 1)) == u"InterpData" &&
            !First.LinkedVariables.empty() && First.LinkedVariables.front())
        {
            const auto Data = *First.LinkedVariables.front();
            const auto DataLayers = Properties.Read(Data.Archive, Data.Export);
            if (!IsA(DataLayers, u"InterpData"))
                throw std::runtime_error("Cooked Matinee data variable requires indirect resolution");
            Result.Data = ReadInterpData(Data, DataLayers);
        }
    }
    return Result;
}

std::vector<std::optional<Core::PackageCatalogExport>> CookedMatineeReader::ReadDirectGroupActorReferences(
    const CookedInterpAction& Action, const CookedInterpGroup& Group, const Core::NameText& Text) const
{
    const auto GroupName = Names.ToString(Group.GroupName);
    std::vector<std::optional<Core::PackageCatalogExport>> References;
    for (const auto& Variable : Action.Variables)
        if (Text.EqualInsensitive(Variable.Description, GroupName))
            for (const auto& Object : Variable.LinkedVariables)
            {
                if (!Object)
                    continue;
                if (Sources[Object->Archive].Package.ExportClassName(Object->Export) != u"SeqVar_Object")
                    throw std::runtime_error("Matinee group actor requires the live variable resolver");
                const auto Fields = Properties.Read(Object->Archive, Object->Export);
                References.push_back(SequenceFields.ResolveReference(Properties.FindScalar(Fields, u"ObjValue")));
            }
    return References;
}

MatineeAnimSets CookedMatineeReader::ReadAnimSets(const CookedInterpGroup& Group) const
{
    return ReadAnimSets(Group.AnimSets);
}

MatineeAnimSets CookedMatineeReader::ReadAnimSets(
    std::span<const std::optional<Core::PackageCatalogExport>> Sets) const
{
    MatineeAnimSets Result;
    for (const auto& Set : Sets)
    {
        auto& Sequences = Result.Sets.emplace_back();
        if (!Set)
            continue;
        const auto Fields = Properties.Read(Set->Archive, Set->Export);
        if (!IsA(Fields, u"AnimSet"))
            throw std::runtime_error("Matinee anim-set reference is not an AnimSet");
        if (const auto Items = Properties.FindArrayScalars(Fields, std::array{PackagePropertyMember{u"Sequences"}}))
            for (const auto& Item : *Items)
                if (const auto Clip = SequenceFields.ResolveReference(Item))
                {
                    const auto PropertiesOfClip = Properties.Read(Clip->Archive, Clip->Export);
                    if (!IsA(PropertiesOfClip, u"AnimSequence"))
                        throw std::runtime_error("Matinee clip reference is not an AnimSequence");
                    const auto Notifies = Properties.FindArrayScalars(PropertiesOfClip, std::array{
                        PackagePropertyMember{u"Notifies"}, PackagePropertyMember{u"Time"}});
                    Sequences.push_back({SequenceFields.ReadName(Properties.FindScalar(PropertiesOfClip, u"SequenceName")),
                        Value<float>(Properties.FindScalar(PropertiesOfClip, u"SequenceLength")),
                        Value<std::int32_t>(Properties.FindScalar(PropertiesOfClip, u"NumFrames")),
                        Notifies && !Notifies->empty()});
                }
    }
    return Result;
}

CookedSkeletalMeshActorAnimation CookedMatineeReader::ReadSkeletalMeshAnimation(Core::PackageCatalogExport Actor) const
{
    if (Sources[Actor.Archive].Package.ExportClassName(Actor.Export) != u"SkeletalMeshActor")
        throw std::runtime_error("Matinee actor uses a different animation owner");
    const auto ActorFields = Properties.Read(Actor.Archive, Actor.Export);
    const auto Component = SequenceFields.ResolveReference(Properties.FindScalar(ActorFields, u"SkeletalMeshComponent"));
    if (!Component)
        throw std::runtime_error("Matinee actor has no skeletal component");
    const auto ComponentFields = Properties.Read(Component->Archive, Component->Export);
    const auto Node = SequenceFields.ResolveReference(Properties.FindScalar(ComponentFields, u"Animations"));
    if (!Node || Sources[Node->Archive].Package.ExportClassName(Node->Export) != u"AnimNodeSequence")
        throw std::runtime_error("Matinee actor does not have a direct sequence node");
    const auto NodeFields = Properties.Read(Node->Archive, Node->Export);
    auto State = std::make_unique<SkeletalMeshActorAnimation>();
    if (const auto Items = Properties.FindArrayScalars(ComponentFields, std::array{PackagePropertyMember{u"AnimSets"}}))
    {
        std::vector<std::optional<Core::PackageCatalogExport>> Authored;
        for (const auto& Item : *Items)
            Authored.push_back(SequenceFields.ResolveReference(Item));
        State->AuthoredAnimSets = ReadAnimSets(Authored);
    }
    auto& Animation = State->Animation;
    Animation.SetAnim(SequenceFields.ReadName(Properties.FindScalar(NodeFields, u"AnimSeqName")), State->AuthoredAnimSets);
    Animation.CurrentTime = Value<float>(Properties.FindScalar(NodeFields, u"CurrentTime"));
    Animation.PreviousTime = Value<float>(Properties.FindScalar(NodeFields, u"PreviousTime"));
    Animation.NotifyWeightThreshold = Value<float>(Properties.FindScalar(NodeFields, u"NotifyWeightThreshold"));
    Animation.NodeTotalWeight = Value<float>(Properties.FindScalar(NodeFields, u"NodeTotalWeight"));
    Animation.NoNotifies = Value<bool>(Properties.FindScalar(NodeFields, u"bNoNotifies"));
    Animation.Looping = Value<bool>(Properties.FindScalar(NodeFields, u"bLooping"));
    return {Actor, *Component, *Node, std::move(State)};
}

void CookedMatineeInstance::BindAction(SeqActInterp& Action, CookedMatineeBindings& Bindings) const
{
    auto Outputs = BindCookedSequenceOutputs(Definition.Outputs, Bindings);
    Sequence* Parent = nullptr;
    if (Definition.Parent)
    {
        auto& Candidate = Bindings.ResolveSequenceOp(*Definition.Parent);
        if (!Candidate.IsA(&Sequence::Class))
            throw std::runtime_error("Cooked Matinee parent is not a Sequence");
        Parent = static_cast<Sequence*>(&Candidate);
    }
    Action.ParentSequence = Parent;
    Action.InputLinks = Definition.Inputs;
    Action.OutputLinks = std::move(Outputs);
    Action.HasReplicatedActorClass = Definition.ReplicatedActorClass.has_value();
    static_cast<SeqActInterpSettings&>(Action) = Definition.Settings;
}

void CookedMatineeInstance::InitInterp(SeqActInterp& Action, CookedMatineeBindings& Bindings)
{
    if (!Definition.Data)
    {
        Action.Data = nullptr;
        return;
    }
    std::vector<InterpGroupInst*> Groups;
    std::vector<std::vector<InterpGroupInst::TrackBinding>> GroupTracks;
    std::vector<std::unique_ptr<InterpTrackInst>> Instances;
    std::vector<std::pair<SkeletalMeshActorAnimation*, const MatineeAnimSets*>> AnimControlActors;
    for (auto& Group : Definition.Data->Groups)
    {
        if (Group.IsFolder)
            continue;
        const auto BoundGroups = Bindings.ResolveInterpGroups(Definition, Group);
        if (BoundGroups.empty())
            throw std::runtime_error("Cooked Matinee group was not instantiated");
        for (auto* Bound : BoundGroups)
        {
            if (!Bound)
                throw std::runtime_error("Cooked Matinee resolved a null group instance");
            Groups.push_back(Bound);
            auto& Tracks = GroupTracks.emplace_back();
            auto* DirectActor = static_cast<SkeletalMeshActorAnimation*>(nullptr);
            auto* GroupSets = static_cast<const MatineeAnimSets*>(nullptr);
            for (auto& Track : Group.Tracks)
            {
                if (Track.Event)
                {
                    auto State = std::make_unique<InterpTrackInstEvent>();
                    State->InitTrackInst(Action);
                    Tracks.push_back({&*Track.Event, State.get()});
                    Instances.push_back(std::move(State));
                }
                else if (Track.AnimControl)
                {
                    if (!GroupSets)
                    {
                        GroupSets = &Bindings.ResolveAnimSets(Group);
                        DirectActor = Bindings.ResolveDirectAnimation(*Bound);
                    }
                    auto State = std::make_unique<InterpTrackInstAnimControl>(DirectActor, *GroupSets, Action.Position);
                    for (const auto& Earlier : Tracks)
                        if (const auto* Other = dynamic_cast<const InterpTrackAnimControl*>(Earlier.Track);
                            Other && Other->SlotName == Track.AnimControl->SlotName)
                            ++State->Channel;
                    Tracks.push_back({&*Track.AnimControl, State.get()});
                    Instances.push_back(std::move(State));
                }
                else
                {
                    const auto Binding = Bindings.ResolveInterpTrack(Group, *Bound, Track.Object);
                    if (!Binding.Track || !Binding.Instance)
                        throw std::runtime_error("Cooked Matinee resolved an incomplete track binding");
                    Tracks.push_back(Binding);
                }
            }
            AnimControlActors.emplace_back(DirectActor, GroupSets);
        }
    }
    for (std::size_t Index = 0; Index < Groups.size(); ++Index)
    {
        Groups[Index]->Tracks = std::move(GroupTracks[Index]);
        const auto [Actor, Sets] = AnimControlActors[Index];
        if (Actor && !Actor->Deleted && std::ranges::any_of(Groups[Index]->Tracks,
            [](const InterpGroupInst::TrackBinding& Binding) { return Binding.Track->NeedsAnimControl; }))
            Groups[Index]->BeginDirectAnimation(*Actor, *Sets);
    }
    OwnedTrackInstances = std::move(Instances);
    Action.GroupInst = std::move(Groups);
    Action.Data = &Definition.Data->Values;
}

void CookedMatineeWorld::BindCookedMatinee(SeqActInterp& Action, CookedInterpAction Definition)
{
    const auto [Entry, Inserted] = Actions.try_emplace(&Action, std::move(Definition));
    if (!Inserted)
        throw std::logic_error("Matinee action already owns a cooked definition");
    try
    {
        Entry->second.BindAction(Action, *this);
    }
    catch (...)
    {
        Actions.erase(Entry);
        throw;
    }
}

void CookedMatineeWorld::InitInterp(SeqActInterp& Action)
{
    Actions.at(&Action).InitInterp(Action, *this);
}

}
