#include "PackageScalarProperty.h"

#include "PackageFieldReader.h"

#include <stdexcept>

namespace UE3::Core
{
PackageScalarProperty Detail::ReadRetailScalarItem(const RetailPackage& Package,
    std::u16string_view Type, FMemoryReader& Reader, bool NamedByte)
{
    if (Type == u"IntProperty")
        return Reader.Read<std::int32_t>();
    if (Type == u"FloatProperty")
        return Reader.Read<float>();
    if (Type == u"StrProperty")
        return Reader.ReadString();
    if (Type == u"NameProperty" || (Type == u"ByteProperty" && NamedByte))
        return ReadFieldName(Package, Reader);
    if (Type == u"ByteProperty")
        return Reader.Read<std::uint8_t>();
    if (Type == u"BoolProperty")
        return Reader.Read<std::uint8_t>() != 0;
    if (Type == u"ObjectProperty" || Type == u"ClassProperty" || Type == u"ComponentProperty" ||
        Type == u"InterfaceProperty")
    {
        const auto& Tables = Package.ObjectTables();
        const auto Index = Reader.Read<std::int32_t>();
        if (std::int64_t(Index) > std::int64_t(Tables.Exports.size()) ||
            std::int64_t(Index) < -std::int64_t(Tables.Imports.size()))
            throw std::runtime_error("Retail scalar references a missing package object");
        return PackageObjectReference{Index};
    }
    throw std::runtime_error("Property is not an implemented retail scalar type");
}

PackageScalarProperty ReadRetailScalarProperty(const RetailPackage& Package,
    const PackagePropertyTag& Tag)
{
    const auto& Tables = Package.ObjectTables();
    if (Tag.Type.Index < 0 || Tag.Type.Number != 0)
        throw std::runtime_error("Invalid retail property type");
    const auto& Type = Tables.Names.at(static_cast<std::size_t>(Tag.Type.Index)).Text;
    FMemoryReader Reader(Tag.Payload, true);
    if (Type == u"BoolProperty" && (!Tag.Boolean || Reader.Remaining() != 0))
        throw std::runtime_error("Invalid retail inline bool property");
    auto Value = Type == u"BoolProperty" ? PackageScalarProperty(*Tag.Boolean) :
        Detail::ReadRetailScalarItem(Package, Type, Reader, Reader.Remaining() != 1);
    if (Reader.Remaining() != 0)
        throw std::runtime_error("Retail scalar property has unaccounted bytes");
    return Value;
}
}
