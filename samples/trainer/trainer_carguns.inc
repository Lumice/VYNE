enum { CG_TANK = 1, CG_TWIN, CG_ROCKETS, CG_GUNS, CG_FRONT, CG_FLAME, CG_MINES, CG_OFF, CG_GLASS, CG_TYRES, CG_ARMOUR, CG_FIRE, CG_FULL };
static constexpr unsigned kCgTurrets = 1u << CG_TANK | 1u << CG_TWIN | 1u << CG_ROCKETS, kCgArms = kCgTurrets | 1u << CG_GUNS | 1u << CG_FRONT | 1u << CG_FLAME | 1u << CG_MINES,
                          kCgSafe = 1u << CG_GLASS | 1u << CG_TYRES | 1u << CG_ARMOUR | 1u << CG_FIRE;
struct CgPart { unsigned id; unsigned fire; };
static constexpr unsigned kCgSideways = 1u << 20;
static constexpr CgPart kCgParts[] = {
    {0x7D49571Eu, 1u << CG_TANK}, {0xC2B52987u, 1u << CG_ROCKETS}, {0x42DEF39Bu, 1u << CG_FLAME}, {0x9CB0E25Fu, 1u << CG_TWIN},
    {0x07B616D2u, 1u << CG_TWIN}, {0x2534D3DBu, 1u << CG_TWIN}, {0x341DE5D4u, 1u << CG_TWIN}, {0x4DABE7F6u, 1u << CG_TWIN}, {0xC94CE5E2u, 1u << CG_TWIN}, {0xF412FAF2u, 1u << CG_TWIN}, {0x52122FC6u, 1u << CG_TWIN}, {0xCEF41EA2u, 1u << CG_TWIN},
    {0xF41B5611u, 1u << CG_GUNS | 1u << CG_FRONT}, {0xD0675FD2u, 1u << CG_GUNS | 1u << CG_FRONT}, {0xDE2DFB5Fu, 1u << CG_GUNS | 1u << CG_FRONT}, {0x0F8DDE1Eu, 1u << CG_GUNS}, {0xAE115261u, 1u << CG_GUNS},
    {0xEBCB1699u, 1u << CG_FRONT}, {0xF988B214u, 1u << CG_FRONT}, {0x34CD5778u, 1u << CG_GUNS | kCgSideways}};
static constexpr struct { int btn; unsigned id; } kCgBtn[] = {{CG_TANK, 0x7D49571Eu}, {CG_TWIN, 0xF412FAF2u}, {CG_ROCKETS, 0xC2B52987u}, {CG_GUNS, 0xF41B5611u}, {CG_FRONT, 0xEBCB1699u}, {CG_FLAME, 0x42DEF39Bu}};
static constexpr struct { int kind; unsigned item; } kCgItem[] = {{CG_TANK, 0x163B0DF6u}, {CG_TWIN, 0x5AAE9333u}, {CG_GUNS, 0x5AAE9333u}, {CG_ROCKETS, 0xCEA17E4Bu}, {CG_FRONT, 0x4E585B87u}, {CG_FLAME, 0x8CC22E4Au}};
struct CgGun { unsigned id = 0, fire = 0; float box[6] = {}; };
struct CgCar { Ref car{}; ModelKey model = 0; std::uint32_t parts = 0; unsigned on = 0, done = 0; std::string plate; };
struct CgMine { Vec3 at{}; Ref obj{}; std::uint64_t born = 0; bool made = false; };
std::vector<CgCar> cg_;
std::vector<CgMine> cgMines_;
std::vector<CgGun> cgGuns_;
unsigned cgBtns_ = 0;
std::uint64_t cgGunsAt_ = 0;
Ref cgGunsOf_{};
Ref cgBefore_{}, cgLast_{}, cgMissCar_{};
std::uint64_t cgMissAt_ = 0;
int cgWant_ = -1, cgFails_ = 0, cgShots_ = 0;
ModelKey cgModel_ = 0;
std::uint64_t cgAskAt_ = 0, cgStart_ = 0, cgSafeAt_ = 0, cgLookAt_ = 0, cgPartsAt_ = 0, cgNext_[CG_FULL + 1] = {}, cgMineAt_ = 0, cgFixAt_ = 0;
bool cgLoaded_ = false, cgMade_ = false, cgMineKey_ = false, cgProof_[2] = {};
void CgSave() {
    std::string o;
    char b[80];
    for (const CgCar& c : cg_) if (c.on) std::snprintf(b, sizeof(b), "%016llX %08X %X [%s]\n", static_cast<unsigned long long>(c.model), c.parts, c.on, c.plate.c_str()), o += b;
    const std::string root = SvRoot();
    if (root.empty()) return;
    if (FILE* f = std::fopen((root + "carguns.txt").c_str(), "wb")) std::fwrite(o.data(), 1, o.size(), f), std::fclose(f);
}
void CgLoad() {
    cgLoaded_ = true;
    const std::string root = SvRoot();
    FILE* f = root.empty() ? nullptr : std::fopen((root + "carguns.txt").c_str(), "rb");
    if (!f) return;
    unsigned long long m = 0;
    unsigned p = 0, on = 0;
    char line[120], pl[12];
    while (cg_.size() < 100 && std::fgets(line, sizeof(line), f)) {
        pl[0] = 0;
        if (std::sscanf(line, "%llx %x %x [%9[^]]]", &m, &p, &on, pl) < 3) continue;
        CgCar c; c.plate = pl; c.model = m, c.parts = p, c.on = on & (1u << CG_MINES | kCgSafe); if (c.on) cg_.push_back(c);
    }
    std::fclose(f);
}
static std::uint32_t CgParts(const Ref& car) {
    std::uint32_t h = 2166136261u;
    for (const auto& p : CarParts(car)) h = (h ^ p.first) * 16777619u, h = (h ^ p.second) * 16777619u;
    return h;
}
static std::string CgPlate(const Ref& car) {
    char p[9] = {};
    const mny::u64 v = Valid(car) ? mny::Ptr(car) : 0;
    return v && SvPlateRead(v, p) ? std::string(p) : std::string();
}
CgCar* CgOf(const Ref& car, bool make) {
    if (!Valid(car)) return nullptr;
    for (CgCar& c : cg_) if (Same(c.car, car)) return &c;
    if (!make && Same(cgMissCar_, car) && GetTickCount64() < cgMissAt_) return nullptr;
    const ModelKey m = ModelOf(car);
    std::uint32_t parts = 0;
    bool asked = false;
    for (CgCar& c : cg_) {
        if (c.model != m || (Valid(c.car) && A::DOES_ENTITY_EXIST(c.car))) continue;
        if (!asked) asked = true, parts = CgParts(car);
        if (c.parts == parts && (c.plate.empty() || c.plate == CgPlate(car))) { c.car = car, c.done = 0; return &c; }
    }
    if (!make) { cgMissCar_ = car, cgMissAt_ = GetTickCount64() + 5000; return nullptr; }
    CgCar c;
    c.car = car, c.model = m, c.parts = CgParts(car), c.plate = CgPlate(car);
    cg_.push_back(c);
    return &cg_.back();
}
static unsigned CgVehicleId(mny::u64 v) {
    __try { const auto* c = mny::Fn<const unsigned char* (__fastcall*)(unsigned)>(0x04E68150u)(mny::EntId(v)); return c ? *reinterpret_cast<const unsigned*>(c + 0x2E0) : 0u; } __except (1) { return 0; }
}
void CgGone(Ref& r) {
    if (Valid(r) && A::DOES_ENTITY_EXIST(r)) { Ref x = r; A::DETACH_ENTITY(x, true, false); A::DELETE_OBJECT(shvi_p2u(&x)); }
    r = Ref{};
}
void CgLook(const Ref& car, std::uint64_t now) {
    if (Same(cgGunsOf_, car) && now < cgGunsAt_) return;
    cgGunsOf_ = car, cgGunsAt_ = now + 700;
    std::vector<CgGun> g;
    unsigned btns = 0;
    const mny::u64 p = Valid(car) ? mny::Ptr(car) : 0;
    if (p && wardhook::partBox) {
        const unsigned id = CgVehicleId(p);
        for (unsigned slot : {0xF77D2A3Eu, 0x9A9019BCu, 0xC057654Au, 0xAE14C0C5u}) {
            const unsigned part = mny::ModCurrent(p, slot);
            CgGun x;
            for (const CgPart& k : kCgParts) if (part && k.id == part) x.id = part, x.fire = k.fire;
            if (!x.id || !id || !wardhook::partBox(part, id, x.box)) continue;
            g.push_back(x);
            for (const auto& k : kCgBtn) if (k.id == part) btns |= 1u << k.btn;
        }
    }
    if (g.size() != cgGuns_.size() || btns != cgBtns_) { char b[110]; std::snprintf(b, sizeof(b), "trainer: car weapons: %zu gun parts of other vehicles on the car (buttons %X)", g.size(), btns); Log(b); }
    cgGuns_ = std::move(g), cgBtns_ = btns;
}
void CgWheel(const Ref& car, bool on) {
    static Ref of{};
    if (!on || !Valid(car) || cgGuns_.empty() || !wardhook::cwOk.load()) { wardhook::cwN.store(0); if (!on) of = Ref{}; return; }
    unsigned items[4] = {}, n = 0;
    for (const CgGun& g : cgGuns_) for (const auto& k : kCgItem) if ((g.fire >> k.kind & 1u) && n < 4 && std::find(items, items + n, k.item) == items + n) items[n++] = k.item;
    if (!n) { wardhook::cwN.store(0); return; }
    const bool fresh = !Same(of, car);
    if (fresh) { of = car; wardhook::cwN.store(0); wardhook::cwOwn.store(false); wardhook::cwCar[0].store(car.lo); wardhook::cwCar[1].store(car.hi); }
    wardhook::cwPed[0].store(ctx_.ped.lo); wardhook::cwPed[1].store(ctx_.ped.hi);
    const unsigned pick = wardhook::cwPick.load();
    if (fresh || (pick && std::find(items, items + n, pick) == items + n)) wardhook::cwPick.store(items[0]);
    for (unsigned i = 0; i < n; ++i) wardhook::cwItem[i].store(items[i]);
    wardhook::cwN.store(n, std::memory_order_release);
}
unsigned CgMay() {
    if (!wardhook::cwN.load() || wardhook::cwOwn.load()) return ~0u;
    unsigned may = kCgSideways;
    const unsigned pick = wardhook::cwPick.load();
    for (const auto& k : kCgItem) if (k.item == pick) may |= 1u << k.kind;
    return may;
}
void CgPress(unsigned bits, const Ref& car) {
    CgCar* c = CgOf(car, true);
    if (!c) { Log("trainer: car weapons: no car"); return; }
    for (int i = 1; i <= CG_FULL; ++i) {
        const unsigned b = 1u << i;
        if (!(bits & b)) continue;
        if (i == CG_OFF) c->on &= ~(1u << CG_MINES);
        else if (i == CG_FULL) c->on = (c->on & kCgSafe) == kCgSafe ? c->on & ~kCgSafe : c->on | kCgSafe;
        else if (b & (1u << CG_MINES | kCgSafe)) c->on ^= b;
    }
    cgSafeAt_ = 0;
    char t[80]; std::snprintf(t, sizeof(t), "trainer: car weapons: pressed %X, the car has %X now", bits, c->on); Log(t);
    CgSave();
}
void CgProof(int which, int kind, const char* own, bool on) {
    if (on == cgProof_[which] || !exists_("_0x3E81CFC1C0233E07")) return;
    cgProof_[which] = on;
    if (on || !FeatOnId(own)) shvi::nativedb::PED::_0x3E81CFC1C0233E07(ctx_.ped, kind, on ? 0.0f : 1.0f);
}
void CgSafe(std::uint64_t now) {
    const CgCar* in = ctx_.inVehicle ? CgOf(ctx_.veh, false) : nullptr;
    CgProof(0, 4, "player.proofbullet", in && (in->on >> CG_GLASS & 1u));
    const bool fire = in && (in->on >> CG_FIRE & 1u), was = cgProof_[1];
    CgProof(1, 8, "player.prooffire", fire);
    if (fire != was && exists_("_0x3E81CFC1C0233E07") && (fire || !FeatOnId("player.proofexpl"))) shvi::nativedb::PED::_0x3E81CFC1C0233E07(ctx_.ped, 7, fire ? 0.0f : 1.0f);
    if (now < cgSafeAt_) return;
    cgSafeAt_ = now + 400;
    for (CgCar& c : cg_) {
        if (!Valid(c.car) || !A::DOES_ENTITY_EXIST(c.car)) continue;
        if (c.on) if (std::string pl = CgPlate(c.car); !pl.empty() && pl != c.plate) c.plate = std::move(pl), CgSave();
        const unsigned on = c.on & kCgSafe, off = c.done & ~on;
        const auto has = [&](int i) { return (on >> i & 1u) != 0; };
        const auto end = [&](int i) { return (off >> i & 1u) != 0; };
        const bool wreck = A::IS_ENTITY_DEAD(c.car);
        if ((has(CG_GLASS) || end(CG_GLASS)) && exists_("SET_VEHICLE_CAN_BE_VISIBLY_DAMAGED")) A::SET_VEHICLE_CAN_BE_VISIBLY_DAMAGED(c.car, !has(CG_GLASS));
        if (has(CG_TYRES) || end(CG_TYRES)) {
            if (exists_("SET_VEHICLE_TYRES_CAN_BURST")) A::SET_VEHICLE_TYRES_CAN_BURST(c.car, !has(CG_TYRES));
            if (exists_("SET_VEHICLE_WHEELS_CAN_BREAK")) A::SET_VEHICLE_WHEELS_CAN_BREAK(c.car, !has(CG_TYRES));
        }
        if (has(CG_ARMOUR) || end(CG_ARMOUR)) {
            if (exists_("SET_VEHICLE_STRONG")) A::SET_VEHICLE_STRONG(c.car, has(CG_ARMOUR));
            if (has(CG_ARMOUR) && !wreck) {
                if (exists_("GET_VEHICLE_ENGINE_HEALTH") && exists_("SET_VEHICLE_ENGINE_HEALTH") && A::GET_VEHICLE_ENGINE_HEALTH(c.car) < 0.9f) A::SET_VEHICLE_ENGINE_HEALTH(c.car, 1.0f);
                if (exists_("GET_VEHICLE_BODY_HEALTH") && exists_("SET_VEHICLE_BODY_HEALTH") && A::GET_VEHICLE_BODY_HEALTH(c.car) < 0.9f) A::SET_VEHICLE_BODY_HEALTH(c.car, 1.0f);
            }
        }
        if (has(CG_FIRE) || end(CG_FIRE)) {
            const bool f = has(CG_FIRE);
            if (exists_("SET_DISABLE_VEHICLE_PETROL_TANK_DAMAGE")) A::SET_DISABLE_VEHICLE_PETROL_TANK_DAMAGE(c.car, f);
            if (exists_("SET_DISABLE_VEHICLE_PETROL_TANK_FIRES")) A::SET_DISABLE_VEHICLE_PETROL_TANK_FIRES(c.car, f);
            if (exists_("SET_VEHICLE_EXPLODES_ON_HIGH_EXPLOSION_DAMAGE")) A::SET_VEHICLE_EXPLODES_ON_HIGH_EXPLOSION_DAMAGE(c.car, !f);
            if (f && !wreck && exists_("IS_ENTITY_ON_FIRE") && exists_("STOP_ENTITY_FIRE") && A::IS_ENTITY_ON_FIRE(c.car)) A::STOP_ENTITY_FIRE(c.car, false, false);
        }
        c.done = on;
    }
}
static Vec3 CgWorld(const WearRot& r, const Vec3& o, const Vec3& p) {
    return V(o.x + r.m[0][0] * p.x + r.m[0][1] * p.y + r.m[0][2] * p.z, o.y + r.m[1][0] * p.x + r.m[1][1] * p.y + r.m[1][2] * p.z, o.z + r.m[2][0] * p.x + r.m[2][1] * p.y + r.m[2][2] * p.z);
}
bool CgMake(ModelKey model, const Vec3& near, std::uint64_t now, Ref* out) {
    if (cgModel_ != model) cgModel_ = model, cgStart_ = now, cgAskAt_ = 0, cgMade_ = false;
    if (!cgMade_) {
        if (ModelQuery("HAS_MODEL_LOADED", model)) { cgBefore_ = lastSpawned_, cgMade_ = true, cgStart_ = now; SpawnObject(ctx_, model, &near); }
        else if (now >= cgAskAt_ + 400) cgAskAt_ = now, shvi::invoke<void>(shvi::sdk::EngineHash("REQUEST_MODEL"), model, false);
    } else if (Valid(lastSpawned_) && !Same(lastSpawned_, cgBefore_) && ModelOf(lastSpawned_) == model && A::DOES_ENTITY_EXIST(lastSpawned_)) {
        *out = lastSpawned_, cgModel_ = 0;
        A::SET_ENTITY_COLLISION(*out, false, false, false);
        return true;
    }
    if (now > cgStart_ + 12000) { cgModel_ = 0, cgWant_ = -1, ++cgFails_; Log("trainer: car weapons: a model did not come"); }
    return false;
}
void CgFly(int kind, const Vec3& from, const Vec3& dir, float speed, float reach, float boom) {
    if (fly_.size() >= 24) return;
    Fly f;
    f.kind = kind, f.born = GetTickCount64(), f.from = from, f.dir = dir, f.speed = speed, f.reach = f.stop = reach, f.boom = boom, f.landed = true;
    if (FlameProbe(from, Add(from, Mul(dir, reach)), &f.hit, &f.who)) f.stop = std::sqrt(Dist2(from, f.hit)), f.solid = true;
    f.fx[0] = vicat::FxLoop(0xA04E3F7Eu, from.x, from.y, from.z, boom > 1.2f ? 1.6f : 1.0f);
    fly_.push_back(f);
}
void CgFlame(const Vec3& from, const Vec3& dir) {
    if (fly_.size() >= 20) return;
    Fly f;
    f.kind = SH_FLAME, f.born = GetTickCount64(), f.from = from, f.dir = dir, f.speed = 26.0f, f.stop = f.reach = 18.0f;
    FlameAim(f);
    f.fx[0] = vicat::FxLoop(0x75F5CB0Au, from.x, from.y, from.z, 2.0f);
    f.fx[1] = vicat::FxLoop(0xEF0F8DD5u, from.x, from.y, from.z, 0.8f);
    if (f.fx[1]) for (const char* k : {"strength", "size"}) A::SET_PARTICLE_FX_LOOPED_EVOLUTION(static_cast<std::int32_t>(f.fx[1]), static_cast<std::int32_t>(vicat::Joaat(k)), 1.0f, true);
    fly_.push_back(f);
}
void CgMines(std::uint64_t now) {
    if (cgMines_.empty()) return;
    if (cgWant_ < 0) for (std::size_t i = 0; i < cgMines_.size(); ++i) if (!cgMines_[i].made) { cgWant_ = 1000; break; }
    if (cgWant_ == 1000) {
        const auto m = std::find_if(cgMines_.begin(), cgMines_.end(), [](const CgMine& x) { return !x.made; });
        const ModelKey k = PedKey("prop_am_ld_mine_ap_01a");
        if (m == cgMines_.end() || !k) cgWant_ = -1;
        else if (CgMake(k, m->at, now, &m->obj)) { m->made = true, cgWant_ = -1; if (exists_("PLACE_OBJECT_ON_GROUND_PROPERLY")) A::PLACE_OBJECT_ON_GROUND_PROPERLY(m->obj, false, false); }
        else if (cgWant_ < 0) m->made = true;
    }
    if (now < cgMineAt_) return;
    cgMineAt_ = now + 120;
    std::vector<Vec3> who;
    for (const Ref& p : Nearby(ctx_, SHVI_ENTITY_PED, 150.0f, true)) if (!Same(p, ctx_.ped) && !A::IS_ENTITY_DEAD(p)) who.push_back(A::GET_ENTITY_COORDS(p, true));
    for (const Ref& v : Nearby(ctx_, SHVI_ENTITY_VEHICLE, 150.0f, true)) if (!(ctx_.inVehicle && Same(v, ctx_.veh)) && !Same(v, cgLast_)) who.push_back(A::GET_ENTITY_COORDS(v, true));
    for (std::size_t i = 0; i < cgMines_.size();) {
        CgMine& m = cgMines_[i];
        const bool hit = now > m.born + 1200 && std::any_of(who.begin(), who.end(), [&](const Vec3& p) { return Dist2(p, m.at) < 6.8f; });
        if (hit) A::ADD_EXPLOSION_WITH_USER_VFX(m.at, 38, 0, 1.0f, true, false, 0.6f);
        if (!hit && now < m.born + 600000) { ++i; continue; }
        if (!m.made && cgWant_ == 1000) { ++i; continue; }
        CgGone(m.obj);
        cgMines_.erase(cgMines_.begin() + static_cast<std::ptrdiff_t>(i));
    }
}
void CgTick() {
    static const bool can = exists_("GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS") && exists_("ADD_EXPLOSION_WITH_USER_VFX") && exists_("SHOOT_SINGLE_BULLET_BETWEEN_COORDS");
    if (!can || !Valid(ctx_.ped)) return;
    if (!cgLoaded_) CgLoad(), wardhook::saveRoot = &SvRoot;
    const std::uint64_t now = GetTickCount64();
    const bool shop = wardhook::menuUp.load() != 0;
    static bool wasShop = false;
    if (wasShop && !shop && !wardhook::mechHoldSince.load()) wardhook::mechVisit.fetch_add(1), wasShop = false;
    wasShop |= shop;
    if (wardhook::mechSweep) wardhook::mechSweep(shop);
    const Ref now1 = shop && Valid(mechHeldVeh_) ? mechHeldVeh_ : ctx_.inVehicle ? ctx_.veh : Ref{};
    PlateTick();
    if (const unsigned bits = wardhook::mechBtnAsk.exchange(0)) CgPress(bits, now1);
    if (Valid(now1) && !Same(now1, cgLast_)) cgLast_ = now1, cgPartsAt_ = now + 3000;
    CgCar* c = cg_.empty() ? nullptr : CgOf(cgLast_, false);
    if (c && Valid(now1) && now >= cgPartsAt_ && !shop) {
        cgPartsAt_ = now + 10000;
        if (const std::uint32_t p = CgParts(now1); p != c->parts) c->parts = p, CgSave();
    }
    if (Valid(now1)) CgLook(now1, now);
    else cgGuns_.clear(), cgBtns_ = 0, cgGunsOf_ = Ref{};
    const unsigned on = c ? c->on : 0u;
    if (shop) { const unsigned all = on | cgBtns_; wardhook::mechBtnOn.store((all & kCgSafe) == kCgSafe ? all | 1u << CG_FULL : all); if (wardhook::mechBtnTitles) wardhook::mechBtnTitles(); }
    if (!cg_.empty()) CgSafe(now);
    if (!cgMines_.empty()) { EnsurePedNames(); if (hashNs_ >= 0) CgMines(now); }
    const bool mine = ctx_.inVehicle && Same(ctx_.veh, now1) && !shop && A::DOES_ENTITY_EXIST(now1);
    CgWheel(now1, mine);
    if (!mine || (cgGuns_.empty() && !(on >> CG_MINES & 1u))) { wardhook::gunYaw.store(0.0f), wardhook::gunEnt.store(0); return; }
    const Ref car = now1;
    const WearRot axes = AgAxes(car);
    const Vec3 at = A::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(car, V(0, 0, 0)), cam = A::GET_GAMEPLAY_CAM_COORD(), look = AimDir();
    const Vec3 ahead = V(axes.m[0][1], axes.m[1][1], axes.m[2][1]), right = V(axes.m[0][0], axes.m[1][0], axes.m[2][0]);
    const CgGun* turret = nullptr;
    for (const CgGun& g : cgGuns_) if (g.fire & kCgTurrets) turret = &g;
    Vec3 roof{}, aim = look;
    float yaw = 0.0f, half = 0.0f;
    if (turret) {
        const float* b = turret->box;
        roof = CgWorld(axes, at, V((b[0] + b[1]) * 0.5f, (b[2] + b[3]) * 0.5f, b[4] + (b[5] - b[4]) * 0.7f)), half = std::max(b[1] - b[0], b[3] - b[2]) * 0.5f;
        const Vec3 far1 = Add(cam, Mul(look, 150.0f));
        aim = Unit(V(far1.x - roof.x, far1.y - roof.y, far1.z - roof.z), look);
        const float lx = aim.x * axes.m[0][0] + aim.y * axes.m[1][0] + aim.z * axes.m[2][0], ly = aim.x * axes.m[0][1] + aim.y * axes.m[1][1] + aim.z * axes.m[2][1];
        yaw = std::atan2(-lx, ly);
        wardhook::gunYaw.store(yaw), wardhook::gunEnt.store(mny::EntId(mny::Ptr(car)));
    } else wardhook::gunYaw.store(0.0f);
    const mny::Pad pad = mny::ReadPad();
    const bool free = !mny::typing.load() && !gcUp_ && !searching_ && !ncOn_ && !GcMenuUp(now) && mny::GameFocused() && !(hkMenu_ && hkMenu_->IsOpen()) && !StudioOn() && !A::IS_ENTITY_DEAD(ctx_.ped);
    const bool fire = free && (mny::Key(VK_LBUTTON) || (pad.ok && (pad.buttons & 0x1000))), drop = free && (mny::Key(VK_MBUTTON) || (pad.ok && (pad.buttons & 0x80)));
    const auto due = [&](int arm, int gap) { if (now < cgNext_[arm]) return false; cgNext_[arm] = now + static_cast<std::uint64_t>(gap); return true; };
    if (fire && !cgGuns_.empty() && !(wardhook::cwN.load() && GcPlainUp())) {
        const unsigned may = CgMay();
        ++cgShots_;
        const float side = cgShots_ & 1 ? 1.0f : -1.0f;
        const auto bullets = [&](const Vec3& from, const Vec3& dir) { A::SHOOT_SINGLE_BULLET_BETWEEN_COORDS(from, Add(from, Mul(dir, 250.0f)), 45, true, 0x13B12163u, ctx_.ped, false, -1.0f, true); };
        for (const CgGun& g : cgGuns_) {
            const unsigned kinds = g.fire & may;
            const float* b = g.box;
            const float wide = std::max(std::fabs(b[0]), std::fabs(b[1]));
            const Vec3 nose = CgWorld(axes, at, V(b[0] * b[1] < 0.0f ? side * wide * 0.9f : (b[0] + b[1]) * 0.5f, b[3] + 0.15f, (b[4] + b[5]) * 0.5f));
            const Vec3 tip = Add(roof, Mul(aim, half + 0.2f));
            if ((kinds & 1u << CG_TANK) && due(CG_TANK, 350)) CgFly(SH_ROCKET, Add(tip, Mul(right, 0.25f * side)), aim, 200.0f, 400.0f, 1.3f);
            if ((kinds & 1u << CG_TWIN) && due(CG_TWIN, 80)) bullets(tip, aim);
            if ((kinds & 1u << CG_ROCKETS) && due(CG_ROCKETS, 400)) CgFly(SH_ROCKET, tip, aim, 90.0f, 300.0f, 1.0f);
            if (kinds & kCgSideways) { if ((kinds & 1u << CG_GUNS) && due(CG_GUNS, 80)) bullets(CgWorld(axes, at, V(side * (wide + 0.15f), (b[2] + b[3]) * 0.5f, (b[4] + b[5]) * 0.5f)), Mul(right, side)); }
            else if ((kinds & 1u << CG_GUNS) && due(CG_GUNS, 80)) bullets(nose, ahead);
            if ((kinds & 1u << CG_FRONT) && due(CG_FRONT, 600)) CgFly(SH_ROCKET, nose, ahead, 90.0f, 300.0f, 1.0f);
            if ((kinds & 1u << CG_FLAME) && due(CG_FLAME, 45)) CgFlame(nose, ahead);
        }
        if (cgLookAt_ < now) { cgLookAt_ = now + 30000; char b[130]; std::snprintf(b, sizeof(b), "trainer: car weapons: firing (%zu gun parts), the turret turned %.0f degrees", cgGuns_.size(), yaw * 57.3f); Log(b); }
    }
    if (drop && !cgMineKey_ && cgMines_.size() < 12 && (on >> CG_MINES & 1u) && due(CG_MINES, 400)) {
        static ModelKey dimsOf = 0;
        static Vec3 mn{}, mx{};
        if (dimsOf != ModelOf(car)) dimsOf = ModelOf(car), ModelDims(dimsOf, &mn, &mx);
        CgMine m;
        m.at = CgWorld(axes, at, V(0, mn.y - 0.9f, mn.z + 0.05f)), m.born = now;
        cgMines_.push_back(m);
    }
    cgMineKey_ = drop;
}
