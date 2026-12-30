namespace shootany {

static std::atomic<bool> g_on{false};
static unsigned char* g_b = nullptr;
static int g_hooks = -1;
static std::string g_failSA;

constexpr size_t kTypeOff = 0x30, kIdOff = 0x9c;
constexpr unsigned char kPed = 3, kVeh = 2;
constexpr unsigned kClearableProofs = 0x0f3f;

template <class T> static T Rd(uintptr_t a) { return *reinterpret_cast<T*>(a); }
template <class T> static void Wr(uintptr_t a, T v) { *reinterpret_cast<T*>(a) = v; }
template <class F> static F Fn(size_t rva) { return reinterpret_cast<F>(g_b + rva); }

static uintptr_t PlayerPed() { return Rd<uintptr_t>(reinterpret_cast<uintptr_t>(g_b) + 0x0AB56E38); }
static bool IsPlayerId(unsigned id) { const uintptr_t p = PlayerPed(); return p && Rd<unsigned>(p + kIdOff) == id; }
static bool IsDead(unsigned id) { return Fn<unsigned char (*)(unsigned)>(0x04E23920)(id) != 0; }
static bool IsPed(uintptr_t e) { return e && Rd<unsigned char>(e + kTypeOff) == kPed; }
static bool Essential(uintptr_t player, uintptr_t t) {
    if (!t) return true;
    if (!player) player = PlayerPed();
    if (!player || t == player) return true;
    return IsPlayerId(Rd<unsigned>(t + kIdOff));
}
static bool Target(uintptr_t player, uintptr_t t) {
    return IsPed(t) && !Essential(player, t) && !IsDead(Rd<unsigned>(t + kIdOff));
}

static bool Shot(uintptr_t player, uintptr_t t) { return IsPed(t) && !Essential(player, t); }

static void ClearProofs(unsigned id) {
    if (IsPlayerId(id)) return;
    if (uintptr_t d = Fn<uintptr_t (*)(unsigned)>(0x003DDB40)(id)) {
        unsigned f10 = Rd<unsigned>(d + 0x10), f14 = Rd<unsigned>(d + 0x14), f18 = Rd<unsigned>(d + 0x18);
        if (f10 & kClearableProofs) Wr<unsigned>(d + 0x10, f10 & ~kClearableProofs);
        if (f14 & kClearableProofs) Wr<unsigned>(d + 0x14, f14 & ~kClearableProofs);
        if (f18 == 1 || f18 == 2) Wr<unsigned>(d + 0x18, 0);
    }
    if (uintptr_t pf = Fn<uintptr_t (*)(unsigned)>(0x04EF6280)(id)) {
        const unsigned char b4a = Rd<unsigned char>(pf + 0x4a), bd6 = Rd<unsigned char>(pf + 0xd6), b6a = Rd<unsigned char>(pf + 0x6a), bf6 = Rd<unsigned char>(pf + 0xf6);
        if (b4a & 2) Wr<unsigned char>(pf + 0x4a, b4a & ~2);
        if (bd6 & 2) Wr<unsigned char>(pf + 0xd6, bd6 & ~2);
        if (b6a & 4) Wr<unsigned char>(pf + 0x6a, b6a & ~4);
        if (bf6 & 4) Wr<unsigned char>(pf + 0xf6, bf6 & ~4);
    }
}

using CompInvFn = void (*)(uintptr_t, uintptr_t, unsigned char);
static CompInvFn o_compInv = nullptr;
static std::unordered_set<unsigned> g_unlocked;
static std::mutex g_unlockedMx;

static void ClearInvincible(uintptr_t ent) {
    const unsigned id = Rd<unsigned>(ent + kIdOff);
    if (IsPlayerId(id)) return;
    const unsigned f10 = [&] { uintptr_t d = Fn<uintptr_t (*)(unsigned)>(0x003DDB40)(id); return d ? Rd<unsigned>(d + 0x10) : 0u; }();
    ClearProofs(id);
    uintptr_t hc = Fn<uintptr_t (*)(unsigned)>(0x05049640)(id);
    if (!hc) return;
    const unsigned char f17 = Rd<unsigned char>(hc + 0x17);
    if (f17 & 2) Wr<unsigned char>(hc + 0x17, f17 & ~2);
    uintptr_t hd = Rd<uintptr_t>(hc + 0x20);
    if (!hd) return;
    const bool wasInv = Rd<unsigned char>(hd + 0x89) || Rd<unsigned char>(hd + 0x88);
    if (wasInv) Wr<unsigned char>(hd + 0x89, 0);
    bool first = false;
    {
        std::lock_guard<std::mutex> lk(g_unlockedMx);
        if (g_unlocked.size() >= 4096) g_unlocked.clear();
        first = g_unlocked.insert(id).second;
    }
    const bool owner = Rd<uintptr_t>(hd + 0xd20) != 0;
    bool deathLock = false;
    if (owner) {
        deathLock = (Rd<unsigned>(hc + 0x14) & 0x02000000) || !Rd<unsigned char>(hd + 0x124) || Rd<int>(hd + 0xb4) < 6;
        if (deathLock || (f10 & 0x702) || first) {
            (o_compInv ? o_compInv : Fn<CompInvFn>(0x04BBC750))(hd, hc, 0);
            if (!Rd<unsigned char>(hd + 0x124)) Wr<unsigned char>(hd + 0x124, 1);
            Fn<void (*)(uintptr_t, unsigned, unsigned char)>(0x01267370)(ent, 0x1cf, 0);
        }
    }
    if ((wasInv || deathLock || first) && owner) Fn<void (*)(uintptr_t)>(0x0597FFA0)(hd);
}

static void ClearBody(uintptr_t ent) {
    if (!Shot(0, ent)) return;
    const unsigned id = Rd<unsigned>(ent + kIdOff);
    if (!IsDead(id)) return;
    ClearProofs(id);
    const uintptr_t hc = Fn<uintptr_t (*)(unsigned)>(0x05049640)(id);
    if (!hc) return;
    if (const unsigned char f17 = Rd<unsigned char>(hc + 0x17); f17 & 2) Wr<unsigned char>(hc + 0x17, f17 & ~2);
    if (const uintptr_t hd = Rd<uintptr_t>(hc + 0x20); hd && Rd<unsigned char>(hd + 0x89)) Wr<unsigned char>(hd + 0x89, 0);
}

static unsigned char (*o_cannotFire)(uintptr_t, uintptr_t, unsigned char) = nullptr;
static unsigned char D_cannotFire(uintptr_t pl, uintptr_t t, unsigned char tr) {
    const unsigned char r = o_cannotFire(pl, t, tr);
    if (!g_on || !r || !t || Essential(pl, t)) return r;
    return 0;
}
static unsigned char (*o_immune)(uintptr_t, uintptr_t) = nullptr;
static unsigned char D_immune(uintptr_t e, uintptr_t ev) {
    if (g_on && Target(0, e)) { ClearInvincible(e); return 0; }
    if (g_on) ClearBody(e);
    return o_immune(e, ev);
}
static void (*o_setInv)(uintptr_t, unsigned char) = nullptr;
static void D_setInv(uintptr_t e, unsigned char inv) {
    if (g_on && inv && IsPed(e) && !Essential(0, e)) return;
    o_setInv(e, inv);
}
static void (*o_reserve)(uintptr_t, unsigned, unsigned char) = nullptr;
static void D_reserve(uintptr_t e, unsigned id, unsigned char lock) {
    if (g_on && lock && IsPed(e) && !Essential(0, e)) return;
    o_reserve(e, id, lock);
}
static unsigned char (*o_canDmg)(uintptr_t) = nullptr;
static unsigned char D_canDmg(uintptr_t e) {
    if (g_on) ClearBody(e);
    const unsigned char r = o_canDmg(e);
    if (!g_on || r || !Target(0, e)) return r;
    ClearInvincible(e);
    return 1;
}
static unsigned char (*o_fireAt)(uintptr_t, uintptr_t, uintptr_t) = nullptr;
static unsigned char D_fireAt(uintptr_t a, uintptr_t wi, uintptr_t t) {
    const unsigned char r = o_fireAt(a, wi, t);
    if (!g_on || !a || !t || !IsPlayerId(Rd<unsigned>(a + kIdOff))) return r;
    const unsigned char ty = Rd<unsigned char>(t + kTypeOff);
    if (ty != kPed) return (!r && ty != kVeh) ? 1 : r;
    if (Essential(a, t)) return r;
    if (!IsDead(Rd<unsigned>(t + kIdOff))) ClearInvincible(t); else ClearBody(t);
    return 1;
}
static unsigned char (*o_ignHit)(uintptr_t, uintptr_t, unsigned, unsigned char*) = nullptr;
static unsigned char D_ignHit(uintptr_t t, uintptr_t a, unsigned ht, unsigned char* skip) {
    const unsigned char r = o_ignHit(t, a, ht, skip);
    if (!g_on || !t || !a || !IsPlayerId(Rd<unsigned>(a + kIdOff)) || !IsPed(t)) return r;
    const unsigned char sv = skip ? *skip : 0;
    if ((r || sv) && !Essential(a, t)) { if (skip) *skip = 0; return 0; }
    return r;
}
static void (*o_hdInv)(uintptr_t, unsigned char) = nullptr;
static void D_hdInv(uintptr_t hd, unsigned char inv) {
    if (g_on && inv && hd) {
        uintptr_t ow = Rd<uintptr_t>(hd + 0xd20);
        if (IsPed(ow) && !Essential(0, ow)) {
            o_hdInv(hd, 0);
            if (Rd<unsigned char>(hd + 0x88)) Fn<void (*)(uintptr_t)>(0x0597FFA0)(hd);
            return;
        }
    }
    o_hdInv(hd, inv);
}
static void D_compInv(uintptr_t hd, uintptr_t hc, unsigned char inv) {
    if (g_on && inv && hd && hc) {
        uintptr_t ow = Rd<uintptr_t>(hd + 0xd20);
        if (IsPed(ow) && !Essential(0, ow)) {
            o_compInv(hd, hc, 0);
            if (!Rd<unsigned char>(hd + 0x124)) Wr<unsigned char>(hd + 0x124, 1);
            return;
        }
    }
    o_compInv(hd, hc, inv);
}
static unsigned char (*o_lockFriend)(uintptr_t) = nullptr;
static unsigned char D_lockFriend(uintptr_t t) {
    const unsigned char r = o_lockFriend(t);
    if (!g_on || r || !Target(PlayerPed(), t)) return r;
    return 1;
}
static uintptr_t Targeting() {
    uintptr_t p = PlayerPed();
    if (!p) return 0;
    uintptr_t pi = Fn<uintptr_t (*)(unsigned)>(0x04DA6540)(Rd<unsigned>(p + kIdOff));
    return pi ? Rd<uintptr_t>(pi + 0x10b0) : 0;
}
static unsigned char (*o_gunGate)(uintptr_t, uintptr_t) = nullptr;
static unsigned char D_gunGate(uintptr_t task, uintptr_t ped) {
    const unsigned char r = o_gunGate(task, ped);
    if (!g_on || !r || !ped || !IsPlayerId(Rd<unsigned>(ped + kIdOff))) return r;
    uintptr_t tg = Targeting();
    if (!tg || Rd<unsigned char>(tg + 0x15f0)) return r;
    uintptr_t t = Rd<uintptr_t>(tg + 0xf80);
    if (!t) t = Rd<uintptr_t>(tg + 0x4e0);
    return Shot(ped, t) ? 0 : r;
}
static unsigned char (*o_fireGate)(uintptr_t) = nullptr;
static unsigned char D_fireGate(uintptr_t ped) {
    const unsigned char r = o_fireGate(ped);
    if (!g_on || r || !ped) return r;
    const unsigned id = Rd<unsigned>(ped + kIdOff);
    if (!IsPlayerId(id)) return r;
    uintptr_t tg = Targeting();
    if (!tg) return r;
    uintptr_t t = Rd<uintptr_t>(tg + 0x4e0);
    if (!Shot(ped, t)) return r;
    alignas(16) unsigned char pos[16];
    std::memcpy(pos, reinterpret_cast<void*>(ped + 0x70), 16);
    if (Fn<unsigned char (*)(const void*, unsigned, unsigned)>(0x04F68BD0)(pos, id, 5) == 0 && Fn<unsigned char (*)(uintptr_t)>(0x00D1B500)(ped) == 0) return 1;
    return r;
}
static unsigned char (*o_collide)(uintptr_t) = nullptr;
static unsigned char D_collide(uintptr_t e) {
    if (g_on) ClearBody(e);
    const unsigned char r = o_collide(e);
    if (!g_on || r || !Target(0, e)) return r;
    ClearProofs(Rd<unsigned>(e + kIdOff));
    return 1;
}
static unsigned char (*o_bulDmg)(uintptr_t, uintptr_t, unsigned char) = nullptr;
static unsigned char D_bulDmg(uintptr_t bul, uintptr_t hit, unsigned char chk) {
    if (g_on && hit) ClearBody(Fn<uintptr_t (*)(unsigned)>(0x0041E240)(Rd<unsigned>(hit + 0x10)));
    const unsigned char r = o_bulDmg(bul, hit, chk);
    if (!g_on || !bul || !hit) return r;
    auto resolve = Fn<uintptr_t (*)(unsigned)>(0x0041E240);
    uintptr_t t = resolve(Rd<unsigned>(hit + 0x10));
    if (!IsPed(t)) return r;
    uintptr_t sh = resolve(Rd<unsigned>(bul + 0x2c));
    if (!sh || !IsPlayerId(Rd<unsigned>(sh + kIdOff))) return r;
    if (!Target(sh, t)) return r;
    ClearProofs(Rd<unsigned>(t + kIdOff));
    return (!r && Rd<float>(bul + 0x210) > 0.0f) ? 1 : r;
}

static unsigned char (*o_friend)(uintptr_t, uintptr_t, unsigned char, unsigned char, unsigned char, unsigned char) = nullptr;
static unsigned char D_friend(uintptr_t sh, uintptr_t t, unsigned char a, unsigned char b, unsigned char c, unsigned char d) {
    if (g_on && sh && t && IsPlayerId(Rd<unsigned>(sh + kIdOff)) && Shot(sh, t)) return 0;
    return o_friend(sh, t, a, b, c, d);
}
static unsigned char (*o_lead)(uintptr_t) = nullptr;
static unsigned char D_lead(uintptr_t t) {
    const unsigned char r = o_lead(t);
    if (!g_on || !r || Essential(0, t)) return r;
    const size_t from = reinterpret_cast<uintptr_t>(_ReturnAddress()) - reinterpret_cast<uintptr_t>(g_b);
    if ((from >= 0x027FC790 && from < 0x02803000) || (from >= 0x028678A0 && from < 0x02868000)) return 0;
    return r;
}

static bool PlainHook(unsigned char* p, unsigned n, void* det, void** orig) {
#ifdef _MSC_VER
    static unsigned char* page = nullptr;
    static unsigned used = 0;
    if (n < 5 || n > 16) return false;
    if (!page) {
        unsigned long long sz = 0;
        unsigned char* b = vicat::TitleBase(&sz);
        for (unsigned long long off = (sz + 0xFFFF) & ~0xFFFFull; b && off < 0x60000000ull && !page; off += 0x10000)
            page = static_cast<unsigned char*>(VirtualAlloc(b + off, 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
        if (!page) return false;
    }
    if (used + 64 > 0x1000) return false;
    unsigned char* c = page + used;
    used += 64;
    const auto jump = [](unsigned char* at, const void* to) {
        const unsigned char j[6] = {0xFF, 0x25, 0, 0, 0, 0};
        std::memcpy(at, j, 6), std::memcpy(at + 6, &to, 8);
    };
    std::memcpy(c, p, n);
    jump(c + n, p + n);
    jump(c + 32, det);
    FlushInstructionCache(GetCurrentProcess(), c, 64);
    *orig = c;
    DWORD old = 0;
    if ((reinterpret_cast<uintptr_t>(p) & 7) > 3 || !VirtualProtect(p, 8, PAGE_EXECUTE_READWRITE, &old)) return false;
    unsigned long long now = 0;
    std::memcpy(&now, p, 8);
    const int rel = static_cast<int>(c + 32 - (p + 5));
    unsigned char w[8];
    std::memcpy(w, &now, 8);
    w[0] = 0xE9, std::memcpy(w + 1, &rel, 4);
    unsigned long long put = 0;
    std::memcpy(&put, w, 8);
    InterlockedExchange64(reinterpret_cast<volatile long long*>(p), static_cast<long long>(put));
    VirtualProtect(p, 8, old, &old);
    FlushInstructionCache(GetCurrentProcess(), p, 8);
    return true;
#else
    (void)p, (void)n, (void)det, (void)orig;
    return false;
#endif
}

struct HookDef { size_t rva; unsigned char n; unsigned char head[19]; void* det; void** orig; };

static int Place() {
    unsigned long long sz = 0;
    g_b = vicat::TitleBase(&sz);
    if (!g_b) return 0;
    const HookDef defs[] = {
        {0x027FE400, 10, {0x41,0x56,0x56,0x57,0x55,0x53,0x48,0x83,0xec,0x30}, (void*)&D_cannotFire, (void**)&o_cannotFire},
        {0x04626D50, 14, {0x41,0x57,0x41,0x56,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x83,0xec,0x40}, (void*)&D_immune, (void**)&o_immune},
        {0x02B83AC0, 6, {0x56,0x53,0x48,0x83,0xec,0x48}, (void*)&D_setInv, (void**)&o_setInv},
        {0x04BE0ED0, 7, {0x56,0x57,0x53,0x48,0x83,0xec,0x50}, (void*)&D_reserve, (void**)&o_reserve},
        {0x0195AC80, 9, {0x56,0x57,0x48,0x83,0xec,0x38,0x48,0x89,0xce}, (void*)&D_canDmg, (void**)&o_canDmg},
        {0x00D1C240, 19, {0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x81,0xec,0x98,0,0,0}, (void*)&D_fireAt, (void**)&o_fireAt},
        {0x01F86400, 16, {0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x83,0xec,0x38}, (void*)&D_ignHit, (void**)&o_ignHit},
        {0x0151A710, 6, {0x38,0x91,0x89,0,0,0}, (void*)&D_hdInv, (void**)&o_hdInv},
        {0x04BBC750, 7, {0x56,0x57,0x53,0x48,0x83,0xec,0x20}, (void*)&D_compInv, (void**)&o_compInv},
        {0x02813110, 6, {0x56,0x57,0x48,0x83,0xec,0x38}, (void*)&D_lockFriend, (void**)&o_lockFriend},
        {0x036F9A80, 9, {0x41,0x56,0x56,0x57,0x53,0x48,0x83,0xec,0x38}, (void*)&D_gunGate, (void**)&o_gunGate},
        {0x00D1B470, 10, {0x56,0x48,0x83,0xec,0x40,0xc5,0xf8,0x28,0x41,0x70}, (void*)&D_fireGate, (void**)&o_fireGate},
        {0x01BA2310, 8, {0x56,0x48,0x83,0xec,0x20,0x40,0xb6,0x01}, (void*)&D_collide, (void**)&o_collide},
        {0x05893C80, 12, {0x41,0x57,0x41,0x56,0x56,0x57,0x55,0x53,0x48,0x83,0xec,0x28}, (void*)&D_bulDmg, (void**)&o_bulDmg},
        {0x00E8D610, 8, {0x56,0x48,0x83,0xec,0x20,0x48,0x85,0xc9}, (void*)&D_lead, (void**)&o_lead},
        {0x04FE0120, 16, {0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x83,0xec,0x38}, (void*)&D_friend, (void**)&o_friend},
    };
    int got = 0;
    char b[40];
    for (const HookDef& h : defs) {
        unsigned char* p = g_b + h.rva;
        if (std::memcmp(p, h.head, h.n) != 0) { std::snprintf(b, sizeof(b), " %X(bytes %02X)", static_cast<unsigned>(h.rva), p[0]), g_failSA += b; continue; }
        const int c = MH_CreateHook(p, h.det, h.orig);
        if (c == MH_OK && vyhook::On(p) == MH_OK) { ++got; continue; }
        if (h.rva == 0x00D1B470 && c == MH_ERROR_UNSUPPORTED_FUNCTION && PlainHook(p, 5, h.det, h.orig)) { ++got; continue; }
        std::snprintf(b, sizeof(b), " %X(hook %d)", static_cast<unsigned>(h.rva), c), g_failSA += b;
    }
    return got;
}

static const char* NoCombatTag(bool on) {
    static const unsigned char kOld[7] = {0x48, 0x8b, 0x05, 0xb1, 0xff, 0x86, 0x09};
    static const unsigned char kNew[7] = {0x31, 0xc0, 0xc3, 0xcc, 0xcc, 0xcc, 0xcc};
    unsigned long long sz = 0;
    unsigned char* b = vicat::TitleBase(&sz);
    if (!b) return "no game image";
    unsigned char* p = b + 0x0012AC20;
    const unsigned char* want = on ? kOld : kNew;
    const unsigned char* put = on ? kNew : kOld;
    if (std::memcmp(p, put, 7) == 0) return on ? "no-combat check already off" : "no-combat check already back";
    if (std::memcmp(p, want, 7) != 0) return "no-combat check bytes differ: left alone";
    DWORD old = 0;
    if (!VirtualProtect(p, 7, PAGE_EXECUTE_READWRITE, &old)) return "could not write the no-combat check";
    std::memcpy(p, put, 7);
    VirtualProtect(p, 7, old, &old);
    FlushInstructionCache(GetCurrentProcess(), p, 7);
    return on ? "no-combat check: off (weapons work in calm zones)" : "no-combat check: back to the game's";
}

namespace fc {
static std::atomic<bool> on{false};
static std::atomic<bool> aim{false};
static int placed = -1;
static std::string failed;
static bool IsMe(uintptr_t ped) { return ped && IsPlayerId(Rd<unsigned>(ped + kIdOff)); }
static bool Protected(uintptr_t player, uintptr_t t) {
    if (!IsPed(t)) return false;
    if (Essential(player, t)) return true;
    return !g_on && Fn<unsigned char (*)(uintptr_t)>(0x00E8D610)(t) != 0;
}
static bool AimsAtProtected(uintptr_t player, uintptr_t tg) {
    if (!tg) return false;
    for (size_t off : {0xf70u, 0xf80u, 0x4e0u}) if (Protected(player, Rd<uintptr_t>(tg + off))) return true;
    return false;
}
constexpr unsigned kLock[3] = {
    (1u << 0x05) | (1u << 0x07) | (1u << 0x09) | (1u << 0x0c) | (1u << 0x0f) | (1u << 0x10) | (1u << 0x11) | (1u << 0x12) |
        (1u << 0x13) | (1u << 0x14) | (1u << 0x15) | (1u << 0x16) | (1u << 0x17) | (1u << 0x18) | (1u << 0x1b),
    (1u << (0x2f - 32)) | (1u << (0x37 - 32)) | (1u << (0x38 - 32)) | (1u << (0x39 - 32)) | (1u << (0x3a - 32)) |
        (1u << (0x3b - 32)) | (1u << (0x3e - 32)) | (1u << (0x3f - 32)),
    (1u << (0x40 - 64)) | (1u << (0x41 - 64)) | (1u << (0x49 - 64)) | (1u << (0x4a - 64)) | (1u << (0x51 - 64)) | (1u << (0x53 - 64)),
};
constexpr unsigned kCalm[3] = {
    (1u << 0x05) | (1u << 0x07) | (1u << 0x09) | (1u << 0x0f) | (1u << 0x10) | (1u << 0x11) | (1u << 0x12) | (1u << 0x13) |
        (1u << 0x16) | (1u << 0x17) | (1u << 0x18) | (1u << 0x1b),
    (1u << (0x2f - 32)) | (1u << (0x38 - 32)) | (1u << (0x39 - 32)) | (1u << (0x3a - 32)) | (1u << (0x3b - 32)) | (1u << (0x3e - 32)),
    (1u << (0x49 - 64)) | (1u << (0x51 - 64)),
};
static bool LockBit(unsigned bit) { const unsigned w = bit >> 5; return w < 3 && (kLock[w] & (1u << (bit & 31))); }

static unsigned (*o_reason)(uintptr_t) = nullptr;
static unsigned BypassReason(unsigned r) {
    switch (r) { case 0x04: case 0x09: case 0x0a: case 0x14: case 0x15: case 0x26: case 0x27: case 0x28: case 0x2e: return 0; default: return r; }
}
static unsigned D_reason(uintptr_t ped) {
    const unsigned r = o_reason(ped);
    if (!on || !r || !IsMe(ped)) return r;
    return BypassReason(r);
}
static unsigned (*o_inner)(uintptr_t, uintptr_t) = nullptr;
static unsigned D_inner(uintptr_t ped, uintptr_t fl) {
    unsigned r = o_inner(ped, fl);
    if (!on || !r || !IsMe(ped)) return r;
    if (r == 0x0a && fl) {
        unsigned f = Rd<unsigned>(fl) | 1;
        r = o_inner(ped, reinterpret_cast<uintptr_t>(&f));
        if (!r) return 0;
    }
    return BypassReason(r);
}
static unsigned char (*o_volBit)(uintptr_t, unsigned, unsigned) = nullptr;
static bool CalmFor(uintptr_t pos, unsigned id) {
    for (unsigned b : {0x09u, 0x11u, 0x05u}) if (o_volBit(pos, id, b)) return true;
    return false;
}
static unsigned char D_volBit(uintptr_t pos, unsigned id, unsigned bit) {
    const unsigned char r = o_volBit(pos, id, bit);
    if (!on || !r || !IsPlayerId(id)) return r;
    if (LockBit(bit) || CalmFor(pos, id)) return 0;
    return r;
}
static unsigned char (*o_volMask)(uintptr_t, unsigned, const unsigned*, uintptr_t) = nullptr;
static unsigned char D_volMask(uintptr_t pos, unsigned id, const unsigned* m, uintptr_t item) {
    const unsigned char r = o_volMask(pos, id, m, item);
    if (!on || !r || !m || !IsPlayerId(id)) return r;
    if (o_volBit && CalmFor(pos, id)) return 0;
    const unsigned f[3] = {m[0] & ~kLock[0], m[1] & ~kLock[1], m[2] & ~kLock[2]};
    if (f[0] == m[0] && f[1] == m[1] && f[2] == m[2]) return r;
    if (!f[0] && !f[1] && !f[2]) return 0;
    return o_volMask(pos, id, f, item);
}
static unsigned char (*o_volSpat)(uintptr_t, unsigned) = nullptr;
static bool NearMe(uintptr_t pos) {
    uintptr_t p = PlayerPed();
    if (!p || !pos) return false;
    alignas(16) unsigned char packed[16];
    alignas(16) float xyz[4] = {};
    std::memcpy(packed, reinterpret_cast<void*>(p + 0x70), 16);
    Fn<void (*)(const void*, float*)>(0x04DC3790)(packed, xyz);
    const float dx = Rd<float>(pos) - xyz[0], dy = Rd<float>(pos + 4) - xyz[1], dz = Rd<float>(pos + 8) - xyz[2];
    return dx * dx + dy * dy + dz * dz <= 900.0f;
}
static unsigned char D_volSpat(uintptr_t pos, unsigned bit) {
    const unsigned char r = o_volSpat(pos, bit);
    if (!on || !r || !NearMe(pos)) return r;
    if (LockBit(bit)) return 0;
    for (unsigned b : {0x09u, 0x11u, 0x05u}) if (o_volSpat(pos, b)) return 0;
    return r;
}
static void ClearMine() {
    uintptr_t p = PlayerPed();
    if (!p) return;
    const unsigned id = Rd<unsigned>(p + kIdOff);
    if (uintptr_t fl = Fn<uintptr_t (*)(unsigned)>(0x04EF6280)(id)) {
        static const std::pair<unsigned, unsigned char> kBits[] = {{0x13, 0x02}, {0x9f, 0x02}, {0x58, 0x10}, {0xe4, 0x10}, {0x61, 0x04}, {0xed, 0x04}};
        for (auto& b : kBits) { const unsigned char v = Rd<unsigned char>(fl + b.first); if (v & b.second) Wr<unsigned char>(fl + b.first, v & ~b.second); }
    }
    if (uintptr_t pi = Fn<uintptr_t (*)(unsigned)>(0x04DA6540)(id)) {
        const unsigned char f = Rd<unsigned char>(pi + 0x100a);
        if (f & 0x40) Wr<unsigned char>(pi + 0x100a, f & ~0x40);
        if (uintptr_t tg = Rd<uintptr_t>(pi + 0x10a8)) { const unsigned char d = Rd<unsigned char>(tg + 0xcb3); if (d & 0xa0) Wr<unsigned char>(tg + 0xcb3, d & ~0xa0); }
    }
    if (uintptr_t sz = Fn<uintptr_t (*)(unsigned)>(0x05069EB0)(id); sz && !Rd<unsigned char>(sz + 0xd7))
        if (uintptr_t sub = Rd<uintptr_t>(sz + 0xb0); sub && Rd<unsigned char>(sub + 0x7e)) Wr<unsigned char>(sub + 0x7e, 0);
}
static unsigned char (*o_accum)(uintptr_t, uintptr_t) = nullptr;
static unsigned char D_accum(uintptr_t ctx, uintptr_t vol) {
    const unsigned char r = o_accum(ctx, vol);
    if (!on) return r;
    ClearMine();
    if (ctx) if (uintptr_t m = Rd<uintptr_t>(ctx + 0x10)) {
        unsigned w[3] = {Rd<unsigned>(m), Rd<unsigned>(m + 4), Rd<unsigned>(m + 8)};
        const bool calm = (w[0] & kCalm[0]) || (w[1] & kCalm[1]) || (w[2] & kCalm[2]);
        for (int i = 0; i < 3; ++i) { const unsigned c = calm ? 0u : (w[i] & ~kLock[i]); if (c != w[i]) Wr<unsigned>(m + i * 4, c); }
    }
    return r;
}
static unsigned char (*o_equip)(uintptr_t, uintptr_t, uintptr_t) = nullptr;
static unsigned char D_equip(uintptr_t ped, uintptr_t item, uintptr_t prm) {
    if (on && IsMe(ped))
        if (uintptr_t fl = Fn<uintptr_t (*)(unsigned)>(0x04EF6280)(Rd<unsigned>(ped + kIdOff)))
            for (unsigned off : {0x58u, 0xe4u}) { const unsigned char v = Rd<unsigned char>(fl + off); if (v & 0x10) Wr<unsigned char>(fl + off, v & ~0x10); }
    return o_equip(ped, item, prm);
}
static unsigned (*o_zone)(uintptr_t, uintptr_t) = nullptr;
static unsigned D_zone(uintptr_t pl, uintptr_t t) {
    const unsigned r = o_zone(pl, t);
    if (!aim || !r || !IsMe(pl) || Protected(pl, t)) return r;
    return 0;
}
static unsigned char (*o_def)(uintptr_t, unsigned) = nullptr;
static unsigned char D_def(uintptr_t ped, unsigned f) { const unsigned char r = o_def(ped, f); return (on && r && IsMe(ped)) ? 0 : r; }
static unsigned char (*o_hold[3])(uintptr_t) = {};
template <int I> static unsigned char D_hold(uintptr_t self) {
    const unsigned char r = o_hold[I](self);
    if (!on || !r || !self) return r;
    return IsMe(Rd<uintptr_t>(self + 8)) ? 0 : r;
}
static unsigned (*o_ret)(uintptr_t, uintptr_t, uintptr_t, unsigned char*) = nullptr;
static unsigned D_ret(uintptr_t hud, uintptr_t ped, uintptr_t w, unsigned char* out) {
    const unsigned s = o_ret(hud, ped, w, out);
    if (aim && out && *out && IsMe(ped)) *out = 0;
    return s;
}
static const unsigned kCombatInputs[] = {0x07ce1e61, 0xf84fa74f, 0xb238fe0b, 0x09add391, 0xac4bd4f1, 0xe30cd707, 0x73846677,
                                         0x733901f3, 0x50ba1a77, 0xd7cafcef, 0xf4330038, 0xee2804d0, 0x27ad4433, 0x889a626f,
                                         0x0c97bac7, 0x215bd5f2, 0x72c288e6, 0xb5eeefb7, 0x6070d032};
static std::mutex g_inMx;
static std::vector<std::pair<uintptr_t, std::vector<unsigned>>> g_inIds;
static bool CombatInput(uintptr_t map, const unsigned char* idp) {
    if (!map || !idp) return false;
    const unsigned id = Rd<unsigned>(reinterpret_cast<uintptr_t>(idp)) & 0xffffff;
    if (!id) return false;
    std::lock_guard<std::mutex> lk(g_inMx);
    auto it = std::find_if(g_inIds.begin(), g_inIds.end(), [&](auto& e) { return e.first == map; });
    if (it == g_inIds.end()) {
        std::vector<unsigned> ids;
        for (unsigned h : kCombatInputs) { unsigned out = 0; Fn<void (*)(uintptr_t, unsigned*, unsigned)>(0x00B1B050)(map, &out, h); if (out & 0xffffff) ids.push_back(out & 0xffffff); }
        if (g_inIds.size() > 16) g_inIds.clear();
        g_inIds.push_back({map, std::move(ids)});
        it = g_inIds.end() - 1;
    }
    return std::find(it->second.begin(), it->second.end(), id) != it->second.end();
}
static void (*o_inDis)(uintptr_t, const unsigned char*, unsigned) = nullptr;
static void D_inDis(uintptr_t m, const unsigned char* id, unsigned f) { if (on && CombatInput(m, id)) return; o_inDis(m, id, f); }
static void (*o_inRel)(uintptr_t, const unsigned char*, unsigned) = nullptr;
static void D_inRel(uintptr_t m, const unsigned char* id, unsigned f) { if (on && CombatInput(m, id)) return; o_inRel(m, id, f); }
static void (*o_locks)(uintptr_t, uintptr_t, uintptr_t) = nullptr;
static void D_locks(uintptr_t self, uintptr_t a, uintptr_t b) {
    uintptr_t tg = aim ? Targeting() : 0;
    if (!tg || self != tg) { o_locks(self, a, b); return; }
    Wr<unsigned char>(self + 0x15f0, 1);
    o_locks(self, a, b);
    const bool keep = (Rd<unsigned char>(self + 0x15f2) | Rd<unsigned char>(self + 0x15f3)) && AimsAtProtected(PlayerPed(), self);
    Wr<unsigned char>(self + 0x15f0, 0), Wr<unsigned char>(self + 0x15f1, 0);
    if (!keep) Wr<unsigned char>(self + 0x15f2, 0), Wr<unsigned char>(self + 0x15f3, 0);
}
static unsigned (*o_use)(uintptr_t, unsigned char, unsigned char, uintptr_t) = nullptr;
static unsigned D_use(uintptr_t ped, unsigned char a, unsigned char b, uintptr_t sel) {
    const unsigned r = o_use(ped, a, b, sel);
    if (!aim || r == 1 || !IsMe(ped)) return r;
    if (r == 0x19 || r == 0x1f || r == 0x21 || r == 0x23) return 1;
    if (r == 0x1a && !AimsAtProtected(ped, Targeting())) return 1;
    return r;
}
static uintptr_t (*o_safety)(uintptr_t) = nullptr;
static uintptr_t D_safety(uintptr_t tg) {
    const uintptr_t t = o_safety(tg);
    if (!aim || !t || !tg) return t;
    const uintptr_t pl = Rd<uintptr_t>(tg + 8);
    if (!IsMe(pl)) return t;
    const unsigned char ty = Rd<unsigned char>(t + kTypeOff);
    if (ty != kPed) return ty == kVeh ? t : 0;
    return Protected(pl, t) ? t : 0;
}
static unsigned char (*o_ncz)(uintptr_t, uintptr_t, uintptr_t) = nullptr;
static unsigned char D_ncz(uintptr_t a, uintptr_t t, uintptr_t pos) {
    const unsigned char r = o_ncz(a, t, pos);
    if (!aim || !r || !IsMe(a) || Protected(a, t)) return r;
    return 0;
}
static unsigned char (*o_tblk)(uintptr_t, unsigned) = nullptr;
static unsigned char D_tblk(uintptr_t ped, unsigned slot) {
    const unsigned char r = o_tblk(ped, slot);
    if (!aim || !r || !IsMe(ped)) return r;
    uintptr_t tg = Targeting();
    if (AimsAtProtected(ped, tg)) return r;
    if (tg) Wr<unsigned char>(tg + 0x15f0, 0), Wr<unsigned char>(tg + 0x15f2, 0), Wr<unsigned char>(tg + 0x15f3, 0);
    return 0;
}
static unsigned char (*o_cfw)(uintptr_t, unsigned) = nullptr;
static unsigned char D_cfw(uintptr_t ctx, unsigned c) {
    const unsigned char r = o_cfw(ctx, c);
    if (!aim || !r || !ctx) return r;
    const uintptr_t sh = Rd<uintptr_t>(ctx);
    if (!IsMe(sh)) return r;
    const uintptr_t t = Rd<uintptr_t>(ctx + 0x68);
    if (IsPed(t) ? Protected(sh, t) : AimsAtProtected(sh, Targeting())) return r;
    return (c >= 0x04 && c <= 0x07) || c == 0x0d ? 0 : r;
}

static int Place() {
    unsigned long long sz = 0;
    if (!g_b) g_b = vicat::TitleBase(&sz);
    if (!g_b) return 0;
    const HookDef defs[] = {
        {0x00632380, 6, {0x56,0x57,0x48,0x83,0xec,0x28}, (void*)&D_reason, (void**)&o_reason},
        {0x0379E800, 8, {0x56,0x57,0x55,0x53,0x48,0x83,0xec,0x38}, (void*)&D_inner, (void**)&o_inner},
        {0x04F68BD0, 6, {0x56,0x57,0x48,0x83,0xec,0x58}, (void*)&D_volBit, (void**)&o_volBit},
        {0x005778D0, 12, {0x41,0x56,0x56,0x57,0x53,0x48,0x81,0xec,0xb8,0x02,0,0}, (void*)&D_volMask, (void**)&o_volMask},
        {0x05289370, 13, {0x48,0x83,0xec,0x38,0xc5,0xf8,0x28,0x01,0x48,0x8d,0x4c,0x24,0x20}, (void*)&D_volSpat, (void**)&o_volSpat},
        {0x040F3260, 9, {0x56,0x57,0x48,0x83,0xec,0x28,0x48,0x89,0xce}, (void*)&D_accum, (void**)&o_accum},
        {0x01466850, 19, {0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x81,0xec,0xd8,0,0,0}, (void*)&D_equip, (void**)&o_equip},
        {0x008EC540, 13, {0x41,0x56,0x56,0x57,0x55,0x53,0x48,0x81,0xec,0x80,0,0,0}, (void*)&D_zone, (void**)&o_zone},
        {0x0089F650, 6, {0x56,0x57,0x48,0x83,0xec,0x28}, (void*)&D_def, (void**)&o_def},
        {0x0089F610, 5, {0x53,0x48,0x83,0xec,0x20}, (void*)&D_hold<0>, (void**)&o_hold[0]},
        {0x0089EA20, 7, {0x56,0x57,0x53,0x48,0x83,0xec,0x20}, (void*)&D_hold<1>, (void**)&o_hold[1]},
        {0x040FB720, 7, {0x56,0x57,0x53,0x48,0x83,0xec,0x20}, (void*)&D_hold<2>, (void**)&o_hold[2]},
        {0x027F23C0, 19, {0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x81,0xec,0x58,0x04,0,0}, (void*)&D_ret, (void**)&o_ret},
        {0x0198C8A0, 9, {0x41,0x56,0x56,0x57,0x53,0x48,0x83,0xec,0x28}, (void*)&D_inDis, (void**)&o_inDis},
        {0x00E77590, 9, {0x41,0x56,0x56,0x57,0x53,0x48,0x83,0xec,0x28}, (void*)&D_inRel, (void**)&o_inRel},
        {0x0103CD40, 19, {0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x81,0xec,0x18,0x02,0,0}, (void*)&D_locks, (void**)&o_locks},
        {0x017B34A0, 14, {0x41,0x57,0x41,0x56,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x83,0xec,0x50}, (void*)&D_use, (void**)&o_use},
        {0x0103B570, 9, {0x56,0x57,0x48,0x83,0xec,0x28,0x48,0x89,0xce}, (void*)&D_safety, (void**)&o_safety},
        {0x00FB9530, 7, {0x56,0x57,0x53,0x48,0x83,0xec,0x30}, (void*)&D_ncz, (void**)&o_ncz},
        {0x00D1BB00, 14, {0x41,0x57,0x41,0x56,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x83,0xec,0x20}, (void*)&D_tblk, (void**)&o_tblk},
        {0x003497A0, 14, {0x41,0x57,0x41,0x56,0x56,0x57,0x53,0x48,0x81,0xec,0x60,0x01,0,0}, (void*)&D_cfw, (void**)&o_cfw},
    };
    MH_Initialize();
    int got = 0;
    char b[16];
    for (const HookDef& h : defs) {
        unsigned char* p = g_b + h.rva;
        if (std::memcmp(p, h.head, h.n) == 0) {
            const int c = MH_CreateHook(p, h.det, h.orig);
            if (c == MH_OK && vyhook::On(p) == MH_OK) { ++got; continue; }
            const unsigned plain = h.rva == 0x04F68BD0 ? 6 : h.rva == 0x05289370 ? 8 : 0;
            if (plain && c == MH_ERROR_UNSUPPORTED_FUNCTION && PlainHook(p, plain, h.det, h.orig)) { ++got; continue; }
        }
        std::snprintf(b, sizeof(b), " %X", static_cast<unsigned>(h.rva)), failed += b;
    }
    return got;
}
}

static bool g_anywhere = false;
static int g_zone = 0;
static void FcUpdate() { fc::on = g_anywhere && fc::placed > 0, fc::aim = (g_anywhere || (g_on && !g_zone)) && fc::placed > 0; }
static int ZoneAsk() {
    static const unsigned char kFind[16] = {0x56, 0x66, 0x85, 0xd2, 0x74, 0x57, 0x0f, 0xb7, 0xd2, 0x48, 0x89, 0xc8, 0x49, 0x89, 0xd1, 0x4d};
    static const unsigned char kBit[6] = {0x56, 0x57, 0x48, 0x83, 0xec, 0x58}, kWhy[6] = {0x56, 0x57, 0x48, 0x83, 0xec, 0x28};
    int z = 0;
    __try {
        const uintptr_t p = PlayerPed(), g = Rd<uintptr_t>(reinterpret_cast<uintptr_t>(g_b) + 0x0999ABD8);
        if (!p) return 0;
        if (g && std::memcmp(g_b + 0x000E87B0, kFind, sizeof(kFind)) == 0 &&
            Fn<unsigned char (*)(uintptr_t, unsigned, unsigned)>(0x000E87B0)(Rd<uintptr_t>(g + 0x20), Rd<unsigned short>(g + 0x28), 0x2C790E9Cu)) z |= 1;
        const unsigned id = Rd<unsigned>(p + kIdOff);
        alignas(16) unsigned char pos[16];
        std::memcpy(pos, reinterpret_cast<void*>(p + 0x70), 16);
        const auto bit = fc::o_volBit ? fc::o_volBit : std::memcmp(g_b + 0x04F68BD0, kBit, 6) == 0 ? Fn<unsigned char (*)(uintptr_t, unsigned, unsigned)>(0x04F68BD0) : nullptr;
        for (unsigned b : {0x05u, 0x09u, 0x11u}) if (bit && bit(reinterpret_cast<uintptr_t>(pos), id, b)) z |= 2;
        const auto why = fc::o_reason ? fc::o_reason : std::memcmp(g_b + 0x00632380, kWhy, 6) == 0 ? Fn<unsigned (*)(uintptr_t)>(0x00632380) : nullptr;
        if (const unsigned r = why ? why(p) : 0; r && r != 0x0a && !fc::BypassReason(r)) z |= 4;
    } __except (1) { return z; }
    return z;
}
static int ZoneNow() {
    unsigned long long sz = 0;
    if (!g_b) g_b = vicat::TitleBase(&sz);
    if (!g_b) return 0;
    g_zone = ZoneAsk();
    FcUpdate();
    return g_zone;
}

static const char* Set(bool on) {
    static char msg[300];
    const bool once = on && (g_hooks < 0 || fc::placed < 0) && !vyhook::batch;
    if (once) vyhook::Begin();
    if (on && g_hooks < 0) g_hooks = Place();
    g_on = on && g_hooks > 0;
    if (on && g_on && fc::placed < 0) fc::placed = fc::Place();
    if (once) vyhook::End();
    FcUpdate();
    if (!on) return "off: the game decides who can be hurt again";
    std::snprintf(msg, sizeof(msg), "on: %d of 16 hooks in place%s%s", g_hooks < 0 ? 0 : g_hooks, g_failSA.empty() ? "" : ", not placed:", g_failSA.c_str());
    return msg;
}

static void DetonateNote(char* out, size_t room) {
    out[0] = 0;
    const uintptr_t p = PlayerPed();
    if (!p || fc::placed <= 0) return;
    alignas(16) unsigned char pos[16];
    std::memcpy(pos, reinterpret_cast<void*>(p + 0x70), 16);
    const unsigned id = Rd<unsigned>(p + kIdOff);
    const auto now = Fn<unsigned char (*)(const void*, unsigned, unsigned)>(0x04F68BD0);
    std::snprintf(out, room, "area rules left 05:%d 2F:%d 16:%d 09:%d 43:%d, block reason %X", now(pos, id, 0x05), now(pos, id, 0x2F), now(pos, id, 0x16), now(pos, id, 0x09), now(pos, id, 0x43),
                  Fn<unsigned (*)(uintptr_t)>(0x00632380)(p));
}

static const char* WeaponsAnywhere(bool on) {
    static char msg[300];
    const char* tag = NoCombatTag(on);
    if (on && fc::placed < 0) fc::placed = fc::Place();
    g_anywhere = on;
    FcUpdate();
    if (!on) return "off: no-combat check and weapon blocks back to the game's";
    std::snprintf(msg, sizeof(msg), "on: %s; weapon-block hooks %d of 21%s%s", tag, fc::placed < 0 ? 0 : fc::placed,
                  fc::failed.empty() ? "" : ", not placed:", fc::failed.c_str());
    return msg;
}

}
