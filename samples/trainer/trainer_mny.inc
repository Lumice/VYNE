#pragma once
#ifdef _WIN32
namespace mny {
using u64 = unsigned long long;
inline unsigned char* Base() { static unsigned char* b = vicat::TitleBase(nullptr); return b; }
template <class F> inline F Fn(u64 rva) { return reinterpret_cast<F>(Base() + rva); }
inline bool Ok(u64 p) { return p > 0x10000 && p < 0x7FFFFFFF0000ull; }
inline u64 Ptr(const shvi_entity_ref& r) { return reinterpret_cast<u64>(shvi::entity_ptr(r)); }

inline u64 LocalPed() {
    if (!Base()) return 0;
    __try { const u64 p = *reinterpret_cast<u64*>(Base() + mny_rva::local_player_ped); return Ok(p) ? p : 0; } __except (1) { return 0; }
}
inline unsigned EntId(u64 ent) {
    __try { return *reinterpret_cast<unsigned*>(ent + mny_rva::ped_entity_id); } __except (1) { return 0; }
}
inline bool Handle(u64 ent, shvi_entity_ref* out) {
    if (!Base() || !Ok(ent)) return false;
    *out = {};
    __try { Fn<void(*)(u64, shvi_entity_ref*, unsigned)>(mny_rva::fn_get_script_handle_for_entity)(ent, out, 2); } __except (1) { return false; }
    return out->lo || out->hi;
}

inline bool VisionFx(int kind, bool on) {
    if (!Base()) return false;
    __try { Fn<void(*)(unsigned char)>(kind == 0 ? mny_rva::fn_gfx_set_nightvision_fx : mny_rva::fn_gfx_set_thermal_fx)(on ? 1 : 0); return true; }
    __except (1) { return false; }
}
inline bool WorldGravity(float g) {
    if (!Base()) return false;
    g = g < 0.02f ? 0.02f : g > 3.0f ? 3.0f : g;
    __try { Fn<void(*)(float)>(mny_rva::fn_set_world_gravity)(g); return true; } __except (1) {}
    __try { *reinterpret_cast<float*>(Base() + mny_rva::world_gravity_scale) = g; return true; } __except (1) { return false; }
}
inline bool WeatherIntensity(float v) {
    if (!Base()) return false;
    v = v < 0 ? 0 : v > 2 ? 2 : v;
    __try { Fn<void(*)(float)>(mny_rva::fn_weather_set_intensity)(v); return true; } __except (1) { return false; }
}
inline bool SeaState(int s) {
    if (!Base()) return false;
    s = s < 0 ? -1 : s > 12 ? 12 : s;
    __try { Fn<void(*)(int)>(mny_rva::fn_set_water_sea_state)(s); return true; } __except (1) { return false; }
}
inline bool WindDirection(float deg, bool on) {
    if (!Base()) return false;
    __try {
        if (!on) { *(Base() + mny_rva::wind_dir_override_active) = 0; return true; }
        while (deg < 0) deg += 360.0f;
        while (deg >= 360.0f) deg -= 360.0f;
        const float r = deg * 3.14159265f / 180.0f;
        float* v = reinterpret_cast<float*>(Base() + mny_rva::wind_dir_override_vec4);
        v[0] = -std::cos(r); v[1] = -std::sin(r); v[2] = 0; v[3] = 0;
        *(Base() + mny_rva::wind_dir_override_active) = 1;
        *reinterpret_cast<float*>(Base() + mny_rva::wind_base_dir_deg) = deg;
        return true;
    } __except (1) { return false; }
}

inline bool ConfigFlag(u64 ped, unsigned flag, bool on) {
    if (!Base() || !Ok(ped) || flag >= 1120) return false;
    __try {
        const u64 comp = Fn<u64(*)(unsigned)>(mny_rva::fn_get_ped_config_flags_comp)(EntId(ped));
        if (!Ok(comp)) return false;
        const u64 word = static_cast<u64>(flag >> 5) * 4;
        const unsigned bit = 1u << (flag & 31);
        for (u64 t : {mny_rva::ped_config_flags_base, mny_rva::ped_config_flags_override}) {
            unsigned* w = reinterpret_cast<unsigned*>(comp + t + word);
            *w = on ? (*w | bit) : (*w & ~bit);
        }
        return true;
    } __except (1) { return false; }
}

inline bool RagdollAllowed(u64 ped, bool allowed) {
    if (!Base() || !Ok(ped)) return false;
    __try {
        const u64 comp = Fn<u64(*)(unsigned)>(mny_rva::fn_get_ped_ragdoll_comp)(EntId(ped));
        if (!Ok(comp)) return false;
        unsigned* w = reinterpret_cast<unsigned*>(comp + 0x238);
        *w = allowed ? (*w | (1u << 29)) : (*w & ~(1u << 29));
        return true;
    } __except (1) { return false; }
}
inline bool Ragdoll(u64 ped, int minMs, int maxMs) {
    if (!Base() || !Ok(ped)) return false;
    shvi_entity_ref h{};
    __try { if (Handle(ped, &h)) Fn<void(*)(const shvi_entity_ref*, unsigned char)>(mny_rva::fn_set_ped_can_ragdoll)(&h, 1); } __except (1) {}
    alignas(16) unsigned char params[0x90] = {};
    const unsigned task = static_cast<unsigned>(mny_rva::nm_relax_task_hash);
    std::memcpy(params + 0, &task, 4);
    std::memcpy(params + 4, &minMs, 4);
    std::memcpy(params + 8, &maxMs, 4);
    __try { Fn<unsigned char(*)(u64, const unsigned char*)>(mny_rva::fn_give_ped_nm_message)(ped, params); return true; } __except (1) { return false; }
}

inline int WalkStyles(u64 ped, unsigned* out, int max) {
    if (!Base() || !Ok(ped)) return 0;
    int n = 0;
    __try {
        const u64 comp = Fn<u64(*)(unsigned)>(mny_rva::fn_get_ped_loco_comp)(EntId(ped));
        if (!Ok(comp)) return 0;
        const u64 arch = *reinterpret_cast<u64*>(comp + mny_rva::loco_arch_ptr_off);
        if (!Ok(arch)) return 0;
        const unsigned def = *reinterpret_cast<unsigned*>(arch + 0x10);
        auto has = Fn<unsigned char(*)(u64, unsigned)>(mny_rva::fn_loco_has_motion_type);
        auto add = [&](unsigned h) {
            if (!h || h == def || n >= max) return;
            for (int i = 0; i < n; ++i) if (out[i] == h) return;
            if (has(arch, h)) out[n++] = h;
        };
        for (u64 h : {mny_rva::loco_mt_stairs, mny_rva::loco_mt_style_b, mny_rva::loco_mt_style_c, mny_rva::loco_mt_style_a, mny_rva::loco_mt_style_d})
            add(static_cast<unsigned>(h));
        const unsigned groups = *reinterpret_cast<unsigned*>(Base() + mny_rva::loco_motion_type_table_groups);
        const u64 tbl = *reinterpret_cast<u64*>(Base() + mny_rva::loco_motion_type_table_ptr);
        if (Ok(tbl))
            for (unsigned g = 0; g < groups && g < 4096 && n < max; ++g) {
                const unsigned char* ctrl = reinterpret_cast<const unsigned char*>(tbl + static_cast<u64>(g) * 0x90);
                for (int s = 0; s < 16 && n < max; ++s)
                    if (!(ctrl[s] & 0x80)) add(*reinterpret_cast<const unsigned*>(ctrl + 0x10 + s * 8));
            }
    } __except (1) {}
    return n;
}
inline int SetWalkStyle(u64 ped, int style, unsigned* chosen) {
    if (!Base() || !Ok(ped)) return -1;
    *chosen = 0;
    if (style <= 0) {
        __try { Fn<void(*)(u64)>(mny_rva::fn_reset_ped_movement_style)(ped); } __except (1) { return -1; }
        return 0;
    }
    unsigned list[64];
    const int n = WalkStyles(ped, list, 64);
    if (n <= 0) return 0;
    *chosen = list[(style - 1) % n];
    __try { Fn<void(*)(u64, unsigned)>(mny_rva::fn_set_ped_movement_style)(ped, *chosen); } __except (1) { return -1; }
    return n;
}

inline bool HasMetaped(u64 ped) {
    __try { return Ok(Fn<u64(*)(unsigned)>(mny_rva::fn_get_ped_metaped_data)(EntId(ped))); } __except (1) { return false; }
}
inline bool BodyMorph(u64 ped, unsigned exprHash, float v) {
    if (!Base() || !Ok(ped) || !exprHash || !HasMetaped(ped)) return false;
    v = v < -2.0f ? -2.0f : v > 2.5f ? 2.5f : v;
    const u64 key = (static_cast<u64>(mny_rva::metaped_expr_ns_prefix) << 32) | exprHash;
    __try {
        auto set = Fn<void(*)(u64, u64, float)>(mny_rva::fn_set_ped_metaped_expr);
        set(ped, key, v);
        unsigned char* flags = reinterpret_cast<unsigned char*>(ped + 0x32);
        *flags |= 1;
        Fn<void(*)(u64)>(mny_rva::fn_apply_ped_metaped_exprs)(ped);
        set(ped, key, v);
        return true;
    } __except (1) { return false; }
}

inline bool UseNearestScenario(u64 ped, float x, float y, float z, float radius) {
    shvi_entity_ref h{};
    if (!Handle(ped, &h)) return false;
    alignas(16) float pos[4] = {x, y, z, 0};
    __try {
        Fn<void(*)(const shvi_entity_ref*, const float*, float, int, unsigned char, unsigned char, unsigned char, unsigned char)>(
            mny_rva::fn_task_use_nearest_scenario_to_pos)(&h, pos, radius, -1, 1, 0, 0, 0);
        return true;
    } __except (1) { return false; }
}

inline int VehicleType(u64 veh) {
    __try {
        const u64 mi = *reinterpret_cast<u64*>(veh + 0x20);
        return Ok(mi) ? static_cast<int>(*reinterpret_cast<unsigned char*>(mi + mny_rva::model_info_veh_type)) : -1;
    } __except (1) { return -1; }
}
}
#endif
