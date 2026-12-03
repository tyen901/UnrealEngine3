#pragma once

#include "CookedSequence.h"
#include "InterpTrackEvent.h"
#include "MatineeAnimation.h"
#include "PackageObjectProperties.h"
#include "SeqActInterp.h"

#include <map>
#include <memory>

namespace UE3::Engine
{
struct CookedInterpTrack
{
    Core::PackageCatalogExport Object;
    std::optional<InterpTrackEvent> Event;
    std::optional<InterpTrackAnimControl> AnimControl;
};

struct CookedInterpGroup
{
    Core::PackageCatalogExport Object;
    Core::FName GroupName{};
    bool IsFolder;
    bool IsParented;
    std::vector<std::optional<Core::PackageCatalogExport>> AnimSets;
    std::vector<CookedInterpTrack> Tracks;
};

struct CookedInterpData
{
    Core::PackageCatalogExport Object;
    InterpData Values;
    std::vector<CookedInterpGroup> Groups;
};

struct CookedInterpVariable
{
    std::u16string Description;
    std::optional<Core::PackageCatalogExport> ExpectedType;
    std::vector<std::optional<Core::PackageCatalogExport>> LinkedVariables;
};

struct CookedInterpAction
{
    Core::PackageCatalogExport Object;
    std::optional<Core::PackageCatalogExport> Parent;
    SeqActInterpSettings Settings;
    std::vector<SequenceInputLink> Inputs;
    std::vector<CookedSequenceOutput> Outputs;
    std::vector<CookedInterpVariable> Variables;
    std::optional<Core::PackageCatalogExport> ReplicatedActorClass;
    std::optional<CookedInterpData> Data;
};

struct CookedSkeletalMeshActorAnimation
{
    Core::PackageCatalogExport Actor;
    Core::PackageCatalogExport Component;
    Core::PackageCatalogExport Node;
    std::unique_ptr<SkeletalMeshActorAnimation> State;
};

class CookedMatineeReader
{
public:
    CookedMatineeReader(std::span<const Core::PackageCatalogSource> InSources,
        const Core::PackageExportCatalog& InCatalog, Core::NamePool& InNames)
        : Sources(InSources), Catalog(InCatalog), Properties(InSources, InCatalog), SequenceFields(InSources, InCatalog, InNames), Names(InNames) {}

    CookedInterpAction Read(std::size_t Archive, std::size_t Export) const;
    MatineeAnimSets ReadAnimSets(const CookedInterpGroup& Group) const;
    CookedSkeletalMeshActorAnimation ReadSkeletalMeshAnimation(Core::PackageCatalogExport Actor) const;
    std::vector<std::optional<Core::PackageCatalogExport>> ReadDirectGroupActorReferences(
        const CookedInterpAction& Action, const CookedInterpGroup& Group, const Core::NameText& Text) const;

private:
    bool IsA(const Core::PackageObjectPropertyLayers& Layers, std::u16string_view Name) const;
    CookedInterpData ReadInterpData(Core::PackageCatalogExport Object,
        const Core::PackageObjectPropertyLayers& Layers) const;
    CookedInterpGroup ReadInterpGroup(Core::PackageCatalogExport Object) const;
    CookedInterpTrack ReadInterpTrack(Core::PackageCatalogExport Object) const;
    MatineeAnimSets ReadAnimSets(std::span<const std::optional<Core::PackageCatalogExport>> Sets) const;

    std::span<const Core::PackageCatalogSource> Sources;
    const Core::PackageExportCatalog& Catalog;
    Core::PackageObjectProperties Properties;
    CookedSequenceReader SequenceFields;
    Core::NamePool& Names;
};

class CookedMatineeBindings : public CookedSequenceOpResolver
{
public:
    virtual ~CookedMatineeBindings() = default;
    virtual std::vector<InterpGroupInst*> ResolveInterpGroups(const CookedInterpAction& Action,
        const CookedInterpGroup& Group) = 0;
    virtual const MatineeAnimSets& ResolveAnimSets(const CookedInterpGroup&) = 0;
    virtual SkeletalMeshActorAnimation* ResolveDirectAnimation(InterpGroupInst&) = 0;
    virtual InterpGroupInst::TrackBinding ResolveInterpTrack(const CookedInterpGroup& Group,
        InterpGroupInst& Instance, Core::PackageCatalogExport Track) = 0;
};

class CookedMatineeInstance
{
public:
    explicit CookedMatineeInstance(CookedInterpAction InDefinition) : Definition(std::move(InDefinition)) {}

    CookedMatineeInstance(const CookedMatineeInstance&) = delete;
    CookedMatineeInstance& operator=(const CookedMatineeInstance&) = delete;

    void BindAction(SeqActInterp& Action, CookedMatineeBindings& Bindings) const;
    void InitInterp(SeqActInterp& Action, CookedMatineeBindings& Bindings);

    const CookedInterpAction& Authored() const noexcept { return Definition; }

private:
    CookedInterpAction Definition;
    std::vector<std::unique_ptr<InterpTrackInst>> OwnedTrackInstances;
};

class CookedMatineeWorld : public MatineeWorld, protected CookedMatineeBindings
{
public:
    void BindCookedMatinee(SeqActInterp& Action, CookedInterpAction Definition);
    void InitInterp(SeqActInterp& Action) final;

private:
    std::map<SeqActInterp*, CookedMatineeInstance> Actions;
};

}
