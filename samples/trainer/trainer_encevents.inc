struct EncPlace { float x, y, z, ax, ay, az; const char* near_; };
struct EncEvent { const char* name; unsigned script; int first, n; };
#include "trainer_encplaces.inc"
static constexpr int kEncCount = static_cast<int>(sizeof(kEncEvents) / sizeof(kEncEvents[0]));
int evShown_ = -1, evLast_ = -1;
int evWatch_ = -1;
std::uint64_t evWatchFrom_ = 0, evWatchNext_ = 0;
bool evWasOn_ = false;
int evArm_ = -1;
bool evArmTried_ = false, evArmForce_ = false, evStarted_ = false, evSaved_ = false;
std::uint64_t evArmFrom_ = 0, evArmNext_ = 0, evGone_ = 0;
Vec3 evArmPos_{};
static std::string EvWhy(unsigned raw) {
    switch (raw) {
        case 3: return "THE GAME WANTS ANOTHER CHARACTER OR AREA FOR IT";
        case 4: return "SOMETHING IN THE STORY OR WORLD HAS TO BE ON FIRST";
        case 5: return "NOT ALLOWED RIGHT NOW (MISSION, WANTED OR SIMILAR)";
        case 6: return "ALREADY USED";
        case 8: return "ANOTHER ACTIVITY IS IN THE WAY";
        case 10: return "NOT LOADED HERE";
        case 11: case 12: return "IT OR SOMETHING LIKE IT HAPPENED NOT LONG AGO";
        case 13: return "TOO MANY THINGS ARE GOING ON NEARBY";
        case 14: return "THE SPOT IS ON SCREEN, LOOK AWAY";
        case 15: return "YOU ARE TOO CLOSE, STEP BACK AND RETURN";
        case 16: return "ITS OWN CONDITION IS NOT MET (STORY OR TIME)";
        default: return "THE GAME SAYS NO (REASON " + std::to_string(raw) + ")";
    }
}
static bool EvStoryOnly(unsigned script) { return script == 0xF78BC0FAu; }
void EvDisarm(const char* why) {
#ifdef _WIN32
    if (evArm_ < 0) return;
    unsigned s[6] = {};
    if (wardhook::encState) wardhook::encState(s);
    if (wardhook::encOff) wardhook::encOff();
    char b[320];
    std::snprintf(b, sizeof(b), "trainer: encounter page: '%s' let go (%s). Asked %u, said no %u, last reason %u, all reasons %X, made %d, blocks lifted %u",
                  kEncEvents[evArm_].name, why, s[0], s[1], s[2], s[3], static_cast<int>(s[4]) - 1, s[5]);
    Log(b);
#else
    (void)why;
#endif
    evArm_ = -1;
}
void EvArmTick() {
#ifdef _WIN32
    if (evArm_ < 0) return;
    const std::uint64_t now = GetTickCount64();
    if (now < evArmNext_) return;
    evArmNext_ = now + 500;
    const EncEvent& e = kEncEvents[evArm_];
    if (!evArmTried_) {
        if (stp_.phase == 1 || stp_.phase == 2) return;
        evArmTried_ = true;
        unsigned others[kEncCount];
        int n = 0;
        for (const EncEvent& o : kEncEvents) if (o.script && o.script != e.script) others[n++] = o.script;
        const float at[3] = {evArmPos_.x, evArmPos_.y, evArmPos_.z};
        char said[300] = "not in this build";
        const int ok = wardhook::encArm ? wardhook::encArm(e.script, at, others, n, evArmForce_, said, sizeof(said)) : 0;
        Log(std::string("trainer: encounter page: '") + e.name + "': " + said);
        if (!ok) { evArm_ = -1; return; }
    }
    if (wardhook::encQuit.load()) {
        const std::string t = std::string("IT STARTED BUT QUIT BY ITSELF: ") + e.name + ". IT NEEDS SOMETHING FROM THE STORY";
        if (now - wardhook::encStartedAt.load() < 20000) flash_ = t, flashUntil_ = now + 8000;
        EvDisarm("its script quit, not started again");
        return;
    }
    if (EvRunning(e.script)) { evStarted_ = true, evGone_ = 0; }
    else if (evStarted_) { if (!evGone_) evGone_ = now; else if (now - evGone_ > 4000) { EvDisarm("it ended"); return; } }
    else if (now - evArmFrom_ > 90000) { EvDisarm("not started in 90 s"); return; }
    if (now - evArmFrom_ > 15000 && Valid(ctx_.ped)) {
        const Vec3 me = A::GET_ENTITY_COORDS(ctx_.ped, true);
        const float dx = me.x - evArmPos_.x, dy = me.y - evArmPos_.y;
        if (dx * dx + dy * dy > 400.0f * 400.0f) EvDisarm("you left");
    }
#endif
}
static bool EvRunning(unsigned script) {
#ifdef _WIN32
    if (!script || !mny::Base()) return false;
    unsigned long long progs[400];
    unsigned threads = 0;
    vicat::LivePrograms(reinterpret_cast<unsigned char*>(mny::Base()), progs, &threads);
    for (unsigned i = 0; i < threads && i < 400; ++i) if (vicat::ProgramHash(progs[i]) == script) return true;
#endif
    return false;
}
static std::vector<std::string> EvNames() {
    std::vector<std::string> v;
    for (const EncEvent& e : kEncEvents) v.push_back(e.n > 1 ? std::string(e.name) + " (" + std::to_string(e.n) + " places)" : std::string(e.name));
    return v;
}
int EvPick() { const Feature* f = Find("enc.event"); return f ? std::clamp(f->i, 0, kEncCount - 1) : 0; }
void EvPlaces(bool force = false) {
    const int k = EvPick();
    Feature* p = Find("enc.place");
    if (!p || (k == evShown_ && !force)) return;
    evShown_ = k;
    p->options.assign(1, "Nearest to me");
    for (int i = 0; i < kEncEvents[k].n; ++i) p->options.push_back(std::to_string(i + 1) + ": near " + kEncPlaces[kEncEvents[k].first + i].near_);
    p->i = 0;
    ++listVersion;
}
int EvNearest(int k) {
    const Vec3 me = A::GET_ENTITY_COORDS(ctx_.ped, true);
    int best = kEncEvents[k].first; float bd = 1e18f;
    for (int i = 0; i < kEncEvents[k].n; ++i) {
        const EncPlace& q = kEncPlaces[kEncEvents[k].first + i];
        const float d = (q.x - me.x) * (q.x - me.x) + (q.y - me.y) * (q.y - me.y);
        if (d < bd) bd = d, best = kEncEvents[k].first + i;
    }
    return best;
}
void EvGo(int k, int at) {
    if (!Valid(ctx_.ped)) return;
    const EncEvent& e = kEncEvents[k];
    const EncPlace& q = kEncPlaces[at];
    evLast_ = at;
    EvDisarm("another one chosen");
    const Feature* force = Find("enc.force");
    evArmForce_ = force && force->on;
    if (evArmForce_ && EvStoryOnly(e.script)) {
        evArmForce_ = false;
        flash_ = std::string(e.name) + ": ONLY STARTS IN THE STORY, IT NEEDS JASON AND LUCIA TOGETHER", flashUntil_ = GetTickCount64() + 9000;
    }
    if (evArmForce_ && !evSaved_) {
        std::string where;
        evSaved_ = BackUpSaves(&where);
        Log(evSaved_ ? "trainer: encounter page: saves copied to " + where : std::string("trainer: encounter page: the saves could not be copied, nothing is started by force"));
        if (!evSaved_) evArmForce_ = false;
    }
    evArm_ = k, evArmTried_ = false, evStarted_ = false, evGone_ = 0, evArmFrom_ = GetTickCount64(), evArmNext_ = 0, evArmPos_ = V(q.x, q.y, q.z);
    evWasOn_ = EvRunning(e.script);
    StartSafeTeleport(ctx_, e.name, V(q.ax, q.ay, q.az + 1.0f));
    stp_.exact = true, stp_.snap = true;
    const float dx = q.x - q.ax, dy = q.y - q.ay;
    if (dx * dx + dy * dy > 1.0f) { float h = std::atan2(-dx, dy); if (h < 0) h += 6.2831853f; stp_.heading = h; }
    evWatch_ = k, evWatchFrom_ = GetTickCount64(), evWatchNext_ = evWatchFrom_ + 3000;
    Log(std::string("trainer: encounter page: going to '") + e.name + "', place " + std::to_string(at - e.first + 1) + " of " + std::to_string(e.n) + (evWasOn_ ? ", already running" : ""));
}
void EvNext() {
    const int k = EvPick();
    const EncEvent& e = kEncEvents[k];
    const int at = evLast_ >= e.first && evLast_ < e.first + e.n ? e.first + (evLast_ - e.first + 1) % e.n : EvNearest(k);
    EvGo(k, at);
}
void EvTick() {
    EvPlaces();
    EvArmTick();
    if (evWatch_ < 0 || stp_.phase == 1 || stp_.phase == 2) return;
    const std::uint64_t now = GetTickCount64();
    if (now < evWatchNext_) return;
    evWatchNext_ = now + 1500;
    const EncEvent& e = kEncEvents[evWatch_];
    if (!e.script) { evWatch_ = -1; return; }
    if (EvRunning(e.script)) {
        Log(std::string("trainer: encounter page: the game runs '") + e.name + "' after " + std::to_string((now - evWatchFrom_) / 1000) + " s");
        flash_ = std::string("ENCOUNTER LOADED: ") + e.name, flashUntil_ = now + 5000;
        evWatch_ = -1;
    } else if (now - evWatchFrom_ > 40000) {
        Log(std::string("trainer: encounter page: '") + e.name + "' did not start in 40 s");
        std::string why;
#ifdef _WIN32
        unsigned s[6] = {};
        if (evArm_ >= 0 && wardhook::encState) wardhook::encState(s);
        if (EvStoryOnly(e.script)) why = ": IT NEEDS JASON AND LUCIA TOGETHER IN THE STORY";
        else if (s[1]) why = ": " + EvWhy(s[2]);
#endif
        if (why.empty() && e.n > 1) why = " (TRY ITS NEXT PLACE)";
        flash_ = std::string("NOT STARTED YET: ") + e.name + why, flashUntil_ = now + 8000;
        evWatch_ = -1;
    }
}
void EvFeatures() {
    ChoiceList(Category::Story, "enc.event", ("Encounter (" + std::to_string(kEncCount) + ")").c_str(), {}, EvNames(), [this](Ctx&, Feature&) { EvPlaces(); });
    ChoiceList(Category::Story, "enc.place", "Place", {}, {"Nearest to me"}, [](Ctx&, Feature&) {});
    Action(Category::Story, "enc.go", "Go to this encounter", {"GET_ENTITY_COORDS"}, [this](Ctx&, Feature&) {
        EvPlaces();
        const int k = EvPick();
        const Feature* p = Find("enc.place");
        EvGo(k, p && p->i > 0 && p->i <= kEncEvents[k].n ? kEncEvents[k].first + p->i - 1 : EvNearest(k));
    });
    Toggle(Category::Story, "enc.force", "Start it even if the game says no", {}, Hold::None, [](Ctx&, Feature&) {});
    if (Feature* f = Find("enc.force")) f->on = true;
    Action(Category::Story, "enc.next", "Go to its next place", {"GET_ENTITY_COORDS"}, [this](Ctx&, Feature&) { EvNext(); });
    Action(Category::Story, "enc.random", "Surprise me (any encounter)", {"GET_ENTITY_COORDS"}, [this](Ctx&, Feature&) {
        const int k = static_cast<int>((GetTickCount64() / 7) % static_cast<std::uint64_t>(kEncCount));
        if (Feature* f = Find("enc.event")) f->i = k;
        EvPlaces();
        EvGo(k, kEncEvents[k].first + static_cast<int>((GetTickCount64() / 3) % static_cast<std::uint64_t>(kEncEvents[k].n)));
    });
}
