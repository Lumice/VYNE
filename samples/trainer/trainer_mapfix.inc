namespace mapfix {

static unsigned char* g_b = nullptr;
static constexpr unsigned kMapAction = 0xE31C6A41u, kMapApp = 0x8646B488u, kPauseApp = 0x01C46AD2u;
static constexpr unsigned kStoryLock = 0x42EE1DA9u, kStateLock = 0x85FE15E5u;
template <class F> static F At(std::size_t rva) { return reinterpret_cast<F>(g_b + rva); }
template <class T> static T Val(const void* p) { T v; std::memcpy(&v, p, sizeof(v)); return v; }

static bool InList(std::size_t rva, unsigned h, bool& known) {
    known = false;
    const unsigned char* p = Val<unsigned char*>(g_b + rva);
    if (!p) return false;
    known = true;
    return At<unsigned char (*)(void*, unsigned, unsigned)>(0x00450900)(Val<void*>(p + 8), Val<unsigned short>(p + 0x10), h) != 0;
}
static bool Locked(const char** why) {
    bool known = false;
    if (At<unsigned char (*)(unsigned)>(0x000FCE80)(kStoryLock)) { *why = "the story keeps it shut"; return true; }
    if (InList(0x0A02D008, kStateLock, known)) { *why = "a game state keeps it shut"; return true; }
    if (!known) { *why = "states not ready"; return true; }
    return false;
}
static bool AppUp(unsigned app) {
    const unsigned char* p = Val<unsigned char*>(g_b + 0x0999ABD8);
    return !p || At<unsigned char (*)(void*, unsigned, unsigned)>(0x0006E5D0)(Val<void*>(p + 0x20), Val<unsigned short>(p + 0x28), app) != 0;
}

static void (*o_row)(unsigned char*, unsigned) = nullptr;
static void D_row(unsigned char* self, unsigned a) {
    o_row(self, a);
    static std::atomic<int> said{0};
    char b[160];
    if (self[0x80] & 1) {
        if (said.fetch_add(1) < 6) shvi::api()->log("trainer: map: the pause menu has its Map row on by itself");
        return;
    }
    const char* why = "";
    if (Locked(&why)) {
        if (said.fetch_add(1) < 20) std::snprintf(b, sizeof(b), "trainer: map: the Map row stays off: %s", why), shvi::api()->log(b);
        return;
    }
    At<unsigned char (*)(unsigned char*, unsigned)>(0x023AD230)(self + 0x80, 1);
    if (said.fetch_add(1) < 20) shvi::api()->log(self[0x80] & 1 ? "trainer: map: the Map row was off because its button was, on again" : "trainer: map: the Map row could not be put on");
}

static bool GameInFront() {
    DWORD pid = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &pid);
    return pid == GetCurrentProcessId();
}
static void SayWho(void** ret) {
    static std::atomic<int> kinds{0};
    static std::atomic<unsigned> seen[12] = {};
    const int have = kinds.load();
    if (have >= 12) return;
    unsigned at[6] = {}, n = 0, key = 0;
    for (int i = 0; i < 80 && n < 6; ++i) {
        const auto d = reinterpret_cast<std::uintptr_t>(ret[i]) - reinterpret_cast<std::uintptr_t>(g_b);
        if (d < 0x2000 || d >= 0x05F00000) continue;
        const unsigned char* c = g_b + d;
        if (c[-5] != 0xE8 && c[-2] != 0xFF && c[-3] != 0xFF && c[-6] != 0xFF) continue;
        at[n++] = static_cast<unsigned>(d);
    }
    for (unsigned i = 0; i < n && i < 4; ++i) key = key * 31 + at[i];
    if (!key) key = 1;
    for (int i = 0; i < have && i < 12; ++i) if (seen[i].load() == key) return;
    const int k = kinds.fetch_add(1);
    if (k >= 12) return;
    seen[k].store(key);
    char b[200];
    std::snprintf(b, sizeof(b), "trainer: map: its button was switched off by %X %X %X %X %X %X", at[0], at[1], at[2], at[3], at[4], at[5]);
    shvi::api()->log(b);
}
static void (*o_off)(unsigned char*, const unsigned*) = nullptr;
static void D_off(unsigned char* rec, const unsigned* why) {
    if (Val<unsigned>(rec + 0x58) != kMapAction || !(rec[0x88] & 2)) { o_off(rec, why); return; }
    SayWho(static_cast<void**>(_AddressOfReturnAddress()));
    static std::atomic<unsigned> kept{0};
    const char* w = "";
    if ((GetAsyncKeyState('M') & 0x8000) && !trainer::mny::typing.load() && GameInFront() && !AppUp(kMapApp) && !AppUp(kPauseApp) && !Locked(&w)) {
        if (kept.fetch_add(1) == 0) shvi::api()->log("trainer: map: M pressed, its button stays on");
        return;
    }
    o_off(rec, why);
}

static void Install(unsigned char* base, unsigned long long size) {
    if (!base || size < 0x0A02D010u || g_b) return;
    g_b = base;
    static constexpr unsigned char kRow[14] = {0x41, 0x56, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xec, 0x30, 0x48, 0x8b, 0x05, 0x57};
    static constexpr unsigned char kOff[13] = {0x56, 0x57, 0x53, 0x48, 0x83, 0xec, 0x20, 0x80, 0x79, 0x45, 0x01, 0x75, 0x28};
    static constexpr unsigned char kSet[11] = {0x41, 0xb8, 0xd2, 0x6a, 0xc4, 0x01, 0xe9, 0x05, 0x00, 0x00, 0x00};
    static constexpr unsigned char kCond[2] = {0x85, 0xc9};
    const bool same = std::memcmp(base + 0x02356DA0, kRow, sizeof(kRow)) == 0 && std::memcmp(base + 0x023AD230, kSet, sizeof(kSet)) == 0 &&
                      std::memcmp(base + 0x000FCE80, kCond, sizeof(kCond)) == 0 && base[0x00450900] == 0xE9;
    const auto put = [&](std::size_t rva, void* det, void** orig) { return MH_CreateHook(base + rva, det, orig) == MH_OK && vyhook::On(base + rva) == MH_OK; };
    const bool row = same && put(0x02356DA0, reinterpret_cast<void*>(&D_row), reinterpret_cast<void**>(&o_row));
    const bool off = same && std::memcmp(base + 0x05091DE0, kOff, sizeof(kOff)) == 0 && put(0x05091DE0, reinterpret_cast<void*>(&D_off), reinterpret_cast<void**>(&o_off));
    char b[120];
    std::snprintf(b, sizeof(b), "trainer: map: pause menu row %s, M key %s", row ? "ok" : "FAILED (game build differs)", off ? "ok" : "FAILED (game build differs)");
    shvi::api()->log(b);
}

}
