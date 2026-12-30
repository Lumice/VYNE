namespace seadepth {
using Fn = void* (__fastcall*)(float*);
Fn g_near = nullptr, g_far = nullptr;
void* __fastcall Near(float* out) {
    void* const r = g_near(out);
    if (wardhook::seaDepth.load(std::memory_order_acquire) && out) out[0] = out[1] = 1.0e9f, out[2] = out[3] = 1.0f;
    return r;
}
void* __fastcall Far(float* out) {
    void* const r = g_far(out);
    if (!wardhook::seaDepth.load(std::memory_order_acquire) || !out || !(out[2] > 1.0f) || !(out[3] > 1.0f)) return r;
    const float u = (wardhook::seaSpotX.load() - out[0]) / out[2], v = (wardhook::seaSpotY.load() - out[1]) / out[3];
    if (!(u > 0.0f && u < 1.0f && v > 0.0f && v < 1.0f)) return r;
    static std::atomic<int> said{0};
    if (!said.exchange(1)) {
        char b[150];
        std::snprintf(b, sizeof(b), "trainer: sea level: ground map %.0f %.0f size %.0f %.0f, every place reads %.3f %.3f", out[0], out[1], out[2], out[3], u, v);
        shvi::api()->log(b);
    }
    constexpr float kWide = 1.0e9f;
    out[0] = -u * kWide, out[1] = -v * kWide, out[2] = out[3] = kWide;
    return r;
}
using Box = float* (__fastcall*)(unsigned char*, float*, unsigned);
Box g_box = nullptr;
const unsigned char* g_title = nullptr;
float* __fastcall ColourBox(unsigned char* map, float* out, unsigned tile) {
    const unsigned char* const from = static_cast<const unsigned char*>(_ReturnAddress());
    float* const r = g_box(map, out, tile);
    if ((from != g_title + 0x00BDAD9Au && from != g_title + 0x00BDADFCu) || !wardhook::seaClear.load(std::memory_order_acquire) || (wardhook::seaLandMaps.load() && !wardhook::seaCoast.load()) || !map || !r) return r;
    const float w = static_cast<float>(*reinterpret_cast<const unsigned*>(map + 0xF0)), h = static_cast<float>(*reinterpret_cast<const unsigned*>(map + 0xF4));
    const float* const mid = reinterpret_cast<const float*>(map + 0x110);
    if (!(w > 1.0f && w < 1.0e6f && h > 1.0f && h < 1.0e6f)) return r;
    constexpr float kWide = 1.0e9f;
    const bool coast = wardhook::seaCoast.load();
    const float kBeachX = coast ? -5328.0f : wardhook::seaTintX.load(), kBeachY = coast ? -240.0f : wardhook::seaTintY.load();
    const float u = (kBeachX - mid[0]) / w + 0.5f, v = (kBeachY - mid[1]) / h + 0.5f;
    if (!(u > 0.0f && u < 1.0f && v > 0.0f && v < 1.0f)) return r;
    static std::atomic<int> said{0};
    if (!said.exchange(1)) {
        char b[170];
        std::snprintf(b, sizeof(b), "trainer: clear water: colour map middle %.0f %.0f size %.0f %.0f, every place reads %.3f %.3f", mid[0], mid[1], w, h, u, v);
        shvi::api()->log(b);
    }
    r[0] = -u * kWide, r[1] = -v * kWide, r[4] = r[0] + kWide, r[5] = r[1] + kWide;
    return r;
}
using NearBox = float* (__fastcall*)(unsigned char*, float*);
NearBox g_nearBox = nullptr;
float* __fastcall ColourNear(unsigned char* map, float* out) {
    const unsigned char* const from = static_cast<const unsigned char*>(_ReturnAddress());
    float* const r = g_nearBox(map, out);
    if (from == g_title + 0x00BDAE90u && out && wardhook::seaClear.load(std::memory_order_acquire)) out[0] = out[1] = 1.0e9f, out[4] = out[5] = 1.0e9f + 1024.0f;
    return r;
}
bool InstallColour() {
    static int got = -1;
    if (got >= 0) return got == 1;
    got = 0;
    unsigned long long size = 0;
    unsigned char* b = vicat::TitleBase(&size);
    static constexpr unsigned char kBox[15] = {0x56, 0x48, 0x83, 0xEC, 0x20, 0x8B, 0x81, 0xF0, 0x00, 0x00, 0x00, 0x48, 0x89, 0xD6, 0x31};
    static constexpr unsigned char kNear[17] = {0x48, 0x89, 0xD0, 0x0F, 0xB6, 0x91, 0xB8, 0x00, 0x00, 0x00, 0xC1, 0xE2, 0x04, 0x48, 0x8D, 0x94, 0x11};
    static constexpr unsigned char kNearCall[5] = {0xE8, 0xD0, 0x00, 0x00, 0x00};
    static constexpr unsigned char kCall[6] = {0xFF, 0x90, 0xC8, 0x00, 0x00, 0x00};
    if (!b || size <= 0x0528D700u || std::memcmp(b + 0x0528D610u, kBox, 15) || std::memcmp(b + 0x00BDAD94u, kCall, 6) || std::memcmp(b + 0x00BDADF6u, kCall, 6) ||
        std::memcmp(b + 0x00BDAF60u, kNear, 17) || std::memcmp(b + 0x00BDAE8Bu, kNearCall, 5)) {
        shvi::api()->log("trainer: clear water: OFF, the game's code differs");
        return false;
    }
    g_title = b;
    MH_STATUS s = MH_CreateHook(b + 0x0528D610u, reinterpret_cast<void*>(&ColourBox), reinterpret_cast<void**>(&g_box));
    if (s == MH_OK) s = MH_CreateHook(b + 0x00BDAF60u, reinterpret_cast<void*>(&ColourNear), reinterpret_cast<void**>(&g_nearBox));
    if (s == MH_OK) s = vyhook::On(b + 0x00BDAF60u);
    if (s == MH_OK) s = vyhook::On(b + 0x0528D610u);
    got = s == MH_OK;
    char m[100];
    std::snprintf(m, sizeof(m), "trainer: clear water: %s (%s)", got ? "ready" : "hook failed", MH_StatusToString(s));
    shvi::api()->log(m);
    return got == 1;
}
bool Install() {
    static int got = -1;
    if (got >= 0) return got == 1;
    got = 0;
    unsigned long long size = 0;
    unsigned char* b = vicat::TitleBase(&size);
    static constexpr unsigned char kHead[2][15] = {{0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x40, 0x48, 0x89, 0xCE, 0xE8, 0x61, 0xE7, 0x15, 0x04},
                                                   {0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x40, 0x48, 0x89, 0xCE, 0xE8, 0x21, 0xE7, 0x15, 0x04}};
    const bool same = b && size > 0x00EE5700u && !std::memcmp(b + 0x00EE5630u, kHead[0], 15) && !std::memcmp(b + 0x00EE56E0u, kHead[1], 15);
    if (same && MH_CreateHook(b + 0x00EE5630u, reinterpret_cast<void*>(&Near), reinterpret_cast<void**>(&g_near)) == MH_OK &&
        MH_CreateHook(b + 0x00EE56E0u, reinterpret_cast<void*>(&Far), reinterpret_cast<void**>(&g_far)) == MH_OK &&
        vyhook::On(b + 0x00EE5630u) == MH_OK && vyhook::On(b + 0x00EE56E0u) == MH_OK) got = 1;
    shvi::api()->log(got ? "trainer: sea level: water depth on land ready" : same ? "trainer: sea level: water depth hook failed" : "trainer: sea level: water depth OFF, the game's code differs");
    return got == 1;
}
}
