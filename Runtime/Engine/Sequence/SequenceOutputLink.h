#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace UE3::Engine
{
class SequenceOp;

struct SequenceLink
{
    bool HasImpulse = false;
    bool Disabled = false;
    bool DisabledInEditor = false;
    float ActivateDelay = 0.0f;

    bool Activate(bool IsEditor) noexcept;
};

using SequenceInputLink = SequenceLink;

struct SequenceConnection
{
    SequenceOp* LinkedOp;
    std::int32_t InputLinkIdx;
};

struct SequenceOutputLink : SequenceLink
{
    std::vector<SequenceConnection> Links;
    std::u16string LinkDesc{};
};
}
