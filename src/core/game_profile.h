#pragma once
#include "game_ready.h"
#include "invoker.h"
#include "native_context.h"
#include "shvi/shvi.h"
#include "online_guard.h"
#include "pattern.h"
#include "pe.h"

#include <memory>
#include <string>
#include <vector>

namespace shvi {

struct HostInfo {
    HMODULE exe = nullptr;
    std::wstring exePath, exeName, exeDir, dataDir;
    pe::FileVersion version;
    std::uint64_t imageSize = 0;
};

enum class ResolveResult { Ok, Retry  , Unsupported };

class GameProfile {
public:
    using TickFn = void (*)();
    virtual ~GameProfile() = default;

    virtual const char* Name() const = 0;
    virtual bool Matches(const HostInfo& host) const = 0;
    virtual std::uint32_t Build() const = 0;

    virtual std::vector<std::wstring_view> AntiCheatModules() const = 0;
    virtual std::vector<std::wstring_view> OnlineCommandLineFlags() const = 0;

    virtual ResolveResult Resolve(const HostInfo& host, const pe::Module& exe, std::string* log) = 0;

    virtual NativeTarget FindTarget(std::uint64_t hash) = 0;

    virtual std::vector<scan::Target> ScanTargets() const { return {}; }
    virtual rage::VectorFixupFn VectorFixup() const { return rage::GenericVectorFixup; }

    virtual bool InstallTick(TickFn tick) = 0;
    virtual void RemoveTick() = 0;

    virtual GameMode QueryMode(Invoker& inv) = 0;

    virtual Readiness GameReady() { return Readiness::Unknown; }
    virtual int MainLockDepth() { return 0; }
    virtual int ReleaseMainLock(int) { return 0; }

    virtual std::uint64_t* GlobalPtr(std::int32_t  ) { return nullptr; }

    virtual int WorldGetAll(std::uint32_t  , std::uint64_t*  , int  ) { return -4; }
    virtual int WorldFind(std::uint32_t  , const float*  , float  , std::uint64_t  , shvi_entity_info*  , int  ) { return -4; }
    virtual bool WorldRef(std::uint32_t  , const shvi_entity_info&  , std::uint64_t*  ) { return false; }
    virtual void* EntityPtr(const std::uint64_t*  ) { return nullptr; }

    virtual void* StaticPtr(std::uint32_t  , std::uint32_t  , std::uint32_t  ) { return nullptr; }

    virtual int CallScriptFunction(std::uint32_t  , std::uint32_t  , const std::uint64_t*  ,
                                   std::uint32_t  , std::uint64_t*  , std::uint32_t  ) {
        return -4;
    }
    virtual int PinScriptObject(std::uint64_t  , std::uint64_t*  ) { return -4; }
    virtual int UnpinScriptObject(std::uint64_t  ) { return -4; }

    virtual std::uint64_t WaitNativeHash() const { return 0; }
};

std::vector<std::unique_ptr<GameProfile>> CreateGta6Profiles();

}
