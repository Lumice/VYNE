static constexpr const char* kDvIds[] = {
    "veh.accel", "veh.power", "veh.toppower", "veh.brakes", "veh.grip", "veh.nitro", "veh.nitropower", "veh.boostkmh", "veh.nolimit", "veh.maxkmh", "veh.seatbelt", "leo.speedo", "veh.steerbias", "mny.drift", "mny.grip",
    "mny.vgravity", "veh.nogravity", "mny.downforce", "mny.sticky", "mny.superbrake", "mny.hornboost", "veh.hornpower", "mny.carjump", "veh.jumppower", "mny.jumparound", "veh.autoflip", "veh.inffuel",
    "leo.bptyres", "veh.god", "veh.ghost", "veh.autorepair", "leo.novisdmg"};
using DvVals = std::vector<std::pair<std::string, double>>;
struct DvCar { int id = 0; ModelKey model = 0; std::string plate, name; DvVals vals; Ref car{}; };
std::vector<DvCar> dv_;
bool dvLoaded_ = false, dvAuto_ = true, dvDirty_ = false;
int dvNow_ = -1;
Ref dvIn_{}; std::uint64_t dvInAt_ = 0, dvNext_ = 0;
bool dvSeen_ = false;
DvVals dvBase_, dvEnter_;
static DvVals DvRead1(Trainer& t) { DvVals v; for (const char* id : kDvIds) if (const Feature* f = t.Find(id)) v.emplace_back(id, SvNum(*f)); return v; }
void DvPut(const DvVals& vals) {
    const std::string said = flash_;
    const std::uint64_t until = flashUntil_;
    for (int pass = 0; pass < 2; ++pass)
        for (const auto& [id, num] : vals) {
            Feature* f = Find(id);
            if (!f || std::find_if(std::begin(kDvIds), std::end(kDvIds), [&](const char* k) { return id == k; }) == std::end(kDvIds)) continue;
            const bool on = f->kind == Kind::Toggle && num != 0;
            if (on != (pass == 1)) continue;
            double want = num;
            if (f->kind == Kind::Float) want = std::clamp(want, static_cast<double>(f->fmin), static_cast<double>(f->fmax));
            if (std::fabs(SvNum(*f) - want) < 1e-4) continue;
            if (f->kind == Kind::Toggle) f->on = on; else if (f->kind == Kind::Float) f->f = static_cast<float>(want); else f->i = static_cast<int>(want);
            Activate(*f);
        }
    flash_ = said, flashUntil_ = until;
}
double DvGeneral(const Feature& f) {
    if (dvNow_ >= 0) for (const auto& [id, num] : dvBase_) if (id == f.id) return num;
    return SvNum(f);
}
std::string DvFile() { const std::string r = SvRoot(); return r.empty() ? r : r + "driving.txt"; }
bool DvSave() {
    std::string o = dvAuto_ ? "auto 1\n" : "auto 0\n";
    char b[200];
    for (const DvCar& c : dv_) {
        if (!c.id && c.plate.empty()) continue;
        std::string plate = c.plate.empty() ? "-" : c.plate;
        std::replace(plate.begin(), plate.end(), ' ', '_');
        std::snprintf(b, sizeof(b), "car %08X %016llX %s %.80s\n", static_cast<unsigned>(c.id), static_cast<unsigned long long>(c.model), plate.c_str(), c.name.c_str()); o += b;
        for (const auto& [id, num] : c.vals) std::snprintf(b, sizeof(b), "set %s %.6g\n", id.c_str(), num), o += b;
    }
    return SvPut(DvFile(), o);
}
void DvLoad() {
    dvLoaded_ = true;
    const std::string p = DvFile();
    FILE* f = p.empty() ? nullptr : std::fopen(p.c_str(), "rb");
    if (!f) return;
    char line[256];
    while (std::fgets(line, sizeof(line), f)) {
        unsigned id = 0; unsigned long long model = 0; char a[64] = {}, name[100] = {}; double num = 0; int on = 0;
        if (std::sscanf(line, "auto %d", &on) == 1) dvAuto_ = on != 0;
        else if (std::sscanf(line, "car %x %llx %63s %99[^\r\n]", &id, &model, a, name) >= 3) {
            if (dv_.size() >= 500) break;
            DvCar c; c.id = static_cast<int>(id), c.model = model, c.plate = a, c.name = name;
            if (c.plate == "-") c.plate.clear();
            std::replace(c.plate.begin(), c.plate.end(), '_', ' ');
            dv_.push_back(std::move(c));
        } else if (!dv_.empty() && std::sscanf(line, "set %63s %lf", a, &num) == 2) dv_.back().vals.emplace_back(a, num);
    }
    std::fclose(f);
    ++listVersion;
}
int DvIdOf(const Ref& v) {
    if (!exists_("DECOR_GET_INT") || !exists_("DECOR_EXIST_ON") || !A::DECOR_EXIST_ON(v, static_cast<std::int32_t>(0x45EEBD7Du))) return 0;
    return static_cast<int>(RawNative("DECOR_GET_INT", {v.lo, v.hi, 0x45EEBD7Du})[0]);
}
DvCar DvWho(const Ref& v) {
    DvCar c;
    c.car = v, c.model = ModelOf(v), c.id = DvIdOf(v);
    char p[9];
    if (const mny::u64 e = mny::Ptr(v); e && SvPlateRead(e, p)) c.plate = p;
    return c;
}
int DvFind(const DvCar& w) {
    for (std::size_t i = 0; i < dv_.size(); ++i) if (Valid(dv_[i].car) && Same(dv_[i].car, w.car) && dv_[i].model == w.model) return static_cast<int>(i);
    for (std::size_t i = 0; i < dv_.size(); ++i) if (w.id && dv_[i].id == w.id && dv_[i].model == w.model) return static_cast<int>(i);
    if (!w.plate.empty()) for (std::size_t i = 0; i < dv_.size(); ++i) {
        const DvCar& c = dv_[i];
        if (c.model != w.model || c.plate != w.plate || (c.id && w.id && c.id != w.id)) continue;
        if (Valid(c.car) && !Same(c.car, w.car) && A::DOES_ENTITY_EXIST(c.car)) continue;
        return static_cast<int>(i);
    }
    return -1;
}
void DvKnow(int i, const DvCar& w) {
    DvCar& c = dv_[static_cast<std::size_t>(i)];
    c.car = w.car;
    if ((w.id && c.id != w.id) || (!w.plate.empty() && c.plate != w.plate)) { if (w.id) c.id = w.id; if (!w.plate.empty()) c.plate = w.plate; dvDirty_ = true; }
}
void DvSay(const std::string& s, int ms = 4000) { flash_ = s, flashUntil_ = GetTickCount64() + static_cast<std::uint64_t>(ms); }
void DvKeepThis() {
    if (!ctx_.inVehicle || !Valid(ctx_.veh)) { DvSay("GET IN THE CAR FIRST"); return; }
    const DvCar w = DvWho(ctx_.veh);
    int i = DvFind(w);
    if (i < 0) {
        if (dv_.size() >= 500) { DvSay("TOO MANY CARS, DELETE SOME FIRST"); return; }
        dv_.push_back(w), i = static_cast<int>(dv_.size()) - 1;
        dv_.back().name = NiceName(SvCarName(w.model), false) + (w.plate.empty() ? "" : " " + w.plate);
    }
    DvKnow(i, w);
    dv_[static_cast<std::size_t>(i)].vals = DvRead1(*this);
    if (dvAuto_ && dvNow_ != i) { if (dvNow_ < 0) dvBase_ = Same(dvIn_, ctx_.veh) && !dvEnter_.empty() ? dvEnter_ : dv_[static_cast<std::size_t>(i)].vals; dvNow_ = i; }
    const bool ok = DvSave();
    dvDirty_ = false, ++listVersion;
    const DvCar& c = dv_[static_cast<std::size_t>(i)];
    DvSay(!ok ? std::string("COULD NOT WRITE THE FILE") : SvUp(c.name) + (c.id || !c.plate.empty() ? ": OPTIONS SAVED FOR THIS CAR" : ": SAVED, BUT THIS ONE HAS NO PLATE, SO ONLY UNTIL IT IS GONE"));
}
void DvUse(int i) {
    if (!ctx_.inVehicle || !Valid(ctx_.veh)) { DvSay("GET IN THE CAR FIRST"); return; }
    if (i < 0) i = DvFind(DvWho(ctx_.veh));
    if (i < 0 || i >= static_cast<int>(dv_.size())) { DvSay("NOTHING SAVED FOR THIS CAR"); return; }
    const DvVals v = dv_[static_cast<std::size_t>(i)].vals;
    DvPut(v);
    DvSay("LOADED THE OPTIONS OF " + SvUp(dv_[static_cast<std::size_t>(i)].name));
}
void DvLeave() {
    if (dvNow_ < 0) return;
    const DvVals v = std::move(dvBase_);
    dvNow_ = -1, dvBase_.clear();
    DvPut(v);
}
void DvDrop(int i) {
    if (i < 0) { if (!ctx_.inVehicle || !Valid(ctx_.veh)) { DvSay("GET IN THE CAR FIRST"); return; } i = DvFind(DvWho(ctx_.veh)); }
    if (i < 0 || i >= static_cast<int>(dv_.size())) { DvSay("NOTHING SAVED FOR THIS CAR"); return; }
    const std::string n = dv_[static_cast<std::size_t>(i)].name;
    if (dvNow_ == i) DvLeave();
    else if (dvNow_ > i) --dvNow_;
    dv_.erase(dv_.begin() + i);
    ++listVersion;
    DvSay(DvSave() ? SvUp(n) + ": OPTIONS DELETED" : std::string("COULD NOT WRITE THE FILE"));
}
void DvTick(std::uint64_t now) {
    if (!dvLoaded_) DvLoad();
    if (!Valid(ctx_.ped)) return;
    if (!svAutoDone_ || !svQueue_.empty() || !offJobs_.empty()) { dvNow_ = -1, dvBase_.clear(), dvSeen_ = false, dvIn_ = Ref{}; return; }
    const Ref v = ctx_.inVehicle && Valid(ctx_.veh) ? ctx_.veh : Ref{};
    if (!Same(v, dvIn_)) {
        if (dvNow_ >= 0) DvLeave();
        dvIn_ = v, dvInAt_ = now, dvSeen_ = false, dvEnter_ = DvRead1(*this);
        return;
    }
    if (!Valid(v)) return;
    if (!dvSeen_) {
        if (now < dvInAt_ + 700) return;
        dvSeen_ = true;
        if (dv_.empty()) return;
        const DvCar w = DvWho(v);
        const int i = DvFind(w);
        char b[160]; std::snprintf(b, sizeof(b), "trainer: car options: model %016llX number %08X plate \"%s\": %s", static_cast<unsigned long long>(w.model), static_cast<unsigned>(w.id), w.plate.c_str(), i < 0 ? "none saved" : "its own"); Log(b);
        if (i < 0) return;
        DvKnow(i, w);
        if (!dvAuto_ || dvNow_ >= 0) return;
        dvBase_ = DvRead1(*this), dvNow_ = i;
        const DvVals vals = dv_[static_cast<std::size_t>(i)].vals;
        DvPut(vals);
        DvSay(SvUp(dv_[static_cast<std::size_t>(i)].name) + ": ITS OWN OPTIONS ARE ON", 3000);
        return;
    }
    if (now < dvNext_) return;
    dvNext_ = now + 1000;
    if (dvNow_ >= 0 && dvAuto_) {
        DvVals& have = dv_[static_cast<std::size_t>(dvNow_)].vals;
        DvVals is = DvRead1(*this);
        bool same = is.size() == have.size();
        for (std::size_t k = 0; same && k < is.size(); ++k) same = is[k].first == have[k].first && std::fabs(is[k].second - have[k].second) < 1e-4;
        if (!same) have = std::move(is), dvDirty_ = true;
    }
    if (dvDirty_) dvDirty_ = false, DvSave();
}
void DvPage(shvi::ui::Menu& menu, shvi::ui::Page& driving) {
    if (!dvLoaded_) DvLoad();
    shvi::ui::Page& p = menu.AddPage("Save & Load car options");
    driving.Submenu("Save & Load", p).Hint("Every car can have its own driving options, also two cars of the same kind");
    p.Button("Save the options for this car", [this] { DvKeepThis(); }).Hint("Speed, handling, boosts, jumps and protection as they are now, only for the car you are in");
    p.Button("Load this car's options", [this] { DvUse(-1); }).Hint("Puts back what you saved for the car you are in");
    p.Toggle("Load by itself when I get in", &dvAuto_, [this] {
        if (!dvAuto_) DvLeave(); else dvSeen_ = false, dvInAt_ = 0;
        if (!DvSave()) DvSay("COULD NOT WRITE THE FILE");
    }).Hint("Get in a saved car and its options come on, what you change is kept for that car. Get out and your normal options are back");
    p.Button("Delete this car's options", [this] { if (SvSure("dvthis", "PRESS AGAIN TO DELETE THEM")) DvDrop(-1); }).Hint("Press twice");
    p.Section(dv_.empty() ? "No cars saved yet" : "Saved cars");
    for (std::size_t i = 0; i < dv_.size(); ++i) {
        shvi::ui::Page& s = menu.AddPage(dv_[i].name);
        const std::string n = dv_[i].name;
        const int at = static_cast<int>(i);
        p.Submenu(n, s).Hint("Use them on another car, or delete them").Id("");
        s.Button("Put these options on the car I'm in", [this, at] { DvUse(at); }).Hint("Works on any car");
        s.Button("Delete", [this, at, n] { if (SvSure("dv" + n + std::to_string(at), "PRESS AGAIN TO DELETE THEM")) DvDrop(at); }).Hint("Press twice");
    }
}
void DvGun(int btn) {
    static constexpr const char* kName[] = {"", "ARMY CANNON", "MACHINE GUN TURRET", "ROCKET TURRET", "SIDE MACHINE GUNS", "SIDE ROCKETS", "FLAMETHROWER", "MINE DROPPER", "ALL CAR GUNS"};
    if (!ctx_.inVehicle || !Valid(ctx_.veh)) { DvSay("GET IN A CAR FIRST"); return; }
    if (wardhook::menuUp.load()) { DvSay("CLOSE THE MECHANIC FIRST"); return; }
    if (btn == CG_MINES) {
        CgPress(1u << CG_MINES, ctx_.veh);
        const CgCar* c = CgOf(ctx_.veh, false);
        DvSay(c && (c->on >> CG_MINES & 1u) ? "MINE DROPPER ON: MIDDLE MOUSE OR D-PAD DROPS ONE" : "MINE DROPPER TAKEN OFF");
        return;
    }
    const mny::u64 v = mny::Ptr(ctx_.veh);
    const int rc = v && wardhook::armSwap ? wardhook::armSwap(mny::EntId(v), btn) : -1;
    if (btn == CG_OFF) CgPress(1u << CG_OFF, ctx_.veh);
    cgGunsAt_ = 0;
    DvSay(rc == -2 ? std::string("NO CAR GUNS FIT ON THIS VEHICLE") : rc < 0 ? std::string("THE GAME'S PARTS ARE NOT READY") : btn == CG_OFF ? std::string("ALL CAR GUNS TAKEN OFF")
          : rc ? std::string(kName[btn]) + " IS ON, PICK IT IN THE WEAPON WHEEL" : std::string(kName[btn]) + " TAKEN OFF", 5000);
}
struct { std::uint64_t down = 0, hop = 0, ground = 0; bool was = false; } dvJump_;
void DvPush(const Ref& v, const Vec3& fw, float fs, float dt, bool ground, float* ax, float* ay, float* az) {
    static const std::uint32_t kHorn = HashName32("INPUT_VEH_HORN"), kBrake = HashName32("INPUT_VEH_BRAKE"), kHand = HashName32("INPUT_VEH_HANDBRAKE"), kGas = HashName32("INPUT_VEH_ACCELERATE");
    const std::uint64_t now = GetTickCount64();
    const auto num = [this](const char* id, float d) { const Feature* f = Find(id); return f ? f->f : d; };
    if (ground) dvJump_.ground = now;
    const bool driver = Same(A::GET_PED_IN_VEHICLE_SEAT(v, -1), ctx_.ped);
    if (!driver) { dvJump_.was = false; return; }
    if (FeatOnId("mny.hornboost") && A::IS_CONTROL_PRESSED(0, kHorn) && fs < 130.0f) {
        const float push = num("veh.hornpower", 35.0f) * dt;
        *ax += fw.x * push, *ay += fw.y * push, *az += fw.z * push;
    }
    if (FeatOnId("mny.superbrake") && ground && fs > 1.0f && A::GET_CONTROL_NORMAL(0, kBrake) > 0.25f) {
        const float less = std::min(fs - 0.5f, 55.0f * dt);
        *ax -= fw.x * less, *ay -= fw.y * less, *az -= fw.z * less;
    }
    const bool hand = A::IS_CONTROL_PRESSED(0, kHand);
    if (hand && !dvJump_.was) dvJump_.down = now;
    if (!hand && dvJump_.was && now - dvJump_.down < 230 && ground && FeatOnId("mny.carjump")) *az += num("veh.jumppower", 8.0f);
    dvJump_.was = hand;
    if (FeatOnId("mny.jumparound") && ground && now >= dvJump_.hop) dvJump_.hop = now + 700, *az += 5.0f;
    const bool wall = FeatOnId("mny.downforce"), sticky = FeatOnId("mny.sticky");
    if ((wall || sticky) && now - dvJump_.ground < 400 && A::GET_CONTROL_NORMAL(0, kGas) > 0.1f) {
        float up[3];
        if (mny::EntUp(mny::Ptr(v), up)) {
            const float k = (wall ? 25.0f : 9.0f) * dt;
            *ax -= up[0] * k, *ay -= up[1] * k, *az -= up[2] * k;
            if (wall && up[2] < 0.8f) *az += 9.8f * dt;
        }
    }
}
