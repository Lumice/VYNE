static constexpr unsigned kChapterConds[6] = {0x5E9C6225u, 0xB09393B7u, 0xB3156907u, 0xCC9B51B9u, 0x009DFBEDu, 0xEB86F9E1u};
static constexpr int kStoryRows = 79;
int chNow_ = 0, chWas_ = 0;
std::uint64_t chPoll_ = 0, msFlagPoll_ = 0;
int ssStage_ = 0;
int ssRow_ = -1, ssChapter_ = 0, ssLast_ = -1, ssDone_ = 0;
int ssTries_[128] = {};
std::uint64_t ssAt_ = 0, ssSeen_ = 0, ssNext_ = 0, ssSayAt_ = 0;
long long ssSave_ = 0;

static int ChapterNow() {
    if (!shvi::native_exists("_0xD0D3FDB70A5FEE95")) return 0;
    int c = 0;
    for (int k = 0; k < 6; ++k) if (RawNative("_0xD0D3FDB70A5FEE95", {kChapterConds[k]})[0] & 0xFF) c = k + 1;
    return c;
}
std::vector<int> msOpen_;
void MsOpenGo(bool skip) {
    const Feature* f = Find("ms.open");
    if (msOpen_.empty() || !f) { MsSay("NO MISSION IS OPEN RIGHT NOW. PLAY ON (CALL, SLEEP OR SWITCH CHARACTER) UNTIL ONE OPENS", 6000); return; }
    MsBegin(msOpen_[static_cast<std::size_t>(std::clamp(f->i, 0, static_cast<int>(msOpen_.size()) - 1))], skip);
}
void MsMark(std::uint64_t now) {
    if (now < msFlagPoll_) return;
    msFlagPoll_ = now + 3000;
    Feature* m = Find("ms.mission");
    if (!m || msShown_ < 0 || !Valid(ctx_.ped)) return;
    if (Feature* o = Find("ms.open")) {
        std::vector<int> open;
        for (int i = MsFirstOpen(); i >= 0; i = MsFirstOpen(i + 1)) open.push_back(i);
        if (open != msOpen_ || o->options.empty() || o->options[0] == "-") {
            const int had = o->i >= 0 && o->i < static_cast<int>(msOpen_.size()) ? msOpen_[static_cast<std::size_t>(o->i)] : -1;
            msOpen_ = open;
            o->options.clear(), o->i = 0;
            for (std::size_t k = 0; k < open.size(); ++k) { o->options.emplace_back(kMissions[open[k]].title); if (open[k] == had) o->i = static_cast<int>(k); }
            if (open.empty()) o->options.emplace_back("(nothing right now)");
            ++listVersion;
            Log("trainer: missions: open now: " + MsOpenNames());
        }
    }
    const MissionGroup& q = kMissionGroups[msShown_];
    bool changed = false;
    for (int i = 0; i < q.n && i < static_cast<int>(m->options.size()); ++i) {
        const unsigned f = MsFlags(kMissions[q.first + i].id);
        std::string s = std::string(kMissions[q.first + i].title) + (MsIsDone(f) ? "  (finished)" : MsIsOpen(f) ? "  (OPEN NOW)" : "");
        if (s != m->options[static_cast<std::size_t>(i)]) m->options[static_cast<std::size_t>(i)] = std::move(s), changed = true;
    }
    if (changed) ++listVersion;
}
static std::filesystem::path ChapterBox(int n) { const std::string r = SrRoot(); return r.empty() ? std::filesystem::path() : std::filesystem::path(r) / "story-saves" / "_chapters" / std::to_string(n); }
void ChapterList() {
    Feature* c = Find("ch.pick");
    if (!c) return;
    const int had = c->i;
    c->options.clear();
    for (int n = 1; n <= 6; ++n) {
        std::string t; float pct = 0; unsigned long long when = 0;
        const std::filesystem::path box = ChapterBox(n), v = box.empty() ? box : MrVersionIn(box);
        char b[64];
        if (!v.empty() && MrHead(v, &t, &pct, &when)) std::snprintf(b, sizeof(b), "Chapter %d  (ready, %.0f%%)", n, pct);
        else std::snprintf(b, sizeof(b), "Chapter %d  (no save yet)", n);
        c->options.emplace_back(b);
    }
    c->i = std::clamp(had, 0, 5);
    ++listVersion;
}
void ChapterKeep(const std::filesystem::path& ver) {
    if (chNow_ < 1 || chNow_ != chWas_) return;
    const std::filesystem::path box = ChapterBox(chNow_);
    std::error_code ec;
    if (box.empty() || std::filesystem::exists(box, ec)) return;
    if (!MrCopy(ver, box / ver.parent_path().filename() / ver.filename(), false)) { std::filesystem::remove_all(box, ec); Log("trainer: chapters: copy failed"); return; }
    Log("trainer: chapters: kept a save for chapter " + std::to_string(chNow_) + " (" + saveTitle_ + ")");
    ChapterList();
}
void ChapterLoad() {
    const Feature* c = Find("ch.pick");
    const int n = c ? c->i + 1 : 1;
    MrPoint p;
    const std::filesystem::path box = ChapterBox(n);
    if (!box.empty()) p.ver = MrVersionIn(box);
    if (p.ver.empty() || !MrHead(p.ver, &p.name, &p.pct, &p.when)) { MrSay("NO SAVE FOR CHAPTER " + std::to_string(n) + " YET: USE \"SKIP THE STORY TO THIS CHAPTER\"", 6000); return; }
    if (ssStage_ || msStage_) { MrSay("CANCEL THE MISSION SKIP FIRST", 4000); return; }
    p.name = "CHAPTER " + std::to_string(n) + " (" + p.name + ")";
    MrLoad(p, 1);
}
void SsStop(const std::string& say, int ms) {
    Log("trainer: story skip: stopped after " + std::to_string(ssDone_) + " missions, chapter " + std::to_string(chNow_) + ", save " + saveTitle_);
    ssStage_ = 0, MsSay(say, ms);
}
void SsBegin(int row, int chapter) {
    if (!Valid(ctx_.ped)) return;
    if (rpRow_ >= 0) { MsSay("FIRST FINISH OR CANCEL THE REPLAY", 4000); return; }
    if (ssStage_) { MsSay("ALREADY SKIPPING THE STORY. PRESS CANCEL TO STOP", 4000); return; }
    if (msStage_) { MsSay("STILL BUSY WITH THE LAST ONE, WAIT OR PRESS CANCEL", 3000); return; }
    if (!shvi::native_exists("_0x9F423A432B425A7F") || !wardhook::missionArm) { MsSay("NOT POSSIBLE ON THIS GAME BUILD", 4000); return; }
    chNow_ = ChapterNow();
    const std::string to = chapter ? "CHAPTER " + std::to_string(chapter) : kMissions[row].title;
    if (chapter && chNow_ >= chapter) { MsSay("YOUR STORY IS ALREADY IN CHAPTER " + std::to_string(chNow_), 5000); return; }
    if (!chapter) {
        const unsigned f = MsFlags(kMissions[row].id);
        if (MsIsDone(f)) { MsSay(to + " IS ALREADY FINISHED IN YOUR STORY", 5000); return; }
        if (MsIsOpen(f)) { MsSay(to + " IS ALREADY OPEN: PRESS START", 5000); return; }
    }
    const std::uint64_t now = GetTickCount64();
    const int key = chapter ? 1000 + chapter : 2000 + row;
    if (msSureRow_ != key || msSureWhat_ != 3 || now - msSureAt_ > 6000) {
        msSureRow_ = key, msSureWhat_ = 3, msSureAt_ = now;
        MsSay("PRESS AGAIN: SKIPS EVERY MISSION UP TO " + to + ". YOUR REAL STORY MOVES ON (SAVES ARE COPIED FIRST)", 6000);
        return;
    }
    msSureRow_ = -1;
    if (Feature* old = Find("story.skipto"); old && old->on) old->on = false, Log("trainer: story skip: the old skip switch was on, turned off");
    ssRow_ = chapter ? -1 : row, ssChapter_ = chapter, ssLast_ = -1, ssDone_ = 0, ssStage_ = 1, ssAt_ = now, ssSeen_ = 0, ssNext_ = 0, ssSayAt_ = 0;
    std::fill(std::begin(ssTries_), std::end(ssTries_), 0);
    Log("trainer: story skip: to " + to + ", from chapter " + std::to_string(chNow_) + ", save " + saveTitle_);
    MsSay("SKIPPING THE STORY TO " + to + ". PRESS CANCEL TO STOP", 6000);
}
void ChTick() {
#ifdef _WIN32
    const std::uint64_t now = GetTickCount64();
    MsMark(now);
    RpTick(now);
    if (now >= chPoll_ && Valid(ctx_.ped)) chPoll_ = now + 20000, chWas_ = chNow_, chNow_ = ChapterNow();
    if (!ssStage_ || now < ssNext_) return;
    ssNext_ = now + 1000;
    if (!Valid(ctx_.ped) || A::IS_ENTITY_DEAD(ctx_.ped)) { ssAt_ = now; return; }
    static_assert(std::size(kMissions) <= std::size(ssTries_));
    if (ssStage_ == 2) {
        if (msStage_) return;
        const bool did = msPassed_ && MsIsDone(MsFlags(kMissions[ssLast_].id));
        ssStage_ = 3, ssAt_ = now;
        Log(std::string("trainer: story skip: ") + kMissions[ssLast_].title + (msPassed_ ? did ? " passed, the game says finished" : " passed, not marked finished yet" : " was not skipped"));
        return;
    }
    if (ssStage_ == 3) {
        const bool did = MsIsDone(MsFlags(kMissions[ssLast_].id));
        if (now - ssAt_ < (did && saveTime_ != ssSave_ ? 20000u : did ? 60000u : 30000u)) return;
        if (did) ++ssDone_;
        ssStage_ = 1, ssAt_ = now, ssSeen_ = 0;
        return;
    }
    if (ssChapter_ && ChapterNow() >= ssChapter_) { SsStop("CHAPTER " + std::to_string(ssChapter_) + " REACHED. " + std::to_string(ssDone_) + " MISSIONS SKIPPED", 10000); return; }
    if (ssRow_ >= 0) {
        const unsigned f = MsFlags(kMissions[ssRow_].id);
        if (MsIsOpen(f) || MsIsDone(f) || EvRunning(kMissions[ssRow_].script)) { SsStop(std::string("READY: ") + kMissions[ssRow_].title + " IS OPEN NOW. " + std::to_string(ssDone_) + " MISSIONS SKIPPED", 10000); return; }
    }
    int row = MsRunning();
    if (row >= 0) {
        if (!ssSeen_) ssSeen_ = now;
        if (now - ssSeen_ < 12000) return;
        if (ssTries_[row] >= 2) { SsStop(std::string("STOPPED: ") + kMissions[row].title + " DOES NOT LET ITSELF BE SKIPPED. PLAY IT, THEN PRESS AGAIN", 10000); return; }
    } else {
        ssSeen_ = 0;
        const bool side = now - ssAt_ > 25000;
        for (int i = 0; i < (side ? static_cast<int>(std::size(kMissions)) : kStoryRows) && row < 0; ++i)
            if (ssTries_[i] < 2 && MsIsOpen(MsFlags(kMissions[i].id))) row = i;
        if (row < 0) {
            if (now - ssAt_ > 150000) SsStop("NO MISSION IS OPEN RIGHT NOW. PLAY ON (CALL, SLEEP OR SWITCH CHARACTER) UNTIL ONE OPENS, THEN PRESS AGAIN", 12000);
            else if (now >= ssSayAt_) ssSayAt_ = now + 20000, flash_ = "WAITING FOR THE GAME TO OPEN THE NEXT MISSION", flashUntil_ = now + 5000;
            return;
        }
    }
    ++ssTries_[row], ssLast_ = row, ssSave_ = saveTime_, msPassed_ = false;
    Log(std::string("trainer: story skip: number ") + std::to_string(ssDone_ + 1) + " = " + kMissions[row].title);
    msSureRow_ = row, msSureWhat_ = 2, msSureAt_ = now;
    MsBegin(row, true);
    if (!msStage_) {
        if (!msSaved_) { SsStop("STOPPED: YOUR SAVES COULD NOT BE COPIED", 6000); return; }
        return;
    }
    ssStage_ = 2;
#endif
}
void ChFeatures() {
    ChoiceList(Category::Story, "ch.pick", "Chapter", {}, {"Chapter 1", "Chapter 2", "Chapter 3", "Chapter 4", "Chapter 5", "Chapter 6"}, [](Ctx&, Feature&) {});
    Action(Category::Story, "ch.load", "Load this chapter (press twice)", {}, [this](Ctx&, Feature&) { ChapterLoad(); });
    Action(Category::Story, "ch.skip", "Skip the story to this chapter (press twice)", {"GET_ENTITY_COORDS"}, [this](Ctx&, Feature&) { const Feature* c = Find("ch.pick"); SsBegin(-1, c ? c->i + 1 : 1); });
    Action(Category::Story, "ch.stop", "Cancel the skip", {}, [this](Ctx&, Feature&) { MsCancel(); });
    Action(Category::Story, "ch.back", "Put my own save back (press twice)", {}, [this](Ctx&, Feature&) { MrRestore(); });
    ChapterList();
}
bool ivOn_ = false, ivSaid_ = false;
std::uint64_t ivSince_ = 0, ivSeen_ = 0;
int ivLines_ = 0;
void IvTick() {
    static const bool have = exists_("IS_PED_RUNNING_TASK_ITEM_INTERACTION");
    if (!have) return;
    const std::uint64_t now = GetTickCount64();
    const bool is = Valid(ctx_.ped) && A::IS_PED_RUNNING_TASK_ITEM_INTERACTION(ctx_.ped, false);
    if (is) ivSeen_ = now;
    const bool on = is || (ivOn_ && now - ivSeen_ < 500);
    const Feature* sa = Find("player.safearms");
    if (on != ivOn_) {
        ivOn_ = on;
        if (on) ivSince_ = now, ivSaid_ = false;
        if (ivLines_++ < 120) Log(on ? std::string("trainer: item view: started, weapons anywhere ") + (sa && sa->on ? "waits" : "is off") : "trainer: item view: over after " + std::to_string((now - ivSince_) / 100) + "00 ms");
    }
    if (on && !ivSaid_ && now - ivSince_ > 1500) {
        ivSaid_ = true;
        if (ivLines_ < 120 && exists_("IS_FIRST_PERSON_CAMERA_ACTIVE")) Log(std::string("trainer: item view: first person ") + (A::IS_FIRST_PERSON_CAMERA_ACTIVE(true, false, false) ? "YES" : "no"));
    }
}
