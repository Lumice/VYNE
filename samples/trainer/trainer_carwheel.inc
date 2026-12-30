NativeFn g_cwOrig[4] = {};
std::atomic<bool> g_cwOk{false};
bool CwMine(const std::uint64_t* a) {
    const unsigned n = wardhook::cwN.load(std::memory_order_acquire);
    if (!a || !n || !g_cwOk.load(std::memory_order_relaxed)) return false;
    ScFrame f[1] = {};
    unsigned long long thr = 0;
    return a[0] == wardhook::cwCar[0].load() && static_cast<unsigned>(a[1]) == static_cast<unsigned>(wardhook::cwCar[1].load()) && ScFrames(f, 1, &thr, 0x17CA1D94u) == 1;
}
bool CwPed(const std::uint64_t* a) {
    if (!a || !wardhook::cwN.load(std::memory_order_acquire) || !g_cwOk.load(std::memory_order_relaxed) || wardhook::cwOwn.load()) return false;
    ScFrame f[1] = {};
    unsigned long long thr = 0;
    return a[0] == wardhook::cwPed[0].load() && static_cast<unsigned>(a[1]) == static_cast<unsigned>(wardhook::cwPed[1].load()) && ScFrames(f, 1, &thr, 0x17CA1D94u) == 1;
}
unsigned long long CwArraySeh(unsigned char* base, unsigned n) {
    __try { return reinterpret_cast<unsigned long long (__fastcall*)(unsigned, unsigned, void*)>(base + 0x00AEB590u)(n, n, base + 0x0ABC4288u); } __except (EXCEPTION_EXECUTE_HANDLER) { return 0; }
}
void CwHas(void* ctx) {
    g_cwOrig[0](ctx);
    auto* const* c = static_cast<std::uint64_t* const*>(ctx);
    if (c[1] && !(c[1][0] & 0xFF) && CwMine(c[0])) c[1][0] = 1;
}
void CwList(void* ctx) {
    g_cwOrig[1](ctx);
    auto* const* c = static_cast<std::uint64_t* const*>(ctx);
    if (!c[0] || !c[1] || !c[0][4] || !CwMine(c[0])) return;
    const unsigned long long cell = c[0][4];
    unsigned long long arr = 0;
    unsigned have = 0;
    if ((c[1][0] & 0xFF) && vicat::QuietRead(&arr, cell, 8) && vicat::Plausible(arr) && vicat::QuietRead(&have, arr + 8, 4) && have) { wardhook::cwOwn.store(true); return; }
    unsigned items[4] = {}, n = std::min(wardhook::cwN.load(), 4u), len = 0, step = 0;
    for (unsigned i = 0; i < n; ++i) items[i] = wardhook::cwItem[i].load();
    arr = CwArraySeh(g_mechSizeBase, n);
    bool ok = vicat::Plausible(arr) && vicat::QuietRead(&len, arr + 8, 4) && vicat::QuietRead(&step, arr + 0x10, 4) && len == n && step == 4;
    for (unsigned i = 0; ok && i < n; ++i) ok = vicat::SnapWrite(arr + 0x28 + 4ull * i, &items[i], 4);
    ok = ok && vicat::SnapWrite(cell, &arr, 8);
    if (ok) c[1][0] = 1;
    static std::atomic<int> told{0};
    if (told.fetch_add(1) < 4) {
        char b[150];
        std::snprintf(b, sizeof(b), "trainer: car weapons: the wheel asked, %u guns shown (%08X %08X %08X), %s", n, items[0], items[1], items[2], ok ? "ok" : "FAILED");
        shvi::api()->log(b);
    }
}
void CwCurrent(void* ctx) {
    g_cwOrig[2](ctx);
    auto* const* c = static_cast<std::uint64_t* const*>(ctx);
    if (!c[0] || !c[1] || !c[0][2] || !CwPed(c[0])) return;
    const unsigned now = wardhook::cwPick.load();
    if (vicat::SnapWrite(c[0][2], &now, 4)) c[1][0] = 1;
}
void CwChoose(void* ctx) {
    auto* const* c = static_cast<std::uint64_t* const*>(ctx);
    if (c[0] && c[1] && static_cast<const int*>(ctx)[4] >= 0 && CwPed(c[0])) {
        const unsigned want = static_cast<unsigned>(c[0][2]);
        bool mine = !want;
        for (unsigned i = 0, n = std::min(wardhook::cwN.load(), 4u); i < n; ++i) mine |= wardhook::cwItem[i].load() == want;
        if (mine) {
            wardhook::cwPick.store(want), c[1][0] = 1;
            char b[90];
            std::snprintf(b, sizeof(b), "trainer: car weapons: chosen in the wheel: %08X", want);
            shvi::api()->log(b);
            return;
        }
    }
    g_cwOrig[3](ctx);
}
void CarWheelInstall(unsigned char* base, unsigned long long size) {
    static constexpr unsigned kAt[4] = {0x04A81010u, 0x04A81E70u, 0x04A827E0u, 0x04A8EB60u};
    static constexpr unsigned char kHead[4][20] = {
        {0x56, 0x57, 0x48, 0x83, 0xEC, 0x38, 0x83, 0x79, 0x10, 0x00, 0x48, 0x89, 0xCE, 0x78, 0x3C, 0x48, 0x8D, 0x3D, 0xBA, 0x34},
        {0x56, 0x57, 0x48, 0x83, 0xEC, 0x48, 0x83, 0x79, 0x10, 0x00, 0x48, 0x89, 0xCE, 0x78, 0x4E, 0x48, 0x8D, 0x3D, 0x5A, 0x26},
        {0x56, 0x57, 0x48, 0x83, 0xEC, 0x38, 0x83, 0x79, 0x10, 0x00, 0x48, 0x89, 0xCE, 0x78, 0x40, 0x48, 0x8D, 0x3D, 0xEA, 0x1C},
        {0x56, 0x57, 0x48, 0x83, 0xEC, 0x38, 0x83, 0x79, 0x10, 0x00, 0x48, 0x89, 0xCE, 0x78, 0x5C, 0x48, 0x8D, 0x0D, 0x6A, 0x59}};
    static constexpr unsigned char kMake[20] = {0x56, 0x48, 0x83, 0xEC, 0x20, 0x85, 0xD2, 0x89, 0xCE, 0x0F, 0x44, 0xD1, 0x4C, 0x89, 0xC1, 0xE8, 0x4C, 0x8D, 0x6B, 0x04};
    static constexpr unsigned char kUse[16] = {0x4C, 0x8D, 0x05, 0x1B, 0xFD, 0x10, 0x06, 0x31, 0xC9, 0x89, 0xDA, 0xE8, 0x1A, 0x70, 0x03, 0xFC};
    static constexpr NativeFn kTo[4] = {&CwHas, &CwList, &CwCurrent, &CwChoose};
    bool ok = size > 0x0ABC4300u && !std::memcmp(base + 0x00AEB590u, kMake, sizeof(kMake)) && !std::memcmp(base + 0x04AB4566u, kUse, sizeof(kUse));
    for (int i = 0; ok && i < 4; ++i) ok = !std::memcmp(base + kAt[i], kHead[i], sizeof(kHead[i]));
    for (int i = 0; ok && i < 4; ++i) ok = MH_CreateHook(base + kAt[i], reinterpret_cast<void*>(kTo[i]), reinterpret_cast<void**>(&g_cwOrig[i])) == MH_OK && vyhook::On(base + kAt[i]) == MH_OK;
    g_cwOk.store(ok), wardhook::cwOk.store(ok);
    shvi::api()->log(ok ? "trainer: car weapon wheel: ok" : "trainer: car weapon wheel: OFF, the game's code differs");
}
