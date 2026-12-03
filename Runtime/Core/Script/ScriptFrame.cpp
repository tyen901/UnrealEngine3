#include "ScriptFrame.h"

#include "NativeObjectOperators.h"
#include "ScriptScalarCast.h"
#include "UnScriptScalar.h"

#include <bit>
#include <stdexcept>

namespace UE3::Core
{
namespace
{
constexpr std::uint8_t FirstExtendedNative = 0x60;
constexpr std::uint8_t FirstDirectNative = 0x70;
constexpr std::uint32_t DebugRecordVersion = 100;
constexpr std::size_t DebugRecordBytes = 14;

constexpr std::uint8_t Byte(ScalarScriptToken Token) noexcept
{
    return static_cast<std::uint8_t>(Token);
}
}

std::uint16_t ScriptFrame::ReadDispatchIndex(std::span<const std::uint8_t>& Code)
{
    if (Code.empty())
        throw std::runtime_error("Truncated retail script token");
    const auto Opcode = Code.front();
    Code = Code.subspan(1);
    if (Opcode < FirstExtendedNative || Opcode >= FirstDirectNative)
        return Opcode;
    if (Code.empty())
        throw std::runtime_error("Truncated retail extended native token");
    const auto Index = static_cast<std::uint16_t>(
        ((static_cast<unsigned>(Opcode) - FirstExtendedNative) << 8) | Code.front());
    Code = Code.subspan(1);
    return Index;
}

std::uint8_t ScriptFrame::ReadByte()
{
    if (Cursor == Code.size())
        throw std::runtime_error("Truncated retail script operand");
    return Code[Cursor++];
}

std::uint16_t ScriptFrame::ReadShort()
{
    if (Code.size() - Cursor < sizeof(std::uint16_t))
        throw std::runtime_error("Truncated retail script branch offset");
    const auto Low = ReadByte();
    return static_cast<std::uint16_t>(Low | (static_cast<unsigned>(ReadByte()) << 8));
}

std::uint32_t ScriptFrame::ReadWord()
{
    if (Code.size() - Cursor < sizeof(std::uint32_t))
        throw std::runtime_error("Truncated retail script word");
    std::uint32_t Word = 0;
    for (unsigned Shift = 0; Shift != 32; Shift += 8)
        Word |= static_cast<std::uint32_t>(ReadByte()) << Shift;
    return Word;
}

std::int32_t ScriptFrame::ReadIntOperand()
{
    const auto Value = StepScalar();
    if (const auto* Integer = std::get_if<std::int32_t>(&Value))
        return *Integer;
    throw std::runtime_error("Expected integer retail script argument");
}

float ScriptFrame::ReadFloatOperand()
{
    const auto Value = StepScalar();
    if (const auto* Float = std::get_if<float>(&Value))
        return *Float;
    throw std::runtime_error("Expected float retail script argument");
}

bool ScriptFrame::ReadBoolOperand()
{
    const auto Value = StepScalar();
    if (const auto* Boolean = std::get_if<bool>(&Value))
        return *Boolean;
    throw std::runtime_error("Expected Boolean retail script argument");
}

UObject* ScriptFrame::ReadObjectOperand()
{
    const auto Value = StepScalar();
    if (const auto* Object = std::get_if<UObject*>(&Value))
        return *Object;
    throw std::runtime_error("Expected object retail script argument");
}

bool ScriptFrame::ReadShortCircuitOperand(bool Left, bool SkipWhen)
{
    if (ReadByte() != Byte(ScalarScriptToken::Skip))
        throw std::runtime_error("Missing retail short-circuit marker");
    const auto SkipSize = ReadShort();
    if (SkipSize < 2 || SkipSize > Code.size() - Cursor)
        throw std::runtime_error("Invalid retail Boolean skip size");
    const auto End = Cursor + SkipSize;
    if (Left == SkipWhen)
    {
        Cursor = End;
        return Left;
    }
    const auto Right = ReadBoolOperand();
    if (ReadByte() != Byte(ScalarScriptToken::EndFunctionParameters) || Cursor != End)
        throw std::runtime_error("Invalid retail Boolean parameter boundary");
    return Right;
}

ScriptReceiver& ScriptFrame::GetReceiver() const
{
    if (!Receiver)
        throw std::runtime_error("Retail script has no receiver");
    return *Receiver;
}

ScriptPropertyAddress ScriptFrame::ReadProperty(ScalarScriptToken Access)
{
    if (Access == ScalarScriptToken::InstanceVariable)
        return GetReceiver().Resolve(ReadWord());
    if (Access != ScalarScriptToken::LocalVariable)
        throw std::runtime_error("Expected a linked retail scalar property");
    if (!Locals)
        throw std::runtime_error("Retail script has no linked locals");
    return {*Locals, Locals->Resolve(ReadWord())};
}

void ScriptFrame::AssignScalar(bool IsBoolean)
{
    auto Access = static_cast<ScalarScriptToken>(ReadByte());
    if (Access == ScalarScriptToken::BoolVariable)
        Access = static_cast<ScalarScriptToken>(ReadByte());
    auto Target = ReadProperty(Access);
    if ((Target.Binding.Type == ScriptPropertyType::Bool) != IsBoolean)
        throw std::runtime_error("Retail scalar assignment opcode does not match property");
    Target.Assign([&] { return StepScalar(); });
}

void ScriptFrame::FinishNativeParameters()
{
    if (ReadByte() != Byte(ScalarScriptToken::EndFunctionParameters))
        throw std::runtime_error("Missing retail native parameter terminator");
    ConsumeDebugInfo();
}

void ScriptFrame::ConsumeDebugInfo()
{
    if (Cursor == Code.size() || Code[Cursor] != Byte(ScalarScriptToken::DebugInfo))
        return;
    if (Code.size() - Cursor < 5)
        throw std::runtime_error("Truncated retail script debug version");
    const auto DebugStart = Cursor;
    ++Cursor;
    if (ReadWord() != DebugRecordVersion)
    {
        Cursor = DebugStart;
        return;
    }
    if (Code.size() - DebugStart < DebugRecordBytes)
        throw std::runtime_error("Truncated retail script debug record");
    const ScriptDebugRecord Record{
        std::bit_cast<std::int32_t>(ReadWord()), std::bit_cast<std::int32_t>(ReadWord()), ReadByte()};
    if (Debug)
        Debug->OnDebugRecord(Record);
}

ScriptScalarValue ScriptFrame::StepScalar()
{
    auto Tail = Code.subspan(Cursor);
    const auto Index = ReadDispatchIndex(Tail);
    Cursor = Code.size() - Tail.size();
    switch (static_cast<ScalarScriptToken>(Index))
    {
    case ScalarScriptToken::LocalVariable:
    case ScalarScriptToken::InstanceVariable:
        return ReadProperty(static_cast<ScalarScriptToken>(Index)).Read();
    case ScalarScriptToken::Self:
        return &GetReceiver().Self;
    case ScalarScriptToken::BoolVariable:
    {
        const auto Address = ReadProperty(static_cast<ScalarScriptToken>(ReadByte()));
        if (Address.Binding.Type != ScriptPropertyType::Bool)
            throw std::runtime_error("Retail bool reference does not name a bool property");
        return Address.Read();
    }
    case ScalarScriptToken::IntConstant:
        return std::bit_cast<std::int32_t>(ReadWord());
    case ScalarScriptToken::FloatConstant:
        return std::bit_cast<float>(ReadWord());
    case ScalarScriptToken::ByteConstant:
        return ReadByte();
    case ScalarScriptToken::IntZero:
        return std::int32_t{0};
    case ScalarScriptToken::IntOne:
        return std::int32_t{1};
    case ScalarScriptToken::IntConstantByte:
        return static_cast<std::int32_t>(ReadByte());
    case ScalarScriptToken::PrimitiveCast:
    {
        const auto* Cast = FindScalarCast(ReadByte());
        if (!Cast)
            throw std::runtime_error("Unimplemented retail primitive conversion");
        return Cast->Convert(StepScalar());
    }
    case ScalarScriptToken::NoObject:
        return static_cast<UObject*>(nullptr);
    case ScalarScriptToken::True:
        return true;
    case ScalarScriptToken::False:
        return false;
    default:
        break;
    }

    if (const auto Unary = FindNativeBoolUnaryOperator(Index))
    {
        const auto Operand = ReadBoolOperand();
        FinishNativeParameters();
        return Unary(Operand);
    }
    switch (static_cast<NativeBoolOperator>(Index))
    {
    case NativeBoolOperator::And:
        return ReadShortCircuitOperand(ReadBoolOperand(), false);
    case NativeBoolOperator::Or:
        return ReadShortCircuitOperand(ReadBoolOperand(), true);
    default:
        break;
    }
    if (const auto Binary = FindNativeBoolBinaryOperator(Index))
    {
        const auto Left = ReadBoolOperand();
        const auto Right = ReadBoolOperand();
        FinishNativeParameters();
        return Binary(Left, Right);
    }

    switch (const auto Op = static_cast<NativeObjectOperator>(Index))
    {
    case NativeObjectOperator::Equal:
    case NativeObjectOperator::NotEqual:
    {
        const auto* Left = ReadObjectOperand();
        const auto* Right = ReadObjectOperand();
        FinishNativeParameters();
        return Op == NativeObjectOperator::Equal ? Left == Right : Left != Right;
    }
    default:
        break;
    }
    if (const auto Unary = FindNativeFloatUnaryOperator(Index))
    {
        const auto Operand = ReadFloatOperand();
        FinishNativeParameters();
        return Unary(Operand);
    }
    if (const auto* Binary = FindNativeFloatBinaryOperator(Index))
    {
        const auto Left = ReadFloatOperand();
        const auto Right = ReadFloatOperand();
        FinishNativeParameters();
        return std::visit([](auto Value) -> ScriptScalarValue { return Value; }, Binary->Evaluate(Left, Right));
    }
    if (const auto Op = FindNativeIntBinaryOperator(Index))
    {
        const auto Left = ReadIntOperand();
        const auto Right = ReadIntOperand();
        FinishNativeParameters();
        return std::visit([](auto Value) -> ScriptScalarValue { return Value; }, Op(Left, Right));
    }
    throw std::runtime_error("Unimplemented retail scalar script dispatch");
}

void ScriptFrame::JumpTo(std::uint16_t Target)
{
    if (Target >= Code.size())
        throw std::runtime_error("Retail script branch target exceeds function");
    Cursor = Target;
}

ScriptScalarValue ScriptFrame::RunScalarFunction()
{
    for (;;)
    {
        switch (static_cast<ScalarScriptToken>(ReadByte()))
        {
        case ScalarScriptToken::Return:
        {
            const auto Result = StepScalar();
            ConsumeDebugInfo();
            return Result;
        }
        case ScalarScriptToken::Jump:
            JumpTo(ReadShort());
            break;
        case ScalarScriptToken::JumpIfNot:
        {
            const auto Target = ReadShort();
            const auto Condition = StepScalar();
            if (const auto* Boolean = std::get_if<bool>(&Condition))
            {
                if (!*Boolean)
                    JumpTo(Target);
            }
            else
                throw std::runtime_error("Retail scalar branch requires boolean result");
            break;
        }
        case ScalarScriptToken::Nothing:
            break;
        case ScalarScriptToken::Let:
            AssignScalar(false);
            break;
        case ScalarScriptToken::LetBool:
            AssignScalar(true);
            break;
        default:
            --Cursor;
            static_cast<void>(StepScalar());
            break;
        }
    }
}
}
