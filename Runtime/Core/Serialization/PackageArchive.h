#pragma once

#include "PackageFileSummary.h"

namespace UE3::Core
{
using LzoBlockDecoder = bool (*)(std::span<const std::byte> Input, std::span<std::byte> Output);

struct PackageArchive
{
    PackageFileSummary Summary;
    std::vector<std::byte> Data;
};

PackageArchive OpenRetailPackageArchive(std::span<const std::byte> File, LzoBlockDecoder Decode);
}
