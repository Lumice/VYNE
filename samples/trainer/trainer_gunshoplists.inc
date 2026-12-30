static constexpr std::uint32_t kGsShop = 0x15812A9Bu, kGsMod = 0x782D43DBu, kGsAll = 0xE7D23526u;
static std::atomic<const std::vector<unsigned>*> g_gsIds{nullptr};
static std::atomic<unsigned> g_gsDonor{0};
static std::atomic<const std::vector<unsigned>*> g_gsGuns{nullptr};
static bool GunShopGun(unsigned id) {
    const auto* v = g_gsGuns.load(std::memory_order_acquire);
    return v && std::binary_search(v->begin(), v->end(), id);
}
static bool GunShopItem(unsigned id) {
    if (!wardhook::gunShop.load(std::memory_order_relaxed)) return false;
    const auto* v = g_gsIds.load(std::memory_order_acquire);
    return v && std::binary_search(v->begin(), v->end(), id);
}
using GsRow = std::array<unsigned char, 0x18>;
struct GsKept { CatNode* n; CatNode own, full; };
static std::vector<GsKept> g_gsKept;
static std::vector<KeptCost> g_gsCosts;
static void GsMounted(const unsigned char* e, int depth, std::unordered_set<std::uint32_t>& out) {
    const std::uint32_t n = *reinterpret_cast<const std::uint32_t*>(e + 0x20);
    const unsigned char* k = *reinterpret_cast<const unsigned char* const*>(e + 0x28);
    if (depth > 5 || !k || !n || n > 64 || !Readable(k, n * 8u)) return;
    const std::uint64_t first = *reinterpret_cast<const std::uint64_t*>(k);
    const bool list = first > 0xFFFFFFFFull && first < 0x800000000000ull && !(first & 7) && Readable(reinterpret_cast<const void*>(first), 0x30);
    if (!list && !Readable(k, n * 0x30u)) return;
    for (std::uint32_t i = 0; i < n; ++i) {
        const unsigned char* c = list ? *reinterpret_cast<const unsigned char* const*>(k + i * 8u) : k + i * 0x30u;
        if (list && (!c || !Readable(c, 0x30))) continue;
        if (const std::uint32_t h = *reinterpret_cast<const std::uint32_t*>(c)) out.insert(h);
        GsMounted(c, depth + 1, out);
    }
}
static bool GsCash(const unsigned char* rows, unsigned n) {
    if (!rows || !n || n > 16 || !Readable(rows, n * 48u)) return false;
    for (unsigned i = 0; i < n; ++i) if (*reinterpret_cast<const std::uint32_t*>(rows + i * 48u) == 0xC96FEC6Bu) return true;
    return false;
}
static int GunShopBundle(unsigned id, unsigned* out, int max) {
    static constexpr unsigned char kCheck[7] = {0x48, 0x8B, 0x0D, 0x28, 0x76, 0xCE, 0x07};
    const unsigned char* db = std::memcmp(g_base + 0x02ED2479u, kCheck, 7) == 0 ? *reinterpret_cast<unsigned char* const*>(g_base + 0x0ABB9AA8u) : nullptr;
    const unsigned char* b = db && Readable(db, 0x58) ? *reinterpret_cast<const unsigned char* const*>(db + 0x18) : nullptr;
    const std::size_t nb = b ? *reinterpret_cast<const std::uint16_t*>(db + 0x20) : 0;
    if (!nb || !Readable(b, nb * 0x40)) return 0;
    std::unordered_set<std::uint32_t> all, done;
    std::vector<std::uint32_t> todo{id};
    for (int depth = 0; depth < 3 && !todo.empty(); ++depth) {
        std::vector<std::uint32_t> more;
        for (const std::uint32_t want : todo) {
            if (!done.insert(want).second) continue;
            std::size_t lo = 0, hi = nb;
            while (lo < hi) { const std::size_t m = (lo + hi) / 2; if (*reinterpret_cast<const std::uint32_t*>(b + m * 0x40) < want) lo = m + 1; else hi = m; }
            if (lo >= nb || *reinterpret_cast<const std::uint32_t*>(b + lo * 0x40) != want) continue;
            const unsigned char* it = *reinterpret_cast<const unsigned char* const*>(b + lo * 0x40 + 0x20);
            const std::size_t n = *reinterpret_cast<const std::uint16_t*>(b + lo * 0x40 + 0x28);
            if (!it || !n || n > 64 || !Readable(it, n * 0x30)) continue;
            for (std::size_t q = 0; q < n; ++q) {
                std::unordered_set<std::uint32_t> on;
                GsMounted(it + q * 0x30, 0, on);
                on.insert(*reinterpret_cast<const std::uint32_t*>(it + q * 0x30));
                for (const std::uint32_t h : on) if (h && all.insert(h).second) more.push_back(h);
            }
        }
        todo = std::move(more);
    }
    int k = 0;
    for (const std::uint32_t h : all) if (k < max) out[k++] = h;
    return k;
}
static CatNode* GsTouch(CatNode* n) {
    for (const auto& k : g_gsKept) if (k.n == n) return n;
    g_gsKept.push_back({n, *n, *n});
    return n;
}
static void GsAddKid(CatNode* to, CatNode* kid, bool first) {
    GsTouch(to);
    const std::uint16_t n = to->nk;
    auto** ka = new CatNode*[n + 1u];
    for (int i = 0; i < n; ++i) ka[i + (first ? 1 : 0)] = to->kids[i];
    ka[first ? 0 : n] = kid;
    to->kids = ka;
    std::atomic_thread_fence(std::memory_order_release);
    to->nk = to->ck = static_cast<std::uint16_t>(n + 1);
}
static void GsAddRows(CatNode* to, const std::vector<GsRow>& more) {
    if (more.empty()) return;
    GsTouch(to);
    const std::size_t n = to->ni + more.size();
    auto* arr = new unsigned char[n * 0x18]();
    if (to->ni) std::memcpy(arr, to->items, to->ni * 0x18u);
    for (std::size_t i = 0; i < more.size(); ++i) std::memcpy(arr + (to->ni + i) * 0x18, more[i].data(), 0x18);
    to->items = arr;
    std::atomic_thread_fence(std::memory_order_release);
    to->ni = to->ci = static_cast<std::uint16_t>(n);
}
static void GsBack() {
    int back = 0;
    for (auto& k : g_gsKept) {
        CatNode* c = k.n;
        if (!Readable(c, sizeof(CatNode)) || c->hash != k.own.hash || c->items != k.full.items || c->kids != k.full.kids) continue;
        c->ni = std::min(c->ni, k.own.ni), c->nk = std::min(c->nk, k.own.nk);
        c->items = k.own.items, c->kids = k.own.kids;
        c->ni = k.own.ni, c->ci = k.own.ci, c->nk = k.own.nk, c->ck = k.own.ck;
        ++back;
    }
    int prices = 0;
    {
        std::lock_guard<std::mutex> lk(g_allMx);
        for (auto& c : g_gsCosts) if (Readable(c.e, 40) && std::memcmp(c.e + 0x18, &c.zero, 8) == 0) {
            const bool same = std::memcmp(c.e + 0x20, c.own + 8, 2) == 0;
            if (!same) *reinterpret_cast<std::uint16_t*>(c.e + 0x20) = 0;
            std::memcpy(c.e + 0x18, c.own, 8);
            if (!same) std::memcpy(c.e + 0x20, c.own + 8, 2);
            ++prices;
        }
        g_gsCosts.clear();
    }
    g_gsNames.store(nullptr, std::memory_order_release);
    g_gsHeads.store(nullptr, std::memory_order_release), g_gsMineNames.store(nullptr, std::memory_order_release);
    g_gsDonor.store(0);
    if (!g_gsKept.empty()) {
        char b[140];
        std::snprintf(b, sizeof(b), "trainer: gun shop: the shop's own lists are back (%d of %zu), %d prices back", back, g_gsKept.size(), prices);
        LogLine(b);
    }
    g_gsKept.clear();
}
static CatNode* GsFind(const std::vector<CatNode*>& top, std::uint32_t hash, int depth = 0) {
    if (depth > 6) return nullptr;
    for (CatNode* n : top) {
        if (!Readable(n, sizeof(CatNode))) continue;
        if (n->hash == hash) return n;
        if (n->kids && n->nk && n->nk < 512 && Readable(n->kids, n->nk * sizeof(void*)))
            if (CatNode* f = GsFind(std::vector<CatNode*>(n->kids, n->kids + n->nk), hash, depth + 1)) return f;
    }
    return nullptr;
}
static void GsGunRows(const std::vector<CatNode*>& top, std::unordered_map<unsigned, GsRow>& out, bool all, int depth = 0) {
    if (depth > 6) return;
    for (CatNode* n : top) {
        if (!Readable(n, sizeof(CatNode))) continue;
        if (n->ni && Readable(n->items, n->ni * 0x18u))
            for (int i = 0; i < n->ni; ++i) {
                GsRow r;
                std::memcpy(r.data(), n->items + i * 0x18, 0x18);
                const auto* w = reinterpret_cast<const std::uint32_t*>(r.data());
                if (all || w[3] == kGsMod) out.emplace(w[0], r);
            }
        if (n->kids && n->nk && n->nk < 512 && Readable(n->kids, n->nk * sizeof(void*))) GsGunRows(std::vector<CatNode*>(n->kids, n->kids + n->nk), out, all, depth + 1);
    }
}
static void GsKinds(CatNode* n, std::unordered_map<unsigned, std::uint32_t>& out, int depth = 0) {
    if (depth > 6 || !Readable(n, sizeof(CatNode))) return;
    if (n->ni && Readable(n->items, n->ni * 0x18u))
        for (int i = 0; i < n->ni; ++i) out.emplace(*reinterpret_cast<const std::uint32_t*>(n->items + i * 0x18), n->hash);
    if (n->kids && n->nk && n->nk < 512 && Readable(n->kids, n->nk * sizeof(void*))) for (int i = 0; i < n->nk; ++i) GsKinds(n->kids[i], out, depth + 1);
}
static void GsHeads(const std::vector<CatNode*>& top, std::unordered_map<std::uint32_t, std::uint32_t>& out, int depth = 0) {
    if (depth > 6) return;
    for (CatNode* n : top) {
        if (!Readable(n, sizeof(CatNode))) continue;
        if (n->ni) out.emplace(n->hash, 0u);
        if (n->kids && n->nk && n->nk < 512 && Readable(n->kids, n->nk * sizeof(void*))) GsHeads(std::vector<CatNode*>(n->kids, n->kids + n->nk), out, depth + 1);
    }
}
static const char* GsKeep(const std::string& s) {
    static std::unordered_map<std::string, const char*> made;
    const auto it = made.find(s);
    if (it != made.end()) return it->second;
    char* p = new char[s.size() + 1];
    std::memcpy(p, s.c_str(), s.size() + 1);
    return made.emplace(s, p).first->second;
}
static void GunShopRename(unsigned gun, const char* name) {
    const auto* now = g_gsMineNames.load(std::memory_order_acquire);
    if (!now || !wardhook::gunShop.load(std::memory_order_relaxed)) return;
    static const auto* vt = reinterpret_cast<const void*>(g_base + 0x06501A20u);
    const auto was = now->find(gun);
    if (!name && was == now->end()) return;
    auto* next = new std::unordered_map<std::uint32_t, TextEntry*>(*now);
    next->erase(gun);
    if (name) next->emplace(gun, new TextEntry{vt, GsKeep(name)});
    g_gsMineNames.store(next, std::memory_order_release);
}
static int GunShopLists(const std::vector<wardhook::GsGun>* guns) {
    std::lock_guard<std::mutex> lk(g_mx);
    GsBack();
    if (!guns) return 0;
    if (!g_base) return -1;
    const unsigned long long tree = *reinterpret_cast<unsigned long long*>(g_base + 0x0ABB8E50u);
    if (!tree || !Readable(reinterpret_cast<void*>(tree), 0x20)) return -2;
    const unsigned long long arr = *reinterpret_cast<unsigned long long*>(tree + 0x10);
    const std::uint16_t count = *reinterpret_cast<std::uint16_t*>(tree + 0x18);
    if (!arr || !count || count > 256 || !Readable(reinterpret_cast<void*>(arr), count * 40u)) return -2;
    const auto top = [&](std::uint32_t h) {
        std::vector<CatNode*> v;
        for (int i = 0; i < count; ++i) {
            const unsigned long long c = arr + 40ull * i;
            if (*reinterpret_cast<std::uint32_t*>(c) != h) continue;
            CatNode** k = *reinterpret_cast<CatNode***>(c + 8);
            const std::uint16_t n = *reinterpret_cast<std::uint16_t*>(c + 0x10);
            if (k && n && n < 64 && Readable(k, n * sizeof(void*))) for (int j = 0; j < n; ++j) if (Readable(k[j], sizeof(CatNode))) v.push_back(k[j]);
        }
        return v;
    };
    const auto shop = top(kGsShop), mod = top(kGsMod), all = top(kGsAll);
    CatNode *root = GsFind(shop, 0x11A918CAu), *side = GsFind(shop, 0x0D409AE0u);
    if (!root || !side || !root->nk || !side->nk || !Readable(side->kids, 8) || !Readable(side->kids[0], sizeof(CatNode)) || KindOf(root) != kKindGroup || KindOf(side->kids[0]) != kKindTiles) {
        LogLine("trainer: gun shop: the shop's catalogue looks different, nothing changed");
        return -3;
    }
    static const auto* vt = reinterpret_cast<const void*>(g_base + 0x06501A20u);
    if (!TextHook()) return -4;
    auto* names = new std::unordered_map<std::uint32_t, TextEntry*>();
    const auto name = [&](std::uint32_t label, const std::string& s) { names->emplace(label, new TextEntry{vt, GsKeep(s)}); };
    std::unordered_map<unsigned, GsRow> rows, every;
    GsGunRows(shop, rows, false), GsGunRows(all, every, true);
    int extra = 0;
    const auto put = [&](std::uint32_t list, unsigned gun) {
        const auto e = every.find(gun);
        CatNode* n = GsFind(shop, list);
        if (e == every.end() || rows.count(gun) || !n || !n->ni) return;
        GsRow r = e->second;
        auto* w = reinterpret_cast<std::uint32_t*>(r.data());
        if (w[3] == kGsMod && !w[5]) w[5] = 0x7F727EC5u;
        GsAddRows(n, {r}), rows.emplace(gun, r), ++extra;
    };
    put(0xF9E83DE3u, 0xF591E1D5u), put(0x44A9EE34u, 0x29E48687u), put(0x44A9EE34u, 0xA856495Au);
    struct Part { std::uint32_t hash, link; const char* title; std::vector<GsRow> r; };
    std::vector<Part> parts = {{0x5EB00002u, 0xF7B7206Au, "Handguns", {}}, {0x5EB00003u, 0xB840E53Du, "Long Guns", {}}, {0x5EB00004u, 0x7F727EC5u, "Melee", {}}}, own;
    std::unordered_set<unsigned> have;
    int tiles = 0, missing = 0;
    auto* mineNames = new std::unordered_map<std::uint32_t, TextEntry*>();
    auto* heads = new std::unordered_map<std::uint32_t, std::uint32_t>();
    std::unordered_map<unsigned, std::uint32_t> kindOf;
    for (const std::uint32_t tab : {0x0D409AE0u, 0x4EDC298Cu, 0x44A9EE34u}) if (CatNode* n = GsFind(shop, tab)) GsKinds(n, kindOf);
    GsHeads(shop, *heads);
    for (const auto& g : *guns) {
        if (g.cls < 0) { if (g.name) name(g.hash, g.name); continue; }
        if (have.count(g.hash) || (!g.name && std::any_of(guns->begin(), guns->end(), [&](const wardhook::GsGun& o) { return o.cls >= 0 && o.name && o.hash == g.hash; }))) continue;
        have.insert(g.hash);
        auto it = rows.find(g.hash);
        if (it == rows.end() && (it = every.find(g.hash)) == every.end()) { ++missing; continue; }
        if (g.name) mineNames->emplace(g.hash, new TextEntry{vt, GsKeep(g.name)});
        const auto kind = kindOf.find(g.hash);
        if (kind != kindOf.end()) {
            auto k = std::find_if(own.begin(), own.end(), [&](const Part& p) { return p.link == kind->second; });
            if (k == own.end()) k = own.insert(own.end(), Part{0x5EB00030u + static_cast<std::uint32_t>(own.size()), kind->second, nullptr, {}});
            k->r.push_back(it->second), ++tiles;
            continue;
        }
        const std::uint32_t link = reinterpret_cast<const std::uint32_t*>(it->second.data())[5];
        parts[link ? (link == parts[1].link ? 1 : link == parts[2].link ? 2 : 0) : g.cls == 3 ? 1 : g.cls == 2 ? 0 : 2].r.push_back(it->second), ++tiles;
    }
    if (tiles) {
        std::vector<CatNode*> kids;
        parts.insert(parts.begin(), own.begin(), own.end());
        for (Part& p : parts) {
            if (p.r.empty()) continue;
            CatNode* n = MechNode(side->kids[0], p.hash, {});
            n->items = new unsigned char[p.r.size() * 0x18];
            for (std::size_t i = 0; i < p.r.size(); ++i) std::memcpy(n->items + i * 0x18, p.r[i].data(), 0x18);
            n->ni = n->ci = static_cast<std::uint16_t>(p.r.size());
            if (p.title) name(p.hash, p.title);
            (*heads)[p.hash] = p.title ? 1u : p.link, kids.push_back(n);
        }
        GsAddKid(root, MechNode(side, 0x5EB00001u, kids), true);
        name(0x5EB00001u, "Your Guns");
    }
    static constexpr std::uint32_t kVar[3][2] = {{0xF7B7206Au, 0xEBA902A9u}, {0xB840E53Du, 0xE51FE464u}, {0x7F727EC5u, 0x0504BDDCu}};
    CatNode* plain = GsFind(mod, 0x6C9CCB3Au);
    int variants = 0;
    for (int i = 0; i < 3 && plain; ++i) {
        CatNode *page = GsFind(mod, kVar[i][0]), *from = GsFind(mod, kVar[i][1]);
        if (!page || !page->nk || !Readable(page->kids, 8) || !Readable(page->kids[0], sizeof(CatNode)) || !from || !from->ni || !Readable(from->items, from->ni * 0x18u)) continue;
        CatNode* list = MechNode(plain, 0x5EB00020u + i, {});
        list->items = from->items, list->ni = from->ni, list->ci = from->ni;
        GsAddKid(page, MechNode(page->kids[0], 0x5EB00010u + i, {list}), false);
        name(0x5EB00010u + i, "Uniques"), name(0x5EB00020u + i, "Unique Variants");
        variants += from->ni;
    }
    for (auto& k : g_gsKept) k.full = *k.n;
    std::unordered_set<std::uint32_t> in;
    for (CatNode* n : shop) NodeIds(n, 0, in);
    for (CatNode* n : mod) NodeIds(n, 0, in);
    for (const auto& g : *guns) if (g.cls >= 0) in.insert(g.hash);
    std::unordered_set<std::uint32_t> mounted;
    int bundles = 0;
    {
        static constexpr unsigned char kCheck2[7] = {0x48, 0x8B, 0x0D, 0x28, 0x76, 0xCE, 0x07};
        const unsigned char* db = std::memcmp(g_base + 0x02ED2479u, kCheck2, 7) == 0 ? *reinterpret_cast<unsigned char* const*>(g_base + 0x0ABB9AA8u) : nullptr;
        const unsigned char* b = db && Readable(db, 0x58) ? *reinterpret_cast<const unsigned char* const*>(db + 0x18) : nullptr;
        const std::size_t nb = b ? *reinterpret_cast<const std::uint16_t*>(db + 0x20) : 0;
        if (nb && Readable(b, nb * 0x40)) {
            std::vector<std::uint32_t> todo(in.begin(), in.end());
            for (int depth = 0; depth < 3 && !todo.empty(); ++depth) {
                std::vector<std::uint32_t> more;
                for (const std::uint32_t id : todo) {
                    std::size_t lo = 0, hi = nb;
                    while (lo < hi) { const std::size_t m = (lo + hi) / 2; if (*reinterpret_cast<const std::uint32_t*>(b + m * 0x40) < id) lo = m + 1; else hi = m; }
                    if (lo >= nb || *reinterpret_cast<const std::uint32_t*>(b + lo * 0x40) != id) continue;
                    const unsigned char* it = *reinterpret_cast<const unsigned char* const*>(b + lo * 0x40 + 0x20);
                    const std::size_t n = *reinterpret_cast<const std::uint16_t*>(b + lo * 0x40 + 0x28);
                    if (!it || !n || n > 64 || !Readable(it, n * 0x30)) continue;
                    for (std::size_t q = 0; q < n; ++q) { const std::uint32_t h = *reinterpret_cast<const std::uint32_t*>(it + q * 0x30); if (in.insert(h).second) more.push_back(h); GsMounted(it + q * 0x30, 0, mounted); }
                    ++bundles;
                }
                todo = std::move(more);
            }
        }
    }
    int opened = 0;
    {
        const unsigned char* idb = *reinterpret_cast<unsigned char* const*>(g_base + 0x0ABB75A0u);
        const unsigned char* r = idb && Readable(idb, 0x68) ? *reinterpret_cast<const unsigned char* const*>(idb + 0x58) : nullptr;
        const std::size_t nr = r ? *reinterpret_cast<const std::uint16_t*>(idb + 0x60) : 0;
        if (nr > 1000 && Readable(r, nr * 0x68)) {
            bool right = false;
            for (std::size_t q = 0; q < nr && !right; ++q) right = *reinterpret_cast<const std::uint32_t*>(r + q * 0x68) == 0x77080F3Eu && *reinterpret_cast<const std::uint32_t*>(r + q * 0x68 + 0x18) == 0xE68A4A98u;
            if (right)
                for (std::size_t q = 0; q < nr; ++q) {
                    const std::uint32_t kind = *reinterpret_cast<const std::uint32_t*>(r + q * 0x68 + 0x18);
                    if (kind == 0xC38FD3EFu || kind == 0x2740FCEBu) opened += in.insert(*reinterpret_cast<const std::uint32_t*>(r + q * 0x68)).second;
                }
        }
    }
    int hidden = 0, cash = 0, bare = 0;
    for (const std::uint32_t h : mounted) hidden += in.insert(h).second;
    in.erase(0u);
    auto* gunIds = new std::vector<unsigned>();
    for (const auto& r : every) gunIds->push_back(r.first);
    for (const auto& r : rows) if (!every.count(r.first)) gunIds->push_back(r.first);
    std::sort(gunIds->begin(), gunIds->end());
    g_gsGuns.store(gunIds, std::memory_order_release);
    auto* ids = new std::vector<unsigned>(in.begin(), in.end());
    std::sort(ids->begin(), ids->end());
    int freed = 0, noPrice = 0;
    {
        std::lock_guard<std::mutex> lk2(g_allMx);
        static constexpr unsigned char kCheck[7] = {0x48, 0x8B, 0x0D, 0x28, 0x76, 0xCE, 0x07};
        unsigned char* db = std::memcmp(g_base + 0x02ED2479u, kCheck, 7) == 0 ? *reinterpret_cast<unsigned char**>(g_base + 0x0ABB9AA8u) : nullptr;
        if (db && Readable(db, 0x58) && !g_allOn)
            for (const unsigned id : *ids) {
                unsigned char* e = CostEntry(db, id);
                const unsigned n = e ? *reinterpret_cast<const std::uint16_t*>(e + 0x20) : 0;
                const unsigned char* zero = n ? ZeroCosts(*reinterpret_cast<unsigned char* const*>(e + 0x18), n) : nullptr;
                if (!zero) { ++noPrice; continue; }
                KeptCost k{e, {}};
                std::memcpy(k.own, e + 0x18, 16), k.zero = zero;
                g_gsCosts.push_back(k);
                std::memcpy(e + 0x18, &zero, 8), ++freed;
                if (!g_gsDonor.load() && every.count(id) && GsCash(zero, n)) g_gsDonor.store(id);
            }
        if (const unsigned char* de = db && Readable(db, 0x58) && !g_allOn && g_gsDonor.load() ? CostEntry(db, g_gsDonor.load()) : nullptr) {
            const unsigned char* line = *reinterpret_cast<const unsigned char* const*>(de + 0x18);
            const std::uint16_t ln = *reinterpret_cast<const std::uint16_t*>(de + 0x20);
            for (const std::uint32_t id : *ids) {
                unsigned char* e = CostEntry(db, id);
                if (!e) { ++bare; continue; }
                const std::uint16_t n = *reinterpret_cast<const std::uint16_t*>(e + 0x20);
                if (!n) { ++bare; continue; }
                if (GsCash(*reinterpret_cast<unsigned char* const*>(e + 0x18), n)) continue;
                KeptCost* k = nullptr;
                for (auto& c : g_gsCosts) if (c.e == e) { k = &c; break; }
                if (!k) { g_gsCosts.push_back({e, {}}), k = &g_gsCosts.back(); std::memcpy(k->own, e + 0x18, 16); }
                k->zero = line;
                *reinterpret_cast<std::uint16_t*>(e + 0x20) = 0;
                std::memcpy(e + 0x18, &line, 8), std::memcpy(e + 0x20, &ln, 2), ++cash;
            }
        }
    }
    g_gsIds.store(ids, std::memory_order_release);
    g_gsMine.store(false), g_gsMineNames.store(mineNames, std::memory_order_release), g_gsHeads.store(heads, std::memory_order_release);
    g_gsNames.store(names, std::memory_order_release);
    char b[240];
    std::snprintf(b, sizeof(b), "trainer: gun shop: %d of your guns in the new tab (%d the game has no tile for), %d guns added to the shop, %d variants, %zu entries unlocked, %d free, %d without a price",
                  tiles, missing, extra, variants, ids->size(), freed, noPrice);
    LogLine(b);
    std::snprintf(b, sizeof(b), "trainer: gun shop: %d bundles with %zu different parts mounted, %d of them were not opened up before; %d were sold another way, %d have no price (price of gun %08X)", bundles, mounted.size(), hidden, cash, bare, g_gsDonor.load());
    LogLine(b);
    std::snprintf(b, sizeof(b), "trainer: gun shop: %d more parts and looks opened up", opened);
    LogLine(b);
    return tiles;
}
