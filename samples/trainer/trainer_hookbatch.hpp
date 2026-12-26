#pragma once
#include <windows.h>
#include <MinHook.h>
#include <vector>
namespace vyhook {
inline bool batch = false;
inline std::vector<void*> noted;
inline MH_STATUS On(void* at) {
    if (!batch) return MH_EnableHook(at);
    const MH_STATUS s = MH_QueueEnableHook(at);
    if (s == MH_OK) noted.push_back(at);
    return s;
}
inline void Begin() { batch = true, noted.clear(); }
inline int End() {
    batch = false;
    if (MH_ApplyQueued() == MH_OK) return static_cast<int>(noted.size());
    int n = 0;
    for (void* at : noted) { const MH_STATUS s = MH_EnableHook(at); n += s == MH_OK || s == MH_ERROR_ENABLED; }
    return n;
}
}
