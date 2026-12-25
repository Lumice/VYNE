#pragma once
#ifdef _WIN32
namespace mny {
inline bool PlayerResetFlags(u64 ped, unsigned char mask) {
    if (!Base() || !Ok(ped)) return false;
    __try {
        const u64 pi = Fn<u64(*)(u64)>(mny_rva::fn_get_player_info)(ped);
        if (!Ok(pi)) return false;
        *reinterpret_cast<unsigned char*>(pi + mny_rva::player_info_reset_flags) |= mask;
        return true;
    } __except (1) { return false; }
}
inline bool DamageMult(u64 ped, float m) {
    if (!Base() || !Ok(ped)) return false;
    m = m < 0.1f ? 0.1f : m > 1000.0f ? 1000.0f : m;
    __try {
        const u64 c = Fn<u64(*)(u64)>(mny_rva::fn_get_ped_damage_comp)(ped);
        if (!Ok(c)) return false;
        *reinterpret_cast<float*>(c + mny_rva::ped_damage_mult_off) = m;
        *reinterpret_cast<float*>(c + mny_rva::ped_veh_damage_mult_off) = m;
        return true;
    } __except (1) { return false; }
}
inline u64 HandGun(u64 ped) {
    if (!Base() || !Ok(ped)) return 0;
    __try {
        const u64 mgr = Fn<u64(*)(unsigned)>(mny_rva::fn_get_ped_weapon_mgr)(*reinterpret_cast<unsigned*>(ped + mny_rva::ped_entity_id));
        if (!Ok(mgr)) return 0;
        const u64 w = Fn<u64(*)(u64, unsigned)>(mny_rva::fn_get_current_weapon)(mgr + mny_rva::wep_mgr_active_slot, 0);
        return Ok(w) ? w : 0;
    } __except (1) { return 0; }
}
inline bool ClipCount(u64 ped, int* now, int* max) {
    const u64 w = HandGun(ped);
    if (!w) return false;
    __try {
        const unsigned at = *reinterpret_cast<unsigned*>(w + 0x338), n = *reinterpret_cast<unsigned short*>(w + 0x330);
        const u64 arr = *reinterpret_cast<u64*>(w + 0x328);
        if (!Ok(arr) || at >= n) return false;
        const int m = *reinterpret_cast<int*>(w + mny_rva::wep_max_clip), c = *reinterpret_cast<int*>(arr + at * 20ull + 0xC);
        if (m < 0 || m > 2000 || c < 0 || c > 2000) return false;
        *now = c, *max = m;
        return true;
    } __except (1) { return false; }
}
inline u64 HandGunInfo(u64 ped) {
    const u64 w = HandGun(ped);
    if (!w) return 0;
    __try {
        const u64 item = *reinterpret_cast<u64*>(w + mny_rva::wep_item_info_off);
        if (!Ok(item)) return 0;
        const u64 hold = *reinterpret_cast<u64*>(item + mny_rva::item_info_wep_ptr);
        if (!Ok(hold)) return 0;
        const u64 info = *reinterpret_cast<u64*>(hold + mny_rva::wep_holder_info_off);
        return Ok(info) ? info : 0;
    } __except (1) { return 0; }
}
struct GunNum { u64 at; float was, now; };
struct GunNums { GunNum e[320]; int n; };
inline bool GunNumSet(GunNums& g, u64 at, float to) {
    __try {
        float& v = *reinterpret_cast<float*>(at);
        for (int i = 0; i < g.n; ++i) if (g.e[i].at == at) {
            if (v == g.e[i].now) return false;
            g.e[i].was = v, g.e[i].now = to, v = to;
            return true;
        }
        if (g.n >= 320) return false;
        g.e[g.n++] = {at, v, to};
        v = to;
        return true;
    } __except (1) { return false; }
}
inline void GunNumsBack(GunNums& g) {
    for (int i = 0; i < g.n; ++i) __try { float& v = *reinterpret_cast<float*>(g.e[i].at); if (v == g.e[i].now) v = g.e[i].was; } __except (1) {}
    g.n = 0;
}
inline float FastTimes(float slider) { return std::pow(30.0f, (std::clamp(slider, 1.0f, 20.0f) - 1.0f) / 19.0f); }
inline float gFastBase = 0.0f;
inline bool FastFire(u64 ped, bool use, bool on, float times, char* say, std::size_t size) {
    static GunNums g{};
    static float did = 0.0f;
    times = FastTimes(times);
    if (did != times) GunNumsBack(g), did = times;
    if (!on) { GunNumsBack(g); return false; }
    const u64 i = use ? HandGunInfo(ped) : 0;
    if (!i) return false;
    for (int k = 0; k < g.n; ++k) if (g.e[k].at == i + mny_rva::wep_info_tbs_min_off && (gFastBase = g.e[k].was, true)) return false;
    float t[4] = {};
    __try { std::memcpy(t, reinterpret_cast<const void*>(i + mny_rva::wep_info_tbs_min_off), 16); } __except (1) { return false; }
    const bool ok = t[0] >= 0.0f && t[0] < 10.0f && t[1] >= 0.0f && t[1] < 10.0f && t[2] >= -1.0f && t[2] < 10.0f && t[3] >= 0.0f && t[3] < 10.0f;
    gFastBase = ok ? t[0] : 0.0f;
    static u64 told = 0;
    if (told != i) { told = i; std::snprintf(say, size, "trainer: fast shooting: time between shots %.3f %.3f %.3f, spin-up %.3f: %s", t[0], t[1], t[2], t[3], ok ? t[0] > 0.0f ? "divided now" : "none, the hand is what is slow: extra bullets" : "does not look right, left alone"); }
    if (!ok) return true;
    for (int k = 0; k < 4; ++k) if (t[k] > 0.0f) GunNumSet(g, i + mny_rva::wep_info_tbs_min_off + k * 4ull, k == 3 ? t[k] / times : t[k] / times < 0.01f ? 0.01f : t[k] / times);
    return true;
}
inline bool NoRecoil(u64 ped, bool use, bool on, char* say, std::size_t size) {
    static GunNums g{};
    if (!on) { GunNumsBack(g); return false; }
    const u64 i = use ? HandGunInfo(ped) : 0;
    if (!i) return false;
    static const unsigned kOff[5] = {0x130, 0x238, 0x23C, 0x26C, 0x270};
    float v[5] = {}; bool any = false;
    __try { for (int k = 0; k < 5; ++k) v[k] = *reinterpret_cast<float*>(i + kOff[k]); } __except (1) { return false; }
    for (int k = 0; k < 5; ++k) if (v[k] > 0.0005f && v[k] <= 100.0f) any |= GunNumSet(g, i + kOff[k], 0.0f);
    if (any) std::snprintf(say, size, "trainer: perfect accuracy: recoil numbers were %.3f %.3f %.3f %.3f %.3f, now 0", v[0], v[1], v[2], v[3], v[4]);
    return any;
}
inline bool NeverDegrade(u64 ped, bool on) {
    ConfigFlag(ped, 294, on);
    shvi_entity_ref h{};
    if (!Handle(ped, &h)) return false;
    __try { Fn<void(*)(const shvi_entity_ref*, unsigned char)>(mny_rva::fn_wep_set_never_degrade_native)(&h, on ? 1 : 0); return true; } __except (1) { return false; }
}
inline bool WeaponWear(u64 ped, float soot, float dirt, float rust) {
    shvi_entity_ref h{};
    if (!Handle(ped, &h)) return false;
    auto cl = [](float v) { return v < 0 ? 0.0f : v > 1 ? 1.0f : v; };
    __try {
        Fn<void(*)(const shvi_entity_ref*, float)>(mny_rva::fn_wep_set_soot)(&h, cl(soot));
        Fn<void(*)(const shvi_entity_ref*, float)>(mny_rva::fn_wep_set_dirt)(&h, cl(dirt));
        Fn<void(*)(const shvi_entity_ref*, float)>(mny_rva::fn_wep_set_rust)(&h, cl(rust));
        return true;
    } __except (1) { return false; }
}
inline bool OrbitAngles(float heading, float pitch) {
    if (!Base()) return false;
    __try {
        const u64 dir = *reinterpret_cast<u64*>(Base() + mny_rva::cam_director_ptr);
        if (!Ok(dir)) return false;
        const u64 cams[2] = {*reinterpret_cast<u64*>(dir + 0x238), *reinterpret_cast<u64*>(dir + 0x910)};
        alignas(16) float hp[4] = {heading, pitch, 0, 0};
        bool done = false;
        for (int i = 0; i < 2; ++i) {
            if (!Ok(cams[i]) || (i == 1 && cams[1] == cams[0])) continue;
            const u64 comps = cams[i] + 0x198;
            if (!Fn<unsigned char(*)(u64)>(mny_rva::fn_cam_has_orbit)(comps)) continue;
            const u64 orbit = Fn<u64(*)(u64)>(mny_rva::fn_cam_get_orbit)(comps);
            if (Ok(orbit)) { Fn<void(*)(u64, const float*)>(mny_rva::fn_cam_orbit_set_angles)(orbit, hp); done = true; }
        }
        return done;
    } __except (1) { return false; }
}
inline bool EntPos(u64 ent, float* p) {
    __try {
        const unsigned* raw = reinterpret_cast<const unsigned*>(ent + mny_rva::ped_pos_packed);
        float lx, ly, z; std::memcpy(&lx, raw + 0, 4); std::memcpy(&ly, raw + 1, 4); std::memcpy(&z, raw + 2, 4);
        const short sx = static_cast<short>(raw[3] & 0xFFFF), sy = static_cast<short>(raw[3] >> 16);
        p[0] = sx * 32.0f + lx; p[1] = sy * 32.0f + ly; p[2] = z;
        return true;
    } __except (1) { return false; }
}
inline bool EntPosSet(u64 ent, const float* p) {
    const float fx = std::floor(p[0] / 32.0f), fy = std::floor(p[1] / 32.0f);
    const short sx = static_cast<short>(fx < -32000 ? -32000 : fx > 32000 ? 32000 : fx);
    const short sy = static_cast<short>(fy < -32000 ? -32000 : fy > 32000 ? 32000 : fy);
    const float lx = p[0] - sx * 32.0f, ly = p[1] - sy * 32.0f;
    unsigned raw[4];
    std::memcpy(raw + 0, &lx, 4); std::memcpy(raw + 1, &ly, 4); std::memcpy(raw + 2, &p[2], 4);
    raw[3] = static_cast<unsigned short>(sx) | (static_cast<unsigned>(static_cast<unsigned short>(sy)) << 16);
    __try { std::memcpy(reinterpret_cast<void*>(ent + mny_rva::ped_pos_packed), raw, 16); return true; } __except (1) { return false; }
}
inline bool EntUp(u64 ent, float* up) {
    __try { std::memcpy(up, reinterpret_cast<const void*>(ent + mny_rva::ped_up_vec), 12); return true; } __except (1) { return false; }
}

struct Pad { unsigned short buttons = 0; unsigned char lt = 0, rt = 0; short lx = 0, ly = 0; bool ok = false; };
inline Pad ReadPad() {
    using GetFn = unsigned long(__stdcall*)(unsigned long, void*);
    static GetFn get = nullptr;
    static bool tried = false;
    if (!tried) {
        tried = true;
        for (const char* dll : {"xinput1_4.dll", "xinput1_3.dll", "xinput9_1_0.dll"})
            if (HMODULE mod = LoadLibraryA(dll)) { get = reinterpret_cast<GetFn>(GetProcAddress(mod, "XInputGetState")); if (get) break; }
    }
    struct { unsigned long packet; unsigned short buttons; unsigned char lt, rt; short lx, ly, rx, ry; } s{};
    Pad p;
    for (unsigned long i = 0; get && i < 4; ++i)
        if (get(i, &s) == 0) { p.buttons = s.buttons; p.lt = s.lt; p.rt = s.rt; p.lx = s.lx; p.ly = s.ly; p.ok = true; break; }
    struct EnginePad { unsigned short buttons; unsigned char lt, rt; short lx, ly, rx, ry; };
    using EngineFn = unsigned(__cdecl*)(EnginePad*);
    static const EngineFn engine = reinterpret_cast<EngineFn>(GetProcAddress(GetModuleHandleW(nullptr), "vyne_pad_state"));
    EnginePad e{};
    if (engine && engine(&e)) {
        p.buttons |= e.buttons;
        if (e.lt > p.lt) p.lt = e.lt;
        if (e.rt > p.rt) p.rt = e.rt;
        if (!p.lx && !p.ly) p.lx = e.lx, p.ly = e.ly;
        p.ok = true;
    }
    return p;
}
inline bool GameFocused() {
    DWORD pid = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &pid);
    return pid == GetCurrentProcessId();
}
inline std::atomic<bool> typing{false};
inline bool Key(int vk) { return !typing.load() && GameFocused() && (GetAsyncKeyState(vk) & 0x8000); }
enum : unsigned short { kPadA = 0x1000, kPadB = 0x2000, kPadRB = 0x0200, kPadL3 = 0x0040 };
inline bool FireHeld(const Pad& p) { return Key(VK_LBUTTON) || p.rt > 200; }
inline bool AimHeld(const Pad& p) { return Key(VK_RBUTTON) || p.lt > 200; }
inline bool TapLeftMouse() {
    if (!GameFocused()) return false;
    INPUT in[2] = {};
    in[0].type = in[1].type = INPUT_MOUSE;
    in[0].mi.dwFlags = MOUSEEVENTF_LEFTDOWN;
    in[1].mi.dwFlags = MOUSEEVENTF_LEFTUP;
    return SendInput(2, in, sizeof(INPUT)) == 2;
}
}
#endif
