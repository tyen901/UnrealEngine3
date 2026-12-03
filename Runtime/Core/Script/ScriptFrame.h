#pragma once

#include "ScriptReceiver.h"

#include <cstddef>
#include <cstdint>
#include <span>
#include <variant>

namespace UE3::Core
{
enum class ScalarScriptToken : std::uint16_t
{
    LocalVariable = 0x00,
    InstanceVariable = 0x01,
    Return = 0x04,
    Jump = 0x06,
    JumpIfNot = 0x07,
    Nothing = 0x0b,
    Let = 0x0f,
    LetBool = 0x14,
    EndFunctionParameters = 0x16,
    Self = 0x17,
    Skip = 0x18,
    VirtualFunction = 0x1b,
    FinalFunction = 0x1c,
    IntConstant = 0x1d,
    FloatConstant = 0x1e,
    NameConstant = 0x21,
    ByteConstant = 0x24,
    IntZero = 0x25,
    IntOne = 0x26,
    True = 0x27,
    False = 0x28,
    NoObject = 0x2a,
    IntConstantByte = 0x2c,
    BoolVariable = 0x2d,
    PrimitiveCast = 0x38,
    DebugInfo = 0x41,
    EmptyParameter = 0x4a
};

struct ScriptDebugRecord
{
    std::int32_t Line;
    std::int32_t Position;
    std::uint8_t Operation;
};

class ScriptDebugSink
{
public:
    virtual ~ScriptDebugSink() = default;
    virtual void OnDebugRecord(const ScriptDebugRecord& Record) = 0;
};

class ScriptFrame
{
public:
    explicit ScriptFrame(std::span<const std::uint8_t> Code, ScriptDebugSink* Debug = nullptr)
        : Code(Code), Debug(Debug) {}
    ScriptFrame(std::span<const std::uint8_t> Code, ScriptScalarStorage& Locals, ScriptDebugSink* Debug = nullptr)
        : Code(Code), Debug(Debug), Locals(&Locals) {}

    ScriptFrame(std::span<const std::uint8_t> Code, ScriptReceiver& Receiver,
        ScriptScalarStorage* Locals = nullptr, ScriptDebugSink* Debug = nullptr)
        : Code(Code), Debug(Debug), Locals(Locals), Receiver(&Receiver) {}

    ScriptScalarValue StepScalar();
    ScriptScalarValue RunScalarFunction();
    std::size_t Offset() const noexcept { return Cursor; }
    static std::uint16_t ReadDispatchIndex(std::span<const std::uint8_t>& Code);

private:
    std::uint8_t ReadByte();
    std::uint16_t ReadShort();
    std::uint32_t ReadWord();
    std::int32_t ReadIntOperand();
    float ReadFloatOperand();
    bool ReadBoolOperand();
    UObject* ReadObjectOperand();
    bool ReadShortCircuitOperand(bool Left, bool SkipWhen);
    ScriptReceiver& GetReceiver() const;
    ScriptPropertyAddress ReadProperty(ScalarScriptToken Access);
    void AssignScalar(bool IsBoolean);
    void FinishNativeParameters();
    void JumpTo(std::uint16_t Target);
    void ConsumeDebugInfo();

    std::span<const std::uint8_t> Code;
    std::size_t Cursor = 0;
    ScriptDebugSink* Debug;
    ScriptScalarStorage* Locals = nullptr;
    ScriptReceiver* Receiver = nullptr;
};
}
