struct GfTab { std::string name; std::uint32_t slot = 0; std::vector<std::uint32_t> parts; };
std::uint32_t gfGun_ = 0; std::uint64_t gfAt_ = 0; int gfTry_ = 0; bool gfRead_ = false, gfNoPaint_ = false;
std::unordered_map<std::uint32_t, std::uint32_t> gfOrig_;
std::vector<std::uint32_t> wepSlotIds_;
int GfSlots(std::uint32_t item, bool has, std::uint32_t* out, int max) {
    int n = 0;
    __try {
        for (std::uint32_t i = 0; i < 64 && n < max; ++i) {
            alignas(16) std::uint32_t buf[16] = {};
            if (!(RawNative(has ? "_ITEMDATABASE_GET_HAS_SLOT_INFO" : "_ITEMDATABASE_GET_FITS_SLOT_INFO", {item, i, reinterpret_cast<std::uint64_t>(buf), 0ull})[0] & 0xFF)) break;
            if (buf[0]) out[n++] = buf[0];
        }
    } __except (1) { return n; }
    return n;
}
bool GfIndex() {
    if (fitIdxDone_) return true;
    fitIdxDone_ = true;
    unsigned long long sz = 0, t = 0, heap = 0, list = 0; unsigned n = 0;
    const auto base = reinterpret_cast<unsigned long long>(vicat::TitleBase(&sz));
    if (base && vicat::SnapRead(&t, base + 0x0A922F88u, 8) && t && vicat::SnapRead(&heap, base + 0x0AB83EC0u, 8) && heap && vicat::SnapRead(&n, t + 0x14, 4) && n > 100 && n < 20000 && vicat::SnapRead(&list, t + 0x18, 8) && list)
        for (unsigned i = 0; i < n; ++i) {
            unsigned off = 0, slot = 0, hash = 0; unsigned char p[0x24]; unsigned long long ty = 0;
            if (!vicat::SnapRead(&off, list + 4ull * i, 4) || !off || !vicat::SnapRead(p, heap + off, sizeof(p)) || !p[0x19]) continue;
            std::memcpy(&hash, p + 0x20, 4); std::memcpy(&ty, p + 0x10, 8);
            if (hash && ty && vicat::SnapRead(&slot, ty + 0xC, 4) && slot) compFits_[hash].assign(1, slot);
        }
    char b[110]; std::snprintf(b, sizeof(b), "trainer: gun editor: %zu parts with their slot, from the game's table of %u", compFits_.size(), n); Log(b);
    return true;
}
std::uint32_t GfSlotOf(std::uint32_t part) { const auto f = compFits_.find(part); return f == compFits_.end() || f->second.empty() ? 0u : f->second[0]; }
struct GfSlotName { std::uint32_t slot; const char* name; bool need; };
static const GfSlotName* GfSlotInfo(std::uint32_t s) {
    static constexpr GfSlotName t[] = {
        {0xCF09765Au, "Scope", false}, {0xF9391CE5u, "Iron Sights", false}, {0x2F572455u, "Iron Sights", false}, {0x853E480Bu, "Muzzle", false}, {0x31CD13B0u, "Barrel", true},
        {0x12F9AF11u, "Magazine", true}, {0x476B7339u, "Magazine", true}, {0x3D546D27u, "Underbarrel", false}, {0x573C2CD5u, "Stock", false}, {0xFD5AC13Du, "Handguard", true},
        {0x7E1B9DF0u, "Flashlight & Laser", false}, {0x83643996u, "Flashlight & Laser", false}, {0xE14B40CBu, "Receiver", true}, {0xD75FC4D7u, "Slide", true}, {0xCFBC19DCu, "Grip", true},
        {0x4B776B47u, "Grip", true}, {0x1A5A77C4u, "Bolt", true}, {0x7F50EC22u, "Pump", true}, {0x178C6B56u, "Fire mode", true}, {0x8D9127BBu, "Shell Holder", false}, {0xB05D5208u, "Magazine Well", false}};
    for (const GfSlotName& e : t) if (e.slot == s) return &e;
    return nullptr;
}
const SvInst* GfHeld(const std::vector<SvInst>& body, std::uint32_t gun) {
    const SvInst* f = nullptr;
    for (const SvInst& b : body) if (b.hash == gun && (!f || (!f->obj && b.obj))) f = &b;
    return f;
}
static int GfRank(const std::string& n) {
    static const char* const o[] = {"Scope", "Iron Sights", "Muzzle", "Barrel", "Magazine", "Grip", "Stock", "Underbarrel", "Handguard", "Flashlight & Laser", "Pump", "Slide", "Receiver", "Bolt", "Fire mode", "Shell Holder", "Magazine Well"};
    for (int i = 0; i < 17; ++i) if (n == o[i]) return i;
    return 20;
}
bool GfBuild(std::uint32_t gun, bool last) {
    static const char* const kCat[14] = {"Scope", "Muzzle", "Barrel", "Magazine", "Grip", "Stock", "Underbarrel", "Paint & Wraps", "Camo", "Materials", "Finishes", "Tints", "Skins & Variants", "Other"};
    std::vector<SvInst> body; int inv = 0;
    SvBodyNow(body, inv);
    const SvInst* me = GfHeld(body, gun);
    std::uint32_t kit = 0; std::vector<std::uint32_t> on = me ? me->parts : std::vector<std::uint32_t>{};
    std::vector<std::uint32_t> slots;
    auto add = [&](std::uint32_t s) { if (s && std::find(slots.begin(), slots.end(), s) == slots.end()) slots.push_back(s); };
    std::uint32_t tmp[64];
    int live = 0;
    if (me && me->own) {
        static SvKid k[32]; static SvKid c[64];
        const int n = SvKids(inv, me->guid, 0, k, 32);
        for (int i = 0; i < n; ++i) if (k[i].kids && !SvIsRare(k[i].item, gun)) {
            kit = k[i].item;
            live = GfSlots(kit, true, tmp, 64);
            for (int s = 0; s < live; ++s) add(tmp[s]);
            const int m = SvKids(inv, k[i].guid, 0, c, 64);
            for (int q = 0; q < m; ++q) {
                add(c[q].slot);
                if (std::find(on.begin(), on.end(), c[q].item) == on.end()) on.push_back(c[q].item);
                const int d = GfSlots(c[q].item, true, tmp, 64);
                for (int s = 0; s < d; ++s) add(tmp[s]);
            }
            break;
        }
    }
    if (!kit && !last) return false;
    const wepfits::WSlots* off = nullptr; int best = 0; bool tie = false;
    for (int i = 0; i < wepfits::kSlotsN; ++i) {
        int hit = 0;
        for (int c = 0; c < wepfits::kSlots[i].nCats; ++c) for (int q = 0; q < wepfits::kSlots[i].cats[c].n; ++q)
            hit += std::find(on.begin(), on.end(), wepfits::kSlots[i].cats[c].comps[q]) != on.end();
        if (hit > best) best = hit, tie = false, off = &wepfits::kSlots[i]; else if (hit && hit == best) tie = true;
    }
    if (tie || best < 2) off = nullptr;
    auto offName = [&](std::uint32_t h) -> const char* {
        if (off) for (int c = 0; c < off->nCats; ++c) for (int q = 0; q < off->cats[c].n; ++q) if (off->cats[c].comps[q] == h) return off->cats[c].name;
        return nullptr;
    };
    std::vector<GfTab> tabs;
    for (std::uint32_t s : slots) { GfTab t; t.slot = s; tabs.push_back(std::move(t)); }
    std::vector<GfTab> extra;
    int hidden = 0, unknown = 0, byList = 0;
    for (const WepMod& m : kWepMods) {
        const auto f = compFits_.find(m.hash);
        if (f != compFits_.end() && !f->second.empty()) {
            bool fits = false;
            if (!offName(m.hash) && std::find(on.begin(), on.end(), m.hash) == on.end()) { ++hidden; continue; }
            add(f->second[0]);
            if (std::none_of(tabs.begin(), tabs.end(), [&](const GfTab& t) { return t.slot == f->second[0]; })) { GfTab t; t.slot = f->second[0]; tabs.push_back(std::move(t)); }
            for (GfTab& t : tabs) if (std::find(f->second.begin(), f->second.end(), t.slot) != f->second.end()) { fits = true; if (std::find(t.parts.begin(), t.parts.end(), m.hash) == t.parts.end()) t.parts.push_back(m.hash); }
            hidden += !fits;
            continue;
        }
        const char* n = offName(m.hash);
        if (!n) { ++unknown; continue; }
        ++byList;
        auto e = std::find_if(extra.begin(), extra.end(), [&](const GfTab& t) { return t.name == n; });
        if (e == extra.end()) { GfTab t; t.name = n; t.slot = 0xF0000000u + static_cast<std::uint32_t>(extra.size()); extra.push_back(std::move(t)); e = extra.end() - 1; }
        e->parts.push_back(m.hash);
    }
    for (GfTab& t : tabs) {
        if (const GfSlotName* k = GfSlotInfo(t.slot)) { t.name = k->name; continue; }
        std::map<std::string, int> votes;
        for (std::uint32_t h : t.parts) if (const char* n = offName(h)) votes[n] += 3;
        if (votes.empty()) for (const WepMod& m : kWepMods) if (std::find(t.parts.begin(), t.parts.end(), m.hash) != t.parts.end()) ++votes[kCat[m.cat < 0 || m.cat > 13 ? 13 : m.cat]];
        int top = 0; for (const auto& [n, v] : votes) if (v > top) top = v, t.name = n;
    }
    for (GfTab& e : extra) tabs.push_back(std::move(e));
    std::stable_sort(tabs.begin(), tabs.end(), [](const GfTab& a, const GfTab& b) { return GfRank(a.name) < GfRank(b.name); });
    std::vector<std::string> names; std::vector<std::vector<std::uint32_t>> comps; std::vector<std::uint32_t> ids;
    std::string line; bool paint = false; int single = 0;
    for (GfTab& t : tabs) {
        if (t.parts.empty()) continue;
        if (const GfSlotName* k = GfSlotInfo(t.slot); t.parts.size() == 1 && (!k || k->need) && std::find(on.begin(), on.end(), t.parts[0]) != on.end()) { ++single; continue; }
        int same = 1; for (const std::string& n : names) same += n == t.name || n.rfind(t.name + " ", 0) == 0;
        if (same > 1) t.name += " " + std::to_string(same);
        paint = paint || GfRank(t.name) == 20;
        line += (line.empty() ? "" : ", ") + t.name + " " + std::to_string(t.parts.size());
        names.push_back(t.name); ids.push_back(t.slot); comps.push_back(std::move(t.parts));
    }
    char b[230]; std::snprintf(b, sizeof(b), "trainer: gun editor: %08X %s: kit %08X, %d slots from the game, %zu in all, offline match %d; %zu tabs, %d parts can't fit, %d by the list, %d no data, %d single",
                               gun, NameForHash(gun), kit, live, slots.size(), off ? best : 0, names.size(), hidden, byList, unknown, single); Log(b);
    if (!line.empty()) Log("trainer: gun editor: tabs: " + line);
    gfNoPaint_ = !paint; gfRead_ = kit != 0 || off;
    wepSlotNames_ = std::move(names); wepSlotComps_ = std::move(comps); wepSlotIds_ = std::move(ids); wepSlotsFor_ = gun;
    ++listVersion;
    return true;
}
struct GfDo { bool quiet = false; int stage = 0; std::uint32_t gun = 0, slot = 0, want = 0, old = 0; std::uint64_t until = 0, next = 0; std::string tab, say; } gfDo_;
static std::uint32_t GfIn(const std::vector<std::uint32_t>& parts, const std::vector<std::uint32_t>& slots, std::uint32_t slot) {
    for (std::size_t i = 0; i < parts.size() && i < slots.size(); ++i) if (slots[i] == slot) return parts[i];
    return 0;
}
void GfPut(const SvInst& me, std::uint32_t slot, std::uint32_t want) {
    std::vector<std::uint32_t> off, on;
    for (std::size_t i = 0; i < me.ask.size(); ++i) if (me.askSlots[i] == slot && me.ask[i] != want) off.push_back(me.ask[i]);
    if (std::any_of(me.ask.begin(), me.ask.end(), [&](std::uint32_t h) { return SvIsRare(h, me.hash); })) {
        for (std::uint32_t h : me.ask) if (SvIsRare(h, me.hash)) off.push_back(h);
        for (std::size_t i = 0; i < me.parts.size() && i < me.slots.size(); ++i) if (me.slots[i] != slot && std::find(me.ask.begin(), me.ask.end(), me.parts[i]) == me.ask.end()) on.push_back(me.parts[i]);
    }
    if (want && std::find(me.ask.begin(), me.ask.end(), want) == me.ask.end()) on.push_back(want);
    SvBodyDo(me, 2, off); SvBodyDo(me, 1, on);
}
void GfDoTick(std::uint64_t now) {
    GfDo& j = gfDo_;
    if (!j.stage || now < j.next) return;
    j.next = now + 80;
    std::vector<SvInst> body; int inv = 0;
    SvBodyNow(body, inv);
    const SvInst* me = GfHeld(body, j.gun);
    if (SvInHand() != j.gun || !me || !me->obj) { Log("trainer: gun editor: the gun left the hand, stopped"); j = GfDo{}; return; }
    const std::uint32_t asked = GfIn(me->ask, me->askSlots, j.slot), shown = GfIn(me->parts, me->slots, j.slot);
    const std::uint32_t goal = j.stage == 1 ? j.want : j.old;
    const bool late = now >= j.until;
    const bool ok = goal ? shown == goal || (late && asked == goal && shown) : !shown;
    if (!ok && !late) return;
    char b[210]; std::snprintf(b, sizeof(b), "trainer: gun editor: %08X %s: %s: wanted %08X \"%s\", asked %08X, shown %08X -> %s", j.gun, NameForHash(j.gun), j.tab.c_str(), goal, goal ? WepModName(goal) : "nothing", asked, shown, ok ? "ok" : "not on"); Log(b);
    if (j.quiet && (ok || j.stage == 2)) { (j.stage == 1 ? gfSetOk_ : gfSetNo_)++; j = GfDo{}; return; }
    if (j.stage == 2) { WswSay(ok ? "THE GAME DID NOT TAKE " + std::string(WepModName(j.want)) : std::string("PICK ANOTHER PART FOR THIS SLOT"), 3000); j = GfDo{}; return; }
    if (ok) { WswSay(j.say, 3000); j = GfDo{}; return; }
    std::string l = "trainer: gun editor: asked:"; char x[24];
    for (std::uint32_t h : me->ask) { std::snprintf(x, sizeof(x), " %08X", h); l += x; }
    l += " shown:"; for (std::uint32_t h : me->parts) { std::snprintf(x, sizeof(x), " %08X", h); l += x; }
    Log(l);
    GfPut(*me, j.slot, j.old);
    j.stage = 2; j.until = now + 1200;
}
int gfSetOk_ = 0, gfSetNo_ = 0;
std::vector<std::pair<std::uint32_t, std::uint32_t>> gfSet_;
std::uint32_t gfSetGun_ = 0; std::string gfSetName_;
void GfAsk() { gfAt_ = GetTickCount64() + 150; gfTry_ = 0; }
void GfTick(std::uint64_t now) {
    GfDoTick(now);
    const std::uint32_t gun = SvInHand();
    if (!gfSetName_.empty() && !gfDo_.stage) {
        if (gun != gfSetGun_) { gfSet_.clear(); gfSetName_.clear(); WswSay("THE GUN CHANGED, STOPPED", 2500); }
        else if (!gfSet_.empty()) { const auto n = gfSet_.front(); gfSet_.erase(gfSet_.begin()); GfSet(gun, n.first, n.second, gfSetName_, true); }
        else {
            char b[150]; std::snprintf(b, sizeof(b), "trainer: gun editor: %s on %08X: %d parts on, %d refused", gfSetName_.c_str(), gun, gfSetOk_, gfSetNo_); Log(b);
            WswSay(gfSetNo_ ? std::to_string(gfSetNo_) + " PARTS OF " + gfSetName_ + " COULD NOT GO ON" : gfSetName_ + ": DONE", 3500);
            gfSetName_.clear();
        }
    }
    if (gun != gfGun_) {
        gfGun_ = gun; gfOrig_.clear(); GfAsk();
        const int cls = gun ? SvClass(gun) : 0;
        if ((cls != 2 && cls != 3) || SvTool(gun)) {
            gfAt_ = 0; gfRead_ = true; wepSlotNames_.clear(); wepSlotComps_.clear(); wepSlotIds_.clear(); wepSlotsFor_ = gun; ++listVersion;
        }
    }
    if (!gfAt_ || now < gfAt_ || !GfIndex()) return;
    if (gc_.stage || svGun_.stage || vf_.phase || gfDo_.stage) { gfAt_ = now + 300; return; }
    if (GfBuild(gun, ++gfTry_ >= 8)) gfAt_ = 0; else gfAt_ = now + 400;
}
void GfApply(std::size_t tab, std::uint32_t slot, std::uint32_t hash) {
    const std::uint32_t gun = SvInHand();
    if (gfDo_.stage) return;
    if (gun != wepSlotsFor_ || tab >= wepSlotIds_.size() || wepSlotIds_[tab] != slot) { WswSay("THE GUN CHANGED, PICK AGAIN", 2500); GfAsk(); return; }
    if (hash && GfSlotOf(hash)) slot = GfSlotOf(hash);
    GfSet(gun, slot, hash, wepSlotNames_[tab], false);
}
static bool GfNeed(std::uint32_t slot) {
    if (const GfSlotName* i = GfSlotInfo(slot)) return i->need;
    return slot == 0x05F45B6Au || slot == 0x668EAB4Fu || slot == 0x81AF9EB2u || slot == 0x38E45E65u;
}
void GfUnique(std::uint32_t item, std::uint32_t hash, bool all) {
    const std::uint32_t gun = SvInHand();
    if (gfDo_.stage || !gfSetName_.empty()) return;
    for (const UniqueSet& u : kUniqueSets) if (u.item == item) {
        if (gun != u.base) { WswSay("THE GUN CHANGED, PICK AGAIN", 2500); GfAsk(); return; }
        for (int i = 0; i < u.count; ++i) {
            const UniquePart& p = kUniqueParts[u.first + i];
            if (!all && p.hash != hash) continue;
            if (GfSlotOf(p.hash) != p.slot) { char b[110]; std::snprintf(b, sizeof(b), "trainer: gun editor: %08X %s: slot %08X, the game says %08X", p.hash, p.label, p.slot, GfSlotOf(p.hash)); Log(b); if (!all) WswSay("THIS PART IS NOT IN YOUR GAME", 3000); continue; }
            if (!all) { GfSet(gun, p.slot, hash, p.label, false); return; }
            gfSet_.emplace_back(p.slot, p.hash);
        }
        if (!all || gfSet_.empty()) return;
        for (const auto& r : kRareWeapons) if (r.item == item) gfSetName_ = NiceName(r.name, true);
        if (gfSetName_.empty()) gfSetName_ = "UNIQUE";
        gfSetGun_ = gun; gfSetOk_ = gfSetNo_ = 0;
        return;
    }
}
void GfMine() {
    if (gfDo_.stage || !gfSetName_.empty()) return;
    if (gfOrig_.empty()) { WswSay("NOTHING WAS CHANGED ON THIS GUN", 2500); return; }
    for (const auto& [slot, part] : gfOrig_) gfSet_.emplace_back(slot, 0u);
    gfSetName_ = "YOUR OWN PARTS"; gfSetGun_ = SvInHand(); gfSetOk_ = gfSetNo_ = 0;
}
void GfSet(std::uint32_t gun, std::uint32_t slot, std::uint32_t hash, const std::string& tab, bool quiet) {
    std::vector<SvInst> body; int inv = 0;
    SvBodyNow(body, inv);
    const SvInst* me = GfHeld(body, gun);
    if (!me || !me->obj) { gfSet_.clear(); gfSetName_.clear(); WswSay("TAKE THE GUN IN YOUR HAND FIRST", 3000); return; }
    const std::uint32_t asked = GfIn(me->ask, me->askSlots, slot), shown = GfIn(me->parts, me->slots, slot), cur = asked ? asked : shown;
    if (!gfOrig_.count(slot)) gfOrig_[slot] = cur;
    const bool need = GfNeed(slot);
    std::uint32_t orig = gfOrig_[slot];
    if (!orig && need) for (std::size_t t = 0; t < wepSlotIds_.size(); ++t) if (wepSlotIds_[t] == slot) for (std::uint32_t h : wepSlotComps_[t]) if (std::strstr(WepModName(h), "Standard")) { orig = h; break; }
    GfDo j; j.gun = gun; j.slot = slot; j.tab = tab; j.quiet = quiet; j.old = shown ? cur : orig;
    if (quiet && (hash ? shown == hash || asked == hash : shown == orig)) { ++gfSetOk_; return; }
    if (!hash) j.want = orig, j.say = j.tab + ": BACK TO THE ORIGINAL";
    else if (shown && (asked == hash || shown == hash)) {
        if (need && (!orig || orig == hash)) { WswSay("THIS GUN NEEDS ONE, PICK ANOTHER " + j.tab, 3000); return; }
        j.want = need ? orig : 0u; j.say = std::string(WepModName(hash)) + (need ? " IS OFF, THE ORIGINAL IS BACK" : " IS OFF");
    } else j.want = hash, j.say = std::string(WepModName(hash)) + " IS ON";
    GfPut(*me, slot, j.want);
    j.stage = 1; j.next = GetTickCount64() + 60; j.until = GetTickCount64() + 1500;
    gfDo_ = std::move(j);
}
