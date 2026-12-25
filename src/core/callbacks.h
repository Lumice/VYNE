#pragma once
#include <windows.h>

#include <atomic>
#include <cstdint>
#include <mutex>
#include <optional>
#include <vector>

namespace shvi {

template <class... A>
class CallbackList {
public:
    using Fn = void (*)(A..., void* user);

    bool Add(void* owner, Fn fn, void* user) {
        if (!fn) return false;
        std::lock_guard lock(mu_);
        entries_.push_back({owner, fn, user, next_++});
        return true;
    }

    void RemoveOwner(void* owner) {
        std::lock_guard lock(mu_);
        std::erase_if(entries_, [owner](const Entry& e) { return e.owner == owner; });
    }

    void Run(A... a) {
        std::vector<Entry> snapshot;
        {
            std::lock_guard lock(mu_);
            snapshot = entries_;
        }
        std::vector<std::uint64_t> failed;
        for (const Entry& e : snapshot)
            if (!Guarded(e.fn, a..., e.user)) failed.push_back(e.id);
        if (failed.empty()) return;
        faults_ += failed.size();
        std::lock_guard lock(mu_);
        std::erase_if(entries_, [&](const Entry& e) {
            for (auto id : failed)
                if (id == e.id) return true;
            return false;
        });
    }

    std::size_t Size() const {
        std::lock_guard lock(mu_);
        return entries_.size();
    }
    std::size_t FaultCount() const { return faults_; }

private:
    struct Entry {
        void* owner;
        Fn fn;
        void* user;
        std::uint64_t id;
    };

    static bool Guarded(Fn fn, A... a, void* user) {
        __try {
            fn(a..., user);
            return true;
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            return false;
        }
    }

    mutable std::mutex mu_;
    std::vector<Entry> entries_;
    std::uint64_t next_ = 1;
    std::atomic<std::size_t> faults_{0};
};

struct KeyEvent {
    std::uint32_t vk;
    bool down;
};

inline std::optional<KeyEvent> TranslateKeyMessage(UINT msg, WPARAM w, LPARAM  ) {
    bool down;
    switch (msg) {
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN: down = true; break;
    case WM_KEYUP:
    case WM_SYSKEYUP: down = false; break;
    default: return std::nullopt;
    }
    auto vk = static_cast<std::uint32_t>(w & 0xFF);
    if (vk == 0) return std::nullopt;
    return KeyEvent{vk, down};
}

}
