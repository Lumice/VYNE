#include <shvi/shvi.h>

#include <MinHook.h>
#include <windows.h>
#include <intrin.h>

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <utility>

namespace {

const shvi_api* g_api;
unsigned char* g_base;
std::uint64_t g_size;

constexpr std::uint32_t kMgrRva = 0x9E24998u;
constexpr std::uint32_t kDirect[] = {0x22FDFF0u, 0x583F040u, 0x235A4E0u,
                                     0x44D0BF0u, 0x44D0A50u, 0x44D0F10u};
constexpr int kMaxHooks = 72;

using Fn = std::uint64_t(__fastcall*)(std::uint64_t, std::uint64_t, std::uint64_t, std::uint64_t, std::uint64_t,
                                      std::uint64_t, std::uint64_t, std::uint64_t);
Fn g_orig[kMaxHooks];
std::uint32_t g_rva[kMaxHooks];
volatile LONG g_distinct[kMaxHooks];
volatile LONG g_off[kMaxHooks];
constexpr LONG kMaxDistinct = 150;

struct Entry {
    volatile LONG used;
    int hook;
    std::uint64_t a1, a2, a3, d2, d3, d2q8, caller;
    std::uint64_t first;
    std::uint64_t block[12];
    std::uint64_t script;
    std::uint64_t thread[16];
    volatile LONG count;
    volatile LONG written;
};
constexpr int kSlots = 16384;
Entry g_tab[kSlots];
volatile LONG g_dropped;

std::uint64_t ReadU32(std::uint64_t p) {
    __try {
        if (p < 0x10000) return ~0ull;
        return *reinterpret_cast<const std::uint32_t*>(p);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return ~0ull;
    }
}
std::uint64_t ReadU64(std::uint64_t p) {
    __try {
        if (p < 0x10000) return ~0ull;
        return *reinterpret_cast<const std::uint64_t*>(p);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return ~0ull;
    }
}
std::uint64_t ScriptHash() {
    static const unsigned char kBytes[] = {0x56, 0x48, 0x83, 0xec, 0x30, 0x48, 0x8d, 0x74, 0x24, 0x2c, 0x48, 0x89};
    if (std::memcmp(g_base + 0x20F36C0u, kBytes, sizeof(kBytes)) != 0) return ~0ull;
    __try {
        return reinterpret_cast<std::uint32_t(__fastcall*)()>(g_base + 0x20F36C0u)();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return ~0ull;
    }
}
void ThreadDump(std::uint64_t out[16]) {
    for (int k = 0; k < 16; ++k) out[k] = ~0ull;
    static const unsigned char kBytes[] = {0x56, 0x48, 0x83, 0xec, 0x30, 0x48, 0x8d, 0x74, 0x24, 0x2c, 0x48, 0x89};
    if (std::memcmp(g_base + 0x20F36C0u, kBytes, sizeof(kBytes)) != 0) return;
    __try {
        std::uint32_t id = 0;
        reinterpret_cast<void(__fastcall*)(std::uint32_t*)>(g_base + 0x4F61E80u)(&id);
        auto* th = reinterpret_cast<const std::uint64_t*>(reinterpret_cast<void*(__fastcall*)(std::uint32_t)>(g_base + 0x4F61F30u)(id));
        if (!th) return;
        for (int k = 0; k < 16; ++k) out[k] = th[k];
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}
std::uint64_t Rel(std::uint64_t p) {
    auto b = reinterpret_cast<std::uint64_t>(g_base);
    return (p >= b && p < b + g_size) ? p - b : p;
}

void Record(int hook, std::uint64_t a1, std::uint64_t a2, std::uint64_t a3, std::uint64_t caller) {
    if (g_off[hook]) return;
    const bool plain = g_rva[hook] == 0x44D0BF0u || g_rva[hook] == 0x44D0A50u || g_rva[hook] == 0x44D0F10u;
    const std::uint64_t d2 = plain ? (a2 & 0xFFFFFFFFull) : ReadU32(a2), d3 = plain ? a3 : ReadU32(a3);
    const std::uint64_t q8 = g_rva[hook] == 0x583F040u ? ReadU64(a2 + 8) : (plain ? (a1 ^ (a3 << 1)) : 0);
    const std::uint64_t key2 = g_rva[hook] == 0x583F040u ? (Rel(ReadU64(a2)) ^ (q8 << 1) ^ (ReadU32(a2 + 0x10) << 7)) : 0;
    std::uint64_t h = (static_cast<std::uint64_t>(hook) * 0x9E3779B97F4A7C15ull) ^ (key2 * 0xC2B2AE3D27D4EB4Full) ^
                      (d2 * 0x165667B19E3779F9ull) ^ (caller * 0x27D4EB2F165667C5ull);
    for (int n = 0; n < 64; ++n) {
        Entry& e = g_tab[(h + static_cast<std::uint64_t>(n)) % kSlots];
        if (e.used == 2) {
            if (e.hook == hook && e.caller == caller && e.d2 == d2 && e.d2q8 == q8) {
                InterlockedIncrement(&e.count);
                return;
            }
            continue;
        }
        if (InterlockedCompareExchange(&e.used, 1, 0) == 0) {
            if (InterlockedIncrement(&g_distinct[hook]) > kMaxDistinct) InterlockedExchange(&g_off[hook], 1);
            e.hook = hook, e.a1 = a1, e.a2 = a2, e.a3 = a3, e.d2 = d2, e.d3 = d3, e.d2q8 = q8, e.caller = caller;
            e.first = GetTickCount64();
            e.script = plain ? ScriptHash() : 0;
            if (plain) ThreadDump(e.thread);
            if (g_rva[hook] == 0x44D0F10u)
                for (int k = 0; k < 12; ++k) e.block[k] = ReadU64(a3 + static_cast<std::uint64_t>(k) * 8);
            e.count = 1;
            InterlockedExchange(&e.used, 2);
            return;
        }
    }
    InterlockedIncrement(&g_dropped);
}

template <int I>
std::uint64_t __fastcall Detour(std::uint64_t a, std::uint64_t b, std::uint64_t c, std::uint64_t d, std::uint64_t e,
                                std::uint64_t f, std::uint64_t g, std::uint64_t h) {
    Record(I, a, b, c, Rel(reinterpret_cast<std::uint64_t>(_ReturnAddress())));
    return g_orig[I](a, b, c, d, e, f, g, h);
}

template <int... Is>
constexpr void* const* MakeDetours(std::integer_sequence<int, Is...>) {
    static void* const t[] = {reinterpret_cast<void*>(&Detour<Is>)...};
    return t;
}

void Line(FILE* f, const char* s);
struct UiEv { std::uint32_t type; std::int32_t i; std::uint32_t hash, pad0, container, pad1; };
using PostFn = std::uint64_t(__fastcall*)(void*, std::uint32_t, const UiEv*);
PostFn g_postOrig;
struct PostRec { volatile LONG used; std::uint32_t chan, type, hash; std::int32_t i; std::uint64_t caller, first; LONG count; int written; };
constexpr int kPostSlots = 8192;
PostRec g_post[kPostSlots];
volatile LONG g_postDropped;
std::uint64_t __fastcall PostDetour(void* mgr, std::uint32_t chan, const UiEv* ev) {
    if (ev) {
        std::uint32_t type = 0, hash = 0;
        std::int32_t iv = 0;
        __try { type = ev->type, hash = ev->hash, iv = ev->i; } __except (EXCEPTION_EXECUTE_HANDLER) {}
        const std::uint64_t caller = Rel(reinterpret_cast<std::uint64_t>(_ReturnAddress()));
        const std::uint64_t h = (chan * 0x9E3779B97F4A7C15ull) ^ (type * 0xC2B2AE3D27D4EB4Full) ^ (hash * 0x165667B19E3779F9ull) ^
                                (static_cast<std::uint32_t>(iv) * 0x27D4EB2F165667C5ull) ^ caller;
        bool done = false;
        for (int n = 0; n < 32 && !done; ++n) {
            PostRec& r = g_post[(h + static_cast<std::uint64_t>(n)) % kPostSlots];
            if (r.used == 2) {
                if (r.chan == chan && r.type == type && r.hash == hash && r.i == iv && r.caller == caller) { InterlockedIncrement(&r.count); done = true; }
                continue;
            }
            if (InterlockedCompareExchange(&r.used, 1, 0) == 0) {
                r.chan = chan, r.type = type, r.hash = hash, r.i = iv, r.caller = caller, r.first = GetTickCount64(), r.count = 1;
                InterlockedExchange(&r.used, 2);
                done = true;
            }
        }
        if (!done) InterlockedIncrement(&g_postDropped);
    }
    return g_postOrig(mgr, chan, ev);
}
using AppStateFn = void(__fastcall*)(const void*, std::uint16_t, std::uint32_t*, std::uint32_t);
std::uint32_t g_appKey[256], g_appState[256];
int g_appN;
void PollApps(FILE* f) {
    char b[160];
    __try {
        const std::uint64_t mgr = *reinterpret_cast<const std::uint64_t*>(g_base + 0x9E24E10u);
        if (mgr < 0x10000) return;
        const std::uint64_t entries = *reinterpret_cast<const std::uint64_t*>(mgr + 0x20);
        const std::uint16_t count = *reinterpret_cast<const std::uint16_t*>(mgr + 0x28);
        if (!entries || !count || count > 256) return;
        for (int k = 0; k < count; ++k) {
            const std::uint32_t key = *reinterpret_cast<const std::uint32_t*>(entries + static_cast<std::uint64_t>(k) * 16);
            std::uint32_t st = 0;
            reinterpret_cast<AppStateFn>(g_base + 0x6AFFB0u)(reinterpret_cast<const void*>(entries), count, &st, key);
            int at = -1;
            for (int j = 0; j < g_appN; ++j) if (g_appKey[j] == key) at = j;
            if (at < 0 && g_appN < 256) at = g_appN++, g_appKey[at] = key, g_appState[at] = ~0u;
            if (at < 0 || g_appState[at] == st) continue;
            SYSTEMTIME t;
            GetLocalTime(&t);
            std::snprintf(b, sizeof(b), "%02d:%02d:%02d.%03d APP %08X state %08X -> %08X%s", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds,
                          key, g_appState[at], st, st == 0x4AA67983u ? " (closed)" : "");
            g_appState[at] = st;
            Line(f, b);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
}
void WritePosts(FILE* f) {
    char b[200];
    for (PostRec& r : g_post) {
        if (r.used != 2 || r.written) continue;
        r.written = 1;
        SYSTEMTIME t;
        GetLocalTime(&t);
        std::snprintf(b, sizeof(b), "%02d:%02d:%02d.%03d EVENT channel %08X type %u hash %08X int %d caller+0x%llX", t.wHour, t.wMinute,
                      t.wSecond, t.wMilliseconds, r.chan, r.type, r.hash, r.i, static_cast<unsigned long long>(r.caller));
        Line(f, b);
    }
}

int g_hooks;
bool Hook(std::uint32_t rva) {
    for (int i = 0; i < g_hooks; ++i)
        if (g_rva[i] == rva) return true;
    if (g_hooks >= kMaxHooks) return false;
    static void* const* detours = MakeDetours(std::make_integer_sequence<int, kMaxHooks>{});
    void* target = g_base + rva;
    const int i = g_hooks;
    g_rva[i] = rva;
    if (MH_CreateHook(target, detours[i], reinterpret_cast<void**>(&g_orig[i])) != MH_OK) return false;
    ++g_hooks;
    return MH_EnableHook(target) == MH_OK;
}

void Line(FILE* f, const char* s) {
    std::fputs(s, f);
    std::fputc('\n', f);
    std::fflush(f);
}

void ScriptMain(void*) {
    char b[512];
    std::uint64_t size = 0;
    HMODULE core = GetModuleHandleW(L"shvi_core.dll");
    using BaseFn = void*(__cdecl*)(std::uint64_t*);
    auto getBase = core ? reinterpret_cast<BaseFn>(GetProcAddress(core, "shvi_title_base")) : nullptr;
    g_base = getBase ? static_cast<unsigned char*>(getBase(&size)) : nullptr;
    g_size = size;
    FILE* f = nullptr;
    char path[MAX_PATH];
    GetModuleFileNameA(nullptr, path, MAX_PATH);
    if (char* s = std::strrchr(path, '\\')) std::strcpy(s + 1, "shvi\\uilog.txt");
    f = std::fopen(path, "w");
    if (!f || !g_base || g_size < kMgrRva + 8) {
        g_api->log("uilog: title base unknown or log file not writable, off");
        return;
    }
    static const unsigned char kClose[] = {0x56, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0x35};
    if (std::memcmp(g_base + 0x44F8570u, kClose, sizeof(kClose)) != 0) {
        Line(f, "uilog: game build differs, off");
        return;
    }
    std::uint64_t mgr = 0;
    for (int t = 0; t < 600 && !(mgr = *reinterpret_cast<std::uint64_t*>(g_base + kMgrRva)); ++t) g_api->script_wait(500);
    MH_Initialize();
    for (std::uint32_t r : kDirect) Hook(r);
    {
        static const unsigned char kPost[19] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x81, 0xEC, 0x78, 0x01, 0x00, 0x00};
        if (std::memcmp(g_base + 0x1B96760u, kPost, sizeof(kPost)) == 0 &&
            MH_CreateHook(g_base + 0x1B96760u, reinterpret_cast<void*>(&PostDetour), reinterpret_cast<void**>(&g_postOrig)) == MH_OK &&
            MH_EnableHook(g_base + 0x1B96760u) == MH_OK)
            Line(f, "uilog: v6 UI event hook on (+0x1B96760)");
        else
            Line(f, "uilog: v6 UI event hook NOT placed (bytes differ)");
    }
    int vt = 0;
    if (mgr) {
        auto* table = *reinterpret_cast<std::uint64_t**>(mgr);
        std::snprintf(b, sizeof(b), "uilog: manager %p vtable +0x%llX", reinterpret_cast<void*>(mgr),
                      static_cast<unsigned long long>(Rel(reinterpret_cast<std::uint64_t>(table))));
        Line(f, b);
        for (int i = 0; i < 64; ++i) {
            std::uint64_t p = ReadU64(reinterpret_cast<std::uint64_t>(table + i));
            std::uint64_t r = Rel(p);
            if (r == p || r >= g_size) break;
            const bool own = (r >= 0x2340000u && r < 0x2370000u) || (r >= 0x5830000u && r < 0x5850000u);
            if (own && Hook(static_cast<std::uint32_t>(r))) ++vt;
            std::snprintf(b, sizeof(b), "uilog: vtable[%d] = +0x%llX", i, static_cast<unsigned long long>(r));
            Line(f, b);
        }
    }
    std::snprintf(b, sizeof(b), "uilog: %d hooks (%d from the vtable). Open the real wardrobe now; note the time.", g_hooks, vt);
    Line(f, b);
    g_api->log(b);
    for (;;) {
        g_api->script_wait(100);
        PollApps(f);
        WritePosts(f);
        for (int i = 0; i < g_hooks; ++i)
            if (g_off[i] == 1) {
                MH_DisableHook(g_base + g_rva[i]);
                g_off[i] = 2;
                std::snprintf(b, sizeof(b), "uilog: fn+0x%X is busy (over %ld distinct calls), unhooked", g_rva[i], kMaxDistinct);
                Line(f, b);
            }
        for (Entry& e : g_tab) {
            if (e.used != 2 || e.written) continue;
            e.written = 1;
            SYSTEMTIME st;
            GetLocalTime(&st);
            std::snprintf(b, sizeof(b),
                          "%02d:%02d:%02d.%03d fn+0x%X a1=%llX a2=%llX a3=%llX *a2=%llX *a3=%llX msg_id=%llX caller+0x%llX",
                          st.wHour, st.wMinute, st.wSecond, st.wMilliseconds, g_rva[e.hook],
                          static_cast<unsigned long long>(Rel(e.a1)), static_cast<unsigned long long>(Rel(e.a2)),
                          static_cast<unsigned long long>(e.a3), static_cast<unsigned long long>(e.d2),
                          static_cast<unsigned long long>(e.d3), static_cast<unsigned long long>(e.d2q8),
                          static_cast<unsigned long long>(e.caller));
            Line(f, b);
            if (e.script) {
                std::snprintf(b, sizeof(b), "    script hash %08llX", static_cast<unsigned long long>(e.script));
                Line(f, b);
                std::snprintf(b, sizeof(b), "    thread:");
                for (int k = 0; k < 16; ++k) {
                    char w[24];
                    std::snprintf(w, sizeof(w), " %016llX", static_cast<unsigned long long>(e.thread[k]));
                    std::strcat(b, w);
                }
                Line(f, b);
            }
            if (g_rva[e.hook] == 0x44D0F10u) {
                std::snprintf(b, sizeof(b), "    block:");
                for (int k = 0; k < 12; ++k) {
                    char w[24];
                    std::snprintf(w, sizeof(w), " %016llX", static_cast<unsigned long long>(e.block[k]));
                    std::strcat(b, w);
                }
                Line(f, b);
            }
        }
    }
}

}

extern "C" SHVI_PLUGIN_EXPORT int shvi_plugin_load(const shvi_api* a) {
    if (!shvi_api_compatible(a)) return SHVI_E_ABI_MISMATCH;
    g_api = a;
    return a->script_register(SHVI_THIS_MODULE, ScriptMain, nullptr);
}
