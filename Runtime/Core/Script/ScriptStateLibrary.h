#pragma once

#include "PackageClassObjects.h"
#include "PackageScriptIndex.h"
#include "ScriptVirtualDispatch.h"

#include <memory>
#include <bit>

namespace UE3::Core
{
class ScriptStateLibrary final : public ScriptFunctionScopes
{
public:
    ScriptStateLibrary(NamePool& Names, NameLoadContext Context, std::span<const PackageCatalogSource> Sources,
        const PackageExportCatalog& Catalog, const PackageClassObjects& Objects, const ScriptFunctionLibrary& Functions)
    {
        std::map<const UClass*, std::vector<Key>> PendingChildren;
        for (std::size_t A = 0; A < Sources.size(); ++A)
        {
            const auto& Source = Sources[A];
            const auto& Rows = Source.Package.ObjectTables().Exports;
            const PackageScriptIndex Fields(Source.Package);
            const LinkerNameMap NameMap(Names, Source.Package.ObjectTables().Names, Context);
            for (std::size_t E = 0; E < Rows.size(); ++E)
            {
                const auto Ref = static_cast<PackageExportRef>(E + 1);
                const auto* Field = Fields.FindField(Ref);
                const auto* Meta = Field ? std::get_if<PackageScriptMetadata>(Field) : nullptr;
                if (!Meta)
                    continue;
                const auto Slots = Functions.LocalFunctions({Source.Name, static_cast<std::uint32_t>(Ref)});
                if (const auto* Class = std::get_if<PackageClass>(&Meta->Type))
                {
                    const auto* Object = Objects.GetExport(A, E);
                    if (!Object)
                        continue;
                    auto& NewClass = Classes[Object];
                    NewClass.Global = BuildNode(Object->GetFName(), Slots, Class->State, *Meta, NameMap);
                    auto& Children = PendingChildren[Object];
                    for (const auto Child : Fields.Children(Ref))
                    {
                        const auto* Metadata = std::get_if<PackageScriptMetadata>(Fields.FindField(Child));
                        if (Metadata && std::holds_alternative<PackageState>(Metadata->Type))
                            Children.push_back({A, static_cast<std::size_t>(Child - 1)});
                    }
                }
                else if (const auto* State = std::get_if<PackageState>(&Meta->Type))
                {
                    const auto Name = NameMap.Resolve(Rows[E].ObjectName);
                    if (Name != FName{})
                        States.emplace(Key{A, E}, BuildNode(Name, Slots, *State, *Meta, NameMap));
                }
            }
        }

        for (auto& [Class, Description] : Classes)
        {
            for (auto* Super = Class->GetSuperClass(); Super; Super = Super->GetSuperClass())
                if (const auto Found = Classes.find(Super); Found != Classes.end())
                {
                    Description.Super = &Found->second;
                    Description.Global.Super = &Found->second.Global;
                    Description.Global.Functions.Super = &Found->second.Global.Functions;
                    break;
                }
            if (const auto Children = PendingChildren.find(Class); Children != PendingChildren.end())
                for (const auto& Child : Children->second)
                    if (const auto Found = States.find(Child); Found != States.end())
                        Description.States.push_back(&Found->second);
        }

        for (auto& [Id, State] : States)
        {
            const auto& Package = Sources[Id.first].Package;
            const auto Ref = Package.ObjectTables().Exports[Id.second].SuperIndex;
            if (Ref == 0)
                continue;
            Key Target;
            if (Ref > 0)
                Target = {Id.first, static_cast<std::size_t>(Ref - 1)};
            else
            {
                const auto Matches = Catalog.FindImportCandidates(Package, static_cast<std::size_t>(-std::int64_t(Ref) - 1));
                if (Matches.Exports.size() != 1 || Matches.RefersToPackage)
                    throw std::runtime_error("Retail state super is not uniquely linked");
                const auto& Entry = Matches.Exports.front();
                Target = {Entry.Archive, Entry.Export};
            }
            const auto Parent = States.find(Target);
            if (Parent == States.end())
                throw std::runtime_error("Retail state super does not designate a state");
            State.Super = &Parent->second;
            State.Functions.Super = &Parent->second.Functions;
        }
    }

    ScriptStateLibrary(const ScriptStateLibrary&) = delete;
    ScriptStateLibrary& operator=(const ScriptStateLibrary&) = delete;

    void InitExecution(UObject& Object) const
    {
        Object.SetStateFrame(std::make_unique<ScriptStateFrame>(Classes.at(Object.GetClass())));
    }

    const ScriptFunctionScope& ClassOf(const UObject& Object) const override
    {
        return Classes.at(Object.GetClass()).Global.Functions;
    }

private:
    using Key = std::pair<std::size_t, std::size_t>;

    static ScriptStateNode BuildNode(FName Name, std::span<const ScriptFunctionSlot> Functions,
        const PackageState& State, const PackageScriptMetadata& Meta, const LinkerNameMap& Names)
    {
        ScriptStateNode Node{Name, {Functions}, State.ProbeMask, State.IgnoreMask, State.StateFlags, {}};
        constexpr std::uint16_t NoTable = 0xffff;
        const auto Program = Meta.Struct.Script;
        if (State.LabelTableOffset == NoTable)
            return Node;

        std::size_t Cursor = State.LabelTableOffset;
        const auto Word = [&] {
            if (Cursor > Program.size() || Program.size() - Cursor < 4)
                throw std::runtime_error("Truncated retail state label");
            std::uint32_t Word = 0;
            for (unsigned Shift = 0; Shift < 32; Shift += 8)
                Word |= std::to_integer<std::uint32_t>(Program[Cursor++]) << Shift;
            return Word;
        };
        for (;;)
        {
            const auto Index = std::bit_cast<std::int32_t>(Word());
            const auto Number = std::bit_cast<std::int32_t>(Word());
            const auto Offset = Word();
            const auto Label = Names.Resolve({Index, Number});
            if (Label == FName{})
                break;
            if (Offset >= State.LabelTableOffset)
                throw std::runtime_error("Retail state label points outside state code");
            Node.Labels.push_back({Label, Offset});
        }
        return Node;
    }

    std::map<const UClass*, ScriptStateClass> Classes;
    std::map<Key, ScriptStateNode> States;
};
}
