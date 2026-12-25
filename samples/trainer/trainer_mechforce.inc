namespace mechforce {
using EvalFn = long long(__fastcall*)(unsigned char*, unsigned char*, unsigned*);
using BlockFn = unsigned char(__fastcall*)(unsigned char*, unsigned*);
using CreateFn = long long(__fastcall*)(unsigned long long*, unsigned long long*);
static EvalFn g_evalOrig = nullptr;
static BlockFn g_blockOrig = nullptr;
static CreateFn g_createOrig = nullptr;
static NativeFn g_guidOrig = nullptr;
static unsigned char* g_base = nullptr;
static std::atomic<unsigned long long> g_def{0};
static std::atomic<unsigned> g_asked[3] = {}, g_no[3] = {}, g_reason[3] = {}, g_unblocked{0};
static std::atomic<int> g_created{0};
static std::atomic<unsigned long long> g_enc{0};
static std::atomic<unsigned long long> g_encMore[3] = {};
static bool EncIs(unsigned long long d) {
    if (d == g_enc.load(std::memory_order_relaxed)) return true;
    for (const auto& x : g_encMore) if (x.load(std::memory_order_relaxed) == d) return true;
    return false;
}
static std::atomic<bool> g_encForce{false};
static std::atomic<unsigned> g_encAsked{0}, g_encNo{0}, g_encRaw{0}, g_encSeen{0}, g_encMade{0}, g_encLifted{0};
static std::atomic<unsigned long long> g_seenLo{0}, g_seenHi{0};
static bool EncForce() {
    if (!g_encForce.load(std::memory_order_relaxed)) return false;
    const unsigned starts = wardhook::encStarts.load();
    if (!starts) return true;
    const unsigned long long now = GetTickCount64();
    static unsigned long long next = 0;
    if (starts == 1) {
        if (now - wardhook::encStartedAt.load() < 400 || now < next) return true;
        next = now + 50;
        unsigned long long tsz = 0;
        if (auto* b = reinterpret_cast<unsigned char*>(vicat::TitleBase(&tsz))) {
            unsigned long long progs[400];
            unsigned threads = 0;
            vicat::LivePrograms(b, progs, &threads);
            const unsigned want = wardhook::encScript.load(), also = wardhook::encScript2.load();
            for (unsigned i = 0; i < threads && i < 400; ++i) if (const unsigned ph = vicat::ProgramHash(progs[i]); ph && (ph == want || ph == also)) return true;
        }
    }
    g_encForce.store(false);
    wardhook::encQuit.store(1);
    return false;
}
static long long __fastcall EvalDetour(unsigned char* out, unsigned char* ctx, unsigned* set) {
    const long long r = g_evalOrig(out, ctx, set);
    const unsigned long long asked = *reinterpret_cast<unsigned long long*>(ctx + 24);
    if (const unsigned long long enc = g_enc.load(std::memory_order_relaxed); enc && EncIs(asked)) {
        g_encAsked.fetch_add(1, std::memory_order_relaxed);
        if (out[0] != 1) {
            const unsigned raw = *reinterpret_cast<unsigned*>(out + 12);
            g_encNo.fetch_add(1, std::memory_order_relaxed), g_encRaw.store(raw, std::memory_order_relaxed);
            if (raw < 32) g_encSeen.fetch_or(1u << raw, std::memory_order_relaxed);
            if (EncForce()) out[0] = 1, out[8] = 1, *reinterpret_cast<unsigned*>(out + 4) = 0;
        }
        return r;
    }
    const unsigned long long def = g_def.load(std::memory_order_relaxed);
    if (!def || asked != def) return r;
    const unsigned s = *reinterpret_cast<unsigned*>(ctx + 48);
    if (s > 2) return r;
    g_asked[s].fetch_add(1, std::memory_order_relaxed);
    if (!out[0]) g_no[s].fetch_add(1, std::memory_order_relaxed), g_reason[s].store(*reinterpret_cast<unsigned*>(out + 4), std::memory_order_relaxed);
    out[0] = 1, out[8] = 1;
    *reinterpret_cast<unsigned*>(out + 4) = 0;
    return r;
}
static unsigned char __fastcall BlockDetour(unsigned char* ctx, unsigned* why) {
    const unsigned char r = g_blockOrig(ctx, why);
    if (const unsigned long long enc = g_enc.load(std::memory_order_relaxed); r && enc && EncIs(*reinterpret_cast<unsigned long long*>(ctx + 24)) && EncForce()) {
        g_encLifted.fetch_add(1, std::memory_order_relaxed);
        *why = 0;
        return 0;
    }
    const unsigned long long def = g_def.load(std::memory_order_relaxed);
    if (!r || !def || *reinterpret_cast<unsigned long long*>(ctx + 24) != def) return r;
    g_unblocked.fetch_add(1, std::memory_order_relaxed);
    *why = 0;
    return 0;
}
static long long __fastcall CreateDetour(unsigned long long* guid, unsigned long long* out) {
    const unsigned long long lo = guid[0], hi = guid[1];
    const long long r = g_createOrig(guid, out);
    if (const unsigned long long enc = g_enc.load(std::memory_order_relaxed)) {
        const unsigned long long all[4] = {enc, g_encMore[0].load(), g_encMore[1].load(), g_encMore[2].load()};
        for (const unsigned long long one : all)
            if (const auto* d = reinterpret_cast<const unsigned long long*>(one); d && d[0] == lo && d[1] == hi) g_encMade.store(static_cast<unsigned>(r) + 1, std::memory_order_relaxed);
    }
    const unsigned long long def = g_def.load(std::memory_order_relaxed);
    if (def) {
        const auto* d = reinterpret_cast<const unsigned long long*>(def);
        if (d[0] == lo && d[1] == hi && g_created.fetch_add(1) < 5) {
            char b[120];
            std::snprintf(b, sizeof(b), "trainer: mechanic here: the game made the shop (result %u, 5 or more = ok)", static_cast<unsigned>(r));
            shvi::api()->log(b);
        }
    }
    return r;
}
static void GuidDetour(void* ctx) {
    const auto* a = *static_cast<const std::uint64_t* const*>(ctx);
    if (a && static_cast<unsigned>(a[0]) && static_cast<unsigned>(a[0]) == wardhook::worldshopsTid.load()) {
        g_seenLo.store(a[1]), g_seenHi.store(a[2]);
        char b[120];
        std::snprintf(b, sizeof(b), "trainer: mechanic: the shop script belongs to activity %016llX%016llX", static_cast<unsigned long long>(a[2]), static_cast<unsigned long long>(a[1]));
        shvi::api()->log(b);
    }
    g_guidOrig(ctx);
}
template <class F>
static bool Walk(unsigned rva, F fn) {
    unsigned groups = 0;
    unsigned long long at = 0;
    const unsigned long long b = reinterpret_cast<unsigned long long>(g_base);
    if (!b || !vicat::SnapRead(&groups, b + rva, 4) || !vicat::SnapRead(&at, b + rva + 8, 8)) return false;
    if (!groups || groups > 0x10000 || (groups & (groups - 1)) || !at) return false;
    unsigned char g[272];
    for (unsigned i = 0; i < groups; ++i) {
        if (!vicat::SnapRead(g, at + 272ull * i, sizeof(g))) return false;
        for (int k = 0; k < 16; ++k) {
            if (g[k] & 0x80) continue;
            unsigned long long e[2];
            std::memcpy(e, g + 16 + 16 * k, 16);
            if (e[1] && fn(e[0], e[1])) return true;
        }
    }
    return true;
}
struct Def { unsigned long long guid[2]; unsigned w16, w20, w24, kind; unsigned char type, pad[3]; unsigned flags, w40, w44; float pos[4]; };
static_assert(sizeof(Def) == 64, "def head");
static void Say(const char* what, unsigned long long at, const Def& d, float dist) {
    char b[260];
    std::snprintf(b, sizeof(b), "trainer: mechanic here: %s %016llX%016llX kind %08X type %u flags %X words %08X %08X %08X at %.1f %.1f %.1f (%.0f m from the bay)", what,
                  d.guid[1], d.guid[0], d.kind, d.type, d.flags, d.w16, d.w20, d.w24, d.pos[0], d.pos[1], d.pos[2], dist);
    shvi::api()->log(b);
    (void)at;
}
static int Arm(unsigned key, const float* bay, char* said, unsigned n) {
    if (!g_evalOrig) { std::snprintf(said, n, "shop test hook not on"); return 0; }
    const auto dist = [&](const Def& d) { return std::sqrt((d.pos[0] - bay[0]) * (d.pos[0] - bay[0]) + (d.pos[1] - bay[1]) * (d.pos[1] - bay[1])); };
    unsigned long long pick = 0;
    Def pd{};
    const unsigned long long lo = g_seenLo.load(), hi = g_seenHi.load();
    int total = 0, nearBy = 0;
    const bool ok = Walk(0x0A922C08u, [&](unsigned long long, unsigned long long at) {
        Def d;
        ++total;
        if (!vicat::SnapRead(&d, at, sizeof(d))) return false;
        const float m = dist(d);
        if (!(m < 40.0f)) return false;
        if (nearBy++ < 24) Say("near the bay:", at, d, m);
        if ((lo || hi) && d.guid[0] == lo && d.guid[1] == hi) pick = at, pd = d;
        return false;
    });
    if (!pick)
        Walk(0x0A922C18u, [&](unsigned long long k, unsigned long long at) {
            if (static_cast<unsigned>(k) != key) return false;
            Def d;
            if (vicat::SnapRead(&d, at, sizeof(d))) {
                Say("this mechanic's own entry:", at, d, dist(d));
                if (dist(d) < 60.0f) pick = at, pd = d;
            }
            return true;
        });
    char b[160];
    std::snprintf(b, sizeof(b), "trainer: mechanic here: %d map entries read%s, %d near the bay", total, ok ? "" : " (table not readable)", nearBy);
    shvi::api()->log(b);
    if (!pick) { std::snprintf(said, n, "the mechanic's entry was not found in the game's shop table"); return 0; }
    for (int i = 0; i < 3; ++i) g_asked[i].store(0), g_no[i].store(0), g_reason[i].store(0);
    g_unblocked.store(0), g_created.store(0);
    g_def.store(pick);
    std::snprintf(said, n, "keeping shop %016llX%016llX open from anywhere (type %u)", pd.guid[1], pd.guid[0], pd.type);
    return 1;
}
static int ArmGuid(unsigned long long hi, unsigned long long lo, float* pos, char* said, unsigned n) {
    if (!g_evalOrig) { std::snprintf(said, n, "shop test hook not on"); return 0; }
    unsigned long long pick = 0;
    Def pd{};
    Walk(0x0A922C08u, [&](unsigned long long, unsigned long long at) {
        Def d;
        if (!vicat::SnapRead(&d, at, sizeof(d)) || d.guid[0] != lo || d.guid[1] != hi) return false;
        pick = at, pd = d;
        return true;
    });
    if (!pick) { std::snprintf(said, n, "shop %016llX%016llX is not in the game's table", hi, lo); return 0; }
    for (int i = 0; i < 3; ++i) g_asked[i].store(0), g_no[i].store(0), g_reason[i].store(0);
    g_unblocked.store(0), g_created.store(0);
    std::memcpy(pos, pd.pos, 12);
    g_def.store(pick);
    std::snprintf(said, n, "keeping shop %016llX%016llX open from anywhere (type %u, at %.1f %.1f %.1f)", hi, lo, pd.type, pos[0], pos[1], pos[2]);
    return 1;
}
static void Disarm(const char* why) {
    if (!g_def.exchange(0)) return;
    char b[300];
    std::snprintf(b, sizeof(b), "trainer: mechanic here: shop tests back to the game (%s). Asked spawn/stay/active %u/%u/%u, the game said no %u/%u/%u (reasons %u/%u/%u), other blocks lifted %u, made %d", why,
                  g_asked[0].load(), g_asked[1].load(), g_asked[2].load(), g_no[0].load(), g_no[1].load(), g_no[2].load(), g_reason[0].load(), g_reason[1].load(), g_reason[2].load(),
                  g_unblocked.load(), g_created.load());
    shvi::api()->log(b);
}
static void EncOff() {
    g_enc.store(0), g_encForce.store(false), wardhook::encScript.store(0), wardhook::encScript2.store(0);
    for (auto& x : g_encMore) x.store(0);
}
static int EncArm(unsigned script, const float* at, const unsigned* others, int nOthers, bool force, char* said, unsigned n) {
    g_enc.store(0);
    for (auto& x : g_encMore) x.store(0);
    wardhook::encScript2.store(0);
    if (!g_evalOrig) { std::snprintf(said, n, "the start check is not hooked"); return 0; }
    unsigned long long own = 0, close = 0;
    float ownD = 120.0f, closeD = 20.0f;
    Def od{}, cd{};
    unsigned cond = 0;
    Walk(0x0A922C18u, [&](unsigned long long, unsigned long long p) {
        Def d;
        if (!vicat::SnapRead(&d, p, sizeof(d)) || d.kind == 0xDBE4BF79u) return false;
        const float x = d.pos[0] - at[0], y = d.pos[1] - at[1], z = d.pos[2] - at[2];
        const float m = std::sqrt(x * x + y * y) + std::fabs(z) * 0.5f;
        if (!(m < 120.0f)) return false;
        unsigned c = 0;
        if (!vicat::SnapRead(&c, p + 100, 4)) return false;
        if (script && c == script) { if (m < ownD) ownD = m, own = p, od = d; return false; }
        for (int i = 0; i < nOthers; ++i) if (c == others[i]) return false;
        if (m < closeD) closeD = m, close = p, cd = d, cond = c;
        return false;
    });
    const unsigned long long pick = own ? own : close;
    if (!pick) { std::snprintf(said, n, "no entry for it in the game's map table"); return 0; }
    const Def& d = own ? od : cd;
    g_encAsked.store(0), g_encNo.store(0), g_encRaw.store(0), g_encSeen.store(0), g_encMade.store(0), g_encLifted.store(0);
    wardhook::encScript.store(script), wardhook::encStarts.store(0), wardhook::encQuit.store(0), wardhook::encStartedAt.store(0);
    g_encForce.store(force && script != 0);
    g_enc.store(pick);
    std::snprintf(said, n, "entry %08X found by %s, %.0f m from the place, kind %08X type %u flags %X condition %08X, %s", d.w20, own ? "its script" : "its place",
                  own ? ownD : closeD, d.kind, d.type, d.flags, own ? script : cond, force ? "start check answered with yes" : "only listening");
    return 1;
}
static int MissionArm(unsigned id, unsigned script, unsigned lead, const float* at, char* said, unsigned n) {
    EncOff();
    if (!g_evalOrig) { std::snprintf(said, n, "the start check is not hooked"); return 0; }
    unsigned long long got[4] = {};
    int c = 0, len = 0;
    said[0] = 0;
    for (int part = 0; part < 2 && !c; ++part)
        Walk(0x0A922C08u, [&](unsigned long long, unsigned long long p) {
            Def d;
            if (!vicat::SnapRead(&d, p, sizeof(d)) || (part ? d.w24 : d.w16) != id) return false;
            const float x = d.pos[0] - at[0], y = d.pos[1] - at[1];
            if (!(x * x + y * y < 120.0f * 120.0f) || c >= 4) return false;
            got[c++] = p;
            if (len < static_cast<int>(n) - 70) len += std::snprintf(said + len, n - len, "[%016llX%016llX type %u flags %X] ", d.guid[1], d.guid[0], d.type, d.flags);
            return false;
        });
    if (!c) { std::snprintf(said, n, "no entry for it in the game's map table"); return 0; }
    g_encAsked.store(0), g_encNo.store(0), g_encRaw.store(0), g_encSeen.store(0), g_encMade.store(0), g_encLifted.store(0);
    wardhook::encScript.store(script), wardhook::encScript2.store(lead), wardhook::encStarts.store(0), wardhook::encQuit.store(0), wardhook::encStartedAt.store(0);
    for (int i = 1; i < 4; ++i) g_encMore[i - 1].store(got[i]);
    g_encForce.store(true);
    g_enc.store(got[0]);
    return c;
}
static bool MissionPlace(unsigned id, float* out) {
    bool own = false, any = false;
    Walk(0x0A922C18u, [&](unsigned long long, unsigned long long p) {
        Def d;
        if (!vicat::SnapRead(&d, p, sizeof(d)) || (d.w16 != id && d.w24 != id)) return false;
        if (std::fabs(d.pos[0]) + std::fabs(d.pos[1]) < 5.0f) return false;
        if (d.w16 != id && any) return false;
        out[0] = d.pos[0], out[1] = d.pos[1], out[2] = d.pos[2], any = true, own = d.w16 == id;
        return own;
    });
    return any;
}
static void EncState(unsigned* o) { o[0] = g_encAsked.load(), o[1] = g_encNo.load(), o[2] = g_encRaw.load(), o[3] = g_encSeen.load(), o[4] = g_encMade.load(), o[5] = g_encLifted.load(); }
using PitchFn = void(__fastcall*)(unsigned char* orbit, float* pitch, unsigned char fresh);
static PitchFn g_pitchOrig = nullptr;
static constexpr float kPitchWide = 1.45f;
static thread_local unsigned char* t_pitchOf = nullptr;
static thread_local float t_pitchLo = 0, t_pitchHi = 0;
static void __fastcall PitchDetour(unsigned char* orbit, float* pitch, unsigned char fresh) {
    float* lim = reinterpret_cast<float*>(orbit + 0x1C20);
    if (wardhook::camFree.load(std::memory_order_relaxed)) {
        if (lim[0] != -kPitchWide || lim[1] != kPitchWide) t_pitchOf = orbit, t_pitchLo = lim[0], t_pitchHi = lim[1], lim[0] = -kPitchWide, lim[1] = kPitchWide;
        wardhook::camFreeSeen.store(true, std::memory_order_relaxed);
        if (*pitch < -kPitchWide) *pitch = -kPitchWide;
        else if (*pitch > kPitchWide) *pitch = kPitchWide;
        return;
    }
    if (t_pitchOf == orbit) {
        if (lim[0] == -kPitchWide && lim[1] == kPitchWide) lim[0] = t_pitchLo, lim[1] = t_pitchHi;
        t_pitchOf = nullptr;
    }
    g_pitchOrig(orbit, pitch, fresh);
}
using SwimFn = unsigned char(__fastcall*)(unsigned char* comp, unsigned char* out, unsigned long long swims, unsigned long long c, unsigned long long d, unsigned long long e);
static SwimFn g_swimOrig = nullptr;
static unsigned char __fastcall SwimDetour(unsigned char* comp, unsigned char* out, unsigned long long swims, unsigned long long c, unsigned long long d, unsigned long long e) {
    const unsigned long long me = wardhook::flyPed.load(std::memory_order_relaxed);
    if (me && (*reinterpret_cast<unsigned long long*>(comp + 8) & ~0xFull) == me) { wardhook::flyDry.fetch_add(1, std::memory_order_relaxed); return 0; }
    return g_swimOrig(comp, out, swims, c, d, e);
}
static void Install(unsigned char* base) {
    static constexpr unsigned char kSwim[19] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x81, 0xec, 0xa8, 0x00, 0x00, 0x00};
    static constexpr unsigned char kPitch[26] = {0x56, 0x48, 0x83, 0xec, 0x30, 0x45, 0x84, 0xc0, 0x75, 0x37, 0xc5, 0xf8, 0x28, 0x81, 0x20, 0x1c, 0x00, 0x00, 0xc5, 0xf8, 0x29, 0x44, 0x24, 0x20, 0xc5, 0xfa};
    static constexpr unsigned char kEval[11] = {0x56, 0x57, 0x53, 0x48, 0x83, 0xec, 0x60, 0x8b, 0x42, 0x30, 0x66};
    static constexpr unsigned char kMake[19] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x81, 0xec, 0xc8, 0x00, 0x00, 0x00};
    static constexpr unsigned char kGuid[10] = {0x56, 0x57, 0x48, 0x83, 0xec, 0x38, 0x83, 0x79, 0x10, 0x00};
    static constexpr unsigned char kBlock[9] = {0x56, 0x48, 0x83, 0xec, 0x20, 0x48, 0x89, 0xd6, 0xe8};
    g_base = base;
    const auto put = [&](unsigned rva, const unsigned char* head, std::size_t n, void* fn, void** orig) {
        unsigned char* p = base + rva;
        return std::memcmp(p, head, n) == 0 && MH_CreateHook(p, fn, orig) == MH_OK && MH_EnableHook(p) == MH_OK;
    };
    const bool e = put(0x05258AF0u, kEval, sizeof(kEval), reinterpret_cast<void*>(&EvalDetour), reinterpret_cast<void**>(&g_evalOrig));
    const bool k = put(0x01A358E0u, kBlock, sizeof(kBlock), reinterpret_cast<void*>(&BlockDetour), reinterpret_cast<void**>(&g_blockOrig));
    const bool c = put(0x01B9BA00u, kMake, sizeof(kMake), reinterpret_cast<void*>(&CreateDetour), reinterpret_cast<void**>(&g_createOrig));
    const bool g = put(0x03E912E0u, kGuid, sizeof(kGuid), reinterpret_cast<void*>(&GuidDetour), reinterpret_cast<void**>(&g_guidOrig));
    if (!e) g_evalOrig = nullptr;
    const bool cam = put(0x008F3A30u, kPitch, sizeof(kPitch), reinterpret_cast<void*>(&PitchDetour), reinterpret_cast<void**>(&g_pitchOrig));
    wardhook::camFreeOk = cam;
    if (!put(0x0547E020u, kSwim, sizeof(kSwim), reinterpret_cast<void*>(&SwimDetour), reinterpret_cast<void**>(&g_swimOrig))) shvi::api()->log("trainer: fly under water hook: FAILED (bytes differ)");
    shvi::api()->log(cam ? "trainer: fly camera hook: on" : "trainer: fly camera hook: FAILED (bytes differ)");
    char b[120];
    std::snprintf(b, sizeof(b), "trainer: mechanic here hooks: shop tests %s, blocks %s, made %s, script owner %s", e ? "ok" : "FAILED", k ? "ok" : "FAILED", c ? "ok" : "FAILED", g ? "ok" : "FAILED");
    shvi::api()->log(b);
    wardhook::encArm = &EncArm, wardhook::encState = &EncState, wardhook::encOff = &EncOff;
    wardhook::missionPlace = &MissionPlace, wardhook::missionArm = &MissionArm;
    wardhook::mechArm = &Arm, wardhook::mechDisarm = &Disarm, wardhook::shopArm = &ArmGuid;
}
}
