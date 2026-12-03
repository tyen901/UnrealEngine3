#include "PackageScriptIndex.h"

#include <limits>
#include <stdexcept>

namespace UE3::Core
{
namespace
{
constexpr std::uint64_t ParameterFlag = 0x80;
constexpr std::uint64_t ReturnFlag = 0x400;

PackageExportRef NextField(const PackageScriptField& Field)
{
    if (const auto* Decl = std::get_if<PackageScriptDeclaration>(&Field))
        return Decl->Field.Next;
    return std::get<PackageScriptMetadata>(Field).Struct.Field.Next;
}

const PackagePropertyDeclaration* GetProperty(const PackageScriptField& Field)
{
    const auto* Decl = std::get_if<PackageScriptDeclaration>(&Field);
    return Decl ? std::get_if<PackagePropertyDeclaration>(&Decl->Type) : nullptr;
}

bool IsFunction(const PackageScriptField& Field)
{
    const auto* Struct = std::get_if<PackageScriptMetadata>(&Field);
    return Struct && std::holds_alternative<PackageFunction>(Struct->Type);
}
}

PackageScriptIndex::PackageScriptIndex(const RetailPackage& Package)
{
    const auto& Exports = Package.ObjectTables().Exports;
    if (Exports.size() > static_cast<std::size_t>(std::numeric_limits<PackageExportRef>::max()))
        throw std::runtime_error("Too many exports for retail script references");
    FieldByExport.resize(Exports.size(), -1);

    for (std::size_t Index = 0; Index < Exports.size(); ++Index)
    {
        if (auto Struct = ReadRetailScriptMetadata(Package, Index))
            Fields.push_back({std::move(*Struct)});
        else if (auto Declaration = ReadRetailScriptDeclaration(Package, Index))
            Fields.push_back({std::move(*Declaration)});
        else
            continue;
        FieldByExport[Index] = static_cast<std::int32_t>(Fields.size() - 1);
    }

    std::vector<bool> Linked(Exports.size());
    for (std::size_t Owner = 0; Owner < Exports.size(); ++Owner)
    {
        if (FieldByExport[Owner] < 0)
            continue;
        auto& Row = Fields[static_cast<std::size_t>(FieldByExport[Owner])];
        const auto* Metadata = std::get_if<PackageScriptMetadata>(&Row.Metadata);
        if (!Metadata)
            continue;

        Row.ChildrenOffset = OrderedChildren.size();
        for (auto Child = Metadata->Struct.Children; Child != 0;)
        {
            const auto* ChildField = FindField(Child);
            if (!ChildField)
                throw std::runtime_error("Retail script child is not a local field");
            const auto ChildIndex = static_cast<std::size_t>(Child - 1);
            if (Exports[ChildIndex].OuterIndex != static_cast<PackageExportRef>(Owner + 1))
                throw std::runtime_error("Retail script child has the wrong outer");
            if (Linked[ChildIndex])
                throw std::runtime_error("Cyclic retail script field list");
            Linked[ChildIndex] = true;
            OrderedChildren.push_back(Child);
            Child = NextField(*ChildField);
        }
        Row.ChildrenCount = OrderedChildren.size() - Row.ChildrenOffset;

        if (!IsFunction(Row.Metadata))
            continue;

        bool HasLocal = false;
        for (const auto Child : Children(Row))
        {
            const auto* Property = GetProperty(*FindField(Child));
            if (!Property)
                throw std::runtime_error("Retail function child is not a property");
            if ((Property->Flags & ParameterFlag) == 0)
            {
                HasLocal = true;
                continue;
            }
            if (HasLocal || Row.ReturnValue != 0)
                throw std::runtime_error("Invalid retail function parameter order");
            if ((Property->Flags & ReturnFlag) != 0)
                Row.ReturnValue = Child;
            else
                ++Row.ParameterCount;
        }
    }
}

const PackageScriptIndex::FieldRow* PackageScriptIndex::FindRow(PackageExportRef Export) const
{
    if (Export <= 0 || static_cast<std::size_t>(Export) > FieldByExport.size())
        return nullptr;
    const auto Row = FieldByExport[static_cast<std::size_t>(Export - 1)];
    return Row < 0 ? nullptr : &Fields[static_cast<std::size_t>(Row)];
}

const PackageScriptField* PackageScriptIndex::FindField(PackageExportRef Export) const
{
    const auto* Row = FindRow(Export);
    return Row ? &Row->Metadata : nullptr;
}

std::span<const PackageExportRef> PackageScriptIndex::Children(const FieldRow& Row) const
{
    return std::span(OrderedChildren).subspan(Row.ChildrenOffset, Row.ChildrenCount);
}

std::span<const PackageExportRef> PackageScriptIndex::Children(PackageExportRef Owner) const
{
    const auto* Row = FindRow(Owner);
    return Row ? Children(*Row) : std::span<const PackageExportRef>();
}

std::optional<PackageFunctionFields> PackageScriptIndex::FunctionFields(PackageExportRef Function) const
{
    const auto* Row = FindRow(Function);
    if (!Row || !IsFunction(Row->Metadata))
        return std::nullopt;
    const auto Fields = Children(*Row);
    return PackageFunctionFields{Fields.first(Row->ParameterCount), Row->ReturnValue,
        Fields.subspan(Row->ParameterCount + (Row->ReturnValue != 0 ? 1u : 0u))};
}
}
