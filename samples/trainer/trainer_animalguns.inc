struct AgModel { std::uint32_t gun; const char* model; };
static constexpr AgModel kAgModels[] = {
    {0x77CB0C4Du, "w_ar_kozlov_01"},
    {0x2DC278D6u, "w_ar_adb_01"},
    {0x9FDF45FCu, "w_ar_hillinger_01"},
    {0x90B5D44Cu, "w_ar_duke_01"},
    {0x99099ECDu, "w_ar_vomfeuer_01"},
    {0x65DCF7A5u, "w_mg_adb_01"},
    {0x13B12163u, "w_mg_goodwin_01"},
    {0x75086B75u, "w_lr_hillinger_01"},
    {0xCCE1EA26u, "w_lr_deever_01"},
    {0x81F9D8A3u, "w_lr_hauners_01"},
    {0xC2053771u, "w_lr_speargun"},
    {0x809294A5u, "w_pi_scorpio_01"},
    {0xDF1F5308u, "w_pi_fairview_01"},
    {0xD5DC4865u, "w_pi_girardi_01"},
    {0x63573CFAu, "w_pi_klose_01"},
    {0x62FDA717u, "w_pi_duke_01"},
    {0x20BEE50Fu, "w_pi_schlamm_01"},
    {0xF1C1575Au, "w_rv_hawklittle_01"},
    {0x904E93C4u, "w_rv_wortham_01"},
    {0xDF7BBA8Cu, "w_rv_scorpio_01"},
    {0xA5DBC466u, "w_rv_hawklittle_02"},
    {0x02D20B5Cu, "w_rv_duke_01"},
    {0x69CBA836u, "w_sg_goodwin_01"},
    {0xC619B3F6u, "w_sg_kozlov_01"},
    {0x78FC1023u, "w_sg_girardi_01"},
    {0x77710C3Eu, "w_sg_masonkeen_01"},
    {0x24690BAAu, "w_sg_fortune_01"},
    {0x3D2B5E55u, "w_sg_shrewsbury_01"},
    {0x6D9BB970u, "w_sg_girardi_01"},
    {0x3841E9AEu, "w_smg_adb_01"},
    {0xE0C9BF6Cu, "w_smg_schlamm_01"},
    {0x2600A487u, "w_smg_vomfeuer_01"},
    {0xE0F3BAF0u, "w_smg_bzi_01"},
    {0x1808B7E2u, "w_smg_zhangwu_01"},
    {0x19849D5Cu, "w_smg_wortham_01"},
    {0x25C3E55Bu, "w_smg_deever_01"},
    {0x785B75A9u, "w_sr_fortune_01"},
    {0xA1AF081Fu, "w_sr_fairview_02"},
    {0xFE6C6C73u, "w_sr_shrewsbury_01"},
    {0x681AF4EEu, "w_sr_fairview_01"},
    {0xBD241CA3u, "w_lr_flaregun_01"},
    {0x4B741DB7u, "w_pi_shocker"},
    {0xABAAB924u, "w_tr_hawklittle_01"},
    {0xDA6EA1DDu, "w_tr_wortham_02"},
    {0x26CE0483u, "w_tr_hillinger_01"},
    {0x1EF1556Bu, "w_tr_wortham_01"},
};
struct AgNow {
    Ref ped{}, gun{}, before{};
    bool mine = false, said = false;
    std::uint32_t hash = 0;
    int stage = 0, bone = 0, way = 0, best = 0, fits = 0;
    float score = -9.0f;
    std::uint64_t at = 0, next = 0, ask = 0;
    ModelKey model = 0;
    WearRot cal{}, want{};
};
AgNow ag_;
std::uint64_t agDown_ = 0, agShot_ = 0, agLoad_ = 0;
bool agGame_ = false;
int agLines_ = 0;
void AgLog(const std::string& s) { if (agLines_ < 120) ++agLines_, Log("trainer: animal gun: " + s); }
public:
void LookKey(bool open) {
    static bool was = false;
    const bool is = mny::GameFocused() && mny::Key(VK_F7);
    if (is && !was && open) settings.mouseLook = !settings.mouseLook;
    was = is;
}
bool agAim_ = false;
std::uint64_t agAimSaid_ = 0;
int agShows_ = 0;
bool AgSeen(const Ref& r) {
    unsigned f = 0;
    const auto p = reinterpret_cast<unsigned long long>(shvi::entity_ptr(r));
    return p && vicat::QuietRead(&f, p + 0x34, 4) && (f & 1u);
}
void AgShow() {
    if (!Valid(ag_.gun) || !A::DOES_ENTITY_EXIST(ag_.gun) || AgSeen(ag_.gun)) return;
    const int n = ++agShows_;
    if (exists_("SET_PED_CURRENT_WEAPON_VISIBLE")) A::SET_PED_CURRENT_WEAPON_VISIBLE(ctx_.ped, true, false, true);
    A::SET_ENTITY_VISIBLE(ag_.gun, true);
    int by = AgSeen(ag_.gun) ? 1 : 0;
    static constexpr unsigned char kShow[36] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x44, 0x8B, 0xB9, 0x9C, 0x00, 0x00, 0x00, 0x44, 0x8B, 0x61, 0x34, 0x48, 0x89, 0xCE, 0x44, 0x89, 0xCB, 0x44, 0x89, 0xC5, 0x89, 0xD7};
    unsigned char* base = mny::Base();
    if (!by && base && !std::memcmp(base + 0x00BA2F00u, kShow, sizeof(kShow))) {
        void* const p = shvi::entity_ptr(ag_.gun);
        const auto show = reinterpret_cast<void(*)(void*, unsigned, unsigned char, unsigned char)>(base + 0x00BA2F00u);
        for (unsigned who : {9u, 0x13u, 0x1Bu, 4u, 2u}) if (p && !by) { show(p, who, 1, 1); if (AgSeen(ag_.gun)) by = static_cast<int>(who) + 0x100; }
    }
    if (n <= 12 || (n % 600 == 0 && n < 6000)) { char b[120]; std::snprintf(b, sizeof(b), "it was hidden (time %d): %s (%X)", n, by ? "shown again" : "STILL hidden", by); AgLog(b); }
}
bool AgOn() {
    const Feature* f = Find("player.beastguns");
    return f && f->on && Valid(ctx_.ped) && !ctx_.inVehicle && !A::IS_ENTITY_DEAD(ctx_.ped) && BeastName(ctx_.ped) && HoldingGun();
}
void AgDrop() {
    if (ag_.mine && Valid(ag_.gun) && A::DOES_ENTITY_EXIST(ag_.gun)) { Ref r = ag_.gun; A::DETACH_ENTITY(r, true, false); A::DELETE_OBJECT(shvi_p2u(&r)); }
    ag_ = AgNow{};
}
static WearRot AgBody(const Ref& p) {
    const Vec3 f = A::GET_ENTITY_FORWARD_VECTOR(p);
    const float n = (std::max)(0.001f, std::sqrt(f.x * f.x + f.y * f.y)), x = f.x / n, y = f.y / n;
    return WearRot{{{y, x, 0}, {-x, y, 0}, {0, 0, 1}}};
}
static WearRot AgAxes(const Ref& e) {
    const Vec3 o = A::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(e, V(0, 0, 0));
    WearRot r{};
    for (int i = 0; i < 3; ++i) {
        const Vec3 a = A::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(e, V(i == 0 ? 1.0f : 0.0f, i == 1 ? 1.0f : 0.0f, i == 2 ? 1.0f : 0.0f));
        r.m[0][i] = a.x - o.x, r.m[1][i] = a.y - o.y, r.m[2][i] = a.z - o.z;
    }
    return r;
}
static bool AgOnPed(const Ref& e, const Ref& p) { return (RawNative("IS_ENTITY_ATTACHED_TO_ENTITY", {e.lo, e.hi, p.lo, p.hi})[0] & 0xFF) != 0; }
static bool AgHands(const std::string& n) { return n.find("monkey") != std::string::npos || n.find("chimpanzee") != std::string::npos; }
int AgBone(const std::string& n) {
    const bool hand = AgHands(n);
    for (int tag : {hand ? 22798 : 21030, hand ? 21030 : 22798}) if (const int i = A::GET_PED_BONE_INDEX(ctx_.ped, tag); i > 0) return i;
    return 0;
}
void AgPlace(int way) {
    const WearRot r = WearMulT(ag_.cal, ag_.want);
    const std::string* n = BeastName(ctx_.ped);
    const float at[3] = {0.0f, n && AgHands(*n) ? 0.03f : 0.12f, 0.0f};
    float off[3] = {};
    for (int i = 0; i < 3; ++i) for (int k = 0; k < 3; ++k) off[i] += ag_.cal.m[k][i] * at[k];
    const auto as = [](float v) { return std::asin((std::max)(-1.0f, (std::min)(1.0f, v))); };
    Vec3 e;
    if (way == 0) e = V(as(r.m[2][1]), std::atan2(-r.m[2][0], r.m[2][2]), std::atan2(-r.m[0][1], r.m[1][1]));
    else if (way == 1) e = V(std::atan2(r.m[2][1], r.m[2][2]), as(-r.m[2][0]), std::atan2(r.m[1][0], r.m[0][0]));
    else e = V(std::atan2(-r.m[1][2], r.m[2][2]), as(r.m[0][2]), std::atan2(-r.m[0][1], r.m[0][0]));
    A::ATTACH_ENTITY_TO_ENTITY(ag_.gun, ctx_.ped, ag_.bone, V(off[0], off[1], off[2]), e, false, false, false, false, 2);
}
void AgFit(std::uint64_t now) {
    if (ag_.mine) A::SET_ENTITY_COLLISION(ag_.gun, false, false, false);
    A::SET_ENTITY_VISIBLE(ag_.gun, true);
    Vec3 mn = V(0, 0, 0), mx = V(0, 0, 0);
    ModelDims(ModelOf(ag_.gun), &mn, &mx);
    const bool x = mx.x - mn.x >= mx.y - mn.y;
    ag_.want = x ? WearRot{{{0, -1, 0}, {1, 0, 0}, {0, 0, 1}}} : WearRot{{{1, 0, 0}, {0, 1, 0}, {0, 0, 1}}};
    A::ATTACH_ENTITY_TO_ENTITY(ag_.gun, ctx_.ped, ag_.bone, V(0, 0, 0), V(0, 0, 0), false, false, false, false, 2);
    ++ag_.fits, ag_.way = ag_.best = 0, ag_.score = -9.0f;
    ag_.stage = 3, ag_.at = now, ag_.next = now + 250;
}
void AgHold(std::uint64_t now) {
    std::uint32_t hash = 0;
    A::GET_CURRENT_PED_WEAPON(ctx_.ped, reinterpret_cast<std::uint64_t>(&hash), 0, true);
    if (!Same(ag_.ped, ctx_.ped) || ag_.hash != hash) { AgDrop(); ag_.ped = ctx_.ped, ag_.hash = hash, ag_.at = now, ag_.next = now + 600; }
    if (now < ag_.next || ag_.stage == 9) return;
    ag_.next = now + 150;
    if (ag_.stage >= 3 && (!A::DOES_ENTITY_EXIST(ag_.gun) || !AgOnPed(ag_.gun, ctx_.ped))) {
        if (ag_.fits >= 4) { AgLog("it does not stay on, left alone"); const Ref p = ag_.ped; AgDrop(); ag_.ped = p, ag_.hash = hash, ag_.stage = 9; return; }
        const int fits = ag_.fits;
        AgDrop(); ag_.ped = ctx_.ped, ag_.hash = hash, ag_.fits = fits, ag_.at = now, ag_.next = now + 300;
        return;
    }
    if (ag_.stage == 0) {
        const std::string* n = BeastName(ctx_.ped);
        ag_.bone = n ? AgBone(*n) : 0;
        if (ag_.bone <= 0) { AgLog("no hand and no head to put it on"); ag_.stage = 9; return; }
        const Ref e = A::GET_CURRENT_PED_WEAPON_ENTITY_INDEX(ctx_.ped, 0);
        const bool there = Valid(e) && A::DOES_ENTITY_EXIST(e);
        char b[200];
        std::snprintf(b, sizeof(b), "%s holds %08X: the game's own gun %s%s%s, bone %d", n->c_str(), hash, there ? "is there" : "is missing", there && A::IS_ENTITY_VISIBLE(e) ? ", visible" : "",
                      there && AgOnPed(e, ctx_.ped) ? ", on the body" : "", ag_.bone);
        AgLog(b);
        if (there) { ag_.gun = e, ag_.mine = false; AgFit(now); return; }
        const auto m = std::find_if(std::begin(kAgModels), std::end(kAgModels), [&](const AgModel& a) { return a.gun == hash; });
        EnsurePedNames();
        ag_.model = m == std::end(kAgModels) || hashNs_ < 0 ? 0 : PedKey(m->model);
        if (!ag_.model || !ModelQuery("IS_MODEL_VALID", ag_.model)) { AgLog("no model for this gun, it stays unseen"); ag_.stage = 9; return; }
        ag_.stage = 1, ag_.at = now, ag_.ask = 0;
        return;
    }
    if (ag_.stage == 1) {
        if (ModelQuery("HAS_MODEL_LOADED", ag_.model)) { ag_.before = lastSpawned_, ag_.stage = 2, ag_.at = now; SpawnObject(ctx_, ag_.model); return; }
        if (now > ag_.at + 15000) { AgLog("its model did not load"); ag_.stage = 9; return; }
        if (now >= ag_.ask + 400) ag_.ask = now, shvi::invoke<void>(shvi::sdk::EngineHash("REQUEST_MODEL"), ag_.model, false);
        return;
    }
    if (ag_.stage == 2) {
        if (now > ag_.at + 10000) { AgLog("it did not appear"); ag_.stage = 9; return; }
        if (!Valid(lastSpawned_) || Same(lastSpawned_, ag_.before) || ModelOf(lastSpawned_) != ag_.model || !A::DOES_ENTITY_EXIST(lastSpawned_)) return;
        ag_.gun = lastSpawned_, ag_.mine = true;
        AgFit(now);
        return;
    }
    if (ag_.stage == 3) {
        if (A::GET_ENTITY_SPEED(ctx_.ped) > 0.4f && now < ag_.at + 3000) return;
        ag_.cal = WearMulT(AgBody(ctx_.ped), AgAxes(ag_.gun));
        float len = 0;
        for (int i = 0; i < 3; ++i) len += ag_.cal.m[i][0] * ag_.cal.m[i][0];
        if (!(len > 0.8f && len < 1.2f)) { AgLog("could not read which way the bone points"); ag_.stage = 5; return; }
        AgPlace(0), ag_.stage = 4, ag_.next = now + 200;
        return;
    }
    if (ag_.stage == 4) {
        const WearRot d = WearMulT(WearMulT(AgBody(ctx_.ped), AgAxes(ag_.gun)), ag_.want);
        const float score = d.m[0][0] + d.m[1][1] + d.m[2][2];
        if (score > ag_.score) ag_.score = score, ag_.best = ag_.way;
        if (score < 2.4f && ag_.way < 2) { AgPlace(++ag_.way), ag_.next = now + 200; return; }
        if (ag_.best != ag_.way) AgPlace(ag_.best);
        char b[120]; std::snprintf(b, sizeof(b), "held (%s, way %d, %.2f of 3)", ag_.mine ? "a copy" : "the game's own gun", ag_.best, ag_.score); AgLog(b);
        ag_.stage = 5;
    }
}
void AgFire(std::uint64_t now) {
    const bool held = !gcUp_ && !searching_ && !GcMenuUp(now) && mny::GameFocused() && !(hkMenu_ && hkMenu_->IsOpen()) && mny::FireHeld(mny::ReadPad()) && !A::IS_PED_RAGDOLL(ctx_.ped);
    if (!held) { agDown_ = 0; return; }
    if (!agDown_) agDown_ = now, agShot_ = 0, agGame_ = false;
    if (A::IS_PED_SHOOTING(ctx_.ped) && !agShot_) agGame_ = true;
    if (agGame_ || flameGun_ || now < agDown_ + 120 || now < agLoad_) return;
    const auto m = std::find_if(std::begin(kAgModels), std::end(kAgModels), [&](const AgModel& a) { return a.gun == ag_.hash; });
    const std::string kind = m == std::end(kAgModels) ? "w_pi" : std::string(m->model).substr(0, 4);
    const bool full = FeatOnId("weapon.fullauto"), sg = kind == "w_sg", sr = kind == "w_sr", lr = kind == "w_lr", autos = kind == "w_ar" || kind == "w_sm" || kind == "w_mg";
    const int gap = autos ? 100 : sg ? 700 : sr ? 1100 : lr ? 1200 : 260;
    if (agShot_ && ((!autos && !full) || now < agShot_ + static_cast<std::uint64_t>(gap))) return;
    int clip = 0, max = 0;
    const bool known = mny::ClipCount(mny::Ptr(ctx_.ped), &clip, &max), freeAmmo = FeatOnId("weapon.infclip") || FeatOnId("weapon.autorefill");
    if (known && !freeAmmo && clip < 1) { agLoad_ = now + 1500; if (max > 0) SetClip(max); return; }
    const Vec3 cam = A::GET_GAMEPLAY_CAM_COORD(), d = AimDir(), me = A::GET_ENTITY_COORDS(ctx_.ped, true);
    const float ahead = std::max(0.0f, (me.x - cam.x) * d.x + (me.y - cam.y) * d.y + (me.z - cam.z) * d.z) + 1.0f;
    const Vec3 from = V(cam.x + d.x * ahead, cam.y + d.y * ahead, cam.z + d.z * ahead);
    A::SET_PED_DESIRED_HEADING(ctx_.ped, std::atan2(-d.x, d.y));
    static constexpr float kSpread[8][2] = {{0, 0}, {1, 0}, {-1, 0}, {0, 1}, {0, -1}, {0.7f, 0.7f}, {-0.7f, 0.7f}, {0.7f, -0.7f}};
    const float l = std::max(0.05f, std::sqrt(d.x * d.x + d.y * d.y));
    for (int k = 0; k < (sg ? 8 : 1); ++k) {
        const float x = sg ? kSpread[k][0] * 6.0f : 0.0f, z = sg ? kSpread[k][1] * 6.0f : 0.0f;
        A::SHOOT_SINGLE_BULLET_BETWEEN_COORDS(from, V(cam.x + d.x * 250.0f + d.y / l * x, cam.y + d.y * 250.0f - d.x / l * x, cam.z + d.z * 250.0f + z), sg ? 18 : sr ? 120 : lr ? 100 : 35, true, ag_.hash, ctx_.ped, false, -1.0f, true);
    }
    if (known && !freeAmmo) SetClip(clip - 1);
    if (!agShot_) AgLog("the game does not fire it, fired from here (" + kind + ")");
    agShot_ = now;
}
void AgAim(std::uint64_t now) {
    const bool want = !gcUp_ && !searching_ && !GcMenuUp(now) && mny::GameFocused() && !(hkMenu_ && hkMenu_->IsOpen()) && mny::AimHeld(mny::ReadPad()) && !A::IS_PED_RAGDOLL(ctx_.ped);
    if (want && !agAim_) {
        zoomhook::steps.store(0), agAimSaid_ = now + 700;
    }
    agAim_ = want;
    const auto m = std::find_if(std::begin(kAgModels), std::end(kAgModels), [&](const AgModel& a) { return a.gun == ag_.hash; });
    zoomhook::want.store(!want ? 1.0f : m != std::end(kAgModels) && std::string(m->model).rfind("w_sr", 0) == 0 ? 0.22f : 0.55f);
    if (!want) { agAimSaid_ = 0; return; }
    const Vec3 d = AimDir();
    A::SET_PED_DESIRED_HEADING(ctx_.ped, std::atan2(-d.x, d.y));
    if (agAimSaid_ && now > agAimSaid_) {
        agAimSaid_ = 0;
        char b[140]; std::snprintf(b, sizeof(b), "aiming: %u pictures zoomed, the game's camera is at %.1f, the screen at %.1f", zoomhook::steps.load(), A::GET_GAMEPLAY_CAM_FOV(), A::GET_FINAL_RENDERED_CAM_FOV()); AgLog(b);
    }
}
void AgTick() {
    static const bool can = exists_("GET_CURRENT_PED_WEAPON_ENTITY_INDEX") && exists_("ATTACH_ENTITY_TO_ENTITY") && exists_("GET_PED_BONE_INDEX") && exists_("GET_CURRENT_PED_WEAPON") && exists_("SHOOT_SINGLE_BULLET_BETWEEN_COORDS");
    if (!can || !AgOn()) { if (Valid(ag_.ped)) AgDrop(); agDown_ = 0, agAim_ = false, zoomhook::want.store(1.0f); return; }
    const std::uint64_t now = GetTickCount64();
    AgHold(now), AgShow(), AgAim(now), AgFire(now);
}
