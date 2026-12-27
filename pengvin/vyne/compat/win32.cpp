// SPDX-License-Identifier: GPL-3.0-or-later
// vhshim, C++ half: the Win32 calls a ViceHook plugin's Linux build makes (compat/include/
// windows.h), on Linux and on the session. Files, clocks and memory are the process's own;
// the window is a model of the title's window: PengVIn draws the plugin's overlay itself.
// Files, clocks and the window model follow the old PengVIn Mods runtime's
// platform.cpp (PengVIn-Kerosene native/src); its glib and curl uses are gone.
//
// Paths: a plugin writes Windows paths; '\' becomes '/'. The plugin's own module file is
// reported beside its PengVIn data folder (`<folder>/.data/<Name>.so` for the data folder
// `<folder>/.data/<Name>`), so a plugin that keeps its files in "<module dir>\<Name>\" keeps
// them in the folder PengVIn gives the mod.
#include <windows.h>
#include <main.h>
#include <vhshim.h>
#include <vyne_compat.h>

#include <algorithm>
#include <cerrno>
#include <climits>
#include <cstdio>
#include <ctime>
#include <fcntl.h>
#include <glob.h>
#include <memory>
#include <string>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

namespace {
std::string narrow(const wchar_t *s, int n = -1) {
    if (!s || !n)
        return {};
    const int length = n < 0 ? int(std::min<size_t>(wcslen(s), INT_MAX)) : n;
    if (!length)
        return {};
    const int need = vhshim_wide_to_utf8(s, length, nullptr, 0);
    if (need <= 0)
        return {};
    std::string text(size_t(need), '\0');
    const int wrote = vhshim_wide_to_utf8(s, length, text.data(), need);
    text.resize(wrote > 0 ? size_t(wrote) : 0);
    return text;
}

std::wstring wide(const char *s, int n = -1) {
    if (!s || !n)
        return {};
    const int length = n < 0 ? int(std::min<size_t>(strlen(s), INT_MAX)) : n;
    if (!length)
        return {};
    const int need = vhshim_utf8_to_wide(s, length, nullptr, 0);
    if (need <= 0)
        return {};
    std::wstring text(size_t(need), L'\0');
    const int wrote = vhshim_utf8_to_wide(s, length, text.data(), need);
    text.resize(wrote > 0 ? size_t(wrote) : 0);
    return text;
}

std::string path(const wchar_t *s) {
    return s ? vyPath(std::wstring(s)) : std::string();
}

DWORD attrs(const struct stat &st) {
    return S_ISDIR(st.st_mode) ? FILE_ATTRIBUTE_DIRECTORY : 0x80;  // FILE_ATTRIBUTE_NORMAL
}

FILETIME ft(timespec ts) {
    const uint64_t n = (uint64_t(ts.tv_sec) + 11644473600ull) * 10000000ull + uint64_t(ts.tv_nsec) / 100;
    return {uint32_t(n), uint32_t(n >> 32)};
}

uint64_t ticks(const FILETIME &f) {
    return f.dwLowDateTime + (uint64_t(f.dwHighDateTime) << 32);
}

struct Search {
    glob_t list{};
    size_t i = 0;
    ~Search() { globfree(&list); }
};

// The title's window and the overlay plane above it, as the old runtime modelled them.
char window, plane;

DWORD copyOut(const std::string &name, wchar_t *out, DWORD n) {
    const std::wstring w = wide(name.c_str());
    const size_t len = std::min(w.size(), size_t(n - 1));
    wmemcpy(out, w.data(), len);
    out[len] = 0;
    return DWORD(len);
}

int linuxProtection(DWORD f) {
    switch (f) {
    case PAGE_READONLY:
        return PROT_READ;
    case PAGE_READWRITE:
    case PAGE_WRITECOPY:
        return PROT_READ | PROT_WRITE;
    case PAGE_EXECUTE:
        return PROT_EXEC;
    case PAGE_EXECUTE_READ:
        return PROT_EXEC | PROT_READ;
    case PAGE_EXECUTE_READWRITE:
    case PAGE_EXECUTE_WRITECOPY:
        return PROT_EXEC | PROT_READ | PROT_WRITE;
    default:
        return PROT_NONE;
    }
}

// What GetProcAddress finds in "ViceHook.dll": the functions ViceHook added after 0.3.2,
// which plugins look up instead of linking. requestPluginReload and setPerfLog are not there:
// PengVIn reloads mods itself, and has no performance log for plugins.
struct Export {
    const char *name;
    void *function;
};
const Export kVicehook[] = {
    {"getPadState", reinterpret_cast<void *>(&getPadState)},
    {"gameInView", reinterpret_cast<void *>(&gameInView)},
    {"getHookKey", reinterpret_cast<void *>(&getHookKey)},
    {"setHookKey", reinterpret_cast<void *>(&setHookKey)},
};
}  // namespace

int WideCharToMultiByte(unsigned, DWORD, const wchar_t *in, int n, char *out, int cap, const char *, BOOL *) {
    return vhshim_wide_to_utf8(in, n, out, cap);
}

int MultiByteToWideChar(unsigned, DWORD, const char *in, int n, wchar_t *out, int cap) {
    return vhshim_utf8_to_wide(in, n, out, cap);
}

DWORD GetModuleFileNameW(HMODULE m, wchar_t *out, DWORD n) {
    if (!out || !n)
        return 0;
    std::string name;
    if (m && m == vhshim_plugin_module()) {
        // <folder>/.data/<Name> -> <folder>/.data/<Name>.so
        const char *data = vhshim_data_dir();
        if (!data || !*data)
            return 0;
        name = data;
        while (name.size() > 1 && name.back() == '/')
            name.pop_back();
        name += ".so";
    } else if (!m) {
        char exe[MAX_PATH];
        const ssize_t l = readlink("/proc/self/exe", exe, sizeof(exe) - 1);
        if (l > 0)
            name.assign(exe, size_t(l));
    }
    if (name.empty()) {
        out[0] = 0;
        return 0;
    }
    return copyOut(name, out, n);
}

HMODULE GetModuleHandleW(const wchar_t *name) {
    if (!name)
        return getGameBase();
    if (!wcscasecmp(name, L"shvi_core.dll"))
        return vyneCoreModule();
    return !wcscasecmp(name, L"ViceHook.dll") ? static_cast<HMODULE>(&vhshim_vicehook_module) : nullptr;
}

FARPROC GetProcAddress(HMODULE h, const char *name) {
    if (const FARPROC f = vyneExport(h, name))
        return f;
    if (h != static_cast<HMODULE>(&vhshim_vicehook_module) || !name)
        return nullptr;
    for (const Export &e : kVicehook)
        if (!strcmp(e.name, name))
            return e.function;
    return nullptr;
}

DWORD GetFileAttributesW(const wchar_t *p) {
    struct stat s {};
    return stat(path(p).c_str(), &s) == 0 ? attrs(s) : INVALID_FILE_ATTRIBUTES;
}

BOOL GetFileAttributesExW(const wchar_t *p, GET_FILEEX_INFO_LEVELS, void *v) {
    struct stat s {};
    if (!v || stat(path(p).c_str(), &s))
        return FALSE;
    *static_cast<WIN32_FILE_ATTRIBUTE_DATA *>(v) = {attrs(s),      ft(s.st_ctim),          ft(s.st_atim),
                                                    ft(s.st_mtim), DWORD(s.st_size >> 32), DWORD(s.st_size)};
    return TRUE;
}

BOOL CreateDirectoryW(const wchar_t *p, void *) {
    return !mkdir(path(p).c_str(), 0755);
}

FILE *_wfopen(const wchar_t *p, const wchar_t *mode) {
    return fopen(path(p).c_str(), narrow(mode).c_str());
}

BOOL MoveFileExW(const wchar_t *a, const wchar_t *b, DWORD flags) {
    return !renameat2(AT_FDCWD, path(a).c_str(), AT_FDCWD, path(b).c_str(),
                      (flags & MOVEFILE_REPLACE_EXISTING) ? 0 : RENAME_NOREPLACE);
}

BOOL MoveFileW(const wchar_t *a, const wchar_t *b) {
    return MoveFileExW(a, b, 0);
}

BOOL DeleteFileW(const wchar_t *p) {
    return !unlink(path(p).c_str());
}

BOOL GetProcessTimes(void *, FILETIME *start, FILETIME *end, FILETIME *kernel, FILETIME *user) {
    // The start of the plugin stands in for the process's: a plugin compares it to file times.
    static const FILETIME at = [] {
        timespec t{};
        clock_gettime(CLOCK_REALTIME, &t);
        return ft(t);
    }();
    if (start)
        *start = at;
    if (end)
        *end = {};
    if (kernel)
        *kernel = {};
    if (user)
        *user = {};
    return TRUE;
}

LONG CompareFileTime(const FILETIME *a, const FILETIME *b) {
    return (ticks(*a) > ticks(*b)) - (ticks(*a) < ticks(*b));
}

BOOL FindNextFileW(HANDLE h, WIN32_FIND_DATAW *fd) {
    if (!fd || !h || h == INVALID_HANDLE_VALUE)
        return FALSE;
    auto &s = *static_cast<Search *>(h);
    while (s.i < s.list.gl_pathc) {
        const char *p = s.list.gl_pathv[s.i++];
        struct stat st {};
        if (stat(p, &st))
            continue;
        const char *b = strrchr(p, '/');
        const std::wstring w = wide(b ? b + 1 : p);
        if (w.size() >= std::size(fd->cFileName))
            continue;
        fd->dwFileAttributes = attrs(st);
        wcscpy(fd->cFileName, w.c_str());
        return TRUE;
    }
    return FALSE;
}

HANDLE FindFirstFileW(const wchar_t *pattern, WIN32_FIND_DATAW *fd) {
    auto s = std::make_unique<Search>();
    if (glob(path(pattern).c_str(), 0, nullptr, &s->list) || !FindNextFileW(s.get(), fd))
        return INVALID_HANDLE_VALUE;
    return s.release();
}

BOOL FindClose(HANDLE h) {
    if (!h || h == INVALID_HANDLE_VALUE)
        return FALSE;
    delete static_cast<Search *>(h);
    return TRUE;
}

BOOL QueryPerformanceFrequency(LARGE_INTEGER *n) {
    n->QuadPart = 1000000000LL;
    return TRUE;
}

BOOL QueryPerformanceCounter(LARGE_INTEGER *n) {
    timespec t{};
    clock_gettime(CLOCK_MONOTONIC, &t);
    n->QuadPart = t.tv_sec * 1000000000LL + t.tv_nsec;
    return TRUE;
}

uint64_t GetTickCount64() {
    LARGE_INTEGER n;
    QueryPerformanceCounter(&n);
    return uint64_t(n.QuadPart) / 1000000;
}

DWORD GetTickCount() {
    return DWORD(GetTickCount64());
}

DWORD GetCurrentProcessId() {
    return DWORD(getpid());
}

HWND GetForegroundWindow() {
    return vhshim_in_view() ? &window : nullptr;
}

BOOL IsWindow(HWND w) {
    return w == &plane || w == &window;
}

BOOL IsWindowVisible(HWND w) {
    return IsWindow(w);
}

DWORD GetWindowThreadProcessId(HWND w, DWORD *pid) {
    if (pid)
        *pid = IsWindow(w) ? DWORD(getpid()) : 0;
    return IsWindow(w) ? DWORD(gettid()) : 0;
}

BOOL GetClientRect(HWND w, RECT *r) {
    if (!r || !IsWindow(w))
        return FALSE;
    int width = 0, height = 0;
    vhshim_window_size(&width, &height);
    *r = {0, 0, long(width), long(height)};
    return TRUE;
}

BOOL GetWindowRect(HWND w, RECT *r) {
    return GetClientRect(w, r);
}

int GetClassNameW(HWND w, wchar_t *out, int n) {
    if (!out || !IsWindow(w) || n < 1)
        return 0;
    wcsncpy(out, w == &plane ? L"ViceHookOverlay" : L"PengVIn", size_t(n - 1));
    out[n - 1] = 0;
    return int(wcslen(out));
}

BOOL EnumWindows(WNDENUMPROC cb, LPARAM p) {
    return cb && cb(&window, p) && cb(&plane, p);
}

HMONITOR MonitorFromWindow(HWND, DWORD) {
    return &window;
}

BOOL GetMonitorInfoW(HMONITOR, MONITORINFO *info) {
    if (!info)
        return FALSE;
    GetClientRect(&window, &info->rcMonitor);
    info->rcWork = info->rcMonitor;
    info->dwFlags = 1;  // MONITORINFOF_PRIMARY
    return TRUE;
}

HWND GetWindow(HWND w, unsigned s) {
    return w == &plane && s == GW_OWNER ? &window : nullptr;
}

LONG GetWindowLongW(HWND, int) {
    return 0x10000000;  // WS_VISIBLE
}

// PengVIn answers as the title's own VirtualQuery does, with the pages it watches for writes as
// they are to the title.
size_t VirtualQuery(const void *ptr, MEMORY_BASIC_INFORMATION *m, size_t n) {
    if (!m || n < sizeof(*m))
        return 0;
    *m = {};
    const pengvin_host_api_t *host = vyneHost();
    pengvin_memory_region_t r{};
    r.size = sizeof r;
    if (!host || !host->regions.query(host->regions.ctx, uintptr_t(ptr), &r))
        return 0;
    m->BaseAddress = reinterpret_cast<void *>(r.base);
    m->AllocationBase = reinterpret_cast<void *>(r.allocation_base);
    m->AllocationProtect = r.allocation_protect;
    m->RegionSize = r.region_size;
    m->State = r.state;
    m->Protect = r.state == PENGVIN_MEM_FREE ? PAGE_NOACCESS : r.protect;
    m->Type = r.kind;
    return sizeof(*m);
}

void *VirtualAlloc(void *hint, size_t n, DWORD, DWORD perms) {
    if (!n)
        return nullptr;
    void *p = mmap(hint, n, linuxProtection(perms), MAP_ANONYMOUS | MAP_PRIVATE | (hint ? MAP_FIXED_NOREPLACE : 0),
                   -1, 0);
    return p == MAP_FAILED ? nullptr : p;
}

BOOL VirtualProtect(void *ptr, size_t n, DWORD f, DWORD *old) {
    MEMORY_BASIC_INFORMATION m{};
    if (!n || !old || !VirtualQuery(ptr, &m, sizeof(m)) || m.State != MEM_COMMIT)
        return FALSE;
    const uintptr_t a = uintptr_t(ptr) & ~uintptr_t(4095), end = uintptr_t(ptr) + n;
    if (end <= a || end > uintptr_t(m.BaseAddress) + m.RegionSize || mprotect(reinterpret_cast<void *>(a), end - a,
                                                                             linuxProtection(f)))
        return FALSE;
    *old = m.Protect;
    return TRUE;
}
