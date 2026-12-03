#pragma once

#include "UnName.h"

#include <string_view>

namespace UE3::Core
{
class UObject;

enum class ScriptStateWarningKind { StateNotFound, LabelNotFound };

struct ScriptStateWarning
{
    ScriptStateWarningKind Kind;
    FName State{};
    FName Label{};
};

class ScriptStateWarningSink
{
public:
    virtual ~ScriptStateWarningSink() = default;
    virtual void GotoStateWarning(const UObject& Receiver, const ScriptStateWarning& Warning) = 0;
};

class ScriptWarningSink
{
public:
    virtual ~ScriptWarningSink() = default;
    virtual void AccessedNone(std::u16string_view SourceProperty) = 0;
};
}
