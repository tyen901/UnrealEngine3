#pragma once

#include "PackageScriptDeclaration.h"
#include "PackageScriptMetadata.h"

#include <cstdint>
#include <span>
#include <variant>
#include <vector>

namespace UE3::Core
{
using PackageScriptField = std::variant<PackageScriptMetadata, PackageScriptDeclaration>;
using PackageExportRef = std::int32_t;

struct PackageFunctionFields
{
    std::span<const PackageExportRef> Parameters;
    PackageExportRef ReturnValue;
    std::span<const PackageExportRef> Locals;
};

class PackageScriptIndex
{
public:
    // Script and default-value spans borrow the package archive.
    explicit PackageScriptIndex(const RetailPackage& Package);
    PackageScriptIndex(RetailPackage&&) = delete;
    PackageScriptIndex(const RetailPackage&&) = delete;

    const PackageScriptField* FindField(PackageExportRef Export) const;
    std::span<const PackageExportRef> Children(PackageExportRef Owner) const;
    std::optional<PackageFunctionFields> FunctionFields(PackageExportRef Function) const;

private:
    struct FieldRow
    {
        PackageScriptField Metadata;
        std::size_t ChildrenOffset = 0;
        std::size_t ChildrenCount = 0;
        std::size_t ParameterCount = 0;
        PackageExportRef ReturnValue = 0;
    };

    const FieldRow* FindRow(PackageExportRef Export) const;
    std::span<const PackageExportRef> Children(const FieldRow& Row) const;
    std::vector<std::int32_t> FieldByExport;
    std::vector<FieldRow> Fields;
    std::vector<PackageExportRef> OrderedChildren;
};
}
