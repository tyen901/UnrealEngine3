#pragma once

#include "PackageObjectTables.h"
#include "UnName.h"

namespace UE3::Core
{
struct NameLoadContext
{
    bool Client;
    bool Server;
    bool Editor;
};

class LinkerNameMap
{
public:
    LinkerNameMap(NamePool& Pool, std::span<const PackageNameEntry> Entries, NameLoadContext Context);
    FName Resolve(PackageNameRef Name) const;

private:
    std::vector<FName> Names;
};
}
