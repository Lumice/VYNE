#pragma once
#include "games/gta6/vi_script.h"

#include <cstdint>
#include <cstring>
#include <string_view>

namespace shvi::gta6 {

enum class ThreadContextMode { None, EngineScope, TlsSwap };

constexpr ThreadContextMode ParseThreadContextMode(std::string_view s) {
    while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' ' || s.back() == '\t')) s.remove_suffix(1);
    while (!s.empty() && (s.front() == ' ' || s.front() == '\t')) s.remove_prefix(1);
    if (s == "scope") return ThreadContextMode::EngineScope;
    if (s == "tls") return ThreadContextMode::TlsSwap;
    return ThreadContextMode::None;
}

struct ThreadContextEngine {
    using ScopeEnterFn = void (*)(void* instance, void* thread, void* scope, bool activate, std::uint32_t id);
    using ScopeLeaveFn = void (*)(void* scope);
    ScopeEnterFn enter = nullptr;
    ScopeLeaveFn leave = nullptr;
    std::uintptr_t (*tlsBlock)() = nullptr;
    std::size_t tlsThreadOffset = 0x1478;
};

struct ThreadPick {
    std::uintptr_t instance = 0, thread = 0;
};
inline ThreadPick PickTlsInstance(std::uintptr_t tlsBlock, std::size_t slots = script::instance::kSlotKinds) {
    ThreadPick p;
    if (!tlsBlock) return p;
#if defined(_MSC_VER)
    __try {
#endif
    for (std::size_t i = 0; i < slots; ++i) {
        std::uintptr_t inst;
        std::memcpy(&inst, reinterpret_cast<const void*>(tlsBlock + script::instance::kTlsSlots + 8 * i), 8);
        if (!inst) continue;
        std::uintptr_t thr;
        std::memcpy(&thr, reinterpret_cast<const void*>(inst + script::instance::kThread), 8);
        if (!thr) continue;
        std::uint8_t probe;
        std::memcpy(&probe, reinterpret_cast<const void*>(inst + script::instance::kId), 1);
        std::memcpy(&probe, reinterpret_cast<const void*>(thr + 0x10), 1);
        p.instance = inst;
        p.thread = thr;
        return p;
    }
#if defined(_MSC_VER)
    } __except (1) {
        p = ThreadPick{};
    }
#endif
    return p;
}

class ScopedScriptThread {
public:
    ScopedScriptThread(ThreadContextMode mode, const ThreadContextEngine& e) : e_(e) {
        if (mode == ThreadContextMode::None || !e.tlsBlock) return;
        std::uintptr_t tls = e.tlsBlock();
        ThreadPick pick = PickTlsInstance(tls);
        if (!pick.thread) return;
        if (mode == ThreadContextMode::EngineScope) {
            if (!e.enter || !e.leave) return;
            std::uint32_t id;
            std::memcpy(&id, reinterpret_cast<const void*>(pick.instance + script::instance::kId), 4);
            e.enter(reinterpret_cast<void*>(pick.instance), reinterpret_cast<void*>(pick.thread), scope_, true, id);
            mode_ = mode;
        } else {
            slot_ = tls + e.tlsThreadOffset;
            std::memcpy(&saved_, reinterpret_cast<const void*>(slot_), 8);
            std::memcpy(reinterpret_cast<void*>(slot_), &pick.thread, 8);
            mode_ = mode;
        }
    }
    ~ScopedScriptThread() {
        if (mode_ == ThreadContextMode::EngineScope) e_.leave(scope_);
        else if (mode_ == ThreadContextMode::TlsSwap) std::memcpy(reinterpret_cast<void*>(slot_), &saved_, 8);
    }
    ScopedScriptThread(const ScopedScriptThread&) = delete;
    ScopedScriptThread& operator=(const ScopedScriptThread&) = delete;
    bool Active() const { return mode_ != ThreadContextMode::None; }

private:
    ThreadContextEngine e_;
    ThreadContextMode mode_ = ThreadContextMode::None;
    std::uintptr_t slot_ = 0, saved_ = 0;
    alignas(16) std::uint8_t scope_[script::scope::kBufferSize] = {};
};

}
