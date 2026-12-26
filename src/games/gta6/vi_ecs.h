#pragma once
#include <cstdint>
#include <cstring>
#include <optional>

namespace shvi::gta6::ecs {

inline constexpr std::uint32_t kIndexMask = 0x1FFFF;
inline constexpr std::uint32_t kWorldShift = 17;
inline constexpr std::uint32_t kWorldMask = 0x1F;
inline constexpr std::uint32_t kMainWorld = 3;
inline constexpr std::uint32_t kGenerationShift = 22;
inline constexpr std::uint32_t kNoIndex = 0x1FFFF;
constexpr std::uint32_t Index(std::uint32_t id) { return id & kIndexMask; }
constexpr std::uint32_t World(std::uint32_t id) { return (id >> kWorldShift) & kWorldMask; }
constexpr std::uint32_t Generation(std::uint32_t id) { return id >> kGenerationShift; }

namespace cls {
inline constexpr std::uint32_t kPed = 0x94821659;
inline constexpr std::uint32_t kVehicle = 0xF820AAA9;
inline constexpr std::uint32_t kEntity = 0xB1389614;
inline constexpr std::uint32_t kDynamicEntity = 0x291DD2F1;
inline constexpr std::uint32_t kObject = 0x9CEC50B6;
inline constexpr std::uint32_t kFwEntity = 0x9423CDDB;
}

namespace detail {
inline std::uint32_t Rd32(std::uintptr_t a) { std::uint32_t v; std::memcpy(&v, reinterpret_cast<const void*>(a), 4); return v; }
inline std::uint64_t Rd64(std::uintptr_t a) { std::uint64_t v; std::memcpy(&v, reinterpret_cast<const void*>(a), 8); return v; }
}

namespace pool {
inline constexpr std::size_t kBase = 0x0;
inline constexpr std::size_t kStride = 0x8;
inline constexpr std::size_t kCapacity = 0xC;
inline constexpr std::size_t kCount = 0x10;
inline constexpr std::size_t kFreeList = 0x20;
inline constexpr std::size_t kInfo = 0x28;
inline constexpr std::size_t kRequired = 0x30;
inline constexpr std::size_t kSize = 0x38;
inline constexpr std::uint32_t kHandleHigh = 0xFFFE0000;
inline constexpr std::uint32_t kGeneration = 0x7FE0000;
}

inline std::uint32_t PoolHandleOf(std::uintptr_t p, std::uintptr_t obj) {
    using namespace detail;
    std::uint64_t base = Rd64(p + pool::kBase);
    std::uint32_t stride = Rd32(p + pool::kStride);
    if (!base || !stride || obj < base) return kNoIndex;
    std::uint32_t index = static_cast<std::uint32_t>((obj - base) / stride) & kIndexMask;
    std::uint32_t info = Rd32(static_cast<std::uintptr_t>(Rd64(p + pool::kInfo)) + 4ull * index);
    return index | (info & pool::kHandleHigh);
}

inline std::uintptr_t PoolAt(std::uintptr_t p, std::uint32_t handle) {
    using namespace detail;
    std::uint32_t index = handle & kIndexMask;
    if (index == kNoIndex) return 0;
    std::uint32_t info = Rd32(static_cast<std::uintptr_t>(Rd64(p + pool::kInfo)) + 4ull * index);
    if ((Rd32(p + pool::kRequired) & ~info) != 0) return 0;
    if ((info & pool::kGeneration) != (handle & pool::kHandleHigh)) return 0;
    std::uint64_t base = Rd64(p + pool::kBase);
    if (!base) return 0;
    return static_cast<std::uintptr_t>(base + std::uint64_t{Rd32(p + pool::kStride)} * index);
}

inline std::uint32_t PoolCapacity(std::uintptr_t p) { return detail::Rd32(p + pool::kCapacity); }
inline std::uint32_t PoolCount(std::uintptr_t p) { return detail::Rd32(p + pool::kCount); }
inline bool PoolHasMoreThan(std::uintptr_t p, std::uint32_t slots) { return PoolCount(p) + std::uint64_t{slots} < PoolCapacity(p); }

inline std::size_t LiveItems(std::uintptr_t p, std::uintptr_t* out, std::size_t max) {
    using namespace detail;
    std::uint64_t base = Rd64(p + pool::kBase);
    if (!base) return 0;
    std::uint32_t stride = Rd32(p + pool::kStride), cap = PoolCapacity(p), need = Rd32(p + pool::kRequired);
    auto info = static_cast<std::uintptr_t>(Rd64(p + pool::kInfo));
    std::size_t n = 0;
    for (std::uint32_t i = 0; i < cap && i < kNoIndex; ++i) {
        if ((need & ~Rd32(info + 4ull * i)) != 0) continue;
        if (out && n < max) out[n] = static_cast<std::uintptr_t>(base + std::uint64_t{stride} * i);
        ++n;
    }
    return n;
}

inline std::uintptr_t WorldPoolItem(std::uintptr_t table, std::uint32_t id) {
    using namespace detail;
    std::uint32_t index = Index(id);
    if (index == kNoIndex) return 0;
    std::uintptr_t p = static_cast<std::uintptr_t>(Rd64(table + 8ull * World(id)));
    if (!p) return 0;
    std::uint32_t info = Rd32(static_cast<std::uintptr_t>(Rd64(p + pool::kInfo)) + 4ull * index);
    if (((info >> 17) & 0x3FF) != Generation(id)) return 0;
    std::uint32_t need = Rd32(p + pool::kRequired);
    if ((need & info) != need) return 0;
    std::uint64_t base = Rd64(p + pool::kBase);
    if (!base) return 0;
    return static_cast<std::uintptr_t>(base + std::uint64_t{Rd32(p + pool::kStride)} * index);
}

namespace world {
inline constexpr std::size_t kRecordSize = 0x238;
inline constexpr std::size_t kSlotsPerEntity = 0x14;
inline constexpr std::size_t kIndexTable = 0x20;
inline constexpr std::size_t kStorage = 0x30;
inline constexpr std::size_t kStorageEntry = 16;
inline constexpr std::uint16_t kNone = 0xFFFF;
}

inline std::uintptr_t Component(std::uintptr_t record, std::uint32_t id, std::uint32_t slot) {
    auto rd32 = [](std::uintptr_t a) { std::uint32_t v; std::memcpy(&v, reinterpret_cast<const void*>(a), 4); return v; };
    auto rd64 = [](std::uintptr_t a) { std::uint64_t v; std::memcpy(&v, reinterpret_cast<const void*>(a), 8); return v; };
    std::uint32_t width = rd32(record + world::kSlotsPerEntity);
    if (width == 0 || slot >= width) return 0;
    std::uintptr_t table = static_cast<std::uintptr_t>(rd64(record + world::kIndexTable));
    std::uint16_t idx;
    std::memcpy(&idx, reinterpret_cast<const void*>(table + 2ull * (std::uint64_t{Index(id)} * width + slot)), 2);
    if (idx == world::kNone) return 0;
    std::uintptr_t storage = static_cast<std::uintptr_t>(rd64(record + world::kStorage)) + world::kStorageEntry * slot;
    return static_cast<std::uintptr_t>(rd64(storage) + rd64(storage + 8) * idx);
}

namespace slot {
inline constexpr std::uint32_t k44 = 44;
inline constexpr std::uint32_t k70 = 70;
inline constexpr std::uint32_t k71 = 71;
inline constexpr std::uint32_t k37 = 37;
inline constexpr std::uint32_t k64 = 64;
inline constexpr std::uint32_t k43 = 43;
inline constexpr std::uint32_t k26 = 26;
inline constexpr std::uint32_t k34 = 34;
inline constexpr std::uint32_t k14 = 14;
}

namespace object {
inline constexpr std::size_t kDefinition = 0x20;
inline constexpr std::size_t kDefinitionArchetype = 0x5C;
inline constexpr std::size_t kArchetypeModel = 0x60;
inline constexpr std::size_t kType = 0x30;
inline constexpr std::size_t kTransform = 0x38;
inline constexpr std::size_t kMatrix = 0x40;
inline constexpr std::size_t kPosition = 0x70;
inline constexpr std::size_t kEntityId = 0x9C;
}

inline constexpr std::size_t kReferenceSize = 16;

struct PackedPosition {
    float x, y, z;
    std::int16_t sectorX, sectorY;
};
static_assert(sizeof(PackedPosition) == 16);
inline constexpr float kSectorSize = 32.0f;

struct Vec3 {
    float x, y, z;
};
constexpr Vec3 Decode(const PackedPosition& p) {
    return {p.x + kSectorSize * p.sectorX, p.y + kSectorSize * p.sectorY, p.z};
}
inline PackedPosition Encode(Vec3 w) {
    auto sector = [](float v) {
        float s = v / kSectorSize;
        long r = static_cast<long>(s >= 0 ? s + 0.5f : s - 0.5f);
        if (r > 32767) r = 32767;
        if (r < -32768) r = -32768;
        return static_cast<std::int16_t>(r);
    };
    PackedPosition p{};
    p.sectorX = sector(w.x);
    p.sectorY = sector(w.y);
    p.x = w.x - kSectorSize * p.sectorX;
    p.y = w.y - kSectorSize * p.sectorY;
    p.z = w.z;
    return p;
}

struct Matrix {
    Vec3 right, forward, up;
};
inline Matrix ReadMatrix(std::uintptr_t obj) {
    Matrix m;
    std::memcpy(&m.right, reinterpret_cast<const void*>(obj + object::kMatrix + 0x00), 12);
    std::memcpy(&m.forward, reinterpret_cast<const void*>(obj + object::kMatrix + 0x10), 12);
    std::memcpy(&m.up, reinterpret_cast<const void*>(obj + object::kMatrix + 0x20), 12);
    return m;
}
constexpr Vec3 LocalToWorld(const Matrix& m, Vec3 pos, Vec3 o) {
    return {pos.x + o.x * m.right.x + o.y * m.forward.x + o.z * m.up.x,
            pos.y + o.x * m.right.y + o.y * m.forward.y + o.z * m.up.y,
            pos.z + o.x * m.right.z + o.y * m.forward.z + o.z * m.up.z};
}
constexpr Vec3 WorldToLocal(const Matrix& m, Vec3 pos, Vec3 w) {
    Vec3 d{w.x - pos.x, w.y - pos.y, w.z - pos.z};
    return {d.x * m.right.x + d.y * m.right.y + d.z * m.right.z,
            d.x * m.forward.x + d.y * m.forward.y + d.z * m.forward.z,
            d.x * m.up.x + d.y * m.up.y + d.z * m.up.z};
}
constexpr float UprightValue(const Matrix& m) { return m.up.z; }

}
