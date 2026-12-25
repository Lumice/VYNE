#pragma once
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <vector>

namespace shvi {

class FiberScheduler {
public:
    using ScriptFn = void (*)(void* user);
    using Clock = std::function<std::uint64_t()>;

    explicit FiberScheduler(Clock clock = {});
    ~FiberScheduler();
    FiberScheduler(const FiberScheduler&) = delete;
    FiberScheduler& operator=(const FiberScheduler&) = delete;

    int Add(void* owner, ScriptFn fn, void* user, std::size_t stackSize = 0);
    void RemoveOwner(void* owner);
    void KillAll();

    void Tick();

    static void Wait(std::uint32_t ms);
    static bool InScript();

    std::size_t Live() const;
    std::size_t Crashed() const;

private:
    enum class State { Ready, Done, Crashed, Removed };
    struct Script {
        int id;
        void* owner;
        ScriptFn fn;
        void* user;
        std::size_t stack;
        void* fiber = nullptr;
        std::uint64_t wakeAt = 0;
        State state = State::Ready;
        FiberScheduler* sched = nullptr;
    };

    static void __stdcall FiberProc(void* param);
    static void RunScript(Script* s);
    void Reap();

    Clock clock_;
    void* callerFiber_ = nullptr;
    std::vector<std::unique_ptr<Script>> scripts_;

    mutable std::mutex mutex_;
    std::vector<std::unique_ptr<Script>> pending_;
    std::vector<void*> removals_;
    bool killAll_ = false;
    int nextId_ = 1;
};

}
