#include "trainer_mechfit.inc"
namespace mechplace {
using U64 = unsigned long long;
using Fn = U64 (__fastcall*)(unsigned char*, unsigned char*, unsigned char*, U64, U64, U64, U64, U64, U64, U64, U64, U64);
Fn g_orig = nullptr;
struct Rec { unsigned char* d = nullptr; const mechfit::Part* p = nullptr; mechfit::Fit f; float mine[12] = {}; bool has = false; };
struct Hide { int at = -1; int ours = 0; };
struct Veh { Hide h[24]; int hn = 0; short jt[64] = {}; int jn = 0; bool said = false; std::atomic<U64> v{0}; std::atomic<U64> at{0}; SRWLOCK l = SRWLOCK_INIT; int car = -1, n = 0; unsigned ent = 0; Rec r[96]; };
struct None { std::atomic<U64> v{0}, sign{0}, at{0}; };
Veh g_veh[48];
std::atomic<int> g_vehN{0};
None g_none[1024];
std::atomic<int> g_bad{0};
std::atomic<unsigned> g_moved{0}, g_hung{0};
SRWLOCK g_new = SRWLOCK_INIT;
bool SlotWanted(unsigned s) { return mechfit::Find(mechfit::kSlots, s) >= 0; }
struct Got { unsigned char* d; const mechfit::Part* p; };
int Gather(const unsigned char* v, Got* out, int most, int* car, unsigned* ent) {
    const unsigned char* e = *reinterpret_cast<unsigned char* const*>(v + 0x848);
    const unsigned n = *reinterpret_cast<const unsigned*>(v + 0x854);
    unsigned char* const* a = *reinterpret_cast<unsigned char* const* const*>(v + 0x858);
    *car = -1;
    if (!e || !a || !n || n > 256 || *reinterpret_cast<const unsigned char* const*>(e + 0x28) != v) return 0;
    *ent = *reinterpret_cast<const unsigned*>(e + 0x9C);
    for (unsigned i = 0; i < n && *car < 0; ++i) if (a[i] && *reinterpret_cast<const unsigned*>(a[i] + 4) == 0xD418625Eu) *car = mechfit::CarOfChassis(*reinterpret_cast<const unsigned*>(a[i]));
    if (*car < 0) return 0;
    int k = 0;
    for (unsigned i = 0; i < n; ++i) {
        const unsigned char* q = a[i];
        if (!q || !SlotWanted(*reinterpret_cast<const unsigned*>(q + 4))) continue;
        const mechfit::Part* p = mechfit::PartOf(*reinterpret_cast<const unsigned*>(q));
        if (!p || mechfit::Owns(*p, *car)) continue;
        const unsigned m = *reinterpret_cast<const unsigned*>(q + 0x14);
        for (unsigned j = 0; j < m && j < 20 && k < most; ++j) if (auto* d = *reinterpret_cast<unsigned char* const*>(q + 0x18 + 8ull * j)) out[k++] = {d, p};
    }
    return k;
}
int GatherSeh(const unsigned char* v, Got* out, int most, int* car, unsigned* ent) { __try { return Gather(v, out, most, car, ent); } __except (EXCEPTION_EXECUTE_HANDLER) { g_bad.fetch_add(1); return 0; } }
U64 Sign(const unsigned char* v) { return *reinterpret_cast<const U64*>(v + 0x858) ^ (static_cast<U64>(*reinterpret_cast<const unsigned*>(v + 0x854)) << 48); }
void Fill(Veh& w, const Got* g, int k, int car, unsigned ent) {
    static thread_local Rec old[96];
    const int was = w.car == car ? w.n : 0;
    std::copy(w.r, w.r + was, old);
    for (int i = 0; i < k; ++i) {
        Rec n;
        n.d = g[i].d, n.p = g[i].p;
        bool fit = false;
        for (int j = 0; j < was; ++j) {
            if (old[j].p == n.p && !fit) n.f = old[j].f, fit = true;
            if (old[j].p == n.p && old[j].d == n.d) { n = old[j], fit = true; break; }
        }
        if (!fit && i && w.r[i - 1].p == n.p) n.f = w.r[i - 1].f, fit = true;
        if (!fit) n.f = mechfit::Calc(*n.p, car);
        w.r[i] = n;
    }
    w.n = k, w.car = car, w.ent = ent;
}
unsigned char* g_base = nullptr;
bool Body(const unsigned char* v) { const U64 t = *reinterpret_cast<const U64*>(v) - reinterpret_cast<U64>(g_base); return t == 0x0646F010u || t == 0x0646F650u; }
struct Off { std::atomic<unsigned> ent{0}, slot{0}; };
Off g_off[128];
std::atomic<int> g_offN{0};
bool Bare(unsigned ent, unsigned slot) { for (int i = 0, n = g_offN.load(std::memory_order_acquire); ent && i < n; ++i) if (g_off[i].ent.load(std::memory_order_relaxed) == ent && g_off[i].slot.load(std::memory_order_relaxed) == slot) return true; return false; }
void SetBare(unsigned ent, unsigned slot, bool on) {
    static std::mutex mu;
    static unsigned next = 0;
    std::lock_guard<std::mutex> l(mu);
    const int n = g_offN.load();
    if (!ent || Bare(ent, slot) == on) return;
    if (!on) { for (int i = 0; i < n; ++i) if (g_off[i].ent.load() == ent && g_off[i].slot.load() == slot) g_off[i].ent.store(0); return; }
    int at = -1;
    for (int i = 0; i < n && at < 0; ++i) if (!g_off[i].ent.load()) at = i;
    if (at < 0) at = n < 128 ? n : static_cast<int>(next++ % 128);
    g_off[at].ent.store(0), g_off[at].slot.store(slot), g_off[at].ent.store(ent);
    if (at == n) g_offN.store(n + 1, std::memory_order_release);
}
int BareOf(unsigned ent, unsigned* out, int most) {
    int k = 0;
    for (int i = 0, n = g_offN.load(std::memory_order_acquire); ent && i < n && k < most; ++i) if (g_off[i].ent.load(std::memory_order_relaxed) == ent) out[k++] = g_off[i].slot.load(std::memory_order_relaxed);
    return k;
}
std::atomic<unsigned> g_hidden{0}, g_again{0};
using SkinFn = void (__fastcall*)(unsigned char* sk, U64* skin, unsigned mode, const unsigned short* list, unsigned short count, unsigned char alt, unsigned char first);
SkinFn g_skinOrig = nullptr;
std::atomic<unsigned> g_joints{0};
void* Skeleton(unsigned char* e) { return reinterpret_cast<void* (__fastcall*)(void*)>((*reinterpret_cast<void***>(e))[0xA8 / 8])(e); }
bool Wing(void* sk, int j, int all) {
    for (const mechfit::Piece& p : mechfit::kPieces) {
        if (p.slot != 0x8CB81681u) continue;
        struct { unsigned char ok, pad[3]; int at; } r = {};
        reinterpret_cast<bool (__fastcall*)(void*, void*, unsigned)>(g_base + 0x0006E840u)(sk, &r, p.name);
        if (r.ok && r.at == j && j > 0 && j < all) return true;
    }
    return false;
}
int Joints(unsigned char* e, const unsigned* slots, int ns, short* out, int most) {
    auto* sk = static_cast<unsigned char*>(Skeleton(e));
    if (!g_skinOrig || !sk) return 0;
    const int all = *reinterpret_cast<const int*>(sk + 0x1D4);
    if (all <= 1 || all > 1024) return 0;
    int c = 0;
    const auto put = [&](int j) { if (j > 0 && j < all && c < most && std::find(out, out + c, static_cast<short>(j)) == out + c) out[c++] = static_cast<short>(j); };
    for (const mechfit::Piece& p : mechfit::kPieces) {
        if (std::find(slots, slots + ns, p.slot) == slots + ns) continue;
        struct { unsigned char ok, pad[3]; int at; } r = {};
        reinterpret_cast<bool (__fastcall*)(void*, void*, unsigned)>(g_base + 0x0006E840u)(sk, &r, p.name);
        if (!r.ok || r.at <= 0 || r.at >= all) continue;
        put(r.at);
        const bool lid = p.slot == 0xB55E9119u;
        if (p.slot != 0x8CB81681u && !lid) continue;
        for (int j = 1; j < all; ++j)
            for (int k = j, n = 0; k > 0 && k < all && n < 12; ++n) if ((k = reinterpret_cast<int (__fastcall*)(void*, int)>(g_base + 0x04DA5A50u)(sk, k)) == r.at) { if (!lid || Wing(sk, j, all)) put(j); break; }
    }
    return c;
}
int JointsSeh(unsigned char* e, const unsigned* slots, int ns, short* out, int most) { __try { return Joints(e, slots, ns, out, most); } __except (EXCEPTION_EXECUTE_HANDLER) { g_bad.fetch_add(1); return 0; } }
int JointsOf(unsigned char* v, const unsigned* slots, int ns, short* out) {
    unsigned char* e = nullptr;
    __try { if (Body(v)) e = *reinterpret_cast<unsigned char**>(v + 0x848); if (e && *reinterpret_cast<unsigned char* const*>(e + 0x28) != v) e = nullptr; } __except (EXCEPTION_EXECUTE_HANDLER) { g_bad.fetch_add(1); return 0; }
    return e ? JointsSeh(e, slots, ns, out, 64) : 0;
}
int ZeroSeh(const U64* skin, const unsigned short* list, int count, int off, const short* jt, int n) {
    __try {
        auto* m = reinterpret_cast<float*>(skin[0]);
        const int rows = static_cast<int>(static_cast<unsigned>(skin[1]));
        if (!m || rows <= 1 || rows > 2048 || count + off != rows) return -1;
        int c = 0;
        for (int i = 0; i < count; ++i) {
            const int j = list ? list[i] : i;
            for (int k = 0; k < n; ++k) if (jt[k] == j) { std::memset(m + 12 * (i + off), 0, 48), ++c; break; }
        }
        return c;
    } __except (EXCEPTION_EXECUTE_HANDLER) { g_bad.fetch_add(1); return 0; }
}
bool BodyOfSeh(const unsigned char* v, unsigned id) {
    __try {
        if (!Body(v)) return false;
        const auto* ent = *reinterpret_cast<const unsigned char* const*>(v + 0x848);
        return ent && *reinterpret_cast<const unsigned char* const*>(ent + 0x28) == v && *reinterpret_cast<const unsigned*>(ent + 0x9C) == id;
    } __except (EXCEPTION_EXECUTE_HANDLER) { g_bad.fetch_add(1); return false; }
}
int CountSeh(const unsigned char* sk) { __try { return *reinterpret_cast<const int*>(sk + 0x1D4); } __except (EXCEPTION_EXECUTE_HANDLER) { g_bad.fetch_add(1); return 0; } }
void __fastcall SkinHook(unsigned char* sk, U64* skin, unsigned mode, const unsigned short* list, unsigned short count, unsigned char alt, unsigned char first) {
    g_skinOrig(sk, skin, mode, list, count, alt, first);
    const int n = g_vehN.load(std::memory_order_acquire);
    if (!n || !sk || !skin || g_bad.load(std::memory_order_relaxed) > 4) return;
    const U64 at = reinterpret_cast<U64>(skin);
    for (int i = 0; i < n; ++i) {
        Veh& w = g_veh[i];
        const U64 v = w.v.load(std::memory_order_relaxed);
        if (!v || (at != v + 0x1B0 && at != v + 0x1D8)) continue;
        AcquireSRWLockShared(&w.l);
        short jt[64];
        const int k = w.v.load() == v ? w.jn : 0;
        const unsigned id = w.ent;
        const int car = w.car;
        std::copy(w.jt, w.jt + k, jt);
        ReleaseSRWLockShared(&w.l);
        if (!k || !BodyOfSeh(reinterpret_cast<const unsigned char*>(v), id)) return;
        const int c = ZeroSeh(skin, list, list ? count : CountSeh(sk), first ? 1 : 0, jt, k);
        static std::atomic<int> told{0};
        static std::atomic<unsigned> last{0};
        const unsigned now = static_cast<unsigned>(car + 1) << 16 ^ static_cast<unsigned>(c + 1) << 8 ^ static_cast<unsigned>(k);
        if (last.exchange(now) != now && told.fetch_add(1) < 24) {
            char b[160];
            std::snprintf(b, sizeof(b), "trainer: parts of other cars: body of car %d, %d of %d joints left out of the picture (list of %d, faults %d)", car, c, k, list ? count : -1, g_bad.load());
            shvi::api()->log(b);
        }
        return;
    }
}
long* Bits(unsigned char* v, int at) { return reinterpret_cast<long*>(v + 0x2A0) + (at >> 5); }
int Pieces(unsigned char* v, const Got* g, int k, int* out, int most, unsigned ent) {
    if (!g_base || !Body(v)) return 0;
    unsigned char* e = *reinterpret_cast<unsigned char* const*>(v + 0x848);
    if (!e || *reinterpret_cast<unsigned char* const*>(e + 0x28) != v) return 0;
    int c = 0;
    unsigned done[40], bare[40];
    int nd = 0;
    const int nb = BareOf(ent, bare, 40);
    for (int i = 0; i < k + nb; ++i) {
        const unsigned slot = i < k ? mechfit::kSlots[g[i].p->slot] : bare[i - k];
        if (std::find(done, done + nd, slot) != done + nd || nd == 40) continue;
        done[nd++] = slot;
        for (const mechfit::Piece& p : mechfit::kPieces) {
            if (p.slot != slot) continue;
            const int at = reinterpret_cast<short (__fastcall*)(void*, unsigned)>(g_base + 0x038A44E0u)(e, p.name);
            if (at < 0 || at >= 1024 || std::find(out, out + c, at) != out + c) continue;
            if (c < most) out[c++] = at;
        }
    }
    return c;
}
int PiecesSeh(unsigned char* v, const Got* g, int k, int* out, int most, unsigned ent) { __try { return Pieces(v, g, k, out, most, ent); } __except (EXCEPTION_EXECUTE_HANDLER) { g_bad.fetch_add(1); return 0; } }
void MarkSeh(unsigned char* v, Hide* h, int n) {
    __try {
        if (!Body(v)) return;
        for (int i = 0; i < n; ++i) {
            const long bit = static_cast<long>(1u << (h[i].at & 31));
            long* w = Bits(v, h[i].at);
            if (*w & bit) continue;
            if (!(InterlockedOr(w, bit) & bit)) (InterlockedExchange(reinterpret_cast<long*>(&h[i].ours), 1) ? g_again : g_hidden).fetch_add(1);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) { g_bad.fetch_add(1); }
}
void UnmarkSeh(unsigned char* v, int at) {
    __try {
        if (Body(v)) InterlockedAnd(Bits(v, at), ~static_cast<long>(1u << (at & 31)));
    } __except (EXCEPTION_EXECUTE_HANDLER) { g_bad.fetch_add(1); }
}
void Want(Veh& w, unsigned char* v, const Got* g, int k, bool same) {
    int at[24];
    const int n = PiecesSeh(v, g, k, at, 24, w.ent);
    Hide now[24];
    for (int i = 0; i < n; ++i) {
        now[i].at = at[i];
        for (int j = 0; same && j < w.hn; ++j) if (w.h[j].at == at[i]) now[i].ours = w.h[j].ours;
    }
    for (int j = 0; same && j < w.hn; ++j) if (w.h[j].ours && std::find(at, at + n, w.h[j].at) == at + n) UnmarkSeh(v, w.h[j].at);
    unsigned slots[64], bare[24];
    int ns = 0;
    for (int i = 0; i < k && ns < 40; ++i) if (const unsigned s = mechfit::kSlots[g[i].p->slot]; std::find(slots, slots + ns, s) == slots + ns) slots[ns++] = s;
    for (int i = 0, nb = BareOf(w.ent, bare, 24); i < nb; ++i) slots[ns++] = bare[i];
    w.jn = ns && g_base ? JointsOf(v, slots, ns, w.jt) : 0;
    if (n != w.hn || !same) {
        static std::atomic<int> told{0};
        if (told.fetch_add(1) < 40) {
            char b[160];
            std::snprintf(b, sizeof(b), "trainer: parts of other cars: %d on car %d, %d pieces and %d joints of the car left out (so far %u, written again %u, faults %d)", k, w.car, n, w.jn, g_hidden.load(), g_again.load(), g_bad.load());
            shvi::api()->log(b);
        }
    }
    std::copy(now, now + 24, w.h);
    w.hn = n;
    if (n) MarkSeh(v, w.h, n);
}
bool Known(const unsigned char* v) { for (int i = 0, n = g_vehN.load(std::memory_order_acquire); i < n; ++i) if (g_veh[i].v.load(std::memory_order_relaxed) == reinterpret_cast<U64>(v)) return true; return false; }
Veh* Of(const unsigned char* v, U64 now) {
    const bool menu = wardhook::menuUp.load(std::memory_order_relaxed) != 0;
    const U64 key = reinterpret_cast<U64>(v);
    Veh* w = nullptr;
    for (int i = 0, n = g_vehN.load(std::memory_order_acquire); i < n && !w; ++i) if (g_veh[i].v.load(std::memory_order_relaxed) == key) w = &g_veh[i];
    if (w && now - w->at.load(std::memory_order_relaxed) < (menu ? 5u : 60u)) return w;
    None& no = g_none[(key >> 5 ^ key >> 14) & 1023];
    if (!w && no.v.load(std::memory_order_relaxed) == key && no.sign.load(std::memory_order_relaxed) == Sign(v) && now - no.at.load(std::memory_order_relaxed) < (menu ? 10u : 200u)) return nullptr;
    Got g[96];
    int car = -1;
    unsigned ent = 0;
    const int k = GatherSeh(v, g, 96, &car, &ent);
    if (w) {
        if (!TryAcquireSRWLockExclusive(&w->l)) return w;
        if (w->v.load() == key) { const bool same = w->ent == ent || !k; Fill(*w, g, k, car, ent), Want(*w, const_cast<unsigned char*>(v), g, k, same), w->at.store(now); }
        ReleaseSRWLockExclusive(&w->l);
        return w;
    }
    unsigned bare[1];
    if (!k && !BareOf(ent, bare, 1)) { no.v.store(key), no.sign.store(Sign(v)), no.at.store(now); return nullptr; }
    AcquireSRWLockExclusive(&g_new);
    const int n = g_vehN.load();
    for (int i = 0; i < n && !w; ++i) if (g_veh[i].v.load() == key) w = &g_veh[i];
    if (!w) {
        int at = n;
        if (n == static_cast<int>(std::size(g_veh))) { at = 0; for (int i = 1; i < n; ++i) if (g_veh[i].at.load() < g_veh[at].at.load()) at = i; }
        Veh& x = g_veh[at];
        AcquireSRWLockExclusive(&x.l);
        x.car = -1, x.n = 0;
        Fill(x, g, k, car, ent);
        x.hn = 0, x.jn = 0;
        Want(x, const_cast<unsigned char*>(v), g, k, false);
        x.at.store(now), x.v.store(key);
        ReleaseSRWLockExclusive(&x.l);
        if (at == n) g_vehN.store(n + 1, std::memory_order_release);
        w = &x;
    }
    ReleaseSRWLockExclusive(&g_new);
    return w;
}
bool Same12(const float* a, const float* b) { for (int i = 0; i < 4; ++i) if (std::memcmp(a + i * 4, b + i * 3, 12)) return false; return true; }
void Put(unsigned char* d, unsigned char* ent, unsigned char* model, Rec& r, const Veh& w) {
    const unsigned ix = *reinterpret_cast<const unsigned*>(d + 0x54);
    auto* const* tbl = *reinterpret_cast<unsigned char* const* const*>(model + 0x10);
    const unsigned char* rec = tbl ? tbl[ix] : nullptr;
    unsigned char& st = d[0x29C];
    if (!rec || (st & 8)) return;
    const unsigned hash = *reinterpret_cast<const unsigned*>(rec + 0x70);
    const int mount = mechfit::Find(mechfit::kMounts, hash);
    float* m = reinterpret_cast<float*>(d + 0x140);
    float* was = reinterpret_cast<float*>(d + 0x180);
    const bool placed = (st & 1) != 0;
    const bool written = placed && (mount < 0 || mechfit::Car(w.car).bone(mount) != nullptr);
    alignas(32) float root[16] = {};
    if (placed && r.has && Same12(m, r.mine)) return;
    if (!written) {
        reinterpret_cast<void (__fastcall*)(void*, unsigned, float*)>((*reinterpret_cast<void***>(ent))[0xE8 / 8])(ent, 0, root);
        const float len = root[0] * root[0] + root[1] * root[1] + root[2] * root[2];
        if (!(len > 0.01f && len < 100.0f) || !std::isfinite(root[12] + root[13] + root[14])) return;
    }
    float yaw = 0.0f;
    if (mechfit::RoofGun(r.p->id)) {
        if (wardhook::gunEnt.load(std::memory_order_relaxed) == w.ent) yaw = wardhook::gunYaw.load(std::memory_order_relaxed);
        if (r.p->id == 0x52122FC6u) yaw -= 1.5708f;
        if (r.p->id == 0xCEF41EA2u) yaw += 1.5708f;
    }
    const mechfit::Fix x = mechfit::Turn(*r.p, r.f, w.car, mount, written, yaw);
    if (written) {
        const bool first = !r.has || !std::memcmp(m, was, 48);
        mechfit::Apply(x, m);
        if (first) std::memcpy(was, m, 64);
    } else {
        mechfit::Apply(x, root);
        std::memcpy(was, r.has ? m : root, 64);
        if (r.has && !Same12(was, r.mine)) std::memcpy(was, root, 64);
        std::memcpy(m, root, 64);
        st = static_cast<unsigned char>((st & 0xFD) | 1);
        const unsigned char s2 = d[0x29D];
        d[0x29D] = static_cast<unsigned char>((s2 & 0xFB) | ((s2 << 1) & 4));
        if (!r.has) g_hung.fetch_add(1);
    }
    for (int i = 0; i < 4; ++i) std::memcpy(r.mine + i * 3, m + i * 4, 12);
    if (!r.has) g_moved.fetch_add(1);
    r.has = true;
}
void PutSeh(unsigned char* d, unsigned char* ent, unsigned char* model, Rec& r, const Veh& w) { __try { Put(d, ent, model, r, w); } __except (EXCEPTION_EXECUTE_HANDLER) { g_bad.fetch_add(1); } }
bool WantSeh(const unsigned char* d, const unsigned char* v, unsigned char* ent, unsigned char* model, bool* wanted) {
    __try { return d && v && ent && model && (d[0x5E] & 0x10) && *reinterpret_cast<const U64*>(d + 0x18) && d[0x3C] != 2 && (*wanted = SlotWanted(*reinterpret_cast<const unsigned*>(d + 0x44)), *wanted || Known(v) || g_offN.load(std::memory_order_relaxed)) && *reinterpret_cast<const U64*>(v + 0x848); }
    __except (EXCEPTION_EXECUTE_HANDLER) { g_bad.fetch_add(1); return false; }
}
short HangSeh(unsigned char* d, bool set, short to) {
    __try { short* p = reinterpret_cast<short*>(d + 0x29A); const short was = *p; if (set) *p = to; return was; } __except (EXCEPTION_EXECUTE_HANDLER) { g_bad.fetch_add(1); return -1; }
}
bool Loose(const unsigned char* d, const unsigned char* v, short at) {
    if (at < 0) return false;
    for (int i = 0, n = g_vehN.load(std::memory_order_acquire); i < n; ++i) {
        Veh& w = g_veh[i];
        if (w.v.load(std::memory_order_relaxed) != reinterpret_cast<U64>(v)) continue;
        AcquireSRWLockShared(&w.l);
        bool r = false, his = false;
        for (int j = 0; j < w.n && !his; ++j) his = w.r[j].d == d;
        for (int j = 0; j < w.hn && !r; ++j) r = w.h[j].at == at && (his || w.h[j].ours);
        ReleaseSRWLockShared(&w.l);
        return r;
    }
    return false;
}
U64 __fastcall Hook(unsigned char* d, unsigned char* v, unsigned char* ent, U64 a4, U64 a5, U64 a6, U64 a7, U64 a8, U64 a9, U64 a10, U64 a11, U64 a12) {
    const short hang = g_base && d && v && g_bad.load(std::memory_order_relaxed) <= 4 && Known(v) ? HangSeh(d, false, 0) : static_cast<short>(-1);
    const bool loose = Loose(d, v, hang);
    if (loose) HangSeh(d, true, -1);
    const U64 r = g_orig(d, v, ent, a4, a5, a6, a7, a8, a9, a10, a11, a12);
    if (loose) HangSeh(d, true, hang);
    bool wanted = false;
    if (g_bad.load(std::memory_order_relaxed) > 4 || !WantSeh(d, v, ent, reinterpret_cast<unsigned char*>(a7), &wanted)) return r;
    Veh* w = Of(v, GetTickCount64());
    if (!w) return r;
    AcquireSRWLockShared(&w->l);
    const bool his = w->v.load(std::memory_order_relaxed) == reinterpret_cast<U64>(v);
    if (his && w->hn) MarkSeh(v, w->h, w->hn);
    if (his && wanted)
        for (int i = 0; i < w->n; ++i) if (w->r[i].d == d) { PutSeh(d, ent, reinterpret_cast<unsigned char*>(a7), w->r[i], *w); break; }
    ReleaseSRWLockShared(&w->l);
    return r;
}
bool Box(unsigned part, unsigned vehicle, float* o) {
    const mechfit::Part* p = mechfit::PartOf(part);
    const auto* e = std::end(mechfit::kIds);
    const auto* c = std::lower_bound(std::begin(mechfit::kIds), e, vehicle, [](const mechfit::IdCar& a, unsigned h) { return a.id < h; });
    if (!p || c == e || c->id != vehicle || mechfit::Owns(*p, c->car)) return false;
    const mechfit::Fit f = mechfit::Calc(*p, c->car);
    float a[3], b[3];
    for (int i = 0; i < 3; ++i) a[i] = f.S[i] * static_cast<float>(p->lo[i]) * 0.001f + f.M[i], b[i] = f.S[i] * static_cast<float>(p->hi[i]) * 0.001f + f.M[i];
    o[0] = a[0], o[1] = b[0], o[2] = -b[2], o[3] = -a[2], o[4] = a[1], o[5] = b[1];
    return true;
}
bool CarKnown(unsigned vehicle, bool* bike) {
    const auto* e = std::end(mechfit::kIds);
    const auto* c = std::lower_bound(std::begin(mechfit::kIds), e, vehicle, [](const mechfit::IdCar& a, unsigned h) { return a.id < h; });
    if (c == e || c->id != vehicle) return false;
    *bike = mechfit::Car(c->car).bike();
    return true;
}
bool OnBike(unsigned part, bool* bike) { const mechfit::Part* p = mechfit::PartOf(part); if (p) *bike = mechfit::Car(p->donor).bike(); return p != nullptr; }
bool TooBig(unsigned part, unsigned vehicle) {
    float b[6];
    if (part == 0xAE115261u) return true;
    if (!Box(part, vehicle, b)) return false;
    const auto* c = std::lower_bound(std::begin(mechfit::kIds), std::end(mechfit::kIds), vehicle, [](const mechfit::IdCar& a, unsigned h) { return a.id < h; });
    const mechfit::Car r(c->car);
    return b[1] - b[0] > 2.0f * r.hw() + 2.2f || b[3] - b[2] > r.zr() - r.zf() + 1.0f || b[5] - b[4] > r.top() - r.bot() + 1.0f || b[3] > 1.6f - r.zf() || b[2] < -r.zr() - 2.0f;
}
using GateFn = int (__fastcall*)(void* ent, unsigned char* comp, const unsigned char* rec);
using PairFn = void (__fastcall*)(unsigned char* comp, const unsigned char* rec, unsigned char on);
using AddFn = void (__fastcall*)(unsigned char* comp, const unsigned char* rec, unsigned char quiet, unsigned char links);
using GoFn = void (__fastcall*)(unsigned char* comp, unsigned id, unsigned char quiet);
using OutFn = void (__fastcall*)(U64* ctx, unsigned place);
GateFn g_gate = nullptr;
PairFn g_pairs = nullptr;
AddFn g_addPart = nullptr;
GoFn g_goPart = nullptr;
OutFn g_outPart = nullptr;
std::atomic<unsigned> g_opened{0}, g_stayed{0};
bool g_free = false;
bool Foreign(const unsigned char* comp, unsigned id) {
    const mechfit::Part* p = g_free ? mechfit::PartOf(id) : nullptr;
    if (!p) return false;
    const unsigned car = *reinterpret_cast<const unsigned*>(comp + 0x2E0);
    const auto* e = std::end(mechfit::kIds);
    const auto* c = std::lower_bound(std::begin(mechfit::kIds), e, car, [](const mechfit::IdCar& a, unsigned h) { return a.id < h; });
    return c != e && c->id == car && !mechfit::Owns(*p, c->car);
}
bool Open(unsigned char* comp, unsigned place) {
    if (place > 0x41F) return false;
    auto& w = reinterpret_cast<unsigned*>(comp + 0x3D0)[place >> 5];
    const unsigned bit = 1u << (place & 31);
    if (!(w & bit)) return false;
    w &= ~bit;
    return true;
}
int __fastcall GateHook(void* ent, unsigned char* comp, const unsigned char* rec) {
    if (comp && rec && Foreign(comp, *reinterpret_cast<const unsigned*>(rec + 0x20)) && Open(comp, *reinterpret_cast<const unsigned short*>(rec + 0x6C))) {
        const unsigned n = g_opened.fetch_add(1) + 1;
        if (n <= 12) {
            char b[120];
            std::snprintf(b, sizeof(b), "trainer: parts of other cars: %08X goes into a place that was locked (%u)", *reinterpret_cast<const unsigned*>(rec + 0x20), n);
            shvi::api()->log(b);
        }
    }
    return g_gate(ent, comp, rec);
}
void __fastcall PairHook(unsigned char* comp, const unsigned char* rec, unsigned char on) {
    if (comp && rec && Foreign(comp, *reinterpret_cast<const unsigned*>(rec + 0x20))) return;
    g_pairs(comp, rec, on);
}
void __fastcall AddPartHook(unsigned char* comp, const unsigned char* rec, unsigned char quiet, unsigned char links) {
    if (links && comp && rec && Foreign(comp, *reinterpret_cast<const unsigned*>(rec + 0x20))) links = 0;
    g_addPart(comp, rec, quiet, links);
}
thread_local int t_going = 0;
void __fastcall GoPartHook(unsigned char* comp, unsigned id, unsigned char quiet) {
    if (t_going && reinterpret_cast<unsigned char*>(_ReturnAddress()) == g_base + 0x03D1E459u) return;
    const int was = t_going;
    t_going = comp && Foreign(comp, id);
    g_goPart(comp, id, quiet);
    t_going = was;
}
void __fastcall OutPartHook(U64* ctx, unsigned place) {
    auto* comp = reinterpret_cast<unsigned char*>(ctx[1]);
    const unsigned n = comp ? *reinterpret_cast<const unsigned*>(comp + 0x304) : 0;
    const auto* const* a = comp ? *reinterpret_cast<const unsigned char* const* const*>(comp + 0x308) : nullptr;
    for (unsigned i = 0; a && i < n && n <= 512; ++i)
        if (a[i] && *reinterpret_cast<const unsigned short*>(a[i] + 0x6C) == place && Foreign(comp, *reinterpret_cast<const unsigned*>(a[i] + 0x20))) { Open(comp, place), g_stayed.fetch_add(1); return; }
    g_outPart(ctx, place);
}
void FreeInstall(unsigned char* base, unsigned long long size) {
    static constexpr unsigned char kGate[24] = {0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x28, 0x31, 0xC0, 0x4D, 0x85, 0xC0, 0x74, 0x7C, 0x48, 0x89, 0xD7, 0x41, 0x0F, 0xB7, 0x50, 0x6C};
    static constexpr unsigned char kPair[24] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x78, 0x40, 0x8A, 0xA9, 0xE9, 0x04, 0x00, 0x00, 0x4C};
    static constexpr unsigned char kAdd[24] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x81, 0xEC, 0x58, 0x04, 0x00, 0x00, 0x48, 0x89, 0xCE, 0x45, 0x89};
    static constexpr unsigned char kGo[24] = {0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x68, 0x48, 0x89, 0xCE, 0x48, 0x8B, 0x49, 0x08, 0x44, 0x89, 0xC3, 0x89, 0xD5};
    static constexpr unsigned char kOut[24] = {0x56, 0x57, 0x48, 0x83, 0xEC, 0x28, 0x48, 0x8B, 0x01, 0x41, 0x89, 0xD0, 0x48, 0x8B, 0x71, 0x08, 0x48, 0x8D, 0x7C, 0x24, 0x24, 0x48, 0x89, 0xF9};
    static constexpr unsigned char kSelf[7] = {0xE8, 0xA7, 0xFD, 0xFF, 0xFF, 0xEB, 0xC0};
    struct H { unsigned rva; const unsigned char* head; void* fn; void** orig; };
    const H hs[] = {{0x0031A5D0u, kGate, reinterpret_cast<void*>(&GateHook), reinterpret_cast<void**>(&g_gate)}, {0x05292F40u, kPair, reinterpret_cast<void*>(&PairHook), reinterpret_cast<void**>(&g_pairs)},
        {0x03D1E560u, kAdd, reinterpret_cast<void*>(&AddPartHook), reinterpret_cast<void**>(&g_addPart)}, {0x03D1E200u, kGo, reinterpret_cast<void*>(&GoPartHook), reinterpret_cast<void**>(&g_goPart)},
        {0x03D43500u, kOut, reinterpret_cast<void*>(&OutPartHook), reinterpret_cast<void**>(&g_outPart)}};
    bool same = g_base && size > 0x05292F80u && !std::memcmp(base + 0x03D1E454u, kSelf, sizeof(kSelf));
    for (const H& h : hs) same = same && !std::memcmp(base + h.rva, h.head, 24);
    int ok = 0;
    if (same) for (const H& h : hs) ok += MH_CreateHook(base + h.rva, h.fn, h.orig) == MH_OK && vyhook::On(base + h.rva) == MH_OK;
    g_free = ok == 5;
    shvi::api()->log(g_free ? "trainer: parts of other cars go by no rules of the game: ok" : same ? "trainer: parts of other cars go by no rules of the game: OFF, a hook is missing" : "trainer: parts of other cars go by no rules of the game: OFF, the game's code differs");
}
void Install(unsigned char* base, unsigned long long size) {
    static constexpr unsigned char kHead[19] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x81, 0xEC, 0x58, 0x01, 0x00, 0x00};
    static constexpr unsigned char kFind[32] = {0x56, 0x57, 0x48, 0x83, 0xEC, 0x28, 0x48, 0x8B, 0x41, 0x20, 0x8A, 0x80, 0x99, 0, 0, 0, 0x24, 0x07, 0x3C, 0x05, 0x75, 0x35, 0x48, 0x8B, 0x01, 0x89, 0xD6, 0x48, 0x89, 0xCF, 0xFF, 0x90};
    static constexpr unsigned char kMissing[36] = {0x31, 0xC0, 0x66, 0x83, 0xFA, 0xFF, 0x74, 0x21, 0x44, 0x0F, 0xB6, 0x81, 0x16, 0x0B, 0, 0, 0x41, 0x80, 0xE0, 0x20, 0x75, 0x13, 0x0F, 0xBF, 0xC2, 0xC1, 0xE8, 0x05, 0x8B, 0x84, 0x81, 0xA0, 0x02, 0, 0, 0x0F};
    if (size > 0x06514998u && !std::memcmp(base + 0x038A44E0u, kFind, sizeof(kFind)) && !std::memcmp(base + 0x04F480E0u, kMissing, sizeof(kMissing))) g_base = base;
    shvi::api()->log(g_base ? "trainer: pieces of the car a foreign part stands in for: ok" : "trainer: pieces of the car a foreign part stands in for: OFF, the game's code differs");
    static constexpr unsigned char kSkin[40] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x58, 0x0F, 0xB7, 0xAC, 0x24, 0xC0, 0x00, 0x00, 0x00, 0x44, 0x89, 0xC7, 0x44, 0x8B, 0x81, 0xD4, 0x01, 0x00, 0x00, 0x44, 0x0F, 0xB6, 0xA4, 0x24, 0xC8};
    static constexpr unsigned char kBone[25] = {0x56, 0x48, 0x83, 0xEC, 0x30, 0x44, 0x89, 0xC0, 0x48, 0x89, 0xD6, 0x4C, 0x8D, 0x44, 0x24, 0x2C, 0x89, 0xC2, 0xE8, 0x89, 0x5E, 0x00, 0x00, 0x84, 0xC0};
    static constexpr unsigned char kUp[47] = {0x4C, 0x8B, 0x41, 0x18, 0x8B, 0x81, 0xD0, 0x01, 0x00, 0x00, 0x48, 0x81, 0xC1, 0x98, 0x01, 0x00, 0x00, 0x45, 0x31, 0xC9, 0x49, 0x83, 0xC0, 0x40, 0x39, 0xD0, 0x4C, 0x0F, 0x4E, 0xC1, 0x44, 0x0F, 0x4E, 0xC8, 0x49, 0x8B, 0x00, 0x44, 0x29, 0xCA, 0x48, 0x63, 0xCA, 0x0F, 0xBF, 0x04, 0x48};
    if (g_base && !std::memcmp(base + 0x04E332B0u, kSkin, sizeof(kSkin)) && !std::memcmp(base + 0x0006E840u, kBone, sizeof(kBone)) && !std::memcmp(base + 0x04DA5A50u, kUp, sizeof(kUp)))
        if (MH_CreateHook(base + 0x04E332B0u, reinterpret_cast<void*>(&SkinHook), reinterpret_cast<void**>(&g_skinOrig)) != MH_OK || vyhook::On(base + 0x04E332B0u) != MH_OK) g_skinOrig = nullptr;
    shvi::api()->log(g_skinOrig ? "trainer: pieces modelled into the body: ok" : "trainer: pieces modelled into the body: OFF, the game's code differs");
    FreeInstall(base, size);
    bool ok = false;
    if (size > 0x06514998u && !std::memcmp(base + 0x001F1940u, kHead, sizeof(kHead))) {
        auto* slot = reinterpret_cast<void* volatile*>(base + 0x06514990u);
        DWORD old = 0;
        if (*slot == base + 0x001F1940u && VirtualProtect(const_cast<void**>(slot), 8, PAGE_READWRITE, &old)) {
            g_orig = reinterpret_cast<Fn>(base + 0x001F1940u);
            InterlockedExchangePointer(slot, reinterpret_cast<void*>(&Hook));
            VirtualProtect(const_cast<void**>(slot), 8, old, &old);
            wardhook::partBox = &Box, ok = true;
        }
    }
    shvi::api()->log(ok ? "trainer: parts of other cars are fitted to the car: ok" : "trainer: parts of other cars are fitted to the car: OFF, the game's code differs");
}
}
