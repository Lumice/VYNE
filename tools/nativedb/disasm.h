#pragma once
#include "image.h"

#include <Zydis/Zydis.h>

#include <cstdint>
#include <optional>

namespace shvi::nativedb {

struct Insn {
    std::uint32_t rva = 0;
    std::uint8_t len = 0;
    enum class Flow { None, Call, Jmp, Jcc, Ret, Int3 } flow = Flow::None;
    bool direct = false;
    std::uint32_t target = 0;
    bool ripMem = false;
    std::uint32_t memTarget = 0;
    ZydisRegister dst = ZYDIS_REGISTER_NONE;
    ZydisRegister src = ZYDIS_REGISTER_NONE;
    ZydisMnemonic mnem = ZYDIS_MNEMONIC_INVALID;
    std::uint16_t writes = 0;
};

inline int Gpr64Index(ZydisRegister r) {
    return (r >= ZYDIS_REGISTER_RAX && r <= ZYDIS_REGISTER_R15) ? static_cast<int>(r - ZYDIS_REGISTER_RAX) : -1;
}

std::optional<Insn> Decode(const ImageView& img, std::uint32_t rva);

}
