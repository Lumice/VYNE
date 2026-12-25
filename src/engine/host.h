#pragma once
#include "scheduler.h"

#include <shvi/shvi.h>

#include <atomic>
#include <cstdint>
#include <functional>
#include <mutex>
#include <string>
#include <vector>

namespace shvi::engine {

class NativeBackend {
public:
    virtual ~NativeBackend() = default;
    virtual void Begin(std::uint64_t hash) = 0;
    virtual void Push(std::uint64_t value) = 0;
    virtual std::uint64_t* Call() = 0;
    virtual bool Exists(std::uint64_t hash) = 0;
};

class NullNatives final : public NativeBackend {
public:
    void Begin(std::uint64_t) override { ret_[0] = ret_[1] = ret_[2] = ret_[3] = 0; }
    void Push(std::uint64_t) override {}
    std::uint64_t* Call() override { return ret_; }
    bool Exists(std::uint64_t) override { return false; }

private:
    std::uint64_t ret_[4] = {};
};

struct HostConfig {
    std::string gameName = "GTA VI";
    std::uint32_t gameBuild = 0;
    std::string platform = SHVI_PLATFORM_NAME;
    std::function<void(const char*)> log;
    Scheduler::Clock clock;
    NativeBackend* natives = nullptr;
    std::function<void*(void*)> ownerOf;
};

class Host {
public:
    explicit Host(HostConfig cfg);
    ~Host();
    Host(const Host&) = delete;
    Host& operator=(const Host&) = delete;

    static Host* Current();
    const shvi_api* Api() const { return &api_; }

    void Frame();
    void Key(std::uint32_t vk, bool down);
    void Block(const char* why);
    bool Blocked() const { return blocked_.load(); }
    void RemoveOwner(void* owner);

    void SetLoadingOwner(void* owner) { loadingOwner_ = owner; }

    Scheduler& Scripts() { return scheduler_; }
    void Log(const char* fmt, ...);
    void* OwnerOf(void* address) const;

private:
    friend struct HostAbi;
    struct Callback { void* owner; void* fn; void* user; };

    HostConfig cfg_;
    NullNatives nullNatives_;
    NativeBackend* natives_;
    Scheduler scheduler_;
    shvi_api api_{};
    std::atomic<bool> blocked_{false};
    std::mutex cbMutex_;
    std::vector<Callback> ticks_, keys_;
    bool inTick_ = false;
    void* loadingOwner_ = nullptr;
    bool warnedOffThread_ = false;
    std::uint64_t zero_[4] = {};
};

void* PlatformModuleOf(void* address);

}
