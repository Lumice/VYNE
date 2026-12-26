#pragma once
#include "crossmap.h"
#include "denylist.h"
#include "native_context.h"

#include <cstring>
#include <functional>
#include <type_traits>
#include <unordered_map>

#pragma warning(disable : 4324)

namespace shvi {

using EngineThunk = void (*)(void* fn, rage::NativeCallContext* ctx);

struct NativeTarget {
    rage::NativeHandler handler = nullptr;
    EngineThunk thunk = nullptr;
    void* fn = nullptr;

    NativeTarget() = default;
    NativeTarget(rage::NativeHandler h) : handler(h) {}
    NativeTarget(EngineThunk t, void* f) : thunk(t), fn(f) {}
    bool Valid() const { return handler != nullptr || (thunk != nullptr && fn != nullptr); }
};

class Invoker {
public:
    using Resolver = std::function<NativeTarget(std::uint64_t hash)>;
    using Gate = std::function<bool()>;
    static constexpr int kMaxArgs = 32;

    Invoker(Resolver resolver, rage::VectorFixupFn fixup = rage::GenericVectorFixup)
        : resolver_(std::move(resolver)), fixup_(fixup ? fixup : rage::GenericVectorFixup) {}

    void SetGate(Gate g) { gate_ = std::move(g); }
    void SetMainLock(std::function<int()> depth, std::function<int(int)> release) { lockDepth_ = std::move(depth), lockRelease_ = std::move(release); }
    void SetCrossmap(const Crossmap* m) { crossmap_ = m; }
    void SetDenylist(const Denylist* d) { denylist_ = d; }

    void Begin(std::uint64_t hash);
    void Push64(std::uint64_t v);
    std::uint64_t* Call() { return CallImpl(true); }

    template <class R = void, class... A>
    R Invoke(std::uint64_t hash, A... a) { return InvokeImpl<R>(true, hash, a...); }
    template <class R = void, class... A>
    R InvokeUnchecked(std::uint64_t hash, A... a) { return InvokeImpl<R>(false, hash, a...); }

    bool LastCallFailed() const { return lastFailed_; }
    std::size_t UnresolvedCount() const { return unresolved_; }
    std::size_t FaultCount() const { return faults_; }
    std::size_t DeniedCount() const { return denied_; }
    bool Has(std::uint64_t hash) { return Lookup(hash).Valid(); }
    bool HasMapped(std::uint64_t hash) {
        std::uint64_t h = crossmap_ ? crossmap_->Map(hash) : hash;
        if (auto it = cache_.find(h); it != cache_.end()) return it->second.Valid();
        return resolver_ ? resolver_(h).Valid() : false;
    }
    void ClearCache() { cache_.clear(); }

private:
    std::function<int()> lockDepth_;
    std::function<int(int)> lockRelease_;
    template <class T>
    static std::uint64_t Slot(T v) {
        static_assert(sizeof(T) <= 8);
        if constexpr (std::is_same_v<T, float>) {
            std::uint32_t b; std::memcpy(&b, &v, 4); return b;
        } else if constexpr (std::is_same_v<T, bool>) {
            return v ? 1u : 0u;
        } else if constexpr (std::is_pointer_v<T>) {
            return reinterpret_cast<std::uintptr_t>(v);
        } else if constexpr (std::is_signed_v<T>) {
            return static_cast<std::uint64_t>(static_cast<std::int64_t>(v));
        } else {
            return static_cast<std::uint64_t>(v);
        }
    }

    template <class R, class... A>
    R InvokeImpl(bool gated, std::uint64_t hash, A... a) {
        Begin(hash);
        (Push64(Slot(a)), ...);
        std::uint64_t* r = CallImpl(gated);
        if constexpr (std::is_void_v<R>) {
            return;
        } else if constexpr (std::is_same_v<R, bool>) {
            return (r[0] & 0xFF) != 0;
        } else {
            static_assert(std::is_trivially_copyable_v<R> && sizeof(R) <= sizeof(ret_));
            R out; std::memcpy(&out, r, sizeof(R)); return out;
        }
    }

    std::uint64_t* CallImpl(bool gated);
    NativeTarget Lookup(std::uint64_t hash);

    Resolver resolver_;
    rage::VectorFixupFn fixup_;
    Gate gate_;
    const Crossmap* crossmap_ = nullptr;
    const Denylist* denylist_ = nullptr;
    std::unordered_map<std::uint64_t, NativeTarget> cache_;

    std::uint64_t hash_ = 0, requestedHash_ = 0;
    alignas(16) std::uint64_t args_[kMaxArgs] = {};
    alignas(16) std::uint64_t ret_[4] = {};
    rage::NativeCallContext ctx_ = {};
    bool lastFailed_ = false;
    std::size_t unresolved_ = 0, faults_ = 0, denied_ = 0;
};

}
