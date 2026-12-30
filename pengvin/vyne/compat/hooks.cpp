// SPDX-License-Identifier: GPL-3.0-or-later
// MinHook's interface over PengVIn's detour chains, so VYNE's hooks and other mods' can be on one
// function, and code patches made with the title's other threads paused.
#include <MinHook.h>
#include <windows.h>
#include <main.h>
#include <vyne_compat.h>

#include <atomic>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

extern "C" void *shvi_title_base(uint64_t *size);

namespace {
struct Hook {
    uint64_t handle;
    bool on;
    bool queued;
};
std::mutex g_mu;
std::unordered_map<void *, Hook> g_hooks;

// The title's code VYNE changed: what was there, and what VYNE wrote.
struct Patch {
    uint8_t *at;
    std::vector<uint8_t> own, mine;
};
std::mutex g_patchMu;
std::vector<Patch> g_patches;
// Set by vyStop: nothing of VYNE's goes into the title's code any more.
std::atomic<bool> g_stopped{false};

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
    if (on && g_stopped)
        return MH_ERROR_NOT_INITIALIZED;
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
    if (g_stopped)
        return MH_ERROR_NOT_INITIALIZED;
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

// What is really there now counts, not the title's file (vyMemcmp): a place that holds neither the
// title's own bytes nor VYNE's is another mod's, and stays as it is.
bool vyPatchCode(void *at, const void *bytes, size_t n) {
    const pengvin_host_api_t *host = vyneHost();
    if (!host || !at || !bytes || !n || n > PENGVIN_CODE_PATCH_MAX)
        return false;
    std::lock_guard<std::mutex> l(g_patchMu);
    if (g_stopped)
        return false;
    uint8_t *const to = static_cast<uint8_t *>(at);
    const uint8_t *const want = static_cast<const uint8_t *>(bytes);
    uint8_t now[PENGVIN_CODE_PATCH_MAX], own[PENGVIN_CODE_PATCH_MAX];
    memcpy(now, to, n);
    Patch *before = nullptr;
    for (Patch &p : g_patches)
        if (p.at == to && p.mine.size() == n)
            before = &p;
    const auto &more = host->detours_more;
    const bool known = before ? !memcmp(now, before->mine.data(), n)
                              : more.original_bytes(more.ctx, uintptr_t(at), own, n) && !memcmp(now, own, n);
    char line[128];
    if (!known) {
        snprintf(line, sizeof line, "the code at 0x%llX is not the title's own: left alone",
                 (unsigned long long)(uintptr_t(at) - host->title_base));
        logLine(line);
        return false;
    }
    const PvCodePatch patch{uintptr_t(at), now, want, uint32_t(n)};
    if (const int rc = pv_patch_paused(&patch, 1, 16)) {
        snprintf(line, sizeof line, "a code patch at %p was refused (%d)", at, rc);
        logLine(line);
        return false;
    }
    if (before)
        before->mine.assign(want, want + n);
    else
        g_patches.push_back({to, {now, now + n}, {want, want + n}});
    return true;
}

bool vyStop(bool closing) {
    g_stopped = true;
    bool done = true;
    {
        std::lock_guard<std::mutex> l(g_mu);
        for (auto &[_, h] : g_hooks) {
            h.queued = false;
            if (h.on)
                done &= set(h, false) == MH_OK;
        }
    }
    if (closing)
        return done;
    std::lock_guard<std::mutex> l(g_patchMu);
    for (size_t i = g_patches.size(); i--;) {
        const Patch &p = g_patches[i];
        const uint32_t n = uint32_t(p.mine.size());
        if (memcmp(p.at, p.own.data(), n)) {
            const PvCodePatch back{uintptr_t(p.at), p.mine.data(), p.own.data(), n};
            const int rc = pv_patch_paused(&back, 1, 16);
            if (rc == -2) {  // a thread is in it: again in the next frame
                done = false;
                continue;
            }
            if (rc) {
                char line[128];
                snprintf(line, sizeof line, "the code at %p could not be put back (%d)", static_cast<void *>(p.at), rc);
                logLine(line);
            }
        }
        g_patches.erase(g_patches.begin() + std::ptrdiff_t(i));
    }
    return done;
}
