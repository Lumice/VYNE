struct GsNow { int page = 0; std::uint32_t gun = 0, item = 0; GcGuid copy{}; bool shown = false; } gsNow_;
std::map<GcGuid, std::uint32_t> gsGunOf_;
std::string gsRaw_;
int gsRawSaid_ = 0;
std::string gsMarkRaw_;
std::uint64_t gsOwnNext_ = 0, gsOwnNewEnd_ = 0;
struct GsLent { GcGun g; bool used = false; int tries = 0; std::uint64_t at = 0; bool seen = false; std::vector<std::uint32_t> had; };
struct GsWant { std::uint32_t gun = 0, kit = 0; int tries = 0; std::uint64_t next = 0; bool show = false; };
std::uint64_t gsQuick_ = 0;
unsigned long long gsListAt_ = 0;
struct GsPress { std::uint64_t at = 0, until = 0; std::uint32_t gun = 0, item = 0; GcGuid copy{}; bool worn = false, again = false; int step = 0; } gsPress_;
std::vector<GsLent> gsLent_;
std::vector<GcGuid> gsModded_;
std::map<GcGuid, GsWant> gsWant_;
std::vector<std::pair<std::uint32_t, std::uint32_t>> gsTake_;
std::unordered_set<std::uint32_t> gsAskedGun_;
std::vector<GcGuid> gsGiveHad_;
std::uint32_t gsGiveGun_ = 0, gsRestGun_ = 0;
std::uint64_t gsGiveUntil_ = 0, gsGiveNext_ = 0, gsRestAt_ = 0, gsPageNext_ = 0, gsAfterAt_ = 0, gsAfterEnd_ = 0;
bool gsDown_ = false;
struct GsEdit { GcGuid copy{}; std::uint32_t gun = 0; std::vector<std::uint32_t> in, last; std::uint64_t next = 0, check = 0; } gsEdit_;
struct GsTap { std::uint64_t at = 0; std::uint32_t gun = 0; GcGuid copy{}; std::vector<std::uint32_t> had; } gsTap_;
std::uint32_t gsFreshGun_ = 0;
int gsFresh_ = 0, gsInv_ = 0;
std::uint64_t gsInvAt_ = 0;
std::uint64_t gsFreshAt_ = 0;
int gsPageSaid_ = 0;
using GsHits = std::vector<std::pair<unsigned long long, unsigned long long>>;
struct GsScan { std::atomic<bool> done{false}; GsHits hits; };
std::shared_ptr<GsScan> gsPageScan_;
GsHits gsPages_;
std::string GsGunName(std::uint32_t gun, std::uint32_t kit) { GcGun g; g.hash = gun; g.kit = kit; std::string s = GcName(g); s.erase(0, std::min(s.size(), s.find_first_not_of("* "))); return s; }
void GsWatchReset() {
    gsNow_ = GsNow{}, gsPress_ = GsPress{};
    gsLent_.clear(), gsModded_.clear(), gsWant_.clear(), gsTake_.clear(), gsAskedGun_.clear(), gsPages_.clear();
    gsGiveGun_ = gsRestGun_ = 0, gsPageNext_ = 0, gsAfterAt_ = 0, gsPageSaid_ = 0, gsPageScan_.reset();
    gsEdit_ = GsEdit{}, gsTap_ = GsTap{}, gsFreshGun_ = 0, gsFresh_ = 0, gsFreshAt_ = 0, gsInvAt_ = 0, wardhook::gsShowGun.store(0);
    gsQuick_ = 0, gsListAt_ = 0, wardhook::gsShowEnd.store(0);
    gsGunOf_.clear(), gsRaw_.clear(), gsRawSaid_ = 0, gsMarkRaw_.clear(), gsOwnNext_ = gsOwnNewEnd_ = 0;
    wardhook::gsOwnNew.store(false);
    { std::lock_guard<std::mutex> l(wardhook::gsOwnMx); wardhook::gsOwn.clear(); }
}
void GsFindPages(std::uint64_t now) {
    if (gsPageScan_) {
        if (!gsPageScan_->done.load()) return;
        gsPages_ = std::move(gsPageScan_->hits), gsPageScan_.reset();
        gsPageNext_ = std::max(gsPageNext_, now + 1500);
        return;
    }
    if (now < gsPageNext_) return;
    const unsigned long long prog = wardhook::gsProg.load(), tHair = prog + kShopKinds[0].cls, tGuns = vicat::VmType(prog, 0x517F), tMod = vicat::VmType(prog, 0x121);
    if (!tGuns || !tMod) return;
    auto job = std::make_shared<GsScan>();
    gsPageScan_ = job, gsPageNext_ = now + 500;
    std::thread([job, tHair, tGuns, tMod] {
        for (const auto& h : vicat::VmScan({tGuns, tMod}, tHair)) if (h.second != tHair) job->hits.push_back(h);
        job->done.store(true);
    }).detach();
}
static const GcGun* GsCopy(const std::vector<GcGun>& all, const GcGuid& id) { for (const GcGun& g : all) if (g.guid == id) return &g; return nullptr; }
std::uint32_t GsMarked(unsigned long long page, unsigned long long prog) {
    unsigned long long list = 0, t = 0, node = 0, kids = 0, rows = 0;
    int at = -1, sub = -1;
    std::uint32_t seen = 0;
    vicat::SnapRead(&seen, page + 0x144, 4);
    const auto good = [](std::uint32_t id) { return id && wardhook::gsItem && wardhook::gsItem(id); };
    std::uint32_t got = 0;
    int how = 0;
    if (vicat::SnapRead(&list, page + 0x18, 8) && vicat::Plausible(list) && vicat::SnapRead(&t, list, 8) && t == vicat::VmType(prog, 0x1451) && vicat::SnapRead(&at, list + 0x24, 4) &&
        vicat::SnapRead(&sub, list + 0x20, 4) && at >= 0 && at < 2000 && vicat::SnapRead(&node, list + 0x18, 8) && vicat::Plausible(node)) {
        const unsigned long long tNode = vicat::VmType(prog, 0x2E1C);
        for (int i = 0; i < 2 && !got; ++i) {
            if (i) {
                if (!vicat::SnapRead(&kids, node + 0x18, 8) || !vicat::Plausible(kids) || !vicat::SnapRead(&node, kids + 0x28 + 8ull * (sub >= 0 && sub < 64 ? sub : 0), 8) || !vicat::Plausible(node)) break;
            }
            if (!vicat::SnapRead(&t, node, 8) || t != tNode) break;
            if (!vicat::SnapRead(&rows, node + 0x20, 8) || !vicat::Plausible(rows)) continue;
            std::uint32_t id = 0;
            if (vicat::SnapRead(&id, rows + 0x28 + 24ull * at, 4) && good(id)) got = id, how = 1 + i;
        }
    }
    if (!got && good(seen)) got = seen, how = 3;
    char b[120]; std::snprintf(b, sizeof(b), "row %d, list %d, way %d, page says %08X", at, sub, how, seen);
    gsMarkRaw_ = b;
    return got;
}
bool GsMineToUse(int inv, const GcGun& g) {
    if (g.place >= 0) return true;
    const std::uint32_t h = GhHolder(inv, g.guid.data());
    return h == static_cast<std::uint32_t>(inv) || h - 0xC0000001u > 5u;
}
void GsOwnTell(std::uint64_t now) {
    if (gsOwnNewEnd_ && now > gsOwnNewEnd_) gsOwnNewEnd_ = 0, wardhook::gsOwnNew.store(false);
    if (now < gsOwnNext_) return;
    gsOwnNext_ = now + 250;
    std::vector<GcGun> all; int inv = 0;
    if (!GcRead(all, inv, true)) return;
    std::map<std::uint32_t, const GcGun*> best;
    for (const GcGun& g : all) {
        if (!GsMineToUse(inv, g)) continue;
        const GcGun*& b = best[g.hash];
        const bool lent = std::any_of(gsModded_.begin(), gsModded_.end(), [&](const GcGuid& m) { return m == g.guid; });
        if (!b || (b->place < 0 && (g.place >= 0 || lent))) b = &g;
    }
    std::vector<wardhook::GsOwn> own;
    for (const GcGun& g : all) { const auto it = best.find(g.hash); if (it != best.end()) own.push_back({g.guid, it->second == &g}); }
    std::lock_guard<std::mutex> l(wardhook::gsOwnMx);
    wardhook::gsOwn = std::move(own);
}
GsNow GsLook() {
    const unsigned long long prog = wardhook::gsProg.load(), tGuns = vicat::VmType(prog, 0x517F), tMod = vicat::VmType(prog, 0x121), tGun = vicat::VmType(prog, 0x6429);
    GsNow best;
    std::string raw;
    int mods = 0;
    for (const auto& h : gsPages_) {
        if (h.second == tMod) {
            unsigned long long type = 0, host = 0, view = 0, t2 = 0;
            GcGuid id{};
            unsigned char shut = 1;
            int state = 0;
            if (!vicat::SnapRead(&type, h.first, 8) || type != h.second || !vicat::SnapRead(id.data(), h.first + 0xE0, 16)) continue;
            ++mods;
            if (id == GcGuid{}) continue;
            if (vicat::SnapRead(&host, h.first + 0x48, 8) && vicat::Plausible(host)) vicat::SnapRead(&shut, host + 8, 1), vicat::SnapRead(&state, host + 0x3C, 4);
            const bool gun3d = vicat::SnapRead(&view, h.first + 0xF8, 8) && vicat::Plausible(view) && vicat::SnapRead(&t2, view, 8) && t2 == tGun;
            const bool live = !shut && (state == 1 || state == 3);
            auto of = gsGunOf_.find(id);
            if (of == gsGunOf_.end()) {
                std::vector<GcGun> all; int inv = 0;
                if (!GcRead(all, inv, true)) continue;
                const GcGun* g = GsCopy(all, id);
                of = gsGunOf_.emplace(id, g ? g->hash : 0).first;
            }
            GsNow n;
            n.page = 2, n.gun = of->second, n.copy = id, n.shown = true;
            n.item = GsMarked(h.first, prog);
            char b[100]; std::snprintf(b, sizeof(b), " [%08X shut %d state %d 3D %d]", n.gun, shut, state, gun3d ? 1 : 0); raw += b;
            if (live && n.gun && best.page != 2) best = n;
            continue;
        }
        unsigned long long type = 0, view = 0, t2 = 0;
        if (h.second != tGuns || !vicat::SnapRead(&type, h.first, 8) || type != h.second || !vicat::SnapRead(&view, h.first + 0xE0, 8) || !vicat::Plausible(view) ||
            !vicat::SnapRead(&t2, view, 8) || t2 != tGun) continue;
        GsNow n;
        n.page = 1;
        if (!vicat::SnapRead(&n.gun, view + 0x88, 4) || !n.gun || !vicat::SnapRead(n.copy.data(), view + 0x8C, 16)) continue;
        n.shown = n.copy != GcGuid{};
        if (n.page > best.page || (n.page == best.page && n.gun != gsNow_.gun)) best = n, gsListAt_ = h.first;
    }
    raw = std::to_string(mods) + " modify page objects" + raw;
    if (raw != gsRaw_ && gsRawSaid_ < 60) ++gsRawSaid_, Log("trainer: gun shop: " + raw);
    gsRaw_ = raw;
    return best;
}
void GsWore(const GcGuid& copy, std::uint32_t gun, std::uint32_t kit) { gsWant_[copy] = GsWant{gun, kit, 0, 0, true}; gcRare_[copy] = kit; }
void GsPressStep(std::uint64_t now) {
    GsPress& p = gsPress_;
    if (!p.at || now < p.at) return;
    std::vector<GcGun> all; int inv = 0;
    const GcGun* g = GcRead(all, inv, true) ? GsCopy(all, p.copy) : nullptr;
    if (!g) { p.at = 0; return; }
    char b[190];
    const auto say = [&](const char* what) { std::snprintf(b, sizeof(b), "trainer: gun shop: %08X unique %08X %s: %s", p.gun, p.item, GsGunName(p.gun, p.item).c_str(), what); Log(b); };
    if (!p.item) {
        const auto w = gsWant_.find(p.copy);
        if (w != gsWant_.end()) { const SvKid* k = GcKit(*g, w->second.kit); if (!k || !k->worn) gsWant_.erase(w), gcRare_.erase(p.copy); }
        p.at = 0;
        return;
    }
    const SvKid* k = GcKit(*g, p.item);
    if (k && k->worn && !p.worn) { GsWore(p.copy, p.gun, p.item); say(p.step ? "on, by VYNE" : "on, by the shop"); p.at = 0; return; }
    if (p.worn) {
        if (!k || !k->worn) gsWant_.erase(p.copy), gcRare_.erase(p.copy), say("taken off by you");
        p.at = 0;
        return;
    }
    if (k) {
        if (p.step >= 8) { say("DOES NOT STAY ON"); p.at = 0; return; }
        GkWear(inv, *g, *k);
        ++p.step, p.at = now + 250;
        return;
    }
    const bool other = std::any_of(all.begin(), all.end(), [&](const GcGun& o) { return o.hash == p.gun && GcKit(o, p.item); });
    if (other && p.step == 0) {
        unsigned long long sz = 0;
        const int rc = vicat::GiveItem(vicat::TitleBase(&sz), p.item, 1);
        std::snprintf(b, sizeof(b), "trainer: gun shop: %08X unique %08X is on another copy, one more asked for -> %d", p.gun, p.item, rc); Log(b);
        p.step = 1, p.at = now + 600;
        return;
    }
    if (other) {
        say("only on another copy: that one is taken out after closing");
        std::erase_if(gsTake_, [&](const auto& t) { return t.first == p.gun; });
        gsTake_.push_back({p.gun, p.item});
        WswSay(SvUp(GsGunName(p.gun, p.item)) + ": YOU GET IT WHEN YOU CLOSE THE SHOP", 4000);
        p.at = 0;
        return;
    }
    if (!p.again && p.step == 0 && now > p.until - 12000) {
        unsigned long long sz = 0;
        const int rc = vicat::GiveItem(vicat::TitleBase(&sz), p.item, 1);
        say(rc > 0 ? "the shop did nothing, given by VYNE" : "the shop did nothing and it could not be given");
        p.step = 1, p.at = now + 600;
        return;
    }
    if (now > p.until) p.at = 0;
    else p.at = now + 200;
}
void GsLend(std::uint64_t now) {
    if (gsGiveGun_) {
        if (now < gsGiveNext_) return;
        gsGiveNext_ = now + 80;
        std::vector<GcGun> all; int inv = 0;
        if (GcRead(all, inv, true))
            for (const GcGun& g : all)
                if (g.hash == gsGiveGun_ && std::find(gsGiveHad_.begin(), gsGiveHad_.end(), g.guid) == gsGiveHad_.end()) {
                    gsLent_.push_back({g}), gsLent_.back().at = now;
                    char b[120]; std::snprintf(b, sizeof(b), "trainer: gun shop: %08X %s can be modified now (free copy, place %d)", g.hash, GsGunName(g.hash, 0).c_str(), g.place); Log(b);
                    gsGiveGun_ = 0, gsOwnNext_ = 0, gsOwnNewEnd_ = now + 400;
                    return;
                }
        if (now > gsGiveUntil_) { char b[90]; std::snprintf(b, sizeof(b), "trainer: gun shop: no free copy of %08X came", gsGiveGun_); Log(b); gsGiveGun_ = 0; }
        return;
    }
    if (gsNow_.page != 1) { gsRestGun_ = 0; return; }
    if (gsNow_.gun != gsRestGun_) { gsRestGun_ = gsNow_.gun, gsRestAt_ = now; return; }
    if (now < gsRestAt_ + 250 || gsAskedGun_.count(gsRestGun_)) return;
    gsAskedGun_.insert(gsRestGun_);
    const int cls = SvClass(gsRestGun_);
    std::vector<GcGun> all; int inv = 0;
    if (cls < 1 || cls > 4 || SvTool(gsRestGun_) || IsFists(ctx_.ped, gsRestGun_) || !GcRead(all, inv, true) || static_cast<std::uint32_t>(inv) - 0xC0000006u < 3u) return;
    if (std::any_of(all.begin(), all.end(), [&](const GcGun& g) { return g.hash == gsRestGun_ && GsMineToUse(inv, g); })) return;
    gsGiveHad_.clear();
    for (const GcGun& g : all) gsGiveHad_.push_back(g.guid);
    wardhook::gsOwnNew.store(true), gsOwnNewEnd_ = now + 3200;
    if (WswGive(gsRestGun_, 3) == 1) gsGiveGun_ = gsRestGun_, gsGiveUntil_ = now + 3000, gsGiveNext_ = now + 60;
    else gsOwnNewEnd_ = now;
}
std::vector<std::uint32_t> GsWorn(int inv, const GcGuid& copy) {
    static SvKid k[256];
    std::vector<std::uint32_t> v;
    const int n = SvKids(inv, copy.data(), 0, k, 256);
    for (int i = 0; i < n; ++i) if (k[i].worn) v.push_back(k[i].item);
    std::sort(v.begin(), v.end());
    return v;
}
static std::string GsDiff(const std::vector<std::uint32_t>& a, const std::vector<std::uint32_t>& b) {
    std::string s;
    for (const std::uint32_t h : a) if (!std::binary_search(b.begin(), b.end(), h)) { char x[12]; std::snprintf(x, sizeof(x), " %08X", h); s += x; }
    return s;
}
void GsShowSoon(std::uint64_t now, std::uint32_t gun, const GcGuid& copy) {
    std::lock_guard<std::mutex> l(wardhook::gsOwnMx);
    wardhook::gsShowId = copy, wardhook::gsShowGun.store(gun), wardhook::gsShowPage.store(gsListAt_), wardhook::gsShowEnd.store(now + 2500);
}
void GsFollow(std::uint64_t now, const GsNow& n, bool press) {
    if (now >= gsInvAt_) { std::vector<SvInst> body; gsInvAt_ = now + 500, gsInv_ = 0, SvBodyNow(body, gsInv_); }
    const int inv = gsInv_;
    if (!inv || inv == -1) return;
    char b[260];
    for (GsLent& l : gsLent_) if (!l.seen && now > l.at + 300) l.seen = true, l.had = GsWorn(inv, l.g.guid);
    if (n.page == 2 && n.shown) {
        if (gsEdit_.copy != n.copy || gsEdit_.check) gsEdit_ = GsEdit{}, gsEdit_.copy = n.copy, gsEdit_.gun = n.gun, gsEdit_.in = gsEdit_.last = GsWorn(inv, n.copy);
        if (now >= gsEdit_.next) gsEdit_.next = now + 150, gsEdit_.last = GsWorn(inv, n.copy);
    } else if (gsEdit_.gun && !gsEdit_.check) gsEdit_.check = now + 900;
    if (gsEdit_.check && now >= gsEdit_.check && n.page == 1) {
        const std::vector<std::uint32_t> is = GsWorn(inv, gsEdit_.copy);
        const std::string lost = GsDiff(gsEdit_.last, is), more = GsDiff(is, gsEdit_.last);
        std::snprintf(b, sizeof(b), "trainer: gun shop: %08X after MODIFY: %zu things on it%s%s%s%s", gsEdit_.gun, is.size(), lost.empty() ? ", nothing lost" : ", lost", lost.c_str(), more.empty() ? "" : ", new", more.c_str()); Log(b);
        if (is != gsEdit_.in) {
            std::uint32_t kit = 0;
            std::vector<GcGun> all; int i2 = 0;
            if (GcRead(all, i2, true)) if (const GcGun* g = GsCopy(all, gsEdit_.copy)) kit = g->kit && SvIsRare(g->kit, g->hash) ? g->kit : 0;
            if (wardhook::gsRename) wardhook::gsRename(gsEdit_.gun, kit ? GsMark(GsGunName(gsEdit_.gun, kit)).c_str() : nullptr);
            if (n.gun == gsEdit_.gun && n.shown && gsListAt_) GsShowSoon(now, 0, gsEdit_.copy);
        }
        gsEdit_ = GsEdit{};
    }
    if (n.page != 1 || n.gun != gsFreshGun_) gsFreshGun_ = n.page == 1 ? n.gun : 0, gsFresh_ = 0, gsFreshAt_ = now + 300;
    else if (!n.shown && n.gun && gsListAt_ && gsFresh_ < 4 && now >= gsFreshAt_ && !gsGiveGun_ && !wardhook::gsShowEnd.load()) {
        gsFreshAt_ = now + 600;
        std::vector<GcGun> all; int i2 = 0;
        if (GcRead(all, i2, true))
            for (const GcGun& g : all)
                if (g.hash == n.gun && GsMineToUse(i2, g)) { ++gsFresh_; GsShowSoon(now, n.gun, g.guid); break; }
    }
    if (press && n.page == 1 && n.gun) gsTap_ = GsTap{now + 1500, n.gun, n.copy, n.shown ? GsWorn(inv, n.copy) : std::vector<std::uint32_t>{}};
    if (gsTap_.at && now >= gsTap_.at) {
        const bool own = gsTap_.copy != GcGuid{};
        const std::vector<std::uint32_t> is = own ? GsWorn(inv, gsTap_.copy) : std::vector<std::uint32_t>{};
        const std::string more = GsDiff(is, gsTap_.had);
        if (gsRawSaid_ < 60) { ++gsRawSaid_; std::snprintf(b, sizeof(b), "trainer: gun shop: pressed in the list on %08X (%s), now page %d%s%s", gsTap_.gun, own ? "your own copy" : "the plain gun", n.page, more.empty() ? "" : ", new on it:", more.c_str()); Log(b); }
        gsTap_.at = 0;
    }
}
void GsKeepOn(std::uint64_t now) {
    if (gsWant_.empty() || gsPress_.at) return;
    static std::uint64_t next = 0;
    if (now < next) return;
    next = now + (now < gsQuick_ ? 60 : 250);
    std::vector<GcGun> all; int inv = 0;
    if (!GcRead(all, inv, true)) return;
    for (auto& w : gsWant_) {
        const GcGun* g = GsCopy(all, w.first);
        const SvKid* k = g ? GcKit(*g, w.second.kit) : nullptr;
        if (k && k->worn && w.second.show && gsNow_.page == 1 && gsNow_.copy == w.first && gsListAt_) {
            std::lock_guard<std::mutex> l(wardhook::gsOwnMx);
            w.second.show = false, wardhook::gsShowId = w.first, wardhook::gsShowGun.store(0), wardhook::gsShowPage.store(gsListAt_), wardhook::gsShowEnd.store(now + 3000);
        }
        if (!k || k->worn || w.second.tries >= 8 || now < w.second.next) continue;
        ++w.second.tries, w.second.next = now + 250, w.second.show = true;
        GkWear(inv, *g, *k);
        char b[150]; std::snprintf(b, sizeof(b), "trainer: gun shop: %08X lost its unique %08X when the page closed, put on again (%d)", w.second.gun, w.second.kit, w.second.tries); Log(b);
    }
}
void GunShopWatch(std::uint64_t now) {
    GsFindPages(now);
    GsOwnTell(now);
    const GsNow n = GsLook();
    if (n.page != gsNow_.page || n.gun != gsNow_.gun || n.copy != gsNow_.copy) {
        if (gsPageSaid_++ < 60) {
            char b[150]; std::snprintf(b, sizeof(b), "trainer: gun shop: page %d (1 = guns, 2 = modify), %08X %s, %s", n.page, n.gun, n.gun ? GsGunName(n.gun, 0).c_str() : "-", n.shown ? "your own copy" : "the plain gun"); Log(b);
        }
        if (n.page != gsNow_.page) {
            gsPageNext_ = std::min(gsPageNext_, now + 150);
            if (gsNow_.page == 2) { gsQuick_ = now + 2000; for (auto& w : gsWant_) w.second.show = true, w.second.tries = 0; }
            std::vector<GcGun> all; int inv = 0;
            if (n.page == 2 && !gsWant_.count(n.copy) && GcRead(all, inv, true))
                if (const GcGun* g = GsCopy(all, n.copy)) if (g->kit && SvIsRare(g->kit, g->hash)) GsWore(g->guid, g->hash, g->kit);
        }
    }
    gsNow_ = n;
    if (gsListAt_ && n.page == 1 && wardhook::gsShowEnd.load()) wardhook::gsShowPage.store(gsListAt_);
    const bool down = mny::Key(VK_RETURN) || mny::Key(VK_LBUTTON) || (mny::ReadPad().buttons & mny::kPadA), press = down && !gsDown_;
    gsDown_ = down;
    if (press && n.page == 1) gsPageNext_ = std::min(gsPageNext_, now + 400);
    if (n.page == 2) {
        if (gsModded_.empty() || gsModded_.back() != n.copy) std::erase(gsModded_, n.copy), gsModded_.push_back(n.copy);
        for (GsLent& l : gsLent_) if (l.g.guid == n.copy) l.used = true;
        if (press) {
            GsPress p;
            p.at = now + 600, p.until = now + 15000, p.gun = n.gun, p.copy = n.copy;
            if (n.item && SvIsRare(n.item, n.gun)) {
                p.item = n.item;
                std::vector<GcGun> all; int inv = 0;
                if (GcRead(all, inv, true)) if (const GcGun* g = GsCopy(all, n.copy)) if (const SvKid* k = GcKit(*g, n.item)) p.worn = k->worn != 0;
            }
            char b[260]; std::snprintf(b, sizeof(b), "trainer: gun shop: pressed on %08X for %08X%s (%s)", n.item, n.gun, p.item ? p.worn ? ", a unique it already wears" : ", a unique" : "", gsMarkRaw_.c_str()); if (gsRawSaid_ < 60) ++gsRawSaid_, Log(b);
            if (gsPress_.at && gsPress_.item && gsPress_.item == p.item && gsPress_.copy == p.copy) gsPress_.again = true;
            else if (p.item || gsWant_.count(p.copy)) gsPress_ = p;
        }
    } else GsKeepOn(now);
    GsFollow(now, n, press);
    GsPressStep(now);
    GsLend(now);
}
void GunShopAfterStart(std::uint64_t now) { gsAfterAt_ = now + 900, gsAfterEnd_ = now + 20000; for (const auto& w : gsWant_) gkForce_[w.first] = w.second.kit; }
void GunShopAfter(std::uint64_t now) {
    if (!gsAfterAt_ || now < gsAfterAt_) return;
    gsAfterAt_ = now + 120;
    if (gc_.stage || svGun_.stage || gr_.stage || vf_.phase || wsw_.stage || gkStage_ >= 2 || ctx_.inVehicle || A::IS_ENTITY_DEAD(ctx_.ped)) {
        if (now > gsAfterEnd_) gsAfterAt_ = 0, Log("trainer: gun shop: afterwards: something else kept going, your guns stay in the stash");
        return;
    }
    std::vector<GcGun> all; int inv = 0;
    if (!GcRead(all, inv, true)) { if (now > gsAfterEnd_) gsAfterAt_ = 0; return; }
    char b[150];
    int left = 0, gone = 0;
    for (GsLent& l : gsLent_) {
        if (l.used || l.tries > 8) continue;
        const GcGun* g = GsCopy(all, l.g.guid);
        if (g && !l.tries && l.seen) {
            const std::string more = GsDiff(GsWorn(inv, l.g.guid), l.had);
            if (!more.empty()) {
                l.used = true, std::erase(gsModded_, l.g.guid), gsModded_.push_back(l.g.guid);
                Log("trainer: gun shop: a free copy stays, you bought for it:" + more);
                continue;
            }
        }
        if (!g || g->place >= 0) { ++gone, l.tries = 99; continue; }
        GrDelete(g->guid.data(), kGrWhy[l.tries++ % 4]), ++left;
    }
    if (gone) { std::snprintf(b, sizeof(b), "trainer: gun shop: %d unused free copies taken back", gone); Log(b); }
    if (left) return;
    const Feature* to = Find("weapon.gunshopto");
    const bool stash = to && to->i == 1;
    int kept = 0;
    while (!gsModded_.empty()) {
        const GcGuid id = gsModded_.front();
        gsModded_.erase(gsModded_.begin());
        const GcGun* g = GsCopy(all, id);
        if (!g || g->place >= 0) continue;
        if (stash) { ++kept; continue; }
        const int later = static_cast<int>(std::count_if(gsModded_.begin(), gsModded_.end(), [&](const GcGuid& o) { const GcGun* x = GsCopy(all, o); return x && x->place < 0 && x->cls == g->cls; }));
        if (later >= 2) continue;
        std::snprintf(b, sizeof(b), "trainer: gun shop: %08X %s goes into your loadout", g->hash, GcName(*g).c_str()); Log(b);
        if (g->cls == 2 || g->cls == 3) { if (exists_("_0xFC28595CA0088AF6")) GcSwap(all, inv, *g); }
        else WswEquip(g->hash);
        gsAfterEnd_ = now + 20000;
        return;
    }
    if (kept) WswSay(std::to_string(kept) + (kept == 1 ? " GUN" : " GUNS") + " IN YOUR STASH: SWAP AT A CAR TRUNK OR ON THE WEAPON WHEEL", 5000);
    if (!gsTake_.empty()) {
        const auto t = gsTake_.back();
        gsTake_.pop_back();
        if (stash) for (const GcGun& g : all) if (g.hash == t.first && GcKit(g, t.second)) { gkForce_[g.guid] = t.second; break; }
        if (!stash) GcTakeOwned(t.first, t.second, GsGunName(t.first, t.second));
        gsAfterEnd_ = now + 20000;
        return;
    }
    for (const auto& w : gsWant_) gkForce_[w.first] = w.second.kit;
    gsAfterAt_ = 0;
    GkSoon(200);
}
