#pragma once

#include "PackageObjectProperties.h"
#include "SequenceRemoteEvents.h"

#include <map>

namespace UE3::Engine
{
struct CookedSequenceOutput
{
    struct Connection
    {
        std::optional<Core::PackageCatalogExport> LinkedOp;
        std::int32_t InputLinkIdx = 0;
    };

    SequenceOutputLink Link;
    std::vector<Connection> Connections;
};

class CookedSequenceOpResolver
{
public:
    virtual ~CookedSequenceOpResolver() = default;
    virtual SequenceOp& ResolveSequenceOp(Core::PackageCatalogExport Object) = 0;
};

std::vector<SequenceOutputLink> BindCookedSequenceOutputs(std::span<const CookedSequenceOutput> Links,
    CookedSequenceOpResolver& Bindings);

class CookedSequenceRegistry final : public CookedSequenceOpResolver
{
public:
    void Add(Core::PackageCatalogExport Object, SequenceObject& Node);
    SequenceObject& Resolve(Core::PackageCatalogExport Object) const;
    SequenceOp& ResolveSequenceOp(Core::PackageCatalogExport Object) override;

private:
    std::map<std::pair<std::size_t, std::size_t>, SequenceObject*> Objects;
};

void BindCookedSequenceObjects(Sequence& Parent,
    std::span<const std::optional<Core::PackageCatalogExport>> Objects, const CookedSequenceRegistry& Registry);

struct CookedSequenceLinks
{
    std::vector<SequenceInputLink> Inputs;
    std::vector<CookedSequenceOutput> Outputs;
};

struct CookedRemoteSequenceOp
{
    Core::PackageCatalogExport Object;
    std::optional<Core::PackageCatalogExport> Parent;
    CookedSequenceLinks Links;
    Core::FName EventName{};
};

struct CookedRemoteSequenceEvent
{
    CookedRemoteSequenceOp Op;
    std::int32_t MaxTriggerCount;
    float ReTriggerDelay;
    bool Enabled;
    bool PlayerOnly;
    bool ClientSideOnly;
};

class CookedSequenceReader
{
public:
    CookedSequenceReader(std::span<const Core::PackageCatalogSource> InSources,
        const Core::PackageExportCatalog& InCatalog, Core::NamePool& InNames)
        : Sources(InSources), Catalog(InCatalog), Properties(InSources, InCatalog), Names(InNames) {}

    CookedSequenceLinks ReadLinks(const Core::PackageObjectPropertyLayers& Layers) const;
    CookedRemoteSequenceOp ReadActivateRemoteEvent(Core::PackageCatalogExport Object) const;
    CookedRemoteSequenceEvent ReadRemoteEvent(Core::PackageCatalogExport Object) const;
    std::vector<std::optional<Core::PackageCatalogExport>> ReadSequenceObjects(Core::PackageCatalogExport Object) const;

    std::optional<Core::PackageCatalogExport> ResolveReference(const std::optional<Core::PackageObjectScalar>& Scalar) const;
    Core::FName ReadName(const std::optional<Core::PackageObjectScalar>& Scalar) const;

private:
    CookedRemoteSequenceOp ReadRemoteOp(Core::PackageCatalogExport Object,
        const Core::PackageObjectPropertyLayers& Layers) const;

    std::span<const Core::PackageCatalogSource> Sources;
    const Core::PackageExportCatalog& Catalog;
    Core::PackageObjectProperties Properties;
    Core::NamePool& Names;
};

void BindCookedRemoteEvent(SeqEventRemoteEvent& Event, const CookedRemoteSequenceEvent& Fields,
    CookedSequenceRegistry& Registry);
void BindCookedActivateRemoteEvent(SeqActActivateRemoteEvent& Action, const CookedRemoteSequenceOp& Fields,
    CookedSequenceRegistry& Registry);
}
