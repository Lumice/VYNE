#pragma comment(lib, "shell32.lib")
namespace vyaddons {
struct Entry { std::wstring path; std::string file, name, where; int group = 0, kind = 0; bool on = false, runs = false, self = false; };
inline std::mutex mu;
inline std::vector<Entry> list;
inline std::atomic<int> changed{0};
inline std::map<std::wstring, std::string> said;
inline std::string Utf8(const std::wstring& w) {
    const int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    std::string s(static_cast<std::size_t>(n > 0 ? n : 0), 0);
    if (n > 0) WideCharToMultiByte(CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), s.data(), n, nullptr, nullptr);
    return s;
}
inline std::wstring Low(std::wstring s) { for (wchar_t& c : s) c = c == L'/' ? L'\\' : static_cast<wchar_t>(c >= L'A' && c <= L'Z' ? c + 32 : c); return s; }
inline bool Ends(const std::wstring& s, const wchar_t* e) { const std::size_t n = std::wcslen(e); return s.size() > n && !s.compare(s.size() - n, n, e); }
inline std::wstring DirOf(HMODULE m) {
    wchar_t p[1024] = {};
    const DWORD n = GetModuleFileNameW(m, p, 1023);
    const std::wstring s(p, n);
    const std::size_t at = s.find_last_of(L"\\/");
    return !n || at == std::wstring::npos ? std::wstring() : s.substr(0, at);
}
inline std::wstring Home() { HMODULE m = GetModuleHandleW(L"shvi_core.dll"); return m ? DirOf(m) : std::wstring(); }
inline std::wstring ViseHome() { HMODULE m = GetModuleHandleW(L"vise_core.dll"); return m ? DirOf(m) : std::wstring(); }
inline std::wstring Real(const std::wstring& dir) {
    HANDLE h = CreateFileW(dir.c_str(), 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, nullptr);
    if (h == INVALID_HANDLE_VALUE) return {};
    wchar_t p[1024] = {};
    const DWORD n = GetFinalPathNameByHandleW(h, p, 1023, 0);
    CloseHandle(h);
    std::wstring s(p, n < 1023 ? n : 0);
    return s.rfind(L"\\\\?\\", 0) == 0 && s.size() > 6 && s[5] == L':' ? s.substr(4) : s;
}
inline int KindOf(const std::wstring& path) {
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (h == INVALID_HANDLE_VALUE) return 0;
    std::string b, keep;
    b.resize(1 << 20);
    int kind = 0;
    bool vise = false;
    DWORD got = 0;
    while (!kind && ReadFile(h, b.data(), static_cast<DWORD>(b.size()), &got, nullptr) && got) {
        keep.append(b.data(), got);
        vise |= keep.find("vise_plugin_init") != std::string::npos;
        if (keep.find("shvi_plugin_load") != std::string::npos) kind = 1;
        keep.erase(0, keep.size() > 32 ? keep.size() - 32 : 0);
    }
    CloseHandle(h);
    return kind ? kind : vise ? 2 : 0;
}
inline std::string NiceFile(const std::wstring& stem) {
    std::string s = Utf8(stem);
    for (char& c : s) if (c == '_' || c == '-') c = ' ';
    if (!s.empty() && s[0] >= 'a' && s[0] <= 'z') s[0] = static_cast<char>(s[0] - 32);
    return s;
}
inline std::vector<std::wstring> Modules() {
    std::vector<std::wstring> v;
    using EnumFn = BOOL(WINAPI*)(HANDLE, HMODULE*, DWORD, LPDWORD);
    static const auto all = reinterpret_cast<EnumFn>(reinterpret_cast<void*>(GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "K32EnumProcessModules")));
    static HMODULE m[2048];
    DWORD need = 0;
    if (!all || !all(GetCurrentProcess(), m, sizeof(m), &need)) return v;
    for (DWORD i = 0; i < need / sizeof(HMODULE) && i < 2048; ++i) {
        wchar_t p[1024] = {};
        if (GetModuleFileNameW(m[i], p, 1023)) v.push_back(Low(p));
    }
    return v;
}
inline bool Runs(const std::vector<std::wstring>& mods, const std::wstring& real) {
    const std::wstring me = Low(real), stem = me.substr(me.find_last_of(L'\\') + 1, me.size() - me.find_last_of(L'\\') - 5) + L".";
    for (const std::wstring& p : mods) {
        const std::wstring f = p.substr(p.find_last_of(L'\\') + 1);
        if (p == me || (f == me.substr(me.find_last_of(L'\\') + 1) && Low(Real(p.substr(0, p.find_last_of(L'\\')))) == me.substr(0, me.find_last_of(L'\\')))) return true;
        if (p.find(L"\\.vise-hot\\") != std::wstring::npos && f.rfind(stem, 0) == 0) return true;
    }
    return false;
}
inline std::vector<Entry> Look() {
    struct Dir { std::wstring p; int group; const wchar_t* ext[3]; };
    std::vector<Dir> dirs;
    const std::wstring home = Home(), vise = ViseHome(), exe = DirOf(nullptr);
    const std::wstring game = home.empty() ? home : home.substr(0, home.find_last_of(L'\\'));
    if (!home.empty()) dirs.push_back({home + L"\\addons", 0, {L".asi"}}), dirs.push_back({home + L"\\plugins", 1, {L".asi"}});
    if (!vise.empty()) for (const wchar_t* d : {L"\\plugins", L"\\mods"}) dirs.push_back({vise + d, 2, {L".asi"}});
    if (!vise.empty()) dirs.push_back({vise + L"\\scripts", 3, {L".luau", L".lua"}});
    for (const std::wstring& r : {exe, game}) if (!r.empty()) for (const wchar_t* d : {L"", L"\\mods", L"\\plugins", L"\\scripts"}) dirs.push_back({r + d, 4, {L".asi"}});
    static std::map<std::wstring, std::pair<unsigned long long, int>> kinds;
    const std::vector<std::wstring> mods = Modules();
    std::vector<std::wstring> been;
    std::vector<Entry> out;
    for (const Dir& d : dirs) {
        const std::wstring real = Real(d.p);
        if (real.empty() || std::find(been.begin(), been.end(), Low(real) + d.ext[0]) != been.end()) continue;
        been.push_back(Low(real) + d.ext[0]);
        WIN32_FIND_DATAW fd;
        HANDLE h = FindFirstFileW((real + L"\\*").c_str(), &fd);
        if (h == INVALID_HANDLE_VALUE) continue;
        do {
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
            const std::wstring name = fd.cFileName;
            std::wstring low = Low(name);
            Entry e;
            e.on = !Ends(low, L".off");
            if (!e.on) low.resize(low.size() - 4);
            bool ours = false;
            for (const wchar_t* x : d.ext) ours |= x && Ends(low, x);
            if (!ours) continue;
            e.path = real + L"\\" + name.substr(0, low.size());
            e.file = Utf8(name.substr(0, low.size())), e.where = Utf8(real), e.group = d.group;
            e.name = NiceFile(name.substr(0, low.find_last_of(L'.')));
            e.self = low == L"trainer.asi" || low == L"vyne.asi";
            if (d.group == 3) e.kind = 3;
            else {
                const unsigned long long sign = (static_cast<unsigned long long>(fd.nFileSizeLow) << 32) ^ fd.ftLastWriteTime.dwLowDateTime ^ (static_cast<unsigned long long>(fd.ftLastWriteTime.dwHighDateTime) << 20);
                auto& k = kinds[e.path];
                if (k.first != sign) k = {sign, KindOf(real + L"\\" + name)};
                e.kind = k.second;
                e.runs = Runs(mods, e.path);
            }
            out.push_back(std::move(e));
        } while (out.size() < 200 && FindNextFileW(h, &fd));
        FindClose(h);
    }
    std::stable_sort(out.begin(), out.end(), [](const Entry& a, const Entry& b) { return a.group != b.group ? a.group < b.group : _stricmp(a.name.c_str(), b.name.c_str()) < 0; });
    return out;
}
inline bool Same(const std::vector<Entry>& a, const std::vector<Entry>& b) {
    return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(), [](const Entry& x, const Entry& y) { return x.path == y.path && x.on == y.on && x.runs == y.runs && x.kind == y.kind && x.group == y.group; });
}
inline void LookNow() {
    std::vector<Entry> now = Look();
    std::lock_guard<std::mutex> l(mu);
    if (Same(now, list)) return;
    list = std::move(now);
    changed.fetch_add(1);
}
inline std::atomic<unsigned long long> openAt{0};
inline void Watch() {
    static std::atomic<bool> up{false};
    if (up.exchange(true)) return;
    std::thread([] {
        for (unsigned n = 0;; ++n) {
            if (n < 3 || GetTickCount64() - openAt.load() < 4000) LookNow();
            Sleep(3000);
        }
    }).detach();
}
inline bool Switch(const Entry& e, bool on) { return MoveFileExW((on ? e.path + L".off" : e.path).c_str(), (on ? e.path : e.path + L".off").c_str(), 0) != 0; }
using LoadFn = int (*)(const shvi_api*);
inline int CallSeh(LoadFn f, const shvi_api* a) { __try { return f(a); } __except (EXCEPTION_EXECUTE_HANDLER) { return -9999; } }
inline void Start(const shvi_api* a) {
    const std::wstring dir = Home() + L"\\addons\\", mark = dir + L"starting.txt";
    if (dir.size() < 12 || GetFileAttributesW(dir.c_str()) == INVALID_FILE_ATTRIBUTES) return;
    std::string bad;
    if (HANDLE h = CreateFileW(mark.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr); h != INVALID_HANDLE_VALUE) {
        char b[300] = {};
        DWORD got = 0;
        ReadFile(h, b, 299, &got, nullptr), bad.assign(b, got);
        CloseHandle(h), DeleteFileW(mark.c_str());
    }
    std::vector<std::wstring> files;
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((dir + L"*.asi").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && Ends(Low(fd.cFileName), L".asi")) files.push_back(fd.cFileName);
    while (FindNextFileW(h, &fd));
    FindClose(h);
    std::sort(files.begin(), files.end());
    for (const std::wstring& f : files) {
        const std::wstring path = dir + f;
        const std::string name = Utf8(f);
        std::string r;
        if (Low(f) == L"trainer.asi" || Low(f) == L"vyne.asi") r = "VYNE is already running, this copy is left alone";
        else if (!bad.empty() && bad == name) {
            const bool moved = MoveFileExW(path.c_str(), (path + L".off").c_str(), 0) != 0;
            r = moved ? "The game crashed while this was starting, so it was switched off" : "The game crashed while this was starting, so it was skipped";
        } else if (KindOf(path) == 2) r = "Made for VISE: it belongs in VISE's plugins folder";
        else {
            if (HANDLE m = CreateFileW(mark.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_FLAG_WRITE_THROUGH, nullptr); m != INVALID_HANDLE_VALUE) {
                DWORD put = 0;
                WriteFile(m, name.data(), static_cast<DWORD>(name.size()), &put, nullptr), CloseHandle(m);
            }
            DWORD mode = 0;
            SetThreadErrorMode(SEM_FAILCRITICALERRORS | SEM_NOOPENFILEERRORBOX, &mode);
            HMODULE m = LoadLibraryExW(path.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
            const DWORD err = m ? 0 : GetLastError();
            SetThreadErrorMode(mode, nullptr);
            if (!m) r = err == 126 ? "Did not start: a file it needs is missing (often ScriptHookV, which GTA 6 does not have)" : err == 127 ? "Did not start: made for another loader or game" : err == 193 ? "Did not start: not a 64-bit Windows file" : "Did not start, Windows error " + std::to_string(err);
            else if (const auto f2 = reinterpret_cast<LoadFn>(reinterpret_cast<void*>(GetProcAddress(m, "shvi_plugin_load")))) {
                const int rc = CallSeh(f2, a);
                r = rc == SHVI_OK ? "Started by VYNE" : rc == -9999 ? "Crashed while starting; the game was kept running" : "Refused to start, answer " + std::to_string(rc);
            } else r = "Loaded by VYNE";
            DeleteFileW(mark.c_str());
        }
        a->log(("trainer: addon " + name + ": " + r).c_str());
        std::lock_guard<std::mutex> l(mu);
        said[path] = r, said[Low(path)] = r;
    }
}
}
