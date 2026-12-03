#include "RetailLzoDecoder.h"

#include "lzokay.hpp"

namespace UE3::Core
{
bool DecodeRetailLzoBlock(std::span<const std::byte> Input, std::span<std::byte> Output)
{
    if (Output.empty())
        return false;
    std::size_t Written = 0;
    const auto Result = lzokay::decompress(reinterpret_cast<const std::uint8_t*>(Input.data()),
        Input.size(), reinterpret_cast<std::uint8_t*>(Output.data()), Output.size(), Written);
    return Result == lzokay::EResult::Success && Written == Output.size();
}
}
