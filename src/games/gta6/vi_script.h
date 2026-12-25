#pragma once
#include <array>
#include <cstdint>
#include <cstring>
#include <optional>

namespace shvi::gta6::script {

inline constexpr std::uint16_t kXboxOpcodeMul = 0x3315;
inline constexpr std::uint32_t kCaseCount = 530;
inline constexpr std::uint16_t kCaseCallFar = 133;
inline constexpr std::uint16_t kCaseCallFarShort = 134;
inline constexpr std::uint16_t kCaseTypeMethodCall = 138;
inline constexpr std::uint16_t kCaseNativeCall = 139;
inline constexpr std::uint16_t kCaseDelegateInvoke = 140;
inline constexpr std::uint16_t kCaseCastProgramType = 141;
inline constexpr std::uint16_t kCaseCastBuiltinType = 142;
inline constexpr std::uint16_t kCaseReturn = 144;
inline constexpr std::uint16_t kCaseJump = 156;
inline constexpr std::uint16_t kCaseJumpShort = 157;
inline constexpr std::uint16_t kCaseSwitch = 158;
inline constexpr std::uint16_t kCaseTailJump = 505;

struct OperandKeys {
    std::array<std::uint8_t, 8> a;
    std::array<std::uint8_t, 8> b;
    std::uint8_t mul;
};
inline constexpr OperandKeys kXboxKeys{{0x85, 0x94, 0xA7, 0xB6, 0xC1, 0xD0, 0xE3, 0xF2},
                                       {0x0D, 0x1C, 0x2F, 0x3E, 0x49, 0x58, 0x6B, 0x7A},
                                       0x6D};

constexpr std::uint16_t OpcodeCase(std::uint16_t raw, std::uint16_t mul) {
    return static_cast<std::uint16_t>(raw * mul);
}

constexpr std::uint32_t InverseModPow2(std::uint32_t odd) {
    std::uint32_t x = odd;
    for (int i = 0; i < 5; ++i) x *= 2u - odd * x;
    return x;
}
constexpr std::uint8_t InverseMod256(std::uint8_t odd) { return static_cast<std::uint8_t>(InverseModPow2(odd)); }

constexpr std::uint16_t RawOpcode(std::uint16_t caseId, std::uint16_t mul) {
    return static_cast<std::uint16_t>(caseId * static_cast<std::uint16_t>(InverseModPow2(mul)));
}

constexpr std::uint64_t DecodeBlock(std::uint64_t raw, const std::array<std::uint8_t, 8>& key, std::uint8_t mul) {
    std::uint64_t out = 0;
    for (int i = 0; i < 8; ++i) {
        auto b = static_cast<std::uint8_t>(raw >> (8 * i)) ^ key[static_cast<std::size_t>(i)];
        out |= static_cast<std::uint64_t>(static_cast<std::uint8_t>(b * mul)) << (8 * i);
    }
    return out;
}

constexpr std::uint64_t EncodeBlock(std::uint64_t value, const std::array<std::uint8_t, 8>& key, std::uint8_t mul) {
    const std::uint8_t inv = InverseMod256(mul);
    std::uint64_t out = 0;
    for (int i = 0; i < 8; ++i) {
        auto b = static_cast<std::uint8_t>(static_cast<std::uint8_t>(value >> (8 * i)) * inv) ^
                 key[static_cast<std::size_t>(i)];
        out |= static_cast<std::uint64_t>(static_cast<std::uint8_t>(b)) << (8 * i);
    }
    return out;
}

enum class CaseKind : std::uint8_t { Seq, Branch, Jump, Switch, Call, Return, Native, TailJump };

namespace detail {
inline constexpr CaseKind S = CaseKind::Seq, B = CaseKind::Branch, J = CaseKind::Jump, W = CaseKind::Switch,
                          C = CaseKind::Call, R = CaseKind::Return, N = CaseKind::Native, T = CaseKind::TailJump;
inline constexpr std::array<std::uint8_t, kCaseCount> kCaseLength{{
     2,  3,  2,  2,  2,  2,  2,  4,  4,  3,  4,  3,  3,  2,  2,  2,
     2,  2,  2,  2,  4,  4,  3,  3,  2,  2,  2,  2,  2,  2,  2,  4,
     3,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  3,  6,  6,
    10,  6, 18,  3,  6,  2,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,
     4,  3,  3,  3,  3,  3,  3,  3,  4,  4,  4,  4,  4,  4,  4,  5,
     3,  3,  3,  3,  3,  3,  3,  3,  4,  3,  4,  4,  4,  4,  4,  4,
     5,  4,  3,  3,  3,  3,  3,  3,  4,  4,  4,  3,  3,  3,  3,  3,
     4,  3,  3,  3,  3,  3,  4,  4,  4,  4,  4,  4,  4,  5,  7,  7,
     2,  3,  3,  3,  4,  7,  5,  8,  6,  5,  4,  8,  6,  7,  4,  3,
     2,  2,  3,  3,  2,  3,  6,  7,  2,  6,  2,  2,  6,  3, 10,  6,
     3,  6,  6,  3,  6,  6,  6,  6,  6,  6,  6,  6,  6,  6,  6,  6,
     6,  6,  6,  6,  6,  6,  6,  6,  6,  6,  6,  6,  6,  6,  6,  6,
     6,  6,  6,  6,  6,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,
     2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,
     2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  4, 10, 18,  2,  2,  2,
     2,  2,  2,  4,  2,  2,  2,  2,  2,  3,  2,  2,  2,  2,  2,  2,
     2,  2,  2,  3,  3,  3,  3,  3,  3,  2,  3,  3,  3,  3,  3,  3,
     2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,
     2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,
     2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,
     2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,
     2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,
     2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  4,
     4,  4,  3,  6,  2,  4,  7,  6,  3,  4,  4,  6,  2,  2,  2,  2,
     2,  2,  2,  2,  2,  2,  2,  2,  3,  4,  6,  4,  4,  6,  6,  9,
     8,  4,  5,  4,  4,  4,  4,  4,  4,  6,  4,  6,  6,  6,  6,  6,
     6,  8,  4,  4,  4,  4,  4,  4,  6,  4,  7,  7,  7,  7,  7,  7,
     9,  7,  4,  4,  4,  4,  4,  6,  4,  4,  4,  4,  4,  6,  7,  7,
     7,  7,  9,  7,  7,  7,  7,  7,  7,  9,  7,  9,  2,  6,  6,  6,
     6,  4,  4,  2,  3,  2,  3,  3,  3,  2,  2,  2,  2,  2,  2,  2,
     2,  2,  2,  2,  2,  2,  2,  2,  2, 14,  3,  3,  3,  3,  3,  3,
     3,  3,  3,  3,  3,  7,  7,  4,  7, 14,  2,  7,  7,  8,  8,  4,
     4,  4,  4,  2,  6,  8,  7,  7,  6,  2,  6,  6,  2,  2,  2,  6,
     6,  7,
}};

inline constexpr std::array<CaseKind, kCaseCount> kCaseKind{{
    S, S, S, S, S, S, S, S, S, S, S, S, S, S, S, S,
    S, S, S, S, S, S, S, S, S, S, S, S, S, S, S, S,
    S, S, S, S, S, S, S, S, S, S, S, S, S, S, S, S,
    S, S, S, S, S, S, S, S, S, S, S, S, S, S, S, S,
    S, S, S, S, S, S, S, S, S, S, S, S, S, S, S, S,
    S, S, S, S, S, S, S, S, S, S, S, S, S, S, S, S,
    S, S, S, S, S, S, S, S, S, S, S, S, S, S, S, S,
    S, S, S, S, S, S, S, S, S, S, S, S, S, S, S, S,
    S, S, S, S, S, C, C, C, C, C, C, N, C, S, S, S,
    R, R, R, S, S, S, S, S, S, S, S, S, J, J, W, B,
    B, B, B, B, B, B, B, B, B, B, B, B, B, B, B, B,
    B, B, B, B, B, B, B, B, B, B, B, B, B, B, B, B,
    B, B, B, B, B, S, S, S, S, S, S, S, S, S, S, S,
    S, S, S, S, S, S, S, S, S, S, S, S, S, S, S, S,
    S, S, S, S, S, S, S, S, S, S, S, S, S, S, S, S,
    S, S, S, S, S, S, S, S, S, S, S, S, S, S, S, S,
    S, S, S, S, S, S, S, S, S, S, S, S, S, S, S, S,
    S, S, S, S, S, S, S, S, S, S, S, S, S, S, S, S,
    S, S, S, S, S, S, S, S, S, S, S, S, S, S, S, S,
    S, S, S, S, S, S, S, S, S, S, S, S, S, S, S, S,
    S, S, S, S, S, S, S, S, S, S, S, S, S, S, S, S,
    S, S, S, S, S, S, S, S, S, S, S, S, S, S, S, S,
    S, S, S, S, S, S, S, S, S, S, S, S, S, S, S, S,
    S, S, S, S, S, S, S, S, S, S, S, S, S, S, S, S,
    S, S, S, S, S, S, S, S, S, S, S, S, S, S, S, C,
    S, S, S, S, S, S, S, S, S, S, S, S, S, S, S, S,
    S, S, S, S, S, S, S, S, S, S, S, S, S, S, S, S,
    S, S, S, S, S, S, S, S, S, S, S, S, S, S, S, S,
    S, S, S, S, S, S, S, S, S, S, S, S, S, S, S, S,
    S, S, S, S, S, S, S, S, S, S, S, S, S, S, S, S,
    S, S, S, S, S, S, S, S, S, S, S, S, S, S, S, S,
    S, S, S, S, S, S, S, S, S, T, S, S, S, S, S, S,
    S, S, S, S, S, S, S, S, S, S, S, S, S, S, S, S,
    S, S,
}};
}

inline constexpr const auto& kCaseLength = detail::kCaseLength;
inline constexpr const auto& kCaseKind = detail::kCaseKind;
inline constexpr std::size_t kMaxInstructionLength = 18;

constexpr std::uint8_t BranchImmBytes(std::uint16_t caseId) {
    if (caseId >= kCaseCount) return 0;
    CaseKind k = kCaseKind[caseId];
    if (k != CaseKind::Branch && k != CaseKind::Jump) return 0;
    return (caseId == 157 || caseId == 160 || caseId == 163) ? 1 : 4;
}

constexpr bool FallsThrough(CaseKind k) {
    return k == CaseKind::Seq || k == CaseKind::Branch || k == CaseKind::Call || k == CaseKind::Native ||
           k == CaseKind::Switch;
}

struct Instruction {
    std::uint32_t offset;
    std::uint16_t caseId;
    std::uint8_t length;
    CaseKind kind;
    std::uint64_t a;
    std::uint64_t b;
    std::optional<std::int64_t> Target() const {
        std::uint8_t w = BranchImmBytes(caseId);
        if (w == 0) return std::nullopt;
        std::int64_t imm = (w == 1) ? static_cast<std::int8_t>(a) : static_cast<std::int32_t>(a);
        return static_cast<std::int64_t>(offset) + 2 + imm;
    }
};

inline std::optional<Instruction> DecodeAt(const std::uint8_t* code, std::size_t size, std::uint32_t offset,
                                           bool obfuscated, const OperandKeys& k, std::uint16_t opcodeMul) {
    if (offset > size || size - offset < 2) return std::nullopt;
    std::uint16_t raw;
    std::memcpy(&raw, code + offset, 2);
    std::uint16_t c = obfuscated ? OpcodeCase(raw, opcodeMul) : raw;
    if (c >= kCaseCount) return std::nullopt;
    std::uint8_t len = kCaseLength[c];
    if (size - offset < len) return std::nullopt;
    std::uint8_t opb[16] = {};
    std::memcpy(opb, code + offset + 2, len - 2u);
    std::uint64_t a, b;
    std::memcpy(&a, opb, 8);
    std::memcpy(&b, opb + 8, 8);
    if (obfuscated) {
        a = DecodeBlock(a, k.a, k.mul);
        b = DecodeBlock(b, k.b, k.mul);
    }
    std::size_t n = len - 2u;
    if (n < 8) a &= (n == 0) ? 0 : (~0ull >> (64 - 8 * n));
    if (n <= 8) b = 0;
    else if (n < 16) b &= ~0ull >> (64 - 8 * (n - 8));
    return Instruction{offset, c, len, kCaseKind[c], a, b};
}

inline std::optional<std::uint64_t> HandlerId(const std::uint8_t* fn, std::size_t avail) {
    constexpr std::size_t kScan = 24;
    for (std::size_t i = 0; i + 4 <= avail && i < kScan; ++i) {
        if (!(fn[i] == 0x83 && fn[i + 1] == 0x79 && fn[i + 2] == 0x10 && fn[i + 3] == 0x00)) continue;
        for (std::size_t j = i + 4; j < i + 4 + 8 && j + 2 <= avail; ++j) {
            std::size_t target;
            if (fn[j] == 0x78) {
                target = j + 2 + static_cast<std::size_t>(static_cast<std::int8_t>(fn[j + 1]));
            } else if (fn[j] == 0x0F && j + 6 <= avail && fn[j + 1] == 0x88) {
                std::int32_t rel;
                std::memcpy(&rel, fn + j + 2, 4);
                if (rel < 0) continue;
                target = j + 6 + static_cast<std::size_t>(rel);
            } else {
                continue;
            }
            for (std::size_t k = target; k < target + 8 && k + 10 <= avail; ++k) {
                if ((fn[k] == 0x48 || fn[k] == 0x49) && fn[k + 1] >= 0xB8 && fn[k + 1] <= 0xBF) {
                    std::uint64_t id;
                    std::memcpy(&id, fn + k + 2, 8);
                    return id;
                }
            }
            return std::nullopt;
        }
        return std::nullopt;
    }
    return std::nullopt;
}

inline constexpr std::size_t kTailJumpSize = 14;
inline constexpr std::size_t kTailJumpSaved = 18;

inline std::array<std::uint8_t, kTailJumpSize> EncodeTailJump(std::uint64_t program, std::uint32_t codeOffset,
                                                              bool obfuscated, const OperandKeys& k,
                                                              std::uint16_t opcodeMul) {
    std::array<std::uint8_t, kTailJumpSize> out{};
    std::uint16_t op = obfuscated ? RawOpcode(kCaseTailJump, opcodeMul) : kCaseTailJump;
    std::uint64_t a = obfuscated ? EncodeBlock(program, k.a, k.mul) : program;
    std::uint64_t b = obfuscated ? EncodeBlock(codeOffset, k.b, k.mul) : codeOffset;
    std::memcpy(out.data(), &op, 2);
    std::memcpy(out.data() + 2, &a, 8);
    std::memcpy(out.data() + 10, &b, 4);
    return out;
}

struct TailJump {
    std::uint64_t program;
    std::uint32_t codeOffset;
};

inline std::optional<TailJump> DecodeTailJump(const std::uint8_t* p, bool obfuscated, const OperandKeys& k,
                                              std::uint16_t opcodeMul) {
    std::uint16_t op;
    std::uint64_t a = 0, b = 0;
    std::memcpy(&op, p, 2);
    std::memcpy(&a, p + 2, 8);
    std::memcpy(&b, p + 10, 4);
    if (obfuscated) {
        if (OpcodeCase(op, opcodeMul) != kCaseTailJump) return std::nullopt;
        a = DecodeBlock(a, k.a, k.mul);
        b = DecodeBlock(b, k.b, k.mul);
    } else if (op != kCaseTailJump) {
        return std::nullopt;
    }
    return TailJump{a, static_cast<std::uint32_t>(b)};
}

enum class TypeKind { Builtin, Dynamic, ProgramLocal };
constexpr TypeKind Classify(std::uint32_t h) {
    if ((h & 0x80000000u) == 0) return TypeKind::ProgramLocal;
    return (h & 0x40000000u) ? TypeKind::Dynamic : TypeKind::Builtin;
}

struct BuiltinType {
    std::uint32_t fullNameHash;
    const char* name;
};

inline constexpr std::array<BuiltinType, 102> kBuiltinTypes{{
    {0x06C25483u, "System.Object"},
    {0xA1AD8BC5u, "System.ValueType"},
    {0xCCDA825Fu, "System.Delegate"},
    {0xE2BF88D1u, "System.MulticastDelegate"},
    {0x042B8172u, "System.Reflection.MemberInfo"},
    {0x2191C299u, "System.Type"},
    {0x819C32AAu, "System.String"},
    {0xB806C3CDu, "System.SByte"},
    {0x9F18AEFEu, "System.Byte"},
    {0xF061D33Bu, "System.Int16"},
    {0x2B71AA3Bu, "System.UInt16"},
    {0xE528BF11u, "System.Int32"},
    {0xD48C0C19u, "System.UInt32"},
    {0xBB6E6905u, "System.Int64"},
    {0x1ADE9885u, "System.UInt64"},
    {0xC94FA866u, "System.Single"},
    {0x17A68C63u, "System.Double"},
    {0x7EDC69DBu, "System.Boolean"},
    {0x6F1B8D45u, "System.Char"},
    {0xA7204A6Cu, "System.Void"},
    {0xE4BF15E8u, "System.Array"},
    {0x4AE55570u, "System.Guid"},
    {0x14EE65ABu, "System.DateTime"},
    {0x989C616Du, "System.TimeSpan"},
    {0x214796A4u, "System.Activator"},
    {0x0D08E906u, "System.Reflection.MethodBase"},
    {0x2096CF91u, "System.Reflection.MethodInfo"},
    {0x5560E057u, "System.Reflection.FieldInfo"},
    {0xE6432DA2u, "System.Reflection.EventInfo"},
    {0xFB57FA49u, "System.Reflection.PropertyInfo"},
    {0x0310F4E8u, "System.Reflection.ParameterInfo"},
    {0x39DB7912u, "System.Collections.BitArray"},
    {0x19935804u, "System.Collections.Comparer"},
    {0x2BE3B1BFu, "System.Collections.DictionaryEntry"},
    {0xC6F3823Eu, "System.Collections.ArrayList"},
    {0x54476194u, "System.EventArgs"},
    {0xAC53F693u, "System.Convert"},
    {0x103EF860u, "System.Random"},
    {0x4211659Eu, "System.Attribute"},
    {0x9832D8FCu, "System.FlagsAttribute"},
    {0xA8FEBE2Cu, "System.Diagnostics.DebuggerDisplayAttribute"},
    {0xDE7F6300u, "System.Enum"},
    {0x413A4B49u, "System.Reflection.MemberTypes"},
    {0xB2FC53AFu, "System.Reflection.BindingFlags"},
    {0x0F8222C5u, "System.WeakReference"},
    {0x46E59347u, "System.GC"},
    {0x478E07D0u, "System.Threading.Tasks.Task"},
    {0xFFAA3A74u, "System.Threading.Tasks.Task`1"},
    {0x720BA976u, "System.Threading.Tasks.ValueTask`1"},
    {0xB512AFF4u, "System.Runtime.CompilerServices.IAsyncStateMachine"},
    {0x9B0CCC9Cu, "System.Runtime.CompilerServices.AsyncTaskMethodBuilder`1"},
    {0x0B3211F7u, "System.Runtime.CompilerServices.AsyncValueTaskMethodBuilder`1"},
    {0x040AED03u, "System.Runtime.CompilerServices.TaskAwaiter`1"},
    {0x5867285Du, "System.Runtime.CompilerServices.ConfiguredTaskAwaitable`1"},
    {0x0A5C5089u, "System.Runtime.CompilerServices.ConfiguredTaskAwaitable`1+ConfiguredTaskAwaiter"},
    {0x046F4806u, "System.Runtime.CompilerServices.ValueTaskAwaiter`1"},
    {0xA8AD2065u, "System.Runtime.CompilerServices.ConfiguredValueTaskAwaitable`1+ConfiguredTaskAwaiter"},
    {0x067E05ABu, "System.Runtime.CompilerServices.ConfiguredValueTaskAwaitable`1"},
    {0xB64D44B4u, "System.Threading.Tasks.TaskCompletionSource`1"},
    {0xA00AE351u, "System.Threading.CancellationToken"},
    {0x9A14255Du, "System.Threading.CancellationTokenSource"},
    {0xAB0B2A86u, "System.Collections.Generic.KeyValuePair`2"},
    {0x35CB79DAu, "System.ValueTuple`1"},
    {0x48051E4Du, "System.ValueTuple`2"},
    {0x52773331u, "System.ValueTuple`3"},
    {0x64B7D7B2u, "System.ValueTuple`4"},
    {0x74B677AFu, "System.ValueTuple`5"},
    {0x7F0A8C5Bu, "System.ValueTuple`6"},
    {0x8950A0E7u, "System.ValueTuple`7"},
    {0x9B93456Cu, "System.ValueTuple`8"},
    {0x373F5BBFu, "System.Span`1"},
    {0xEDFAA2A5u, "System.Rage"},
    {0xBA36382Fu, "System.Nullable`1"},
    {0x64DE629Cu, nullptr},
    {0xBD682A19u, "System.Collections.Generic.Dictionary`2"},
    {0xB76D8278u, "System.Collections.Generic.Dictionary`2+Entry"},
    {0x9B89108Fu, "System.Collections.Generic.Dictionary`2+Enumerator"},
    {0xB0C3600Eu, "System.Collections.Generic.Dictionary`2+KeyCollection"},
    {0x0CCA0070u, "System.Collections.Generic.Dictionary`2+KeyCollection+Enumerator"},
    {0xE458D83Fu, "System.Collections.Generic.Dictionary`2+ValueCollection"},
    {0x884A835Au, "System.Collections.Generic.Dictionary`2+ValueCollection+Enumerator"},
    {0xD837D23Au, "System.IDisposable"},
    {0x5E55DFFAu, "System.IComparable"},
    {0x2F091095u, "System.Collections.IEnumerable"},
    {0xA7DC029Cu, "System.Collections.IEnumerator"},
    {0x5F12DD8Eu, "System.Collections.IComparer"},
    {0x64398993u, "System.Collections.IEqualityComparer"},
    {0xC2DCD17Au, "System.Collections.ICollection"},
    {0x3A6CF10Cu, "System.Collections.IDictionary"},
    {0x6E45D8A3u, "System.Collections.IDictionaryEnumerator"},
    {0x7EB19F8Cu, "System.Collections.IList"},
    {0x3560E5FFu, "System.Collections.Generic.IEnumerable`1"},
    {0x9A94BA4Cu, "System.Collections.Generic.IEnumerator`1"},
    {0xD7682DE6u, "System.Collections.Generic.ICollection`1"},
    {0x3C33AF5Au, "System.Collections.Generic.IList`1"},
    {0x754D69A3u, "System.Collections.Generic.IReadOnlyCollection`1"},
    {0xBF03703Du, "System.Collections.Generic.IReadOnlyList`1"},
    {0x61C6D605u, "System.Collections.Generic.IDictionary`2"},
    {0x3D803FFCu, "System.Collections.Generic.IReadOnlyDictionary`2"},
    {0xAEC033EEu, "System.StringSplitOptions"},
    {0x04F9AC0Bu, "System.Threading.Tasks.TaskStatus"},
    {0xB6EE1733u, "System.DayOfWeek"},
}};

inline const char* BuiltinTypeName(std::uint32_t handle) {
    if (Classify(handle) != TypeKind::Builtin) return nullptr;
    std::uint32_t i = handle & 0x3FFFFFFFu;
    return i < kBuiltinTypes.size() ? kBuiltinTypes[i].name : nullptr;
}

namespace type {
inline constexpr std::size_t kStride = 136;
inline constexpr std::size_t kShortHash = 0x10;
inline constexpr std::size_t kFullNameHash = 0x18;
inline constexpr std::size_t kHandle = 0x1C;
inline constexpr std::size_t kBase = 0x20;
inline constexpr std::size_t kMethods = 0x28;
inline constexpr std::size_t kMethodCount = 0x30;
inline constexpr std::size_t kFlags = 0x6C;
}

namespace program {
inline constexpr std::size_t kNameHash = 0x10;
inline constexpr std::size_t kRefCount = 0x14;
inline constexpr std::size_t kResourceVersionField = 0x18;
inline constexpr std::uint16_t kResourceVersion = 111;
inline constexpr std::size_t kNativeKey = 0x24;
inline constexpr std::size_t kTypeCount = 0x2C;
inline constexpr std::size_t kTypes = 0x30;
inline constexpr std::size_t kCodeBase = 0xE8;
inline constexpr std::size_t kDataBase = 0xF0;
inline constexpr std::size_t kFlags = 0x110;
inline constexpr std::size_t kPatchTableOffset = 0x134;
inline constexpr std::size_t kPatchCount = 0x138;
inline constexpr std::size_t kImportCount = 0x144;
inline constexpr std::size_t kImports = 0x148;
}

namespace import {
inline constexpr std::size_t kStride = 24;
inline constexpr std::size_t kProgram = 0x00;
inline constexpr std::size_t kNameHash = 0x08;
inline constexpr std::size_t kStaticOffset = 0x0C;
inline constexpr std::size_t kFirstType = 0x10;
inline constexpr std::size_t kTypeCount = 0x14;
}

namespace thread {
inline constexpr std::size_t kVtable = 0x00;
inline constexpr std::size_t kOwner = 0x08;
inline constexpr std::size_t kState = 0x10;
inline constexpr std::size_t kScopeDepth = 0x11;
inline constexpr std::size_t kRunId = 0x14;
inline constexpr std::size_t kStatics = 0x18;
inline constexpr std::size_t kRootProgram = 0x20;
inline constexpr std::size_t kStackBegin = 0x28;
inline constexpr std::size_t kLocalsBegin = 0x30;
inline constexpr std::size_t kFramesBegin = 0x38;
inline constexpr std::size_t kFramesBase = 0x40;
inline constexpr std::size_t kFrame = 0x48;
inline constexpr std::size_t kFrameBottom = 0x50;
inline constexpr std::size_t kFramesEnd = 0x58;
inline constexpr std::size_t kCallDepth = 0x60;
inline constexpr std::size_t kLocalsBase = 0x68;
inline constexpr std::size_t kLocalsTop = 0x70;
inline constexpr std::size_t kLocalsEnd = 0x78;
inline constexpr std::size_t kStackBase = 0x80;
inline constexpr std::size_t kStackEnd = 0x88;
inline constexpr std::size_t kStackTop = 0x90;
inline constexpr std::size_t kCommitCount = 0x98;
inline constexpr std::size_t kBaseSize = 0xA0;
inline constexpr std::size_t kFrameSize = 56;
inline constexpr std::uint8_t kStateRunning = 1;
inline constexpr std::uint8_t kStateReturned = 2;
inline constexpr std::size_t kVirtualScriptCall = 17;
inline constexpr std::size_t kStoryStackSlots = 0x80, kStoryLocalSlots = 0x500, kStoryFrames = 16;
inline constexpr std::size_t kStoryStack = kBaseSize;
inline constexpr std::size_t kStoryLocals = kStoryStack + 8 * kStoryStackSlots;
inline constexpr std::size_t kStoryFramesArea = kStoryLocals + 8 * kStoryLocalSlots;
inline constexpr std::size_t kStorySize = kStoryFramesArea + kFrameSize * kStoryFrames;
static_assert(kStoryStack == 20 * 8 && kStoryLocals == 148 * 8 && kStoryFramesArea == 1428 * 8,
              "0x141C17F00 passes this+20, this+148 and this+1428 qwords");
static_assert(kStorySize == 0x3020, "the story thread's deleting destructor frees 0x3020 bytes");
}

namespace frame {
inline constexpr std::size_t kPc = 0x00;
inline constexpr std::size_t kProgram = 0x08;
inline constexpr std::size_t kArgs = 0x10;
inline constexpr std::size_t kLocals = 0x18;
inline constexpr std::size_t kSavedLocalsTop = 0x20;
inline constexpr std::size_t kDelegateIndex = 0x2C;
inline constexpr std::size_t kDelegate = 0x30;
}

namespace instance {
inline constexpr std::size_t kSize = 0x390;
inline constexpr std::size_t kGetThreadSlot = 12;
inline constexpr std::size_t kId = 0x348;
inline constexpr std::size_t kSlot = 0x378;
inline constexpr std::size_t kProgram = 0x380;
inline constexpr std::size_t kThread = 0x388;
inline constexpr std::size_t kTlsSlots = 0xF80;
inline constexpr std::size_t kSlotKinds = 6;
}

namespace instance_list {
inline constexpr std::size_t kCapacity = 0x0;
inline constexpr std::size_t kCount = 0x4;
inline constexpr std::size_t kItems = 0x8;
}

namespace scope {
inline constexpr std::size_t kTimestamp = 0x00;
inline constexpr std::size_t kInstance = 0x08;
inline constexpr std::size_t kPrevThread = 0x10;
inline constexpr std::size_t kThread = 0x18;
inline constexpr std::size_t kPrevState = 0x20;
inline constexpr std::size_t kPrevActive = 0x21;
inline constexpr std::size_t kBufferSize = 0x80;
}

template <class Fn>
std::size_t ForEachInstance(std::uintptr_t list, Fn&& fn, std::size_t maxCount = 4096) {
    auto at = [](std::uintptr_t a) { std::uintptr_t v; std::memcpy(&v, reinterpret_cast<const void*>(a), 8); return v; };
    std::uint32_t count, cap;
    std::memcpy(&count, reinterpret_cast<const void*>(list + instance_list::kCount), 4);
    std::memcpy(&cap, reinterpret_cast<const void*>(list + instance_list::kCapacity), 4);
    if (count > cap || count > maxCount) return 0;
    std::uintptr_t items = at(list + instance_list::kItems);
    std::size_t n = 0;
    for (std::uint32_t i = 0; i < count; ++i) {
        std::uintptr_t slot = at(items + 8u * i);
        std::uintptr_t inst = slot ? at(slot) : 0;
        if (!inst) continue;
        fn(inst, at(inst + instance::kThread));
        ++n;
    }
    return n;
}

class ThreadView {
public:
    explicit ThreadView(std::uintptr_t t) : t_(t) {}
    std::uint8_t State() const { return Read<std::uint8_t>(thread::kState); }
    std::uintptr_t Owner() const { return Read<std::uintptr_t>(thread::kOwner); }
    std::uintptr_t Statics() const { return Read<std::uintptr_t>(thread::kStatics); }
    std::uintptr_t RootProgram() const { return Read<std::uintptr_t>(thread::kRootProgram); }
    std::uintptr_t Frame() const { return Read<std::uintptr_t>(thread::kFrame); }
    std::uint32_t CallDepth() const { return Read<std::uint32_t>(thread::kCallDepth); }
    std::size_t FrameCount() const {
        std::uintptr_t base = Read<std::uintptr_t>(thread::kFramesBase), cur = Frame();
        return cur + thread::kFrameSize < base ? 0 : (cur + thread::kFrameSize - base) / thread::kFrameSize;
    }
    bool LooksValid() const {
        auto p = [&](std::size_t o) { return Read<std::uintptr_t>(o); };
        std::uintptr_t fb = p(thread::kFramesBase), cur = p(thread::kFrame), fe = p(thread::kFramesEnd);
        std::uintptr_t lb = p(thread::kLocalsBase), lt = p(thread::kLocalsTop), le = p(thread::kLocalsEnd);
        std::uintptr_t sb = p(thread::kStackBase), st = p(thread::kStackTop), se = p(thread::kStackEnd);
        if (!fb || !lb || !sb) return false;
        if (!(lb <= lt && lt <= le && sb <= st && st <= se)) return false;
        if (cur + thread::kFrameSize < fb || cur + thread::kFrameSize > fe) return false;
        if ((cur + thread::kFrameSize - fb) % thread::kFrameSize) return false;
        if ((fe - fb) % thread::kFrameSize || (le - lb) % 8 || (se - sb) % 8) return false;
        std::uint8_t s = State();
        return s <= 8;
    }
    std::uintptr_t CurrentProgram() const {
        std::uintptr_t fb = Read<std::uintptr_t>(thread::kFramesBase);
        for (std::uintptr_t f = Frame(); f + thread::kFrameSize > fb && f >= fb; f -= thread::kFrameSize)
            if (At<std::uintptr_t>(f + frame::kLocals)) return At<std::uintptr_t>(f + frame::kProgram);
        return 0;
    }
    std::optional<std::uint32_t> CurrentPcOffset() const {
        if (!FrameCount()) return std::nullopt;
        std::uintptr_t f = Frame();
        std::uintptr_t prog = At<std::uintptr_t>(f + frame::kProgram);
        std::uintptr_t pc = At<std::uintptr_t>(f + frame::kPc);
        if (!prog) return std::nullopt;
        std::uintptr_t code = At<std::uintptr_t>(prog + program::kCodeBase);
        if (pc < code) return std::nullopt;
        return static_cast<std::uint32_t>(pc - code);
    }
    std::uintptr_t Address() const { return t_; }

private:
    template <class T>
    static T At(std::uintptr_t a) {
        T v;
        std::memcpy(&v, reinterpret_cast<const void*>(a), sizeof(T));
        return v;
    }
    template <class T>
    T Read(std::size_t off) const { return At<T>(t_ + off); }
    std::uintptr_t t_;
};

class ProgramView {
public:
    explicit ProgramView(std::uintptr_t p) : p_(p) {}
    bool LooksValid() const { return p_ && Read<std::uint16_t>(program::kResourceVersionField) == program::kResourceVersion; }
    std::uint32_t NameHash() const { return Read<std::uint32_t>(program::kNameHash); }
    std::uint32_t TypeCount() const { return Read<std::uint32_t>(program::kTypeCount); }
    std::uint32_t ImportCount() const { return Read<std::uint32_t>(program::kImportCount); }
    std::uint32_t PatchCount() const { return Read<std::uint32_t>(program::kPatchCount); }
    std::uintptr_t Code() const { return Read<std::uintptr_t>(program::kCodeBase); }
    std::uintptr_t Data() const { return Read<std::uintptr_t>(program::kDataBase); }
    bool Obfuscated() const { return (Read<std::uint8_t>(program::kFlags + 1) & 1) != 0; }
    std::uintptr_t Address() const { return p_; }
    std::uintptr_t Imports() const { return Read<std::uintptr_t>(program::kImports); }

    std::uintptr_t FindImport(std::uint32_t nameHash) const {
        std::uint32_t n = ImportCount();
        std::uintptr_t t = Imports();
        if (!t || n == 0 || n > 4096) return 0;
        if (nameHash == NameHash()) return t;
        std::uint32_t lo = 1, hi = n;
        while (lo < hi) {
            std::uint32_t mid = lo + (hi - lo) / 2;
            std::uintptr_t e = t + import::kStride * mid;
            std::uint32_t h = At<std::uint32_t>(e + import::kNameHash);
            if (h == nameHash) return e;
            if (h < nameHash) lo = mid + 1;
            else hi = mid;
        }
        return 0;
    }

private:
    template <class T>
    static T At(std::uintptr_t a) {
        T v;
        std::memcpy(&v, reinterpret_cast<const void*>(a), sizeof(T));
        return v;
    }
    template <class T>
    T Read(std::size_t off) const { return At<T>(p_ + off); }
    std::uintptr_t p_;
};

inline std::uintptr_t StaticAddress(std::uintptr_t t, std::uint32_t moduleHash, std::uint32_t field) {
    ThreadView tv(t);
    std::uintptr_t statics = tv.Statics(), root = tv.RootProgram();
    if (!statics || !root) return 0;
    std::uintptr_t e = ProgramView(root).FindImport(moduleHash);
    if (!e) return 0;
    std::uint32_t off;
    std::memcpy(&off, reinterpret_cast<const void*>(e + import::kStaticOffset), 4);
    return statics + off + field;
}

struct WalkStats {
    std::size_t instructions = 0;
    std::size_t resyncs = 0;
    std::uint32_t end = 0;
};

template <class Fn>
WalkStats Walk(const std::uint8_t* code, std::size_t size, std::uint32_t start, bool obfuscated,
               const OperandKeys& k, std::uint16_t opcodeMul, Fn&& fn) {
    WalkStats s;
    std::uint32_t o = start;
    while (o < size) {
        auto i = DecodeAt(code, size, o, obfuscated, k, opcodeMul);
        if (!i) {
            ++s.resyncs;
            o += 2;
            continue;
        }
        ++s.instructions;
        if (!fn(*i)) {
            s.end = o;
            return s;
        }
        o += i->length;
    }
    s.end = o > size ? static_cast<std::uint32_t>(size) : o;
    return s;
}

struct NativeCall {
    std::uint32_t site;
    std::uint32_t handlerOffset;
    std::uint8_t argc, retc;
};

constexpr NativeCall NativeCallOf(const Instruction& i) {
    return NativeCall{i.offset, static_cast<std::uint32_t>(i.a), static_cast<std::uint8_t>(i.a >> 32),
                      static_cast<std::uint8_t>(i.a >> 40)};
}

template <class Fn>
WalkStats ForEachNativeCall(const std::uint8_t* code, std::size_t size, bool obfuscated, const OperandKeys& k,
                            std::uint16_t opcodeMul, Fn&& fn) {
    return Walk(code, size, 0, obfuscated, k, opcodeMul, [&](const Instruction& i) {
        if (i.kind == CaseKind::Native) fn(NativeCallOf(i));
        return true;
    });
}

}
