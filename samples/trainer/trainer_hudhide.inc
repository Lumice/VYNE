namespace hudmovie {
using phonetile::Blank;
using phonetile::GValue;
using AdvanceFn = float(__fastcall*)(void* self, float dt, unsigned n, bool cap);
inline AdvanceFn g_orig = nullptr;
inline int g_state = 0;
inline unsigned g_gen = 0;
inline int g_wait = 0, g_said = 0;
inline bool Set(unsigned long long root, bool shown) {
    phonetile::g_root = root, phonetile::g_broken = false;
    GValue r = Blank();
    if (!phonetile::P_Root(&r)) return false;
    phonetile::SetBool(r, "visible", shown);
    const bool ok = !phonetile::g_broken;
    phonetile::P_Rel(&r);
    return ok;
}
float __fastcall AdvDetour(void* self, float dt, unsigned n, bool cap) {
    const float r = g_orig(self, dt, n, cap);
    const unsigned long long me = reinterpret_cast<unsigned long long>(self);
    if (me != hudhide::movie.load()) return r;
    if (const unsigned g = hudhide::gen.load(); g != g_gen) g_gen = g, g_state = 0, g_wait = 0;
    const bool hide = hudhide::want.load();
    if (!hide && !g_state) return r;
    if (g_wait > 0) { --g_wait; return r; }
    unsigned long long root = 0, p16 = 0, p88 = 0;
    if (!vicat::SnapRead(&root, me + 24, 8) || !vicat::Plausible(root) || !vicat::SnapRead(&p16, root + 16, 8) || !vicat::Plausible(p16) || !vicat::SnapRead(&p88, p16 + 88, 8) || !vicat::Plausible(p88)) return r;
    const bool ok = Set(root, !hide);
    if ((g_state != 0) != hide && g_said < 20) ++g_said, phonetile::Log(!ok ? "trainer: hide the HUD: the HUD did not take it" : hide ? "trainer: hide the HUD: hidden" : "trainer: hide the HUD: back");
    g_state = ok && hide ? 1 : 0;
    g_wait = ok ? 20 : 120;
    return r;
}
inline void Pump(unsigned char* base, unsigned long long size) {
    static bool done = false;
    if (done || !hudhide::want.load()) return;
    done = true;
    static const unsigned char kBytes[] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x81, 0xEC, 0xD8};
    const unsigned long long rva = 0x51889F0;
    if (size < rva + 32 || std::memcmp(base + rva, kBytes, sizeof(kBytes)) != 0) { phonetile::Log("trainer: hide the HUD: bytes differ (other game build): off"); return; }
    const bool ok = MH_CreateHook(base + rva, reinterpret_cast<void*>(&AdvDetour), reinterpret_cast<void**>(&g_orig)) == MH_OK && vyhook::On(base + rva) == MH_OK;
    phonetile::Log(ok ? "trainer: hide the HUD: ready" : "trainer: hide the HUD: could not hook");
}
}
