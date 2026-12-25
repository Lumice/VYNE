#pragma once
#include <atomic>
#include <functional>
#include <mutex>
#include <span>
#include <string>
#include <string_view>

namespace shvi {

enum class GameMode { Unknown, Offline, Transition, Online };
const char* ToString(GameMode m);

class OnlineGuard {
public:
    static constexpr int kArmTicks = 30;

    struct Preflight {
        bool ok = true;
        std::string reason;
    };
    using ModuleLoaded = std::function<bool(std::wstring_view)>;
    static Preflight Check(std::span<const std::wstring_view> antiCheatModules,
                           std::span<const std::wstring_view> onlineFlags, std::wstring_view commandLine,
                           const ModuleLoaded& isLoaded);

    void Report(GameMode m);
    void Latch(std::string reason);

    bool Allowed() const { return !latched_.load() && armed_; }
    bool Latched() const { return latched_.load(); }
    std::string Reason() const;
    GameMode Last() const { return last_; }

private:
    std::atomic<bool> latched_{false};
    bool armed_ = false;
    int offlineStreak_ = 0;
    GameMode last_ = GameMode::Unknown;
    mutable std::mutex reasonMutex_;
    std::string reason_;
};

}
