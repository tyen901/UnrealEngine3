#pragma once

#include <cstddef>
#include <span>

namespace UE3::Core
{
bool DecodeRetailLzoBlock(std::span<const std::byte> Input, std::span<std::byte> Output);
}
