#pragma once

#include "ScriptScalarLocals.h"

namespace UE3::Core
{
struct ScriptScalarCast
{
    ScriptPropertyType Source;
    ScriptPropertyType Destination;
    ScriptScalarValue (*Convert)(const ScriptScalarValue&);
};

const ScriptScalarCast* FindScalarCast(std::uint8_t Index) noexcept;
}
