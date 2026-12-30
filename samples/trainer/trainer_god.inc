struct InvMark { Ref who{}; unsigned script = 0; };
inline static std::vector<InvMark> invMarks_;
struct InvCalls {
    unsigned char* base = nullptr;
    bool ok = false;
    InvCalls() {
        unsigned long long size = 0;
        base = vicat::TitleBase(&size);
        static constexpr unsigned char a[14] = {0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x28, 0x8B, 0x69}, b[8] = {0x48, 0x8B, 0x01, 0xFF, 0x49, 0x10, 0x75, 0x2A},
                                       c[14] = {0x56, 0x48, 0x83, 0xEC, 0x20, 0xE8, 0x96, 0xCC, 0xC7, 0xFF, 0x48, 0x85, 0xC0, 0x74}, d[14] = {0x41, 0x56, 0x56, 0x57, 0x55, 0x53, 0x48, 0x8B, 0x15, 0xAB, 0xEC, 0x77, 0x05, 0x8B},
                                       e[14] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83}, f[14] = {0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x30, 0x48, 0x8D, 0x7C, 0x24, 0x2C, 0x48, 0x89},
                                       g[14] = {0x56, 0x53, 0x48, 0x83, 0xEC, 0x38, 0x48, 0x8B, 0x01, 0x48, 0x8B, 0x49, 0x08, 0x48};
        const auto is = [&](unsigned at, const unsigned char* w, std::size_t n) { return std::memcmp(base + at, w, n) == 0; };
        ok = base && size > 0x0AAD5000u && is(0x4B40u, a, 14) && is(0x04D9DAB0u, b, 8) && is(0x007BA630u, c, 14) && is(0x051CCAF0u, d, 14) && is(0x019D0A70u, e, 14) && is(0x04F61E80u, f, 14) && is(0x03C26990u, g, 14);
        Log(ok ? "trainer: god mode: own entries are taken away again: ok" : "trainer: god mode: another build of the game, the plain way");
    }
};
static const InvCalls& InvGame() { static const InvCalls c; return c; }
static unsigned InvScript() {
    alignas(16) unsigned id[4] = {};
    reinterpret_cast<char (*)(unsigned*)>(InvGame().base + 0x04F61E80u)(id);
    return id[0];
}
static bool InvList(const Ref& who, std::vector<unsigned>& scripts, const std::vector<unsigned>* drop = nullptr, int at = 1) {
    const InvCalls& g = InvGame();
    if (!g.ok || !Valid(who)) return false;
    void* lock = g.base + 0x0AAD44E0u;
    alignas(16) unsigned char ref[32] = {};
    static_assert(sizeof(Ref) >= 16);
    std::memcpy(ref, &who, 16);
    bool person = false;
    reinterpret_cast<void (*)(void*)>(g.base + 0x4B40u)(lock);
    unsigned char* ent = reinterpret_cast<unsigned char* (*)(void*)>(g.base + 0x007BA630u)(ref);
    unsigned char kind = 0;
    if (ent && vicat::SnapRead(&kind, reinterpret_cast<unsigned long long>(ent) + 0x30, 1) && kind == 3) {
        unsigned char* own = reinterpret_cast<unsigned char* (*)(void*)>(g.base + 0x051CCAF0u)(ent);
        struct { unsigned cap, pad; unsigned long long at; } t{};
        if (own && vicat::SnapRead(&t, reinterpret_cast<unsigned long long>(own) + 0x18 + at * 16ull, 16) && t.cap <= 4096u) {
            person = true;
            for (unsigned i = 0; i < t.cap; ++i) {
                struct { signed char full[16]; unsigned key[16][2]; } b{};
                if (!vicat::SnapRead(&b, t.at + i * 144ull, 144)) break;
                for (int k = 0; k < 16; ++k) if (b.full[k] >= 0 && b.key[k][1] == 0x48391B87u) scripts.push_back(b.key[k][0]);
            }
            if (drop) for (const unsigned s : *drop) if (std::find(scripts.begin(), scripts.end(), s) != scripts.end())
                reinterpret_cast<void (*)(void*, int, unsigned long long)>(g.base + 0x019D0A70u)(own + 0x10, at, s | 0x48391B87ull << 32);
        }
    }
    reinterpret_cast<void (*)(void*)>(g.base + 0x04D9DAB0u)(lock);
    return person;
}
static void InvSet(const Ref& who, bool on) {
    std::vector<unsigned> has, mine;
    for (const InvMark& m : invMarks_) if (Same(m.who, who)) mine.push_back(m.script);
    if (!InvList(who, has, on ? nullptr : &mine)) { A::SET_ENTITY_INVINCIBLE(who, on); return; }
    if (on) {
        if (!has.empty()) return;
        const unsigned s = InvScript();
        A::SET_ENTITY_INVINCIBLE(who, true);
        if (std::find(mine.begin(), mine.end(), s) == mine.end()) invMarks_.push_back({who, s});
        if (invMarks_.size() > 400) invMarks_.erase(invMarks_.begin(), invMarks_.begin() + 200);
        return;
    }
    invMarks_.erase(std::remove_if(invMarks_.begin(), invMarks_.end(), [&](const InvMark& m) { return Same(m.who, who); }), invMarks_.end());
}
inline static std::vector<InvMark> frzMarks_;
static void FrzSet(const Ref& who, bool on) {
    std::vector<unsigned> has, mine;
    for (const InvMark& m : frzMarks_) if (Same(m.who, who)) mine.push_back(m.script);
    if (!InvList(who, has, on ? nullptr : &mine, 0)) { A::FREEZE_ENTITY_POSITION(who, on); return; }
    if (on) {
        for (const unsigned s : mine) if (std::find(has.begin(), has.end(), s) != has.end()) return;
        const unsigned s = InvScript();
        const bool theirs = std::find(has.begin(), has.end(), s) != has.end();
        A::FREEZE_ENTITY_POSITION(who, true);
        if (!theirs && std::find(mine.begin(), mine.end(), s) == mine.end()) frzMarks_.push_back({who, s});
        if (frzMarks_.size() > 400) frzMarks_.erase(frzMarks_.begin(), frzMarks_.begin() + 200);
        return;
    }
    if (mine.empty()) A::FREEZE_ENTITY_POSITION(who, false);
    frzMarks_.erase(std::remove_if(frzMarks_.begin(), frzMarks_.end(), [&](const InvMark& m) { return Same(m.who, who); }), frzMarks_.end());
}
static std::string FrzWho(const Ref& who) {
    std::vector<unsigned> has;
    if (!InvList(who, has, nullptr, 0)) return "?";
    std::string s;
    for (const unsigned id : has) s += (s.empty() ? "" : " ") + std::to_string(id);
    return s.empty() ? "nobody" : "script " + s;
}
Ref invPed_{};
std::uint64_t invAt_ = 0;
std::string invSaid_;
void InvWatch(std::uint64_t now) {
    if (now < invAt_ || !Valid(ctx_.ped)) return;
    invAt_ = now + 1000;
    if (!Same(invPed_, ctx_.ped)) {
        if (Valid(invPed_) && A::DOES_ENTITY_EXIST(invPed_)) InvSet(invPed_, false);
        invPed_ = ctx_.ped;
    }
    const Feature* god = Find("player.god");
    if ((god && god->on) || stp_.phase != 0) { invSaid_.clear(); return; }
    for (const InvMark& m : invMarks_) if (Same(m.who, ctx_.ped)) { InvSet(ctx_.ped, false); Log("trainer: god mode is off: an entry of the menu was still on you, taken away"); break; }
    std::vector<unsigned> has;
    if (!InvList(ctx_.ped, has)) return;
    std::string s;
    for (const unsigned id : has) s += " " + std::to_string(id);
    if (s != invSaid_) invSaid_ = s, Log(s.empty() ? "trainer: god mode is off and nothing keeps you unhurtable" : "trainer: god mode is off, but the game itself keeps you unhurtable, script" + s);
}
