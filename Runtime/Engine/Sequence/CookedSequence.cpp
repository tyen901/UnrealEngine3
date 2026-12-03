#include "CookedSequence.h"

#include <array>
#include <stdexcept>

namespace UE3::Engine
{
namespace
{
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

template <class Op>
void BindRemote(Op& Target, const CookedRemoteSequenceOp& Fields, CookedSequenceRegistry& Registry)
{
    auto Outputs = BindCookedSequenceOutputs(Fields.Links.Outputs, Registry);
    if (!Fields.Parent)
        throw std::runtime_error("Cooked remote event has no parent sequence");
    auto& Parent = Registry.Resolve(*Fields.Parent);
    if (!Parent.IsA(&Sequence::Class))
        throw std::runtime_error("Cooked remote event owner is not a Sequence");
    Target.ParentSequence = static_cast<Sequence*>(&Parent);
    Target.InputLinks = Fields.Links.Inputs;
    Target.OutputLinks = std::move(Outputs);
    Target.EventName = Fields.EventName;
}
}

void CookedSequenceRegistry::Add(Core::PackageCatalogExport Object, SequenceObject& Node)
{
    const auto [_, Inserted] = Objects.try_emplace(std::pair{Object.Archive, Object.Export}, &Node);
    if (!Inserted)
        throw std::logic_error("Cooked sequence identity already has a live node");
}

SequenceObject& CookedSequenceRegistry::Resolve(Core::PackageCatalogExport Object) const
{
    return *Objects.at(std::pair{Object.Archive, Object.Export});
}

SequenceOp& CookedSequenceRegistry::ResolveSequenceOp(Core::PackageCatalogExport Object)
{
    auto& Node = Resolve(Object);
    if (!Node.IsA(&SequenceOp::Class))
        throw std::runtime_error("Cooked output target is not a SequenceOp");
    return static_cast<SequenceOp&>(Node);
}

void BindCookedSequenceObjects(Sequence& Parent,
    std::span<const std::optional<Core::PackageCatalogExport>> Objects, const CookedSequenceRegistry& Registry)
{
    std::vector<SequenceObject*> Members;
    Members.reserve(Objects.size());
    for (const auto& Member : Objects)
        Members.push_back(Member ? &Registry.Resolve(*Member) : nullptr);
    Parent.SequenceObjects = std::move(Members);
}

std::vector<SequenceOutputLink> BindCookedSequenceOutputs(std::span<const CookedSequenceOutput> Links,
    CookedSequenceOpResolver& Bindings)
{
    std::vector<SequenceOutputLink> Outputs;
    Outputs.reserve(Links.size());
    for (const auto& Cooked : Links)
    {
        auto Link = Cooked.Link;
        for (const auto& Edge : Cooked.Connections)
        {
            auto* Destination = Edge.LinkedOp ? &Bindings.ResolveSequenceOp(*Edge.LinkedOp) : nullptr;
            Link.Links.push_back({Destination, Edge.InputLinkIdx});
        }
        Outputs.push_back(std::move(Link));
    }
    return Outputs;
}

std::optional<Core::PackageCatalogExport> CookedSequenceReader::ResolveReference(
    const std::optional<Core::PackageObjectScalar>& Scalar) const
{
    const auto Ref = Value<Core::PackageObjectReference>(Scalar);
    return Ref.Index ? std::optional{Catalog.ResolveExport(Sources[Scalar->Archive].Package, Scalar->Archive, Ref.Index)} :
        std::nullopt;
}

Core::FName CookedSequenceReader::ReadName(const std::optional<Core::PackageObjectScalar>& Scalar) const
{
    if (!Scalar)
        return {};
    const auto Ref = std::get<Core::PackageNameRef>(Scalar->Value);
    const auto& Text = Sources[Scalar->Archive].Package.ObjectTables().Names.at(Ref.Index).Text;
    return Names.Make(Text, Ref.Number, Core::FindName::Add, false);
}

CookedSequenceLinks CookedSequenceReader::ReadLinks(const Core::PackageObjectPropertyLayers& Layers) const
{
    const auto LinkFlags = [&](PackagePropertyMember Element)
    {
        const auto Find = [&](std::u16string_view Name)
        {
            return Properties.FindScalar(Layers, std::array{Element, PackagePropertyMember{Name}});
        };
        return SequenceInputLink{Value<bool>(Find(u"bHasImpulse")), Value<bool>(Find(u"bDisabled")),
            Value<bool>(Find(u"bDisabledPIE")), Value<float>(Find(u"ActivateDelay"))};
    };

    CookedSequenceLinks Links;
    if (const auto Inputs = Properties.FindArrayScalars(Layers, std::array{
        PackagePropertyMember{u"InputLinks"}, PackagePropertyMember{u"LinkDesc"}}))
        for (std::size_t Index = 0; Index < Inputs->size(); ++Index)
            Links.Inputs.push_back(LinkFlags(At(u"InputLinks", Index)));

    if (const auto Outputs = Properties.FindArrayScalars(Layers, std::array{
        PackagePropertyMember{u"OutputLinks"}, PackagePropertyMember{u"LinkDesc"}}))
        for (std::size_t Index = 0; Index < Outputs->size(); ++Index)
        {
            const auto Member = At(u"OutputLinks", Index);
            CookedSequenceOutput Item{{LinkFlags(Member), {}, Value<std::u16string>((*Outputs)[Index])}, {}};
            const auto Edges = Properties.FindArrayScalars(Layers, std::array{
                Member, PackagePropertyMember{u"Links"}, PackagePropertyMember{u"LinkedOp"}});
            if (Edges)
                for (std::size_t Link = 0; Link < Edges->size(); ++Link)
                {
                    const auto InputIndex = Properties.FindScalar(Layers, std::array{
                        Member, At(u"Links", Link), PackagePropertyMember{u"InputLinkIdx"}});
                    Item.Connections.push_back({ResolveReference((*Edges)[Link]), Value<std::int32_t>(InputIndex)});
                }
            Links.Outputs.push_back(std::move(Item));
        }
    return Links;
}

CookedRemoteSequenceOp CookedSequenceReader::ReadRemoteOp(Core::PackageCatalogExport Object,
    const Core::PackageObjectPropertyLayers& Layers) const
{
    return {Object, ResolveReference(Properties.FindScalar(Layers, u"ParentSequence")), ReadLinks(Layers),
        ReadName(Properties.FindScalar(Layers, u"EventName"))};
}

CookedRemoteSequenceOp CookedSequenceReader::ReadActivateRemoteEvent(Core::PackageCatalogExport Object) const
{
    if (Sources[Object.Archive].Package.ExportClassName(Object.Export) != u"SeqAct_ActivateRemoteEvent")
        throw std::runtime_error("Object is not a cooked remote event action");
    return ReadRemoteOp(Object, Properties.Read(Object.Archive, Object.Export));
}

CookedRemoteSequenceEvent CookedSequenceReader::ReadRemoteEvent(Core::PackageCatalogExport Object) const
{
    if (Sources[Object.Archive].Package.ExportClassName(Object.Export) != u"SeqEvent_RemoteEvent")
        throw std::runtime_error("Object is not a cooked remote event");
    const auto Fields = Properties.Read(Object.Archive, Object.Export);
    return {ReadRemoteOp(Object, Fields), Value<std::int32_t>(Properties.FindScalar(Fields, u"MaxTriggerCount")),
        Value<float>(Properties.FindScalar(Fields, u"ReTriggerDelay")), Value<bool>(Properties.FindScalar(Fields, u"bEnabled")),
        Value<bool>(Properties.FindScalar(Fields, u"bPlayerOnly")), Value<bool>(Properties.FindScalar(Fields, u"bClientSideOnly"))};
}

std::vector<std::optional<Core::PackageCatalogExport>> CookedSequenceReader::ReadSequenceObjects(
    Core::PackageCatalogExport Object) const
{
    const auto Layers = Properties.Read(Object.Archive, Object.Export);
    std::vector<std::optional<Core::PackageCatalogExport>> Entries;
    if (const auto Items = Properties.FindArrayScalars(Layers, std::array{PackagePropertyMember{u"SequenceObjects"}}))
        for (const auto& Item : *Items)
            Entries.push_back(ResolveReference(Item));
    return Entries;
}

void BindCookedRemoteEvent(SeqEventRemoteEvent& Event, const CookedRemoteSequenceEvent& Fields,
    CookedSequenceRegistry& Registry)
{
    BindRemote(Event, Fields.Op, Registry);
    Event.MaxTriggerCount = Fields.MaxTriggerCount;
    Event.ReTriggerDelay = Fields.ReTriggerDelay;
    Event.Enabled = Fields.Enabled;
    Event.PlayerOnly = Fields.PlayerOnly;
    Event.ClientSideOnly = Fields.ClientSideOnly;
}

void BindCookedActivateRemoteEvent(SeqActActivateRemoteEvent& Action, const CookedRemoteSequenceOp& Fields,
    CookedSequenceRegistry& Registry)
{
    BindRemote(Action, Fields, Registry);
}
}
