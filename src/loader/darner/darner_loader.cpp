#include <windows.h>
#include <shellapi.h>

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>

#pragma comment(lib, "shell32.lib")

#ifndef SHVI_START_ASI
extern "C" {
void* g_shvi_proxy_targets[64] = {};
}
#endif

#ifdef SHVI_START_ASI
#define LOADER_NAME "VYNE"
#else
#define LOADER_NAME "darner loader"
#endif

namespace {

#ifndef SHVI_START_ASI
#ifdef SHVI_PROXY_DXGI
const wchar_t kRealName[] = L"\\dxgi.dll";
const char* const kExports[] = {"ApplyCompatResolutionQuirking", "CompatString", "CompatValue", "CreateDXGIFactory",
                                "CreateDXGIFactory1", "CreateDXGIFactory2", "DXGID3D10CreateDevice", "DXGID3D10CreateLayeredDevice",
                                "DXGID3D10GetLayeredDeviceSize", "DXGID3D10RegisterLayers", "DXGIDeclareAdapterRemovalSupport",
                                "DXGIDisableVBlankVirtualization", "DXGIDumpJournal", "DXGIGetDebugInterface1",
                                "DXGIReportAdapterConfiguration", "PIXBeginCapture", "PIXEndCapture", "PIXGetCaptureState",
                                "SetAppCompatStringPointer", "UpdateHMDEmulationStatus"};
#else
const wchar_t kRealName[] = L"\\xinput1_4.dll";
const char* const kExports[] = {"XInputEnable", "XInputGetAudioDeviceIds", "XInputGetBatteryInformation", "XInputGetCapabilities",
                                "XInputGetKeystroke", "XInputGetState", "XInputSetState", "#100", "#101", "#102", "#103", "#104", "#108", "#109"};
#endif

std::uintptr_t MissingExport() {
    SetLastError(ERROR_PROC_NOT_FOUND);
    return ERROR_DEVICE_NOT_CONNECTED;
}

void LoadReal() {
    wchar_t path[MAX_PATH];
    UINT n = GetSystemDirectoryW(path, MAX_PATH);
    HMODULE real = nullptr;
    if (n && n + 16 < MAX_PATH) {
        lstrcatW(path, kRealName);
        real = LoadLibraryW(path);
    }
    for (std::size_t i = 0; i < sizeof(kExports) / sizeof(kExports[0]); ++i) {
        FARPROC p = nullptr;
        if (real) p = kExports[i][0] == '#' ? GetProcAddress(real, MAKEINTRESOURCEA(atoi(kExports[i] + 1))) : GetProcAddress(real, kExports[i]);
        g_shvi_proxy_targets[i] = p ? reinterpret_cast<void*>(p) : reinterpret_cast<void*>(&MissingExport);
    }
}
#endif

wchar_t g_game[MAX_PATH * 2] = {};
wchar_t g_log[MAX_PATH * 2] = {};

void Log(const char* fmt, ...) {
    if (!g_log[0]) return;
    FILE* f = nullptr;
    if (_wfopen_s(&f, g_log, L"a") || !f) return;
    SYSTEMTIME st;
    GetLocalTime(&st);
    std::fprintf(f, "[%02d:%02d:%02d] ", st.wHour, st.wMinute, st.wSecond);
    va_list a;
    va_start(a, fmt);
    std::vfprintf(f, fmt, a);
    va_end(a);
    std::fputc('\n', f);
    std::fclose(f);
}

bool FindGameExe() {
    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (!argv) return false;
    bool ok = false;
    for (int i = 1; i < argc && !ok; ++i) {
        const std::size_t len = std::wcslen(argv[i]);
        if (len > 4 && _wcsicmp(argv[i] + len - 4, L".exe") == 0 && len < MAX_PATH * 2) {
            lstrcpyW(g_game, argv[i]);
            ok = true;
        }
    }
    for (int i = 1; i < argc && !ok; ++i) {
        const wchar_t* dir = argv[i];
        if (dir[0] == L'-' && std::wcschr(dir, L'=')) dir = std::wcschr(dir, L'=') + 1;
        const std::size_t len = std::wcslen(dir);
        if (!len || len + 32 > MAX_PATH * 2) continue;
        lstrcpyW(g_game, dir);
        if (g_game[len - 1] != L'\\' && g_game[len - 1] != L'/') lstrcatW(g_game, L"\\");
        lstrcatW(g_game, L"game_scarlett_master.exe");
        const DWORD at = GetFileAttributesW(g_game);
        ok = at != INVALID_FILE_ATTRIBUTES && !(at & FILE_ATTRIBUTE_DIRECTORY);
    }
    LocalFree(argv);
    return ok;
}

struct Title {
    unsigned char* base = nullptr;
    std::uint64_t size = 0;
};

static const unsigned char kTitleSig[19] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x81, 0xec, 0x28, 0x01, 0x00, 0x00};
static const DWORD kTitleSigRva = 0x4DA5740;
static const DWORD kTitleStamp = 0x6AF783D4;
static const DWORD kTitleSize = 184995840;

int CheckImage(unsigned char* base, Title* out, int* confirmed) {
    __try {
        auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(base);
        if (dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew <= 0 || dos->e_lfanew > 4096) return 0;
        auto* nt = reinterpret_cast<IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
        if (nt->Signature != IMAGE_NT_SIGNATURE || nt->FileHeader.Machine != IMAGE_FILE_MACHINE_AMD64) return 0;
        if (nt->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC || nt->OptionalHeader.SizeOfImage < (64u << 20)) return 0;
        const bool title = nt->FileHeader.TimeDateStamp == kTitleStamp && nt->OptionalHeader.SizeOfImage == kTitleSize;
        if (confirmed) *confirmed = title;
        if (confirmed && !title && kTitleSigRva + sizeof(kTitleSig) < nt->OptionalHeader.SizeOfImage) {
            MEMORY_BASIC_INFORMATION ms{};
            if (VirtualQuery(base + kTitleSigRva, &ms, sizeof(ms)) && ms.State == MEM_COMMIT && !(ms.Protect & (PAGE_NOACCESS | PAGE_GUARD)))
                *confirmed = std::memcmp(base + kTitleSigRva, kTitleSig, sizeof(kTitleSig)) == 0;
        }
        out->base = base;
        out->size = nt->OptionalHeader.SizeOfImage;
        return 1;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}

bool FindTitleImpl(Title* t, bool confirm) {
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    auto* p = static_cast<unsigned char*>(si.lpMinimumApplicationAddress);
    MEMORY_BASIC_INFORMATION m;
    Title best{};
    bool have = false;
    while (p < si.lpMaximumApplicationAddress && VirtualQuery(p, &m, sizeof(m))) {
        if (m.State == MEM_COMMIT && m.BaseAddress == m.AllocationBase && !(m.Protect & (PAGE_NOACCESS | PAGE_GUARD))) {
            Title c{};
            int conf = 0;
            if (CheckImage(static_cast<unsigned char*>(m.BaseAddress), &c, &conf)) {
                if (confirm) {
                    if (conf) { *t = c; return true; }
                } else {
                    HMODULE mod = nullptr;
                    const bool loaded = GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                                           static_cast<LPCWSTR>(m.BaseAddress), &mod);
                    if (!loaded && (!have || c.size > best.size)) best = c, have = true;
                }
            }
        }
        p = static_cast<unsigned char*>(m.BaseAddress) + m.RegionSize;
    }
    if (!confirm && have) *t = best;
    return confirm ? false : have;
}

static const unsigned char kTitleSig2[10] = {0x49, 0xbb, 0x00, 0x00, 0xc0, 0x85, 0x01, 0x00, 0x00, 0x00};
static const DWORD kTitleSig2Rva = 0x24796BC;

int VerifyAt(unsigned char* base) {
    __try {
        if (std::memcmp(base + kTitleSigRva, kTitleSig, sizeof(kTitleSig)) != 0) return 0;
        if (std::memcmp(base + kTitleSig2Rva, kTitleSig2, sizeof(kTitleSig2)) != 0) return 0;
        return 1;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}

int ScanOneRegion(unsigned char* r, SIZE_T n, Title* t) {
    __try {
        if (n < sizeof(kTitleSig)) return 0;
        const SIZE_T end = n - sizeof(kTitleSig);
        for (SIZE_T i = 0; i <= end; ++i) {
            if (r[i] != kTitleSig[0]) continue;
            if (std::memcmp(r + i, kTitleSig, sizeof(kTitleSig)) != 0) continue;
            unsigned char* base = r + i - kTitleSigRva;
            if ((reinterpret_cast<std::uintptr_t>(base) & 0xFFF) != 0) continue;
            if (VerifyAt(base)) {
                t->base = base;
                t->size = 0x10000000;
                return 1;
            }
        }
        return 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}

void* volatile g_image = nullptr;
volatile std::uint64_t g_imageSize = 0;

bool ImageGiven() { return g_image && g_imageSize; }

bool FindTitleByCode(Title* t) {
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    auto* p = static_cast<unsigned char*>(si.lpMinimumApplicationAddress);
    MEMORY_BASIC_INFORMATION m;
    while (p < si.lpMaximumApplicationAddress && VirtualQuery(p, &m, sizeof(m)) && !ImageGiven()) {
        const SIZE_T rs = m.RegionSize;
        const DWORD run = PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;
        if (m.State == MEM_COMMIT && (m.Protect & run) && !(m.Protect & (PAGE_GUARD | PAGE_WRITECOMBINE | PAGE_NOCACHE)) && rs >= 0x1000 && rs <= (1ull << 31)) {
            if (ScanOneRegion(static_cast<unsigned char*>(m.BaseAddress), rs, t)) return true;
        }
        p = static_cast<unsigned char*>(m.BaseAddress) + (rs ? rs : 0x1000);
    }
    return false;
}

struct TitleInfo {
    std::uint32_t struct_size;
    std::uint32_t version;
    void* image_base;
    std::uint64_t image_size;
    const wchar_t* exe_path;
};
static_assert(sizeof(TitleInfo) == 32, "ABI");

#ifdef SHVI_START_ASI

bool TryFolder(HMODULE m, int up, const wchar_t* tail, wchar_t* core) {
    wchar_t dir[MAX_PATH * 2];
    const DWORD n = m ? GetModuleFileNameW(m, dir, MAX_PATH) : 0;
    if (!n || n >= MAX_PATH) return false;
    for (int i = lstrlenW(dir); i > 0 && up; --i)
        if (dir[i - 1] == L'\\') dir[i - 1] = 0, --up;
    if (up) return false;
    lstrcatW(dir, tail);
    lstrcpyW(core, dir);
    lstrcatW(core, L"\\shvi_core.dll");
    if (GetFileAttributesW(core) == INVALID_FILE_ATTRIBUTES) return false;
    lstrcpyW(g_log, dir);
    lstrcatW(g_log, L"\\start.log");
    return true;
}

bool FindVyne(wchar_t* core) {
    HMODULE self = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(&FindGameExe), &self);
    return TryFolder(self, 1, L"\\VYNE", core) || TryFolder(self, 2, L"\\VYNE", core) ||
           TryFolder(GetModuleHandleW(L"vise_core.dll"), 1, L"\\plugins\\VYNE", core) ||
           TryFolder(GetModuleHandleW(L"ViceHook.dll"), 1, L"\\VYNE", core) ||
           TryFolder(GetModuleHandleW(L"ViceHook.dll"), 1, L"\\plugins\\VYNE", core);
}
#endif

DWORD WINAPI LoaderThread(LPVOID) {
    wchar_t core[MAX_PATH * 2];
#ifdef SHVI_START_ASI
    if (!FindVyne(core)) return 0;
    if (!FindGameExe()) lstrcpyW(g_game, L"game_scarlett_master.exe");
#else
    wchar_t env[8];
    if (GetEnvironmentVariableW(L"DARNER_LOAD_DLLS", env, 8) || GetEnvironmentVariableW(L"VICTORY_LOAD_DLLS", env, 8)) return 0;
    if (!FindGameExe()) return 0;
    lstrcpyW(core, g_game);
    for (int i = lstrlenW(core); i > 0; --i)
        if (core[i - 1] == L'\\' || core[i - 1] == L'/') { core[i] = 0; break; }
    lstrcpyW(g_log, core);
    lstrcatW(g_log, L"shvi\\darner-loader.log");
    lstrcatW(core, L"shvi\\shvi_core.dll");
    if (GetFileAttributesW(core) == INVALID_FILE_ATTRIBUTES) return 0;
#endif
    Log(LOADER_NAME ": game %ls; waiting for the emulator to map it", g_game);
    Title t;
    const ULONGLONG start = GetTickCount64();
    const ULONGLONG until = start + 15ull * 60 * 1000;
    const ULONGLONG fallbackAfter = start + 90ull * 1000;
    int how = 0;
    ULONGLONG nextScan = 0;
    for (;;) {
        if (ImageGiven()) { t.base = static_cast<unsigned char*>(g_image); t.size = g_imageSize; how = 4; break; }
        if (FindTitleImpl(&t, true)) { how = 1; break; }
        const ULONGLONG nowt = GetTickCount64();
        if (nowt >= nextScan) {
            nextScan = nowt + 1000;
            if (FindTitleByCode(&t)) { how = 2; break; }
        }
        if (nowt > fallbackAfter && FindTitleImpl(&t, false)) { how = 3; break; }
        if (nowt > until) { Log(LOADER_NAME ": no title found in 15 minutes (searched PE images and game code); giving up"); return 1; }
        Sleep(25);
    }
    Log(LOADER_NAME ": title at %p, %llu MB (%s)", t.base, static_cast<unsigned long long>(t.size >> 20),
        how == 4 ? "given by the mod loader" : how == 1 ? "PE image matched" : how == 2 ? "game code fingerprint matched (no PE headers mapped)" : "largest PE, fingerprint not found - a different game build?");
    Sleep(1500);
    HMODULE dll = GetModuleHandleW(L"shvi_core.dll");
    if (!dll) dll = LoadLibraryExW(core, nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
    if (!dll) { Log(LOADER_NAME ": could not load shvi_core.dll (error %lu)", GetLastError()); return 1; }
    using Fn = int(__cdecl*)(const TitleInfo*);
    auto fn = reinterpret_cast<Fn>(GetProcAddress(dll, "victory_on_title_mapped"));
    if (!fn) { Log(LOADER_NAME ": shvi_core.dll has no victory_on_title_mapped"); return 1; }
    TitleInfo info{sizeof(TitleInfo), 1, t.base, t.size, g_game};
    const int rc = fn(&info);
    Log(LOADER_NAME ": mod menu started (victory_on_title_mapped returned %d)", rc);
    return static_cast<DWORD>(rc);
}

}

BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(inst);
#ifdef SHVI_START_ASI
        HMODULE self = nullptr;
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN, reinterpret_cast<LPCWSTR>(&LoaderThread), &self);
#else
        LoadReal();
#endif
#ifdef SHVI_START_ASI
        wchar_t found[MAX_PATH * 2];
        if (FindVyne(found)) DeleteFileW(g_log);
#endif
        if (HANDLE h = CreateThread(nullptr, 0, &LoaderThread, nullptr, 0, nullptr)) CloseHandle(h);
    }
    return TRUE;
}

#ifdef SHVI_START_ASI
struct HostApi {
    std::uint32_t size;
    std::uint16_t major, minor;
    void* fn[36];
    void* (*game_image)(std::size_t* size);
};
static_assert(offsetof(HostApi, game_image) == 296, "ABI");

extern "C" __declspec(dllexport) int shvi_plugin_load(const HostApi* api) {
    if (api) Log(LOADER_NAME ": started by the mod loader (ABI %u.%u)", api->major, api->minor);
    if (api && api->major == 1 && api->minor >= 13 && api->size >= sizeof(HostApi) && api->game_image) {
        std::size_t n = 0;
        if (void* p = api->game_image(&n); p && n) {
            g_imageSize = n;
            g_image = p;
        }
    }
    return 0;
}
extern "C" __declspec(dllexport) void shvi_plugin_unload() {}
#endif
