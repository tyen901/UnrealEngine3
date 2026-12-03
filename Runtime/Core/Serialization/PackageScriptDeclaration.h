#pragma once

#include "PackageField.h"
#include "RetailPackage.h"

#include <optional>
#include <variant>

namespace UE3::Core
{
enum class PackagePrimitiveProperty
{
    Bool,
    Float,
    Int,
    String,
    Name
};

struct PackageByteDeclaration { std::int32_t Enum; };
struct PackageObjectDeclaration { std::int32_t Class; };
struct PackageComponentDeclaration { std::int32_t Class; };
struct PackageClassDeclaration { std::int32_t Class; std::int32_t MetaClass; };
struct PackageStructDeclaration { std::int32_t Struct; };
struct PackageArrayDeclaration { std::int32_t Inner; };
struct PackageMapDeclaration { std::int32_t Key; std::int32_t Value; };
struct PackageInterfaceDeclaration { std::int32_t Class; };
struct PackageDelegateDeclaration { std::int32_t Signature; std::int32_t SourceFunction; };

using PackageDeclaredType = std::variant<PackagePrimitiveProperty, PackageByteDeclaration,
    PackageObjectDeclaration, PackageComponentDeclaration, PackageClassDeclaration,
    PackageStructDeclaration, PackageArrayDeclaration, PackageMapDeclaration,
    PackageInterfaceDeclaration, PackageDelegateDeclaration>;

struct PackagePropertyDeclaration
{
    std::int32_t ArrayDimension;
    std::uint64_t Flags;
    PackageNameRef Category;
    std::int32_t ArraySizeEnum;
    std::optional<std::uint16_t> ReplicationOffset;
    PackageDeclaredType Type;
};

struct PackageEnumDeclaration { std::vector<PackageNameRef> Values; };
struct PackageConstantDeclaration { std::u16string Literal; };

struct PackageScriptDeclaration
{
    std::int32_t NetIndex;
    PackageField Field;
    std::variant<PackagePropertyDeclaration, PackageEnumDeclaration, PackageConstantDeclaration> Type;
};

std::optional<PackageScriptDeclaration> ReadRetailScriptDeclaration(const RetailPackage& Package,
    std::size_t ExportIndex);
}
