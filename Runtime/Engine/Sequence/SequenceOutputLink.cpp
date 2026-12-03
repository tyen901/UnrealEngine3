#include "SequenceOutputLink.h"

namespace UE3::Engine
{
bool SequenceLink::Activate(bool IsEditor) noexcept
{
    if (Disabled || (IsEditor && DisabledInEditor))
        return false;
    HasImpulse = true;
    return true;
}
}
