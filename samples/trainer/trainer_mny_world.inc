#pragma once
#ifdef _WIN32
namespace mny {
inline bool ZombieLook(u64 ped) {
    if (!Base() || !Ok(ped)) return false;
    __try {
        const u64 mi = *reinterpret_cast<u64*>(ped + 0x20);
        if (!Ok(mi)) return false;
        const u64 e1 = Fn<u64(*)(unsigned)>(mny_rva::fn_vfx_ped_lookup_1)(*reinterpret_cast<unsigned*>(mi + 0x288));
        if (!Ok(e1)) return false;
        const u64 e2 = Fn<u64(*)(unsigned)>(mny_rva::fn_vfx_ped_lookup_2)(*reinterpret_cast<unsigned*>(e1));
        if (!Ok(e2)) return false;
        const u64 ev = Fn<u64(*)(unsigned)>(mny_rva::fn_vfx_ped_damage_events)(*reinterpret_cast<unsigned*>(e2 + 0x0c));
        if (!Ok(ev)) return false;
        unsigned pack = 0;
        for (u64 off : {0x74ull, 0x1cull, 0x38ull, 0x64ull, 0x68ull}) { pack = *reinterpret_cast<unsigned*>(ev + off); if (pack) break; }
        if (!pack) return false;
        Fn<void(*)(u64, unsigned, float, float)>(mny_rva::fn_apply_ped_damage_pack)(ped, pack, 0.0f, 1.0f);
        return true;
    } __except (1) { return false; }
}
inline void MakeHostile(u64 npc, bool zombieGroup) {
    if (!Ok(npc)) return;
    ConfigFlag(npc, 183, true);
    ConfigFlag(npc, 77, true);
    ConfigFlag(npc, 193, false);
    ConfigFlag(npc, 232, true);
    ConfigFlag(npc, 233, true);
    ConfigFlag(npc, 33, true);
    ConfigFlag(npc, 347, true);
    __try { Fn<void(*)(u64, unsigned, unsigned char)>(mny_rva::fn_set_ped_combat_attributes)(npc, 23, 1); } __except (1) {}
    alignas(16) shvi_entity_ref h{};
    if (!Handle(npc, &h)) return;
    (void)zombieGroup;
    const unsigned grp = static_cast<unsigned>(mny_rva::rel_group_hates_player);
    __try {
        Fn<void(*)(const shvi_entity_ref*, unsigned)>(mny_rva::fn_set_ped_rel_group_hash)(&h, grp);
        Fn<void(*)(const shvi_entity_ref*, unsigned)>(mny_rva::fn_set_ped_rel_group_default)(&h, grp);
    } __except (1) {}
}
inline bool Settled(u64 ped) {
    if (!Base() || !Ok(ped)) return false;
    __try {
        const u64 rag = Fn<u64(*)(unsigned)>(0x50F21C0)(EntId(ped));
        return !rag || static_cast<int>(*reinterpret_cast<unsigned*>(rag + 1196) << 28) < 536870913;
    } __except (1) { return false; }
}
inline unsigned ZombieWalk(u64 ped, bool mainFirst = false) {
    if (!Base() || !Ok(ped)) return 0;
    __try {
        const u64 comp = Fn<u64(*)(unsigned)>(mny_rva::fn_get_ped_loco_comp)(EntId(ped));
        if (!Ok(comp)) return 0;
        const u64 arch = *reinterpret_cast<u64*>(comp + mny_rva::loco_arch_ptr_off);
        if (!Ok(arch)) return 0;
        auto has = Fn<unsigned char(*)(u64, unsigned)>(mny_rva::fn_loco_has_motion_type);
        static constexpr unsigned k[] = {vicat::Joaat("possessed_corpse"), vicat::Joaat("possessed")};
        for (int n = 0; n < 2; ++n) if (const int i = mainFirst ? 1 - n : n; has(arch, k[i])) return i + 1;
    } __except (1) {}
    return 0;
}
inline int MaxWanted(int set) {
    if (!Base()) return -1;
    __try {
        int* p = reinterpret_cast<int*>(Base() + mny_rva::max_wanted_level);
        const int was = *p;
        if (set >= 0) *p = set;
        return was;
    } __except (1) { return -1; }
}
}
#endif
