// SPDX-License-Identifier: GPL-3.0-or-later
// MinHook's interface over PengVIn's detour chains, so VYNE's hooks and other mods' can be on one
// function, and code patches made with the title's other threads paused.
#include <MinHook.h>
#include <windows.h>
#include <main.h>
#include <vyne_compat.h>

#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>
#include <unordered_map>

extern "C" void *shvi_title_base(uint64_t *size);

namespace {
struct Hook {
    uint64_t handle;
    bool on;
    bool queued;
};
std::mutex g_mu;
std::unordered_map<void *, Hook> g_hooks;

MH_STATUS status(uint32_t s) {
    switch (s) {
    case PENGVIN_HOOK_OK:
        return MH_OK;
    case PENGVIN_HOOK_INVALID:
        return MH_ERROR_NOT_EXECUTABLE;
    case PENGVIN_HOOK_NO_MEMORY:
        return MH_ERROR_MEMORY_ALLOC;
    case PENGVIN_HOOK_BUSY:
        return MH_ERROR_MEMORY_PROTECT;
    case PENGVIN_HOOK_NOT_FOUND:
        return MH_ERROR_NOT_CREATED;
    default:
        return MH_ERROR_UNSUPPORTED_FUNCTION;
    }
}

const char *reason(uint32_t s) {
    static const char *const names[] = {"ok", "not title code", "its bytes differ", "its first instructions cannot be moved",
                                        "no memory near it", "busy", "another hook covers it", "not found"};
    return s < std::size(names) ? names[s] : "unknown";
}

MH_STATUS set(Hook &h, bool on) {
    if (h.on == on)
        return on ? MH_ERROR_ENABLED : MH_ERROR_DISABLED;
    const auto &d = vyneHost()->detours;
    const uint32_t s = d.set_enabled(d.ctx, h.handle, on);
    if (s == PENGVIN_HOOK_OK)
        h.on = on;
    return status(s);
}

// A jump, as every hook writes over a function's start.
bool jumps(const uint8_t *f) {
    return f[0] == 0xE9 || (f[0] == 0xFF && f[1] == 0x25);
}

template <class F> MH_STATUS each(void *target, F f) {
    std::lock_guard<std::mutex> l(g_mu);
    if (target) {
        const auto it = g_hooks.find(target);
        return it == g_hooks.end() ? MH_ERROR_NOT_CREATED : f(it->second);
    }
    for (auto &[_, h] : g_hooks)
        f(h);
    return MH_OK;
}
}  // namespace

// Only where a function has another mod's hook: what VYNE hooked itself reads as it does on Windows,
// and code changed anywhere else stays "not as expected".
bool vyOwnBytesAre(const void *at, const void *bytes, size_t n) {
    const pengvin_host_api_t *host = vyneHost();
    uint64_t size = 0;
    const uintptr_t base = uintptr_t(shvi_title_base(&size));
    const uintptr_t a = uintptr_t(at), start = a & ~uintptr_t(15);  // the title aligns its functions to 16
    uint8_t own[64];
    if (!host || !base || start < base || a - base >= size || n > sizeof own || !jumps(reinterpret_cast<const uint8_t *>(start)))
        return false;
    {
        std::lock_guard<std::mutex> l(g_mu);
        if (g_hooks.count(reinterpret_cast<void *>(start)))
            return false;
    }
    const auto &more = host->detours_more;
    return more.original_bytes(more.ctx, a, own, n) && !memcmp(own, bytes, n);
}

MH_STATUS MH_Initialize() {
    return MH_OK;
}

MH_STATUS MH_Uninitialize() {
    return MH_OK;
}

// PengVIn's links go in switched on; MinHook's are created switched off. The link is on for the
// moment between the two calls, with *original already set, so a call then runs the detour.
MH_STATUS MH_CreateHook(void *target, void *detour, void **original) {
    const pengvin_host_api_t *host = vyneHost();
    if (!host || !target || !detour)
        return MH_ERROR_NOT_INITIALIZED;
    std::lock_guard<std::mutex> l(g_mu);
    if (g_hooks.count(target))
        return MH_ERROR_ALREADY_CREATED;
    static uintptr_t unused;
    pengvin_detour_desc_t desc{};
    desc.size = sizeof desc;
    desc.target = uintptr_t(target);
    desc.detour = uintptr_t(detour);
    desc.out_original = original ? reinterpret_cast<uintptr_t *>(original) : &unused;
    Hook h{};
    const bool shared = jumps(static_cast<const uint8_t *>(target));
    const uint32_t s = host->detours.install(host->detours.ctx, &desc, &h.handle);
    if (s != PENGVIN_HOOK_OK) {
        char line[128];
        snprintf(line, sizeof line, "hook at 0x%llX refused: %s", (unsigned long long)(uintptr_t(target) - host->title_base),
                 reason(s));
        logLine(line);
        return status(s);
    }
    if (shared) {
        char line[96];
        snprintf(line, sizeof line, "hook at 0x%llX shared with another mod",
                 (unsigned long long)(uintptr_t(target) - host->title_base));
        logLine(line);
    }
    h.on = host->detours.set_enabled(host->detours.ctx, h.handle, false) != PENGVIN_HOOK_OK;
    g_hooks.emplace(target, h);
    return MH_OK;
}

MH_STATUS MH_RemoveHook(void *target) {
    std::lock_guard<std::mutex> l(g_mu);
    const auto it = g_hooks.find(target);
    if (it == g_hooks.end())
        return MH_ERROR_NOT_CREATED;
    const auto &d = vyneHost()->detours;
    const uint32_t s = d.remove(d.ctx, it->second.handle);
    if (s == PENGVIN_HOOK_OK)
        g_hooks.erase(it);
    return status(s);
}

MH_STATUS MH_EnableHook(void *target) {
    return each(target, [](Hook &h) { return set(h, true); });
}

MH_STATUS MH_DisableHook(void *target) {
    return each(target, [](Hook &h) { return set(h, false); });
}

MH_STATUS MH_QueueEnableHook(void *target) {
    return each(target, [](Hook &h) {
        h.queued = true;
        return MH_OK;
    });
}

// As MinHook's: the first error, with every other queued hook still switched on.
MH_STATUS MH_ApplyQueued() {
    MH_STATUS first = MH_OK;
    each(nullptr, [&first](Hook &h) {
        if (h.queued && !h.on)
            if (const MH_STATUS s = set(h, true); s != MH_OK && first == MH_OK)
                first = s;
        h.queued = false;
        return MH_OK;
    });
    return first;
}

const char *MH_StatusToString(MH_STATUS s) {
    return s == MH_OK ? "MH_OK" : "a hook error";
}

bool vyPatchCode(void *at, const void *bytes, size_t n) {
    if (!at || !bytes || !n || n > PENGVIN_CODE_PATCH_MAX)
        return false;
    uint8_t now[PENGVIN_CODE_PATCH_MAX];
    memcpy(now, at, n);
    const PvCodePatch patch{uintptr_t(at), now, static_cast<const uint8_t *>(bytes), uint32_t(n)};
    const int rc = pv_patch_paused(&patch, 1, 16);
    if (rc) {
        char line[96];
        snprintf(line, sizeof line, "a code patch at %p was refused (%d)", at, rc);
        logLine(line);
    }
    return rc == 0;
}
