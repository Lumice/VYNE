#include <windows.h>

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include <shvi/shvi.hpp>

namespace budget {
long long ReadFile();
std::atomic<long long> want{-2};
std::atomic<long long> own{0}, now{0}, used{0};
std::atomic<int> state{0};

namespace {
constexpr unsigned kBudget = 0x09C3E060u, kUsed = 0x098D26D8u, kInit = 0x024796BCu;
constexpr unsigned char kInitBytes[10] = {0x49, 0xbb, 0x00, 0x00, 0xc0, 0x85, 0x01, 0x00, 0x00, 0x00};

unsigned char* Base(unsigned long long* size) {
    HMODULE core = GetModuleHandleW(L"shvi_core.dll");
    using BaseFn = void*(__cdecl*)(unsigned long long*);
    auto f = core ? reinterpret_cast<BaseFn>(GetProcAddress(core, "shvi_title_base")) : nullptr;
    return f ? static_cast<unsigned char*>(f(size)) : nullptr;
}
bool Read(const unsigned char* p, void* out, std::size_t n) {
    __try { std::memcpy(out, p, n); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
bool Write64(unsigned char* p, std::uint64_t v) {
    __try { *reinterpret_cast<volatile std::uint64_t*>(p) = v; return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
void Say(const char* s) {
    if (auto* a = shvi::api()) a->log(s);
}

DWORD WINAPI Run(void*) {
    if (want.load() == -2) want = ReadFile();
    unsigned char* base = nullptr;
    unsigned long long size = 0;
    std::uint64_t mine = 0;
    for (int tick = 0;; ++tick) {
        Sleep(tick < 3000 ? 50 : 500);
        if (!base) {
            base = Base(&size);
            if (!base) continue;
            unsigned char head[10] = {};
            if (size < kBudget + 8 || !Read(base + kInit, head, 10) || std::memcmp(head, kInitBytes, 10) != 0) {
                state = -1;
                Say("trainer: stream budget: the game's code differs; not used");
                return 0;
            }
        }
        std::uint64_t b = 0, u = 0;
        if (!Read(base + kBudget, &b, 8) || !Read(base + kUsed, &u, 8) || !b) continue;
        if (b != mine && (b == 0x185C00000ull || b == 0xF8900000ull || !own.load())) {
            own = static_cast<long long>(b);
            if (state.load() != 1) {
                char m[160];
                std::snprintf(m, sizeof(m), "trainer: stream budget: the game's own is %llu MB; asked %lld MB", b >> 20, want.load());
                Say(m);
                state = 1;
            }
        }
        used = static_cast<long long>(u);
        const std::uint64_t ownB = static_cast<std::uint64_t>(own.load());
        const long long w = want.load();
        std::uint64_t target = ownB;
        if (w > 0 && (static_cast<std::uint64_t>(w) << 20) < ownB) {
            target = static_cast<std::uint64_t>(w) << 20;
            const std::uint64_t inUse = (u + 0xFFFFull) & ~0xFFFFull;
            if (target < inUse) target = inUse;
            if (target > ownB) target = ownB;
        }
        if (target != b) {
            if (Write64(base + kBudget, target)) mine = target;
        }
        now = static_cast<long long>(target);
    }
}
}

long long ReadFile() {
    char path[MAX_PATH] = {};
    HMODULE core = GetModuleHandleW(L"shvi_core.dll");
    if (!core || !GetModuleFileNameA(core, path, MAX_PATH)) return 0;
    std::string p = path;
    p = p.substr(0, p.find_last_of('\\') + 1) + "stream-budget.txt";
    long long mb = 0;
    if (FILE* f = std::fopen(p.c_str(), "rb")) {
        char line[64] = {};
        if (std::fgets(line, sizeof(line), f)) mb = std::atoll(line);
        std::fclose(f);
    }
    return mb > 0 && mb < 100000 ? mb : 0;
}
void Save(long long mb) {
    char path[MAX_PATH] = {};
    HMODULE core = GetModuleHandleW(L"shvi_core.dll");
    if (!core || !GetModuleFileNameA(core, path, MAX_PATH)) return;
    std::string p = path;
    p = p.substr(0, p.find_last_of('\\') + 1) + "stream-budget.txt";
    if (FILE* f = std::fopen(p.c_str(), "wb")) {
        if (mb > 0) std::fprintf(f, "%lld\r\n", mb);
        else std::fputs("default\r\n", f);
        std::fclose(f);
    }
    want = mb > 0 ? mb : 0;
}
void Start() {
    static std::atomic<bool> started{false};
    if (started.exchange(true)) return;
    if (HANDLE t = CreateThread(nullptr, 0, &Run, nullptr, 0, nullptr)) CloseHandle(t);
}
namespace {
struct AutoStart { AutoStart() { Start(); } } g_autoStart;
}
}
