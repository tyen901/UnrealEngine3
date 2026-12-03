#pragma once

#include "ScriptReceiver.h"

#include <type_traits>

namespace UE3::Core
{
template<class Body, class... Arguments>
decltype(auto) CallFinalFunction(Body Function, const ScriptReceiver& Receiver, Arguments... Values)
{
    if constexpr (std::is_invocable_v<Body, Arguments..., const ScriptReceiver&>)
        return Function(Values..., Receiver);
    else
        return Function(Values...);
}
}
