#include "LinkerNameMap.h"

namespace UE3::Core
{
LinkerNameMap::LinkerNameMap(NamePool& Pool, std::span<const PackageNameEntry> Entries, NameLoadContext Context)
{
    constexpr std::uint64_t LoadForClient = 0x0001000000000000ull;
    constexpr std::uint64_t LoadForServer = 0x0002000000000000ull;
    constexpr std::uint64_t LoadForEdit = 0x0004000000000000ull;
    const auto Mask = (Context.Client ? LoadForClient : 0) | (Context.Server ? LoadForServer : 0) |
        (Context.Editor ? LoadForEdit : 0);

    Names.reserve(Entries.size());
    for (const auto& Entry : Entries)
        Names.push_back((Entry.Flags & Mask) != 0 ? Pool.Make(Entry.Text, 0, FindName::Add, false) : FName{});
}

FName LinkerNameMap::Resolve(PackageNameRef Name) const
{
    const auto Base = Names.at(static_cast<std::size_t>(Name.Index));
    return Base != FName{} ? FName{Base.Index, Name.Number} : Base;
}
}
