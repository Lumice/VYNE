struct MissionRow { const char* title; unsigned id, script, lead; };
struct MissionGroup { const char* name; int first, n; };
#include "trainer_missionlist.inc"
int msShown_ = -1, msRow_ = -1;
int msStage_ = 0;
bool msSkip_ = false, msLead_ = false, msSaved_ = false, msPassed_ = false;
unsigned msScript_ = 0;
int msAsks_ = 0;
std::uint64_t msAt_ = 0, msNext_ = 0, msGone_ = 0, msArmAt_ = 0, msSureAt_ = 0;
int msSureRow_ = -1, msSureWhat_ = 0;
std::string msOldTitle_;
float msPlace_[3] = {};

int MsPick() {
    const Feature *g = Find("ms.group"), *m = Find("ms.mission");
    if (!g || !m) return 0;
    const MissionGroup& q = kMissionGroups[std::clamp(g->i, 0, static_cast<int>(std::size(kMissionGroups)) - 1)];
    return q.first + std::clamp(m->i, 0, q.n - 1);
}
void MsList() {
    const Feature* g = Find("ms.group");
    Feature* m = Find("ms.mission");
    if (!g || !m || g->i == msShown_) return;
    msShown_ = std::clamp(g->i, 0, static_cast<int>(std::size(kMissionGroups)) - 1);
    const MissionGroup& q = kMissionGroups[msShown_];
    m->options.clear();
    for (int i = 0; i < q.n; ++i) m->options.emplace_back(kMissions[q.first + i].title);
    m->i = 0;
    ++listVersion;
}
void MsSay(const std::string& s, int ms) { flash_ = s, flashUntil_ = GetTickCount64() + static_cast<std::uint64_t>(ms); Log("trainer: missions: " + s); }
int MsRunning() {
#ifdef _WIN32
    if (!mny::Base()) return -1;
    unsigned long long progs[400];
    unsigned threads = 0;
    vicat::LivePrograms(reinterpret_cast<unsigned char*>(mny::Base()), progs, &threads);
    for (unsigned i = 0; i < threads && i < 400; ++i) {
        const unsigned h = vicat::ProgramHash(progs[i]);
        for (int k = 0; k < static_cast<int>(std::size(kMissions)); ++k) if (kMissions[k].script == h) return k;
    }
#endif
    return -1;
}
bool MsPass() {
#ifdef _WIN32
    if (passArmed_ || GetTickCount64() < passCooldown_) return false;
    unsigned long long size = 0;
    unsigned char* base = vicat::TitleBase(&size);
    const int rc = base ? vicat::ArmPassMission(base, &passArmed_) : -1;
    if (rc != 1) { Log(rc ? "trainer: missions: the pass does not fit this game build" : "trainer: missions: no mission controller loaded yet"); return false; }
    passStage_ = 1, passArmedAt_ = GetTickCount64(), passAt_ = passArmedAt_ + 500;
    passFrame_ = exists_("GET_FRAME_COUNT") ? A::GET_FRAME_COUNT() : 0;
    return true;
#else
    return false;
#endif
}
static unsigned MsFlags(unsigned id) {
    return shvi::native_exists("_0x9F423A432B425A7F") ? static_cast<unsigned>(RawNative("_0x9F423A432B425A7F", {id})[0]) : 0u;
}
static bool MsIsDone(unsigned f) { return (f & 0x80u) != 0; }
static bool MsIsOpen(unsigned f) { return (f & 0x180u) == 0x100u; }
static int MsFirstOpen(int from = 0) {
    for (int i = from; i < static_cast<int>(std::size(kMissions)); ++i) if (MsIsOpen(MsFlags(kMissions[i].id))) return i;
    return -1;
}
static std::string MsOpenNames() {
    std::string s;
    int n = 0;
    for (int i = MsFirstOpen(); i >= 0 && n < 3; i = MsFirstOpen(i + 1), ++n) s += (n ? ", " : "") + std::string(kMissions[i].title);
    return n ? s : "NOTHING";
}
struct RpStep { char what; unsigned id; unsigned long long lo, hi; int bit; };
std::vector<RpStep> rpUndo_;
int rpRow_ = -1;
bool rpRan_ = false;
int rpVoid_ = 0;
std::uint64_t rpGone_ = 0, rpPoll_ = 0;
static bool RpBit(unsigned id, int bit) { return (RawNative("_0x1F246A04BDDA99AE", {id, static_cast<std::uint64_t>(bit)})[0] & 0xFF) != 0; }
void RpUndo(const char* why) {
    if (rpUndo_.empty()) { rpRow_ = -1; return; }
    for (auto s = rpUndo_.rbegin(); s != rpUndo_.rend(); ++s) {
        if (s->what == 'f') RawNative("_0xF7049FB4CE6EA969", {s->id, static_cast<std::uint64_t>(s->bit)});
        else if (s->what == 'n') RawNative("_0x480014E54CD33903", {s->id, 0});
        else RawNative("_0x7467DC6EF5A16C74", {s->lo, s->hi, 0});
    }
    const bool ok = rpRow_ < 0 || MsIsDone(MsFlags(kMissions[rpRow_].id));
    Log("trainer: missions: replay of " + std::string(rpRow_ >= 0 ? kMissions[rpRow_].title : "?") + " put back (" + why + "), " + std::to_string(rpUndo_.size()) + " changes, " + (ok ? "finished again" : "NOT MARKED FINISHED"));
    rpUndo_.clear(), rpRow_ = -1, rpRan_ = false, rpGone_ = 0;
}
void RpTick(std::uint64_t now) {
    if (rpRow_ < 0 || now < rpPoll_) return;
    rpPoll_ = now + 1000;
    if (!Valid(ctx_.ped)) {
        if (++rpVoid_ >= 6) Log("trainer: missions: replay forgotten, a save was loaded"), rpUndo_.clear(), rpRow_ = -1, rpRan_ = false, rpGone_ = 0;
        return;
    }
    rpVoid_ = 0;
    if (EvRunning(kMissions[rpRow_].script)) { rpRan_ = true, rpGone_ = 0; return; }
    if (!rpRan_) return;
    if (!rpGone_) rpGone_ = now;
    if (now - rpGone_ < 25000) return;
    const std::string t = kMissions[rpRow_].title;
    RpUndo("the replay is over");
    MsSay("REPLAY OVER: " + t + " IS MARKED FINISHED AGAIN", 6000);
}
void RpBegin(int row) {
    const MissionRow& r = kMissions[row];
    const MissionReplay* m = nullptr;
    for (const MissionReplay& q : kMissionReplay) if (q.id == r.id) m = &q;
    static const char* const kNeed[] = {"_0x1F246A04BDDA99AE", "_0xF7049FB4CE6EA969", "_0xC663AE0D5D968A80", "_0x480014E54CD33903", "_0x7467DC6EF5A16C74"};
    for (const char* n : kNeed) if (!shvi::native_exists(n)) m = nullptr;
    if (!m) { MsSay(std::string(r.title) + " CAN'T BE REPLAYED: THE GAME HAS NO MARKER FOR IT. LOAD AN OLDER SAVE FROM \"MISSION SAVES\"", 8000); return; }
    if (msStage_ || ssStage_) { MsSay("STILL BUSY WITH THE LAST ONE, WAIT OR PRESS CANCEL", 3000); return; }
    if (rpRow_ >= 0) { MsSay(std::string("FIRST FINISH THE REPLAY OF ") + kMissions[rpRow_].title + ", OR PRESS CANCEL", 5000); return; }
    if (m->who) {
        const ModelKey other = m->who == 1 ? 0x6B13B6B43F959856ull : 0xFBF1DAE41545B75Dull;
        if (ModelOf(ctx_.ped) == other) { MsSay(std::string(r.title) + " IS ONLY FOR " + (m->who == 1 ? "JASON" : "LUCIA") + ": SWITCH CHARACTER FIRST", 6000); return; }
    }
    if (RpBit(r.id, 2)) { MsSay(std::string("NOT NOW: THE STORY HIDES ") + r.title + " AT THIS POINT", 5000); return; }
    float at[3] = {};
    if (!wardhook::missionPlace || !wardhook::missionPlace(r.id, at)) { MsSay(std::string("NO PLACE ON THE MAP FOR ") + r.title, 5000); return; }
    const std::uint64_t t = GetTickCount64();
    if (msSureRow_ != row || msSureWhat_ != 4 || t - msSureAt_ > 6000) {
        msSureRow_ = row, msSureWhat_ = 4, msSureAt_ = t;
        MsSay(std::string("PRESS AGAIN TO REPLAY: ") + r.title + " (YOUR SAVES ARE COPIED FIRST)", 6000);
        return;
    }
    msSureRow_ = -1;
    if (!msSaved_) {
        std::string where;
        msSaved_ = BackUpSaves(&where);
        if (!msSaved_) { MsSay("NOT STARTED: YOUR SAVES COULD NOT BE COPIED", 5000); return; }
        Log("trainer: missions: saves copied to " + where);
    }
    const unsigned was = MsFlags(r.id), hubWas = m->hub ? MsFlags(m->hub) : 0;
    rpRow_ = row, rpRan_ = false, rpGone_ = 0;
    RawNative("_0x7467DC6EF5A16C74", {m->lo, m->hi, 1}), rpUndo_.push_back({'c', 0, m->lo, m->hi, 0});
    if (!RpBit(r.id, 0)) RawNative("_0x480014E54CD33903", {r.id, 1}), rpUndo_.push_back({'n', r.id, 0, 0, 0});
    if (m->hub && !RpBit(m->hub, 0)) RawNative("_0x480014E54CD33903", {m->hub, 1}), rpUndo_.push_back({'n', m->hub, 0, 0, 0});
    for (const int bit : {7, 10}) if (RpBit(r.id, bit)) RawNative("_0xC663AE0D5D968A80", {r.id, static_cast<std::uint64_t>(bit)}), rpUndo_.push_back({'f', r.id, 0, 0, bit});
    const unsigned is = MsFlags(r.id);
    char b[260];
    std::snprintf(b, sizeof(b), "trainer: missions: replay '%s' (id %08X): flags %X -> %X, marker entry %08X %X -> %X, %d changes, place %.1f %.1f %.1f", r.title, r.id, was, is, m->hub, hubWas,
                  m->hub ? MsFlags(m->hub) : 0, static_cast<int>(rpUndo_.size()), at[0], at[1], at[2]);
    Log(b);
    if (MsIsDone(is)) { RpUndo("the game did not take it"), MsSay(std::string("THE GAME DID NOT TAKE THE REPLAY OF ") + r.title, 6000); return; }
    std::copy(at, at + 3, msPlace_);
    msRow_ = row, msSkip_ = false, msLead_ = false, msPassed_ = false, msScript_ = r.script, msAsks_ = 0, msAt_ = t, msNext_ = 0, msGone_ = 0, msArmAt_ = 0, msOldTitle_ = saveTitle_, msStage_ = 1;
    const Vec3 me = A::GET_ENTITY_COORDS(ctx_.ped, true), to = V(at[0], at[1], at[2]);
    if (Dist2(me, to) > 12.0f * 12.0f) StartSafeTeleport(ctx_, r.title, V(to.x, to.y, to.z + 1.0f)), stp_.exact = true, stp_.snap = true;
}
bool MsKeepSaves() {
    if (msSaved_) return true;
    std::string where;
    msSaved_ = BackUpSaves(&where);
    Log(msSaved_ ? "trainer: missions: saves copied to " + where : std::string("trainer: missions: the saves could not be copied"));
    return msSaved_;
}
void MsBegin(int row, bool skip) {
#ifdef _WIN32
    if (!Valid(ctx_.ped)) return;
    const MissionRow& r = kMissions[row];
    const std::uint64_t now = GetTickCount64();
    const int run = MsRunning();
    if (run >= 0) {
        if (skip && run == row) {
            if (!MsKeepSaves()) { MsSay("NOT SKIPPED: YOUR SAVES COULD NOT BE COPIED", 5000); return; }
            msRow_ = row, msScript_ = r.script, msStage_ = 3, msSkip_ = true, msPassed_ = false, msAt_ = now, msArmAt_ = now, msGone_ = 0, msOldTitle_ = saveTitle_;
            MsSay(std::string("SKIPPING THE MISSION YOU ARE IN: ") + r.title, 6000);
        } else MsSay(std::string("A MISSION IS RUNNING: ") + kMissions[run].title + ". FINISH OR QUIT IT FIRST", 5000);
        return;
    }
    if (msStage_) { MsSay("STILL BUSY WITH THE LAST ONE, WAIT OR PRESS CANCEL", 3000); return; }
    if (!wardhook::missionArm || !wardhook::missionPlace) { MsSay("NOT POSSIBLE ON THIS GAME BUILD", 4000); return; }
    if (const unsigned f = MsFlags(r.id); shvi::native_exists("_0x9F423A432B425A7F") && !MsIsOpen(f)) {
        if (MsIsDone(f)) { if (skip) MsSay(std::string(r.title) + " IS ALREADY FINISHED", 4000); else RpBegin(row); }
        else MsSay(std::string(r.title) + " IS STILL LOCKED. OPEN NOW: " + MsOpenNames() + ". USE \"SKIP THE STORY UP TO THIS MISSION\" TO GET THERE", 9000);
        return;
    }
    if (msSureRow_ != row || msSureWhat_ != (skip ? 2 : 1) || now - msSureAt_ > 6000) {
        msSureRow_ = row, msSureWhat_ = skip ? 2 : 1, msSureAt_ = now;
        MsSay(std::string(skip ? "PRESS AGAIN TO SKIP: " : "PRESS AGAIN TO START: ") + r.title + " (YOUR SAVES ARE COPIED FIRST)", 6000);
        return;
    }
    msSureRow_ = -1;
    if (!MsKeepSaves()) { MsSay(skip ? "NOT SKIPPED: YOUR SAVES COULD NOT BE COPIED" : "NOT STARTED: YOUR SAVES COULD NOT BE COPIED", 5000); return; }
    msLead_ = false;
    msRow_ = row, msSkip_ = skip, msPassed_ = false, msScript_ = r.script, msAsks_ = 0, msAt_ = now, msNext_ = 0, msGone_ = 0, msArmAt_ = 0, msOldTitle_ = saveTitle_;
    msStage_ = 1;
    float at[3] = {};
    const bool have = wardhook::missionPlace(r.id, at);
    char b[260];
    std::snprintf(b, sizeof(b), "trainer: missions: %s '%s' (id %08X, script %08X%s), place %s %.1f %.1f %.1f, story save '%s'", skip ? "skip" : "start", r.title, r.id, msScript_,
                  r.lead ? ", has a lead-in" : "", have ? "from the map table" : "unknown", at[0], at[1], at[2], saveTitle_.c_str());
    Log(b);
    if (!have) { msStage_ = 0, MsSay(std::string("NO PLACE ON THE MAP FOR ") + r.title + ", IT ONLY STARTS FROM THE MISSION BEFORE IT", 7000); return; }
    std::copy(at, at + 3, msPlace_);
    {
        const Vec3 me = A::GET_ENTITY_COORDS(ctx_.ped, true), to = V(at[0], at[1], at[2]);
        if (Dist2(me, to) > 12.0f * 12.0f) StartSafeTeleport(ctx_, r.title, V(to.x, to.y, to.z + 1.0f)), stp_.exact = true, stp_.snap = true;
    }
#else
    (void)row, (void)skip;
#endif
}
void MsTick() {
    MsList();
#ifdef _WIN32
    if (!msStage_) return;
    const std::uint64_t now = GetTickCount64();
    if (now < msNext_) return;
    msNext_ = now + 500;
    const MissionRow& r = kMissions[msRow_];
    if (msStage_ == 1) {
        if (stp_.phase == 1 || stp_.phase == 2) { if (now - msAt_ > 60000) msStage_ = 0, MsSay("NOT STARTED: THE TRIP TOOK TOO LONG", 5000); return; }
        if (now - msAt_ < 2500) return;
        msStage_ = 2, msAt_ = now;
    }
    if (msStage_ == 2) {
        if (EvRunning(r.script) || (r.lead && EvRunning(r.lead))) {
            msLead_ = !EvRunning(r.script), msScript_ = msLead_ ? r.lead : r.script, msStage_ = 3, msAt_ = now;
            flash_ = std::string(msLead_ ? "THE PEOPLE ARE HERE, WALK UP TO THEM: " : msSkip_ ? "SKIPPING: " : "MISSION STARTED: ") + r.title, flashUntil_ = now + 7000;
            Log(std::string("trainer: missions: the game started ") + (msLead_ ? "the lead-in" : "the mission itself") + " after " + std::to_string(msAsks_) + " looks");
            return;
        }
        if (!msAsks_++ && rpRow_ == msRow_) {
            flash_ = std::string("THE MARKER OF ") + r.title + " IS COMING BACK, WALK INTO IT", flashUntil_ = now + 7000;
        } else if (msAsks_ == 1) {
            char said[400] = "";
            const int n = wardhook::missionArm(r.id, r.script, r.lead, msPlace_, said, sizeof(said));
            Log(std::string("trainer: missions: ") + std::to_string(n) + " entries told yes: " + said);
            if (!n) { msStage_ = 0, MsSay(std::string("COULD NOT START: ") + r.title + " IS NOT ON THE GAME'S MAP RIGHT NOW", 6000); return; }
            flash_ = std::string("ASKING THE GAME TO START: ") + r.title, flashUntil_ = now + 6000;
        }
        if (rpRow_ == msRow_) {
            if (now - msAt_ > 60000) {
                char b[160];
                std::snprintf(b, sizeof(b), "trainer: missions: replay not started after 60 s, flags %X", MsFlags(r.id));
                Log(b);
                msStage_ = 0, MsSay(std::string(r.title) + " HAS NOT STARTED YET: ITS MARKER MAY NEED A CALL OR ANOTHER TIME OF DAY. CANCEL PUTS IT BACK", 10000);
            }
            return;
        }
        if (now - msAt_ > 45000 || wardhook::encQuit.load()) {
            unsigned s[6] = {};
            wardhook::encState(s);
            char b[260];
            std::snprintf(b, sizeof(b), "trainer: missions: not started. The game asked %u times, said no %u (last reason %u, all %X), made %u, blocks lifted %u, starts %u", s[0], s[1], s[2], s[3], s[4], s[5], wardhook::encStarts.load());
            Log(b);
            wardhook::encOff();
            msStage_ = 0, MsSay(std::string("THE GAME DID NOT START ") + r.title + ". SAY \"CHECK THE LOG\"", 8000);
        }
        return;
    }
    if (msLead_ && EvRunning(r.script)) {
        msLead_ = false, msScript_ = r.script, msAt_ = now, msArmAt_ = 0, msGone_ = 0;
        Log("trainer: missions: the lead-in went over into the mission");
        flash_ = std::string(msSkip_ ? "SKIPPING: " : "MISSION STARTED: ") + r.title, flashUntil_ = now + 6000;
    }
    const bool on = EvRunning(msScript_);
    if (!on) {
        if (!msGone_) { msGone_ = now; return; }
        if (now - msGone_ < 3000) return;
        const std::string sec = std::to_string((msGone_ - msAt_) / 1000);
        msStage_ = 0, wardhook::encOff();
        if (msSkip_ && msPassed_) MsSay(std::string("MISSION SKIPPED: ") + r.title + ". THE GAME FINISHED IT", 7000);
        else if (msGone_ - msAt_ < 10000) MsSay(std::string("IT STARTED BUT QUIT BY ITSELF: ") + r.title, 7000);
        else Log(std::string("trainer: missions: '") + r.title + "' ended after " + sec + " s");
        Log("trainer: missions: script gone after " + sec + " s, story save '" + msOldTitle_ + "' -> '" + saveTitle_ + "'");
        return;
    }
    msGone_ = 0;
    if (msLead_) { if (now - msAt_ > 300000) msStage_ = 0, wardhook::encOff(), Log("trainer: missions: stopped watching the lead-in after 5 minutes"); return; }
    if (!msSkip_) { if (now - msAt_ > 15000) msStage_ = 0, wardhook::encOff(), Log(std::string("trainer: missions: '") + r.title + "' is running normally"); return; }
    if (!msArmAt_) msArmAt_ = msAt_ + 9000;
    if (now >= msArmAt_) {
        const bool did = MsPass();
        if (did) msPassed_ = true;
        Log(did ? "trainer: missions: told the mission's own controller: passed" : "trainer: missions: pass not taken yet, trying again");
        msArmAt_ = now + 14000;
    }
    if (now - msAt_ > 120000) msStage_ = 0, wardhook::encOff(), MsSay(std::string("COULD NOT SKIP: ") + r.title + " IS STILL RUNNING, PLAY IT OR QUIT IT FROM THE PAUSE MENU", 9000);
#endif
}
void MsCancel() {
    if (!msStage_ && !ssStage_ && rpRow_ < 0) { MsSay("NOTHING TO CANCEL", 2500); return; }
    msStage_ = 0, ssStage_ = 0;
    if (rpRow_ >= 0 && !EvRunning(kMissions[rpRow_].script)) {
        const std::string t = kMissions[rpRow_].title;
        RpUndo("cancelled");
        MsSay("REPLAY CANCELLED: " + t + " IS MARKED FINISHED AGAIN", 5000);
        return;
    }
    if (wardhook::encOff) wardhook::encOff();
    MsSay("CANCELLED. A MISSION ALREADY RUNNING HAS TO BE QUIT FROM THE PAUSE MENU", 5000);
}
#include "trainer_chapters.inc"
void MsFeatures() {
    std::vector<std::string> g;
    for (const MissionGroup& q : kMissionGroups) g.push_back(std::string(q.name) + " (" + std::to_string(q.n) + ")");
    ChoiceList(Category::Story, "ms.group", "Part of the story", {}, std::move(g), [this](Ctx&, Feature&) { MsList(); });
    ChoiceList(Category::Story, "ms.mission", "Mission", {}, {"-"}, [](Ctx&, Feature&) {});
    ChoiceList(Category::Story, "ms.open", "Open now", {}, {"-"}, [](Ctx&, Feature&) {});
    Action(Category::Story, "ms.openstart", "Start the open one (press twice)", {"GET_ENTITY_COORDS"}, [this](Ctx&, Feature&) { MsOpenGo(false); });
    Action(Category::Story, "ms.openskip", "Skip the open one (press twice)", {"GET_ENTITY_COORDS"}, [this](Ctx&, Feature&) { MsOpenGo(true); });
    Action(Category::Story, "ms.start", "Start or replay this mission (press twice)", {"GET_ENTITY_COORDS"}, [this](Ctx&, Feature&) { MsList(), MsBegin(MsPick(), false); });
    Action(Category::Story, "ms.skip", "Skip this mission (press twice)", {"GET_ENTITY_COORDS"}, [this](Ctx&, Feature&) { MsList(), MsBegin(MsPick(), true); });
    Action(Category::Story, "ms.stop", "Cancel", {}, [this](Ctx&, Feature&) {
        MsCancel();
    });
    Action(Category::Story, "ms.upto", "Skip the story up to this mission (press twice)", {"GET_ENTITY_COORDS"}, [this](Ctx&, Feature&) { MsList(), SsBegin(MsPick(), 0); });
    MsList();
}
