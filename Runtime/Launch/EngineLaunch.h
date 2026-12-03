#pragma once

#include <string_view>

namespace UE3::Launch
{
enum class EngineClassKind { GameEngine, UnrealEdEngine };

class EngineInstance
{
public:
    virtual ~EngineInstance() = default;
    virtual void DisableSound() = 0;
    virtual void Init(std::wstring_view Arguments) = 0;
};

class EngineClassObjects
{
public:
    virtual ~EngineClassObjects() = default;
    virtual EngineInstance& ConstructConfiguredEngine(EngineClassKind Base) = 0;
};

struct EngineInstances
{
    EngineInstance* Engine = nullptr;
    EngineInstance* Editor = nullptr;
    EngineInstance* UnrealEd = nullptr;
};

void ConstructLaunchEngine(EngineInstances& Globals, EngineClassObjects& Objects, std::wstring_view Arguments,
                           bool IsEditor, bool Benchmarking);
}
