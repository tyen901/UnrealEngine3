#pragma once

#include "PackageField.h"
#include "PackagePropertyTags.h"

#include <optional>
#include <variant>

namespace UE3::Core
{
struct PackageStruct
{
    std::int32_t NetIndex;
    PackageField Field;
    std::int32_t ScriptText;
    std::int32_t Children;
    std::int32_t CppText;
    std::int32_t Line;
    std::int32_t TextPosition;
    std::span<const std::byte> Script;
};

struct PackageFunction
{
    std::uint16_t NativeIndex;
    std::uint8_t OperatorPrecedence;
    std::uint32_t FunctionFlags;
    std::optional<std::uint16_t> ReplicationOffset;
    PackageNameRef FriendlyName;
};

struct PackageStateFunction
{
    PackageNameRef Name;
    std::int32_t Function;
};

struct PackageState
{
    std::uint64_t ProbeMask;
    std::uint64_t IgnoreMask;
    std::uint16_t LabelTableOffset;
    std::uint32_t StateFlags;
    std::vector<PackageStateFunction> Functions;
};

struct PackageComponentTemplate
{
    PackageNameRef Name;
    std::int32_t TemplateObject;
};

struct PackageImplementedInterface
{
    std::int32_t Class;
    std::int32_t VTableProperty;
};

struct PackageClass
{
    PackageState State;
    std::uint32_t ClassFlags;
    std::uint8_t SerializedClassByte;
    std::int32_t WithinClass;
    PackageNameRef ConfigName;
    std::vector<PackageNameRef> HiddenCategories;
    std::vector<PackageComponentTemplate> ComponentTemplates;
    std::vector<PackageImplementedInterface> Interfaces;
    std::vector<PackageNameRef> ExpandedCategories;
    std::int32_t ClassDefaultObject;
};

struct PackageScriptStruct
{
    std::uint32_t StructFlags;
    PackagePropertyList Defaults;
};

struct PackageScriptMetadata
{
    PackageStruct Struct;
    std::variant<PackageFunction, PackageState, PackageClass, PackageScriptStruct> Type;
};

std::optional<PackageScriptMetadata> ReadRetailScriptMetadata(const RetailPackage& Package,
    std::size_t ExportIndex);
}
