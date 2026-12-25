#pragma once
#include <cstddef>
#include <cstdint>

namespace shvi::rage {

struct scrVector {
    float x; std::uint32_t _px;
    float y; std::uint32_t _py;
    float z; std::uint32_t _pz;
};
static_assert(sizeof(scrVector) == 24);

struct alignas(16) scrVec3N {
    float x, y, z;
    std::uint32_t w;
};

struct NativeCallContext {
    void* ret;
    std::uint32_t argCount;
    void* args;
    std::uint32_t dataCount;
    scrVector* outVectors[4];
    scrVec3N inVectors[4];
    std::uint8_t pad[96];
};
static_assert(offsetof(NativeCallContext, argCount) == 0x08);
static_assert(offsetof(NativeCallContext, args) == 0x10);
static_assert(offsetof(NativeCallContext, dataCount) == 0x18);
static_assert(offsetof(NativeCallContext, outVectors) == 0x20);
static_assert(offsetof(NativeCallContext, inVectors) == 0x40);
static_assert(sizeof(NativeCallContext) == 0xE0);

using NativeHandler = void (*)(NativeCallContext*);

struct ViNativeContext {
    std::uint64_t* args;
    std::uint64_t* ret;
    std::uint32_t argCount;
    std::uint32_t retCount;
};
static_assert(offsetof(ViNativeContext, ret) == 0x08);
static_assert(offsetof(ViNativeContext, argCount) == 0x10);
static_assert(offsetof(ViNativeContext, retCount) == 0x14);
static_assert(sizeof(ViNativeContext) == 0x18);
using ViNativeHandler = void (*)(ViNativeContext*);
using VectorFixupFn = void (*)(NativeCallContext*);

inline void GenericVectorFixup(NativeCallContext* c) {
    std::uint32_t n = c->dataCount > 4 ? 4 : c->dataCount;
    for (std::uint32_t i = 0; i < n; ++i) {
        scrVector* out = c->outVectors[i];
        if (!out) continue;
        out->x = c->inVectors[i].x;
        out->y = c->inVectors[i].y;
        out->z = c->inVectors[i].z;
    }
    c->dataCount = 0;
}

}
