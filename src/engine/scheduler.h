#pragma once
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <vector>

namespace shvi::engine {

class Scheduler {
public:
    using ScriptFn = void (*)(void* user);
    using Clock = std::function<std::uint64_t()>;

    explicit Scheduler(Clock clock = {});
    ~Scheduler();
    Scheduler(const Scheduler&) = delete;
    Scheduler& operator=(const Scheduler&) = delete;

    int Add(void* owner, ScriptFn fn, void* user, std::size_t stackSize = 0);
    void RemoveOwner(void* owner);
    void KillAll();

    void Tick();

    static void Wait(std::uint32_t ms);
    static bool InScript();

    std::size_t Live() const;
    std::size_t Crashed() const;

    static constexpr std::size_t kDefaultStack = 1u << 20;

    struct Script;

private:
    friend struct SchedulerAccess;
    void Reap();

    Clock clock_;
    struct Caller;
    std::unique_ptr<Caller> caller_;
    std::vector<std::unique_ptr<Script>> scripts_;

    mutable std::mutex mutex_;
    std::vector<std::unique_ptr<Script>> pending_;
    std::vector<void*> removals_;
    bool killAll_ = false;
    int nextId_ = 1;
};

}
