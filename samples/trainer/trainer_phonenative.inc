namespace phonenative {
inline void Log(const char* m) { if (shvi::api() && shvi::api()->log) shvi::api()->log(m); }

constexpr std::uint32_t Joaat(const char* s, bool lower) {
    std::uint32_t h = 0;
    for (; *s; ++s) {
        unsigned char b = static_cast<unsigned char>(*s);
        if (lower && b >= 'A' && b <= 'Z') b = static_cast<unsigned char>(b + 32);
        h += b, h += h << 10, h ^= h >> 6;
    }
    h += h << 3, h ^= h >> 11, h += h << 15;
    return h;
}
constexpr bool IsHash(std::uint32_t h, const char* s) { return h == Joaat(s, true) || h == Joaat(s, false); }

constexpr std::uint32_t kChanPhone = 0xC44A10D7u;
constexpr std::uint32_t kAppMessages = 0xDE4C1007u, kAppCamera = 0x25584DB6u, kAppRed = 0x6EAF6B7Du;
constexpr std::uint32_t kStockApps[9] = {kAppMessages, 0xDAAF4950u, kAppCamera, 0x1A7E17BCu, 0x590C3B27u, kAppRed, 0x5E18DE2Bu, 0xC55F9698u, 0xA4FEB6F7u};

struct Tile { std::uint32_t id, label; unsigned long long tex; const char* name; int app; };
constexpr int kTiles = 2;
const Tile kTile[kTiles] = {
    {Joaat("APP_RADARPLUS_VYNE", true), Joaat("CT_RADARPLUS_VYNE", true), 0x5659524144520001ull, "Radar+", 1},
    {Joaat("APP_AUTOVY_VYNE", true), Joaat("CT_AUTOVY_VYNE", true), 0x5659415554560001ull, "AUTOVY", 2},
};

constexpr std::uint32_t kPostEvent = 0x1B96760u, kEnumColl = 0x1542330u, kGetCount = 0x100C980u, kGetItem = 0x5728D80u,
                        kResolveText = 0x0B853B0u, kCopyProp = 0x22E80F0u, kImgState = 0x13B8880u, kImgApply = 0x22CABB0u,
                        kLoadTiled = 0x4037A10u;
constexpr std::uint32_t kSyncTransform = 0x0593C00u, kParentOrigin = 0x0593E40u, kApplySfTiled = 0x2317320u, kClearPending = 0x10DA5F0u,
                        kCreateGfxImage = 0x4036F20u, kInitTexDesc = 0x501F4A0u, kCreateTexture = 0x5204E60u, kGetManagedObj = 0x100B6D0u;

struct UiEv { std::uint32_t type; std::int32_t i; std::uint32_t hash, pad0, container, pad1; };
struct Delegate { void* ctx; const void* invoke; const void* copy; const void* dtor; };

using PostFn = std::uint64_t(__fastcall*)(void*, std::uint32_t, const UiEv*);
using EnumFn = std::uint64_t(__fastcall*)(std::uint32_t, void*, const Delegate*);
using CountFn = std::uint32_t(__fastcall*)(void*);
using ItemFn = void(__fastcall*)(std::uint32_t, void*, std::uint32_t, const Delegate*);
using TextFn = const char*(__fastcall*)(void*, std::uint32_t);
using CopyFn = std::uint64_t(__fastcall*)(void*, void*, void*, std::uint32_t);
using StateFn = std::uint64_t(__fastcall*)(void*);
using ApplyFn = void(__fastcall*)(void*, void*, std::uint64_t, std::uint32_t, std::uint64_t, std::uint8_t);
using LoadFn = void*(__fastcall*)(void*, void*, std::uint64_t, const float*);
using SyncFn = void(__fastcall*)(void*, void*, std::uint8_t);
using OriginFn = void(__fastcall*)(void*, float*);
using SfTiledFn = void(__fastcall*)(void*, std::uint64_t, const float*, const void*, std::uint8_t);
using ClearFn = void(__fastcall*)(void*);
using GfxImgFn = void*(__fastcall*)(void*, void*, std::uint32_t, std::uint32_t, std::uint32_t, void*, const float*);
using DescFn = void(__fastcall*)(unsigned char*, std::uint8_t, std::uint16_t, std::uint16_t, std::uint8_t, std::uint8_t, std::uint8_t, std::uint16_t, std::uint8_t);
struct alignas(16) TexInit { const unsigned char* pixels; std::uint64_t reserved; void* gpuMem; std::uint64_t gpuSize; std::uint32_t pad0; std::uint8_t pad1, pad2[3]; };
using TexFn = void*(__fastcall*)(std::uint64_t, const unsigned char*, std::uint32_t, std::uint32_t, const TexInit*, std::uint32_t, std::uint8_t,
                                 const unsigned char*, const std::uint32_t*, void*);
using ManagedObjFn = void*(__fastcall*)(void*);

unsigned char* g_base = nullptr;
PostFn oPost; EnumFn oEnum; CountFn oCount; ItemFn oItem; TextFn oText; CopyFn oCopy; StateFn oState; ApplyFn oApply; LoadFn oLoad;
std::atomic<int> g_installed{0};

std::atomic<int> g_focused{0};
std::atomic<std::uint32_t> g_lastStock{0};
alignas(16) unsigned char g_wrap[kTiles][128], g_data[kTiles][128];
std::atomic<unsigned long long> g_wrapMt{0};
std::atomic<bool> g_ready{false}, g_ofRed{false};
std::atomic<unsigned long long> g_listColl{0};
std::atomic<std::uint32_t> g_realCount{0};
std::atomic<unsigned long long> g_iconOff{0};
std::atomic<void*> g_iconTex[kTiles] = {};
std::mutex g_iconLock;

int TileOfTex(std::uint64_t t) { for (int i = 0; i < kTiles; ++i) if (kTile[i].tex == t) return i; return -1; }
const Tile* Focused() { const int f = g_focused.load(); return f >= 1 && f <= kTiles ? &kTile[f - 1] : nullptr; }

bool Readable(std::uint64_t a, std::size_t n) {
    if (a < 0x10000 || a > 0x7FFFFFFF0000ull || (a & 3)) return false;
    MEMORY_BASIC_INFORMATION mbi{};
    if (!VirtualQuery(reinterpret_cast<void*>(a), &mbi, sizeof(mbi)) || mbi.State != MEM_COMMIT) return false;
    if (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD)) return false;
    if (!(mbi.Protect & (PAGE_READONLY | PAGE_READWRITE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE))) return false;
    return a + n <= reinterpret_cast<std::uint64_t>(mbi.BaseAddress) + mbi.RegionSize;
}
bool Stock(std::uint32_t w) { for (std::uint32_t s : kStockApps) if (s == w) return true; return false; }

void CloneTile(void* elem) {
    const std::uint64_t e = reinterpret_cast<std::uint64_t>(elem);
    if (!Readable(e, 96) || g_ofRed.load()) return;
    const auto* words = reinterpret_cast<const std::uint32_t*>(elem);
    const auto* qwords = reinterpret_cast<const std::uint64_t*>(elem);
    for (int wi = 0; wi < 24; ++wi) {
        if (!Stock(words[wi])) continue;
        const bool red = words[wi] == kAppRed;
        if (!g_ready.load() || red) {
            for (int i = 0; i < kTiles; ++i) {
                std::memcpy(g_wrap[i], elem, 96);
                *reinterpret_cast<std::uint32_t*>(g_wrap[i] + wi * 4) = kTile[i].id;
            }
            g_wrapMt = qwords[0], g_ready = true;
            if (red) g_ofRed = true;
        }
        return;
    }
    for (int qi = 1; qi < 12; ++qi) {
        const std::uint64_t child = qwords[qi];
        if (!Readable(child, 96)) continue;
        const auto* cw = reinterpret_cast<const std::uint32_t*>(child);
        for (int wi = 0; wi < 24; ++wi) {
            if (!Stock(cw[wi])) continue;
            const bool red = cw[wi] == kAppRed;
            if (!g_ready.load() || red) {
                for (int i = 0; i < kTiles; ++i) {
                    unsigned char* d = g_data[i];
                    std::memcpy(d, reinterpret_cast<const void*>(child), 96);
                    *reinterpret_cast<std::uint32_t*>(d + wi * 4) = kTile[i].id;
                    if (wi * 4 == 0x08) {
                        *reinterpret_cast<std::uint32_t*>(d + 0x0C) = kTile[i].label;
                        *reinterpret_cast<std::uint64_t*>(d + 0x10) = kTile[i].tex;
                        d[0x18] = 0, d[0x19] = 1;
                    }
                    std::memcpy(g_wrap[i], elem, 96);
                    *reinterpret_cast<std::uint64_t*>(g_wrap[i] + qi * 8) = reinterpret_cast<std::uint64_t>(d);
                }
                g_wrapMt = qwords[0], g_ready = true;
                if (red) g_ofRed = true;
            }
            return;
        }
    }
}

struct EnumState { Delegate orig; bool phone; void* lastType; int count, lastRet; };
struct ItemState { Delegate orig; };
void __fastcall ProxyNoop(void*) {}
void __fastcall ProxyCopy(void** dst, void* const* src) { if (dst && src) *dst = *src; }
int CallEnumCb(const Delegate& cb, void* type, int idx, void* elem) {
    if (!cb.ctx) return reinterpret_cast<int(__fastcall*)(void*, int, void*)>(const_cast<void*>(cb.invoke))(type, idx, elem);
    return reinterpret_cast<int(__fastcall*)(void*, void*, int, void*)>(const_cast<void*>(cb.invoke))(cb.ctx, type, idx, elem);
}
void CallItemCb(const Delegate& cb, void* type, void* elem) {
    if (!cb.ctx) reinterpret_cast<void(__fastcall*)(void*, void*)>(const_cast<void*>(cb.invoke))(type, elem);
    else reinterpret_cast<void(__fastcall*)(void*, void*, void*)>(const_cast<void*>(cb.invoke))(cb.ctx, type, elem);
}
void __fastcall ProxyItem(void* st, void* type, void* elem) {
    CloneTile(elem);
    CallItemCb(static_cast<ItemState*>(st)->orig, type, elem);
}
int __fastcall ProxyEnum(void* st, void* type, int idx, void* elem) {
    auto* s = static_cast<EnumState*>(st);
    s->lastType = type, s->count = idx + 1;
    if (s->phone && idx >= 0) CloneTile(elem);
    return s->lastRet = CallEnumCb(s->orig, type, idx, elem);
}

bool (*g_postPre)(std::uint32_t chan, const std::uint32_t* ev) = nullptr;
std::atomic<bool> g_phonePost{false};
std::uint64_t __fastcall HPost(void* mgr, std::uint32_t chan, const UiEv* ev) {
    if (chan == kChanPhone && ev) {
        UiEv e = *ev;
        const bool exitEv = IsHash(e.hash, "EXIT") || IsHash(e.hash, "TEMP_EXIT_SCREEN");
        if (phoneapp::appOpen.load()) {
            if (exitEv) phoneapp::exitReq = 1;
            return 1;
        }
        for (int i = 0; i < kTiles; ++i) {
            if (kTile[i].id != e.hash) continue;
            g_focused = i + 1;
            constexpr std::uint32_t kAppSecond = 0xDAAF4950u;
            const bool msg = g_lastStock.load() == kAppMessages;
            g_lastStock = msg ? kAppSecond : kAppMessages;
            UiEv x = e;
            x.hash = msg ? kAppSecond : kAppMessages, x.i = msg ? 1 : 0;
            phoneapp::focusedTile = kTile[i].app;
            return oPost(mgr, chan, &x);
        }
        if (IsHash(e.hash, "LaunchFocusedApp")) {
            if (const Tile* t = Focused()) { phoneapp::launch = t->app; return 1; }
        } else if (e.hash && !exitEv) {
            g_focused = 0, g_lastStock = e.hash, phoneapp::focusedTile = 0;
        }
    }
    return oPost(mgr, chan, ev);
}
std::uint64_t __fastcall HPostHub(void* mgr, std::uint32_t chan, const UiEv* ev) {
    if (g_postPre && ev && g_postPre(chan, reinterpret_cast<const std::uint32_t*>(ev))) return 1;
    if (g_phonePost.load()) return HPost(mgr, chan, ev);
    return oPost(mgr, chan, ev);
}
int g_postHooked = 0;
bool EnsurePostHook(unsigned char* base) {
    if (g_postHooked) return g_postHooked > 0;
    static const unsigned char want[] = {0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x81,0xEC,0x78,0x01,0x00,0x00};
    MH_Initialize();
    g_postHooked = std::memcmp(base + kPostEvent, want, sizeof(want)) == 0 &&
                   MH_CreateHook(base + kPostEvent, reinterpret_cast<void*>(&HPostHub), reinterpret_cast<void**>(&oPost)) == MH_OK &&
                   MH_EnableHook(base + kPostEvent) == MH_OK ? 1 : -1;
    return g_postHooked > 0;
}
std::uint32_t __fastcall HCount(void* p) {
    const std::uint32_t real = oCount(p);
    if (!p || !real) return real;
    auto* obj = static_cast<unsigned char*>(p) - 0xE8;
    const std::uint32_t len = *reinterpret_cast<const std::uint32_t*>(obj + 0xE0);
    const std::uint32_t p0 = len >= 1 ? *reinterpret_cast<const std::uint32_t*>(obj + 0x20) : 0;
    if (!IsHash(p0, "UiHomeScreenApp")) return real;
    const auto* vt = *reinterpret_cast<const std::uint64_t* const*>(obj);
    std::uint32_t leaf = 0;
    if (vt) reinterpret_cast<void(__fastcall*)(void*, std::uint32_t*)>(vt[0x78 / 8])(obj, &leaf);
    if (!IsHash(leaf, "_homeScreenDynamicAppList")) return real;
    void* coll = reinterpret_cast<ManagedObjFn>(g_base + kGetManagedObj)(obj);
    if (!coll) return real;
    g_listColl = reinterpret_cast<unsigned long long>(coll);
    if (g_realCount.exchange(real) != real) {
        char b[96];
        std::snprintf(b, sizeof(b), "phonenative: home screen has %u tiles of its own, +%d VYNE", real, kTiles);
        Log(b);
    }
    return real + kTiles;
}
void __fastcall HItem(std::uint32_t dom, void* list, std::uint32_t idx, const Delegate* cb) {
    const unsigned long long coll = g_listColl.load();
    if (coll && reinterpret_cast<unsigned long long>(list) == coll && cb) {
        const std::uint32_t real = g_realCount.load();
        const Delegate orig = *cb;
        if (idx >= real && idx - real < static_cast<std::uint32_t>(kTiles) && g_ready.load()) {
            CallItemCb(orig, reinterpret_cast<void*>(g_wrapMt.load()), g_wrap[idx - real]);
            return;
        }
        ItemState st{orig};
        const Delegate proxy{&st, reinterpret_cast<const void*>(&ProxyItem), reinterpret_cast<const void*>(&ProxyCopy), reinterpret_cast<const void*>(&ProxyNoop)};
        oItem(dom, list, idx, &proxy);
        return;
    }
    oItem(dom, list, idx, cb);
}
std::uint64_t __fastcall HEnum(std::uint32_t dom, void* coll, const Delegate* cb) {
    if (!coll || !cb) return oEnum(dom, coll, cb);
    const unsigned long long pc = g_listColl.load();
    const bool phone = pc && reinterpret_cast<unsigned long long>(coll) == pc;
    EnumState st{*cb, phone, nullptr, 0, 0};
    const Delegate proxy{&st, reinterpret_cast<const void*>(&ProxyEnum), reinterpret_cast<const void*>(&ProxyCopy), reinterpret_cast<const void*>(&ProxyNoop)};
    const std::uint64_t r = oEnum(dom, coll, &proxy);
    if (phone && st.lastRet != 1 && st.lastType && g_ready.load())
        for (int i = 0; i < kTiles; ++i)
            if (CallEnumCb(st.orig, st.lastType, st.count + i, g_wrap[i]) == 1) break;
    return r;
}
const char* __fastcall HText(void* t, std::uint32_t flag) {
    if (t) {
        const std::uint32_t label = *reinterpret_cast<const std::uint32_t*>(static_cast<unsigned char*>(t) + 0x198);
        for (const Tile& x : kTile) if (x.label == label) return x.name;
        if (label == Joaat("CT_TEXTS", true) || label == Joaat("CT_CAMERA", true))
            if (const Tile* f = Focused()) return f->name;
    }
    return oText(t, flag);
}
std::uint64_t __fastcall HCopy(void* src, void* p2, void* dst, std::uint32_t flags) {
    const Tile* f = Focused();
    if (f && src) {
        const auto* vt = *reinterpret_cast<const std::uint64_t* const*>(src);
        if (vt) {
            std::uint32_t leaf = 0;
            reinterpret_cast<void(__fastcall*)(void*, std::uint32_t*)>(vt[0x78 / 8])(src, &leaf);
            if (IsHash(leaf, "_appHomeScreenFocusedAppLabel")) {
                auto* ptr = reinterpret_cast<std::uint32_t*>(reinterpret_cast<void*(__fastcall*)(void*)>(vt[0x50 / 8])(src));
                const std::size_t size = reinterpret_cast<std::size_t(__fastcall*)(void*)>(vt[0x58 / 8])(src);
                if (size == 4 && ptr) {
                    const std::uint32_t old = *ptr;
                    *ptr = f->label;
                    const std::uint64_t r = oCopy(src, p2, dst, flags);
                    *ptr = old;
                    return r;
                }
            }
        }
    }
    return oCopy(src, p2, dst, flags);
}
std::uint64_t __fastcall HState(void* img) {
    if (img) {
        auto* b = static_cast<unsigned char*>(img);
        if (TileOfTex(*reinterpret_cast<const std::uint64_t*>(b + 0x198)) >= 0) {
            auto* wh = reinterpret_cast<float*>(b + 0x118);
            if (wh[0] <= 0.0f && wh[1] <= 0.0f) wh[0] = wh[1] = 128.0f;
            return 4;
        }
    }
    return oState(img);
}
void __fastcall HApply(void* img, void* sf, std::uint64_t txd, std::uint32_t tex, std::uint64_t tiled, std::uint8_t flag) {
    if (img && TileOfTex(tiled) >= 0) {
        auto* b = static_cast<unsigned char*>(img);
        const float* size = reinterpret_cast<const float*>(b + 0x118);
        float origin[2] = {};
        reinterpret_cast<OriginFn>(g_base + kParentOrigin)(img, origin);
        auto* pos = reinterpret_cast<float*>(b + 0x120);
        const float rx = pos[0] - origin[0], ry = pos[1] - origin[1];
        const unsigned long long c = g_iconOff.load();
        float ox, oy;
        if (c) {
            const std::uint32_t lo = static_cast<std::uint32_t>(c), hi = static_cast<std::uint32_t>(c >> 32);
            std::memcpy(&ox, &lo, 4), std::memcpy(&oy, &hi, 4);
        } else if (rx > 10.0f && ry > 10.0f) ox = rx * (8.0f / 72.0f), oy = ry * (8.0f / 72.0f);
        else ox = rx, oy = ry;
        pos[0] = origin[0] + ox, pos[1] = origin[1] + oy;
        b[0x14C] |= 0x02;
        reinterpret_cast<SyncFn>(g_base + kSyncTransform)(img, sf, 1);
        const void* rect = b[0x1A8] ? static_cast<const void*>(b + 0x1AC) : nullptr;
        reinterpret_cast<SfTiledFn>(g_base + kApplySfTiled)(sf, tiled, size, rect, flag == 2 ? 1 : 0);
        reinterpret_cast<ClearFn>(g_base + kClearPending)(img);
        b[0x1A2] = 1;
        return;
    }
    if (tiled && img && !g_iconOff.load()) {
        auto* b = static_cast<unsigned char*>(img);
        const float* size = reinterpret_cast<const float*>(b + 0x118);
        if (std::fabs(size[0] - 128.0f) < 0.5f && std::fabs(size[1] - 128.0f) < 0.5f) {
            const float* pos = reinterpret_cast<const float*>(b + 0x120);
            float origin[2] = {};
            reinterpret_cast<OriginFn>(g_base + kParentOrigin)(img, origin);
            const float ox = pos[0] - origin[0], oy = pos[1] - origin[1];
            if (ox > 0.5f && ox < 20.0f && oy > 0.5f && oy < 20.0f) {
                std::uint32_t lo, hi;
                std::memcpy(&lo, &ox, 4), std::memcpy(&hi, &oy, 4);
                g_iconOff = static_cast<unsigned long long>(lo) | (static_cast<unsigned long long>(hi) << 32);
            }
        }
    }
    oApply(img, sf, txd, tex, tiled, flag);
}

constexpr int kIcon = 256;
constexpr float kRadius = 122.0f;
struct C3 { float r, g, b; };
C3 RadarColour(float x, float y) {
    const C3 bg{0.05f, 0.07f, 0.06f}, green{0.24f, 0.88f, 0.55f}, dim{0.10f, 0.42f, 0.27f};
    const float d = std::sqrt(x * x + y * y);
    for (float r : {34.0f, 68.0f, 102.0f}) if (std::fabs(d - r) < 3.2f) return dim;
    if (std::fabs(x) < 2.2f && d < 104.0f) return dim;
    if (std::fabs(y) < 2.2f && d < 104.0f) return dim;
    const float a = std::atan2(x, -y);
    if (d < 104.0f && a > 0.0f && a < 0.9f) { const float t = a / 0.9f; return C3{bg.r + (green.r - bg.r) * t * 0.55f, bg.g + (green.g - bg.g) * t * 0.55f, bg.b + (green.b - bg.b) * t * 0.55f}; }
    if (d < 104.0f && std::fabs(a - 0.9f) < 0.03f) return green;
    for (auto [bx, by] : {std::pair<float, float>{38.0f, -52.0f}, {-46.0f, 30.0f}}) if ((x - bx) * (x - bx) + (y - by) * (y - by) < 81.0f) return green;
    if (d < 7.0f) return C3{1.0f, 1.0f, 1.0f};
    return bg;
}
C3 AutovyColour(float x, float y) {
    const C3 bg{0.05f, 0.06f, 0.05f}, white{1.0f, 1.0f, 1.0f}, green{0.24f, 0.88f, 0.55f};
    const float d = std::sqrt(x * x + y * y);
    const float a = std::atan2(x, -y);
    const float y2 = y - 12.0f, d2 = std::sqrt(x * x + y2 * y2), a2 = std::atan2(x, -y2);
    if (std::fabs(d2 - 78.0f) < 8.0f && std::fabs(a2) < 2.2f) return a2 > 1.1f ? green : white;
    for (int k = -4; k <= 4; ++k) {
        const float ta = k * 0.5f;
        const float px = std::sin(ta), py = -std::cos(ta);
        const float along = x * px + y2 * py, across = std::fabs(x * py - y2 * px);
        if (across < 2.6f && along > 52.0f && along < 64.0f) return white;
    }
    const float na = 0.85f, nx = std::sin(na), ny = -std::cos(na);
    const float along = x * nx + y2 * ny, across = std::fabs(x * ny - y2 * nx);
    if (along > -6.0f && along < 66.0f && across < 4.5f - along * 0.04f) return green;
    if (d2 < 11.0f) return white;
    (void)d, (void)a;
    return bg;
}
std::vector<unsigned char> DrawIcon(int which) {
    std::vector<unsigned char> px(static_cast<std::size_t>(kIcon) * kIcon * 4, 0);
    constexpr int S = 4;
    for (int py = 0; py < kIcon; ++py)
        for (int pxl = 0; pxl < kIcon; ++pxl) {
            float sr = 0, sg = 0, sb = 0;
            int inside = 0;
            for (int s = 0; s < S * S; ++s) {
                const float x = pxl + ((s % S) + 0.5f) / S - kIcon / 2.0f, y = py + ((s / S) + 0.5f) / S - kIcon / 2.0f;
                if (x * x + y * y > kRadius * kRadius) continue;
                const C3 c = which == 0 ? RadarColour(x, y) : AutovyColour(x, y);
                sr += c.r, sg += c.g, sb += c.b, ++inside;
            }
            unsigned char* o = &px[(static_cast<std::size_t>(py) * kIcon + pxl) * 4];
            if (!inside) continue;
            o[0] = static_cast<unsigned char>(sr / inside * 255.0f + 0.5f);
            o[1] = static_cast<unsigned char>(sg / inside * 255.0f + 0.5f);
            o[2] = static_cast<unsigned char>(sb / inside * 255.0f + 0.5f);
            o[3] = static_cast<unsigned char>(inside * 255 / (S * S));
        }
    return px;
}
void* IconTexture(int tile) {
    if (void* t = g_iconTex[tile].load()) return t;
    std::lock_guard<std::mutex> g(g_iconLock);
    if (void* t = g_iconTex[tile].load()) return t;
    static std::vector<unsigned char> pixels[kTiles];
    pixels[tile] = DrawIcon(tile);
    unsigned char desc[16] = {}, zero[16] = {};
    reinterpret_cast<DescFn>(g_base + kInitTexDesc)(desc, 0x1C, kIcon, kIcon, 1, 0, 0xFF, 1, 1);
    TexInit init{pixels[tile].data(), 0, nullptr, 0, 0, 0, {}};
    void* tex = reinterpret_cast<TexFn>(g_base + kCreateTexture)(0, desc, 1, 2, &init, 8, 0, zero, nullptr, nullptr);
    if (tex) g_iconTex[tile] = tex;
    char b[96];
    std::snprintf(b, sizeof(b), "phonenative: %s icon texture %s", kTile[tile].name, tex ? "made" : "NOT made");
    Log(b);
    return tex;
}
void* IconSeh(int tile) {
    __try { return IconTexture(tile); } __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
}
void* __fastcall HLoad(void* loader, void* req, std::uint64_t tiled, const float* rect) {
    const int t = TileOfTex(tiled);
    if (t >= 0 && loader && req && rect) {
        if (void* tex = IconSeh(t)) {
            void* mgr = *reinterpret_cast<void* const*>(static_cast<unsigned char*>(loader) + 0x18);
            const std::uint32_t flags = *reinterpret_cast<const std::uint32_t*>(static_cast<unsigned char*>(req) + 0x10);
            const float r[4] = {rect[0], rect[1], rect[2], rect[3]};
            return reinterpret_cast<GfxImgFn>(g_base + kCreateGfxImage)(mgr, tex, 0, flags, 0x3FFFFF, nullptr, r);
        }
    }
    return oLoad(loader, req, tiled, rect);
}

void Install(unsigned char* base) {
    if (g_installed.load()) return;
    g_base = base;
    struct H { const char* name; std::uint32_t rva; const char* bytes; void* det; void** orig; };
    const H hs[] = {
        {"EnumerateCollection", kEnumColl, "41574156415541545657555348 81EC28010000", reinterpret_cast<void*>(&HEnum), reinterpret_cast<void**>(&oEnum)},
        {"GetItemAt", kGetItem, "4157415656575553 4881ECC80000004C8B32", reinterpret_cast<void*>(&HItem), reinterpret_cast<void**>(&oItem)},
        {"ResolveLocalizedText", kResolveText, "5657 4883EC28488BB99001000041 89D0", reinterpret_cast<void*>(&HText), reinterpret_cast<void**>(&oText)},
        {"CopyPropToUi", kCopyProp, "41574156415541545657555348 81EC88000000", reinterpret_cast<void*>(&HCopy), reinterpret_cast<void**>(&oCopy)},
        {"UIImage GetLoadState", kImgState, "565753 4883EC304889CE488DB970010000", reinterpret_cast<void*>(&HState), reinterpret_cast<void**>(&oState)},
        {"UIImage ApplyTexture", kImgApply, "41574156415541545657555348 83EC48", reinterpret_cast<void*>(&HApply), reinterpret_cast<void**>(&oApply)},
        {"LoadTiledTexture", kLoadTiled, "4156565753 4883EC584889CF4C89C1", reinterpret_cast<void*>(&HLoad), reinterpret_cast<void**>(&oLoad)},
        {"GetCount", kGetCount, "565753 4883EC30488D9918FFFFFF4889CE", reinterpret_cast<void*>(&HCount), reinterpret_cast<void**>(&oCount)},
    };
    char b[200];
    for (const H& h : hs) {
        unsigned char want[32];
        int n = 0;
        for (const char* p = h.bytes; *p && n < 32;) {
            if (*p == ' ') { ++p; continue; }
            auto hex = [](char c) { return c <= '9' ? c - '0' : (c | 32) - 'a' + 10; };
            want[n++] = static_cast<unsigned char>(hex(p[0]) * 16 + hex(p[1]));
            p += 2;
        }
        if (std::memcmp(base + h.rva, want, static_cast<std::size_t>(n)) != 0) {
            std::snprintf(b, sizeof(b), "phonenative: %s at +0x%X is not the known code (other game build, or hooked already: is uilog.asi in?) - phone tiles off", h.name, h.rva);
            Log(b);
            g_installed = -1;
            return;
        }
    }
    if (!EnsurePostHook(base)) { Log("phonenative: the UI event poster could not be hooked - phone tiles off"); g_installed = -1; return; }
    MH_Initialize();
    int ok = 0;
    for (const H& h : hs) {
        if (MH_CreateHook(base + h.rva, h.det, h.orig) != MH_OK || MH_EnableHook(base + h.rva) != MH_OK) {
            std::snprintf(b, sizeof(b), "phonenative: hook %s FAILED after %d placed (those pass the game's own way)", h.name, ok);
            Log(b);
            g_installed = -1;
            return;
        }
        ++ok;
    }
    g_installed = 1;
    g_phonePost = true;
    phoneapp::nativeTiles = 1;
    Log("phonenative: 9 hooks on (poster shared) - RADAR+ and AUTOVY are tiles on the phone's home screen (next time the phone is taken out)");
}

}
