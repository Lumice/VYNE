#pragma once
#ifdef _WIN32
namespace mny {
inline u64 CurrentVehicle() {
    if (!Base()) return 0;
    __try { const u64 v = *reinterpret_cast<u64*>(Base() + mny_rva::current_vehicle); return Ok(v) ? v : 0; } __except (1) { return 0; }
}
inline int VehType8(u64 veh) {
    __try {
        const u64 mi = *reinterpret_cast<u64*>(veh + 0x20);
        return Ok(mi) ? *reinterpret_cast<unsigned char*>(mi + mny_rva::model_info_veh_type) : -1;
    } __except (1) { return -1; }
}
inline bool RoadMods(u64 veh) { const int t = VehType8(veh); return t == 0 || t == 2 || t == 7; }
inline bool RoadSafe(u64 veh) {
    if (!RoadMods(veh)) return false;
    __try { return *reinterpret_cast<unsigned char*>(veh + mny_rva::veh_class_byte) <= 6; } __except (1) { return false; }
}
inline u64 CompById(u64 fnRva, u64 veh) {
    if (!Base() || !Ok(veh) || !fnRva) return 0;
    __try { const u64 c = Fn<u64(*)(unsigned)>(fnRva)(EntId(veh)); return Ok(c) ? c : 0; } __except (1) { return 0; }
}
inline u64 EngineComp(u64 veh) { return CompById(mny_rva::fn_get_veh_engine_comp, veh); }
inline u64 WheelComp(u64 veh) { return CompById(mny_rva::fn_get_veh_wheel_comp, veh); }
inline u64 ExtraComp(u64 veh) { return CompById(mny_rva::fn_get_veh_extra_comp, veh); }
inline u64 VarComp(u64 veh) {
    u64 c = CompById(mny_rva::fn_get_veh_variation_comp_fast, veh);
    if (c) return c;
    __try { c = Fn<u64(*)(u64)>(mny_rva::fn_get_veh_variation_comp)(veh); return Ok(c) ? c : 0; } __except (1) { return 0; }
}
inline void ApplyVariation(u64 var) {
    __try {
        const u64 p = *reinterpret_cast<u64*>(var + 0x700);
        if (Ok(p)) Fn<void(*)(u64, unsigned char)>(mny_rva::fn_veh_apply_variation)(var, 1);
    } __except (1) {}
}
inline bool HasShaderFx(u64 veh) {
    __try {
        const u64 dh = *reinterpret_cast<u64*>(veh + mny_rva::entity_draw_handler);
        return Ok(dh) && Ok(Fn<u64(*)(u64)>(mny_rva::fn_get_veh_shader_effect)(dh));
    } __except (1) { return false; }
}
template <class T> inline bool HCall(u64 fnRva, u64 veh, T arg) {
    shvi_entity_ref h{};
    if (!fnRva || !Handle(veh, &h)) return false;
    __try { Fn<void(*)(const shvi_entity_ref*, T)>(fnRva)(&h, arg); return true; } __except (1) { return false; }
}

struct AtArr { unsigned cap, count; unsigned* data; };
inline int CopyFree(AtArr* a, unsigned* out, int max) {
    int n = 0;
    __try {
        if (Ok(reinterpret_cast<u64>(a->data))) {
            const unsigned cnt = a->count < a->cap ? a->count : a->cap;
            for (unsigned i = 0; i < cnt && n < max; ++i) out[n++] = a->data[i];
            Fn<void(*)(void*)>(mny_rva::fn_game_heap_free)(a->data);
        }
    } __except (1) {}
    a->data = nullptr; a->count = a->cap = 0;
    return n;
}
inline int ModCategories(u64 veh, unsigned* out, int max) {
    AtArr a{};
    __try { Fn<void(*)(unsigned, AtArr*)>(mny_rva::fn_veh_get_available_categories)(EntId(veh), &a); } __except (1) { return 0; }
    return CopyFree(&a, out, max);
}
inline int ModItems(u64 veh, unsigned cat, unsigned* out, int max) {
    AtArr a{};
    __try { Fn<void(*)(unsigned, unsigned, AtArr*)>(mny_rva::fn_veh_get_items_for_category)(EntId(veh), cat, &a); } __except (1) { return 0; }
    return CopyFree(&a, out, max);
}
inline unsigned ModCurrent(u64 veh, unsigned cat) {
    unsigned cur = 0;
    __try { Fn<unsigned*(*)(unsigned*, unsigned, unsigned)>(mny_rva::fn_get_veh_mod_by_cat)(&cur, EntId(veh), cat); } __except (1) { return 0; }
    return cur;
}
inline bool ModAdd(u64 veh, unsigned item) { return item && HCall<unsigned>(mny_rva::fn_veh_add_mod_item_native, veh, item); }
inline bool ModRemove(u64 veh, unsigned item) { return item && HCall<unsigned>(mny_rva::fn_veh_remove_mod_item_native, veh, item); }
inline std::atomic<bool> otherLanguage{false};
inline bool GameText(unsigned hash, char* buf, int cap) {
    buf[0] = 0;
    if (!hash || !Base() || otherLanguage.load(std::memory_order_relaxed)) return false;
    __try {
        const u64 p = Fn<u64(*)(unsigned, unsigned char)>(mny_rva::fn_get_text_by_hash)(hash, 0);
        if (!Ok(p)) return false;
        int n = 0;
        for (const char* s = reinterpret_cast<const char*>(p); *s && n < cap - 1; ++s)
            if (*s >= 0x20 && *s < 0x7F) buf[n++] = *s;
        buf[n] = 0;
        return n > 0 && buf[0] != '~';
    } __except (1) { buf[0] = 0; return false; }
}

inline bool NeonChannels(u64 veh, bool l, bool r, bool f, bool b) {
    if (!RoadMods(veh) || !EngineComp(veh)) return false;
    shvi_entity_ref h{};
    if (!Handle(veh, &h)) return false;
    __try { Fn<void(*)(const shvi_entity_ref*, unsigned char, unsigned char, unsigned char, unsigned char)>(mny_rva::fn_veh_set_neon_channels)(&h, l, r, f, b); return true; }
    __except (1) {}
    const u64 comp = EngineComp(veh);
    __try {
        alignas(16) unsigned char buf[48] = {};
        std::memcpy(buf, reinterpret_cast<void*>(comp + 0x278), 32);
        std::memcpy(buf + 32, reinterpret_cast<void*>(comp + 0x298), 4);
        buf[8] = l; buf[9] = r; buf[10] = f; buf[11] = b;
        Fn<void(*)(u64, const unsigned char*)>(mny_rva::fn_veh_set_neon_flags)(comp, buf);
        return true;
    } __except (1) { return false; }
}
inline bool NeonRgb(u64 veh, int r, int g, int b) {
    if (!RoadSafe(veh) || !HasShaderFx(veh)) return false;
    shvi_entity_ref h{};
    if (!Handle(veh, &h)) return false;
    __try { Fn<void(*)(const shvi_entity_ref*, unsigned, unsigned, unsigned)>(mny_rva::fn_veh_set_primary_rgb_native)(&h, r & 255, g & 255, b & 255); return true; }
    __except (1) { return false; }
}

inline bool PlateParts(u64 veh, unsigned* ecs, u64* mod, u64* owner, u64* data) {
    *ecs = EntId(veh); *mod = *owner = *data = 0;
    if (!*ecs) return false;
    __try {
        u64 m = Fn<u64(*)(unsigned)>(mny_rva::fn_get_veh_mod_comp)(*ecs);
        *mod = Ok(m) ? m : 0;
        const u64 vis = Fn<u64(*)(unsigned)>(mny_rva::fn_get_veh_visual_comp)(*ecs);
        if (Ok(vis)) {
            const u64 o = *reinterpret_cast<u64*>(vis + mny_rva::veh_vis_comp_owner_off);
            if (o & ~0xFull) {
                *owner = o;
                const u64 pd = Fn<u64(*)(u64)>(mny_rva::fn_get_veh_plate_data)(o);
                *data = Ok(pd) ? pd : 0;
            }
        }
    } __except (1) {}
    return true;
}
inline void PlateClearOverride(u64 mod) {
    __try {
        alignas(8) unsigned char q[0x38] = {};
        Fn<void*(*)(unsigned char*)>(mny_rva::fn_veh_plate_attr_query_init)(q);
        if (Fn<unsigned char(*)(u64, unsigned char*)>(mny_rva::fn_veh_mod_comp_find_attr)(mod, q)) {
            u64 item; std::memcpy(&item, q + 0x18, 8);
            if (Ok(item)) {
                const unsigned hash = *reinterpret_cast<unsigned*>(item + 0x20);
                if (hash) Fn<void(*)(u64, unsigned, unsigned char)>(mny_rva::fn_veh_mod_comp_remove_item)(mod, hash, 0);
            }
        }
    } __except (1) {}
}
inline void PlateCommit(unsigned ecs, u64 mod, u64 owner, u64 data, const unsigned char* sso16, unsigned seed) {
    __try {
        Fn<u64(*)(u64, const unsigned char*)>(mny_rva::fn_veh_plate_set_string)(data, sso16);
        Fn<void(*)(u64, unsigned)>(mny_rva::fn_veh_plate_rebuild)(data, seed ? seed : ((ecs ^ 0x517CC1B7u) ? (ecs ^ 0x517CC1B7u) : 1));
        Fn<void(*)(u64, u64)>(mny_rva::fn_veh_plate_sync_all_cse)(owner, data);
        if (mod) *reinterpret_cast<unsigned char*>(mod + mny_rva::veh_mod_comp_plate_dirty_off) &= ~1;
    } __except (1) {}
}
inline bool PlateText(u64 veh, const char* text) {
    unsigned ecs; u64 mod, owner, data;
    if (!Base() || !Ok(veh) || !PlateParts(veh, &ecs, &mod, &owner, &data)) return false;
    unsigned char p8[8] = {};
    int n = 0;
    for (const char* s = text; *s && n < 8; ++s) {
        char ch = *s;
        if (ch >= 'a' && ch <= 'z') ch = static_cast<char>(ch - 32);
        if ((ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9') || ch == ' ') p8[n++] = static_cast<unsigned char>(ch);
    }
    unsigned char sso[16] = {};
    std::memcpy(sso, p8, 8);
    sso[15] = 0x88;
    if (mod) {
        PlateClearOverride(mod);
        __try { std::memcpy(reinterpret_cast<void*>(mod + mny_rva::veh_mod_comp_plate_text_off), p8, 8); } __except (1) {}
    }
    if ((owner & ~0xFull) && data) { PlateCommit(ecs, mod, owner, data, sso, 0); return true; }
    if (mod) { __try { *reinterpret_cast<unsigned char*>(mod + mny_rva::veh_mod_comp_plate_dirty_off) |= 1; return true; } __except (1) {} }
    return false;
}
inline bool PlateRaw(u64 mod, char* p8) {
    __try { std::memcpy(p8, reinterpret_cast<void*>(mod + mny_rva::veh_mod_comp_plate_text_off), 8); return true; } __except (1) { return false; }
}
inline std::string PlateNow(u64 veh) {
    unsigned ecs; u64 mod, owner, data;
    char p8[9] = {};
    if (!Base() || !Ok(veh) || !PlateParts(veh, &ecs, &mod, &owner, &data) || !mod || !PlateRaw(mod, p8)) return {};
    for (int i = 0; i < 8; ++i) if (p8[i] && !((p8[i] >= 'A' && p8[i] <= 'Z') || (p8[i] >= '0' && p8[i] <= '9') || p8[i] == ' ')) p8[i] = 0;
    return p8;
}
inline bool PlateRandom(u64 veh, unsigned seed) {
    unsigned ecs; u64 mod, owner, data;
    if (!Base() || !Ok(veh) || !PlateParts(veh, &ecs, &mod, &owner, &data)) return false;
    bool did = false;
    if (mod) { __try { Fn<void(*)(u64)>(mny_rva::fn_veh_randomize_plate_direct)(mod); did = true; } __except (1) {} }
    if ((owner & ~0xFull) && data) {
        unsigned char sso[16] = {};
        unsigned char p8[8] = {};
        if (mod) { __try { std::memcpy(p8, reinterpret_cast<void*>(mod + mny_rva::veh_mod_comp_plate_text_off), 8); } __except (1) {} }
        if (p8[0]) { std::memcpy(sso, p8, 8); sso[15] = 0x88; } else sso[15] = 0x80;
        PlateCommit(ecs, mod, owner, data, sso, seed ? seed : 1);
        did = true;
    }
    return did;
}

struct Swatch { unsigned hash; unsigned char r, g, b; };
inline bool PaintItemRgb(unsigned item, unsigned char* r, unsigned char* g, unsigned char* b) {
    int R = 0, G = 0, B = 0;
    __try { if (!Fn<unsigned char(*)(unsigned, int*, int*, int*)>(mny_rva::fn_veh_get_paint_item_rgb_native)(item, &R, &G, &B)) return false; } __except (1) { return false; }
    auto c = [](int v) { return static_cast<unsigned char>(v < 0 ? 0 : v > 255 ? 255 : v); };
    *r = c(R); *g = c(G); *b = c(B);
    return true;
}
inline int Swatches(u64 veh, unsigned cat, Swatch* out, int max) {
    static unsigned items[1024];
    const int n = ModItems(veh, cat, items, 1024);
    int k = 0;
    for (int i = 0; i < n && k < max; ++i)
        if (PaintItemRgb(items[i], &out[k].r, &out[k].g, &out[k].b)) out[k++].hash = items[i];
    return k;
}
inline int PaintSlotSwatches(u64 veh, int slot, Swatch* out, int max) {
    const u64 cats[4] = {mny_rva::veh_paint_cat_primary, mny_rva::veh_paint_cat_secondary, mny_rva::veh_paint_cat_tertiary, mny_rva::veh_paint_cat_trim};
    int n = Swatches(veh, static_cast<unsigned>(cats[slot & 3]), out, max);
    if (n > 0) return n;
    static unsigned all[256];
    const int nc = ModCategories(veh, all, 256);
    int seen = 0, first = -1;
    for (int i = 0; i < nc && i < 128; ++i) {
        n = Swatches(veh, all[i], out, max);
        if (n <= 0) continue;
        if (first < 0) first = i;
        if (seen++ == slot) return n;
    }
    return first >= 0 ? Swatches(veh, all[first], out, max) : 0;
}
inline unsigned PaintRgb(u64 veh, int slot, int r, int g, int b) {
    static Swatch sw[1024];
    const int n = PaintSlotSwatches(veh, slot, sw, 1024);
    int best = -1; unsigned bestD = 0xFFFFFFFFu;
    for (int i = 0; i < n; ++i) {
        const int dr = sw[i].r - r, dg = sw[i].g - g, db = sw[i].b - b;
        const unsigned d = static_cast<unsigned>(dr * dr + dg * dg + db * db);
        if (d < bestD) bestD = d, best = i;
    }
    if (best >= 0 && ModAdd(veh, sw[best].hash)) return sw[best].hash;
    return 0;
}
inline bool ColorCombo(u64 veh, int idx) {
    __try {
        unsigned cnt = 8;
        const u64 mi = *reinterpret_cast<u64*>(veh + 0x20);
        if (Ok(mi)) {
            const u64 pd = *reinterpret_cast<u64*>(mi + 0x140);
            if (Ok(pd)) { cnt = Fn<unsigned(*)(u64)>(mny_rva::fn_veh_get_color_combo_count)(pd); if (!cnt) cnt = 1; }
        }
        Fn<void(*)(u64, unsigned char)>(mny_rva::fn_veh_set_color_combo)(veh, static_cast<unsigned char>(static_cast<unsigned>(idx) % cnt));
        return true;
    } __except (1) { return false; }
}

inline int Livery(u64 veh, int idx) {
    const u64 var = VarComp(veh);
    shvi_entity_ref h{};
    if (!var || !Handle(veh, &h)) return -1;
    __try {
        if (idx >= 0) { Fn<void(*)(const shvi_entity_ref*, unsigned)>(mny_rva::fn_veh_set_livery_byte)(&h, static_cast<unsigned>(idx)); ApplyVariation(var); }
        return Fn<unsigned char(*)(const shvi_entity_ref*)>(mny_rva::fn_veh_get_livery_byte)(&h);
    } __except (1) { return -1; }
}
inline bool Tint(u64 veh, float v) { return HasShaderFx(veh) && HCall<float>(mny_rva::fn_veh_set_shader_tint_param, veh, v < 0 ? 0.0f : v > 1 ? 1.0f : v); }
inline bool Gloss(u64 veh, float v) { return HasShaderFx(veh) && HCall<float>(mny_rva::fn_veh_set_shader_wetness, veh, v < 0 ? 0.0f : v > 1 ? 1.0f : v); }
inline bool Lock(u64 veh, bool locked) { return HCall<unsigned char>(mny_rva::fn_veh_set_lock_flag, veh, locked ? 0 : 1); }
inline bool Siren(u64 veh, bool on) {
    const u64 c = EngineComp(veh);
    if (!c) return false;
    __try { Fn<void(*)(u64, unsigned char)>(mny_rva::fn_veh_set_siren)(c, on ? 1 : 0); return true; } __except (1) { return false; }
}
inline bool LightMult(u64 veh, float m) {
    const u64 c = EngineComp(veh);
    if (!c) return false;
    m = m < 0.5f ? 0.5f : m > 10.0f ? 10.0f : m;
    __try { Fn<void(*)(u64, float)>(mny_rva::fn_veh_set_light_mult)(c, m); return true; } __except (1) { return false; }
}
inline bool RadioMute(u64 veh, bool mute) {
    bool any = HCall<unsigned char>(mny_rva::fn_veh_set_engine_bit_228, veh, mute ? 1 : 0);
    any |= HCall<unsigned char>(mny_rva::fn_veh_set_audio_flag_669, veh, mute ? 1 : 0);
    any |= HCall<unsigned char>(mny_rva::fn_veh_set_audio_mode_630, veh, mute ? 0 : 1);
    shvi_entity_ref h{};
    if (Handle(veh, &h)) { __try { Fn<void(*)(const shvi_entity_ref*, unsigned char, unsigned char)>(mny_rva::fn_veh_set_audio_flags_118)(&h, mute, mute); any = true; } __except (1) {} }
    return any;
}

inline void AxleGrip(u64 wc, float mult) {
    __try {
        const int cnt = *reinterpret_cast<int*>(wc + 0x64);
        const u64 arr = *reinterpret_cast<u64*>(wc + 0x68);
        if (cnt <= 0 || cnt > 16 || !Ok(arr)) return;
        for (int i = 0; i < cnt; ++i) {
            const u64 axle = *reinterpret_cast<u64*>(arr + static_cast<u64>(i) * 8);
            if (!Ok(axle)) continue;
            const float g = *reinterpret_cast<float*>(axle + 0x3c);
            if (!(g > 0.001f) || g != g) continue;
            float* dst = reinterpret_cast<float*>(axle + 0x60);
            dst[0] = dst[1] = dst[2] = dst[3] = g * mult;
        }
    } __except (1) {}
}
inline bool Drift(u64 veh, bool on) {
    if (!RoadSafe(veh)) return false;
    const u64 wc = WheelComp(veh);
    if (!wc) return false;
    HCall<unsigned char>(mny_rva::fn_veh_set_reduce_grip, veh, on ? 1 : 0);
    if (!on) AxleGrip(wc, 1.0f);
    return true;
}
inline bool Grip(u64 veh, float m) {
    if (!RoadSafe(veh)) return false;
    const u64 wc = WheelComp(veh);
    if (!wc) return false;
    m = m < 0.1f ? 0.1f : m > 3.0f ? 3.0f : m;
    const bool def = m > 0.99f && m < 1.01f;
    HCall<unsigned char>(mny_rva::fn_veh_set_reduce_grip, veh, 0);
    if (EngineComp(veh)) HCall<float>(mny_rva::fn_veh_set_grip_mult, veh, def ? -1.0f : m);
    AxleGrip(wc, m);
    return true;
}
inline bool VehGravity(u64 veh, float g) {
    g = g < 0 ? 0.0f : g > 35 ? 35.0f : g;
    const u64 c = EngineComp(veh);
    if (c) { __try { Fn<void(*)(u64, float)>(mny_rva::fn_veh_set_gravity_float)(c, g); return true; } __except (1) {} }
    return HCall<unsigned char>(mny_rva::fn_veh_set_gravity_enabled, veh, g > 0.1f ? 1 : 0);
}

inline bool ModKit(u64 veh, int kit) {
    if (!RoadSafe(veh)) return false;
    const u64 var = VarComp(veh);
    if (!var) return false;
    const bool ok = HCall<unsigned>(mny_rva::fn_veh_set_mod_kit_handle, veh, static_cast<unsigned>(kit < 0 ? 0 : kit > 32 ? 32 : kit));
    ApplyVariation(var);
    return ok;
}
inline bool ToggleModBit(u64 veh, unsigned bit, bool on) {
    if (bit >= 32 || !RoadSafe(veh)) return false;
    const u64 var = VarComp(veh);
    if (!var || !ExtraComp(veh)) return false;
    const bool ok = HCall<unsigned>(on ? mny_rva::fn_veh_set_toggle_mod_bit : mny_rva::fn_veh_clear_extra_bit2, veh, bit);
    if (on) ApplyVariation(var);
    return ok;
}
inline bool RepairSilent(u64 veh) {
    if (!Base() || !Ok(veh)) return false;
    __try { Fn<void(*)(u64)>(mny_rva::fn_vehicle_repair_silent)(veh); return true; } __except (1) { return false; }
}
}
#endif
