enum { SH_FLAME = 5, SH_BALL, SH_ROCKET, SH_FIREWORK, SH_FLASH, SH_SMOKE, SH_LAST = SH_SMOKE };
struct Fly { int kind = 0; Vec3 from{}, dir{}; float gone = 0, stop = 0, speed = 0, reach = 0; bool landed = false, solid = false, spark = false; float boom = 0; std::uint64_t born = 0; unsigned fx[2] = {}; Vec3 hit{}; Ref who{}; };
std::vector<Fly> fly_;
struct Heated { Ref car{}; int n = 0; std::uint64_t at = 0; };
std::vector<Heated> heated_;
std::uint64_t flameUntil_ = 0, flameNext_ = 0, burnNext_ = 0, litNext_ = 0, litAt_ = 0;
Vec3 lit_{};
bool flameGun_ = false;
float AmmoSize() {
    const Feature* f = Find("weapon.ammosize");
    return f ? std::clamp(f->f, 0.25f, 10.0f) : 1.0f;
}
static Vec3 FlyPos(const Fly& f, float gone) {
    const Vec3 p = Add(f.from, Mul(f.dir, gone));
    const float k = f.kind == SH_FLAME && f.reach > 0.0f ? gone / f.reach : 0.0f;
    return V(p.x, p.y, p.z - 2.2f * k * k);
}
bool FlameProbe(const Vec3& a, const Vec3& b, Vec3* out, Ref* who) {
    if (!exists_("START_EXPENSIVE_SYNCHRONOUS_SHAPE_TEST_LOS_PROBE") || !exists_("GET_SHAPE_TEST_RESULT")) return false;
    alignas(16) std::int32_t hit[8] = {};
    alignas(16) float at[12] = {}, side[12] = {};
    alignas(16) std::uint64_t ent[4] = {};
    A::GET_SHAPE_TEST_RESULT(A::START_EXPENSIVE_SYNCHRONOUS_SHAPE_TEST_LOS_PROBE(a, b, -1, ctx_.ped, 7), reinterpret_cast<std::uint64_t>(&hit[0]), reinterpret_cast<std::uint64_t>(&at[0]),
                             reinterpret_cast<std::uint64_t>(&side[0]), reinterpret_cast<std::uint64_t>(&ent[0]), false);
    if (!hit[0]) return false;
    const float whole = std::sqrt(Dist2(a, b));
    for (const Vec3& p : {V(at[0], at[1], at[2]), V(at[0], at[2], at[4])}) {
        if (!std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z) || std::sqrt(Dist2(a, p)) + std::sqrt(Dist2(p, b)) > whole + 0.3f) continue;
        *out = p;
        const Ref e{ent[0], ent[1]};
        if (Valid(e) && A::DOES_ENTITY_EXIST(e)) *who = e;
        return true;
    }
    return false;
}
void FlameAim(Fly& f) {
    float from = 0.0f;
    for (float to : {f.reach * 0.6f, f.reach}) {
        const Vec3 a = FlyPos(f, from);
        if (FlameProbe(a, FlyPos(f, to), &f.hit, &f.who)) { f.stop = std::min(f.reach, from + std::sqrt(Dist2(a, f.hit))), f.solid = true; break; }
        from = to;
    }
    if (!f.solid) {
        const float feet = A::GET_ENTITY_COORDS(ctx_.ped, true).z - 1.0f;
        for (float g = 2.0f; g <= f.reach; g += 0.5f) if (const Vec3 p = FlyPos(f, g); p.z < feet) { f.stop = g, f.hit = V(p.x, p.y, feet + 0.05f), f.solid = true; break; }
    }
    static std::uint64_t said = 0;
    if (const std::uint64_t now = GetTickCount64(); now >= said) {
        said = now + 3000;
        char b[150]; std::snprintf(b, sizeof(b), "trainer: flamethrower: ends after %.1f of %.1f m, %s%s", f.stop, f.reach, f.solid ? "on something solid" : "in the air", Valid(f.who) ? " (a person, car or thing)" : ""); Log(b);
    }
}
void FlameLand(const Fly& f, std::uint64_t now) {
    if (!f.solid) return;
    if (Valid(f.who) && A::DOES_ENTITY_EXIST(f.who) && !Same(f.who, ctx_.ped) && !(ctx_.inVehicle && Same(f.who, ctx_.veh)) && !(exists_("IS_ENTITY_ON_FIRE") && A::IS_ENTITY_ON_FIRE(f.who))) {
        const auto it = std::find_if(heated_.begin(), heated_.end(), [&](const Heated& h) { return Same(h.car, f.who); });
        if (A::IS_ENTITY_A_PED(f.who)) A::START_ENTITY_FIRE(f.who, 75.0f, -1, 0);
        else if (it == heated_.end()) heated_.push_back({f.who, 1, now});
        else if (it->at = now; ++it->n == 5) A::START_ENTITY_FIRE(f.who, 1.0f, 0, 0);
    }
    const float s = std::clamp(0.5f * AmmoSize(), 0.2f, 5.0f), safe = 1.5f + 2.0f * s;
    if (now < litNext_ || Dist2(f.hit, A::GET_ENTITY_COORDS(ctx_.ped, true)) < safe * safe) return;
    if (now - litAt_ < 1100 && Dist2(f.hit, lit_) < 1.2f * s * s + 0.4f) return;
    A::ADD_EXPLOSION_WITH_USER_VFX(f.hit, 2, 0, s, now - litAt_ > 1500, false, 0.0f);
    litNext_ = now + 250, litAt_ = now, lit_ = f.hit;
}
std::chrono::steady_clock::time_point flyClock_{};
static bool FlyKind(int m) { return m >= SH_FLAME && m <= SH_FIREWORK; }
Vec3 Muzzle(const Vec3& dir) {
    const Vec3 h = A::GET_PED_BONE_COORDS(ctx_.ped, 22798, V(0, 0, 0));
    const Vec3 me = A::GET_ENTITY_COORDS(ctx_.ped, true);
    return Add(Dist2(h, me) < 9.0f ? h : V(me.x, me.y, me.z + 0.4f), Mul(dir, 0.75f));
}
void FlyStart(int kind) {
    const std::uint64_t now = GetTickCount64();
    if (fly_.size() >= (kind == SH_FLAME ? 20u : 24u)) return;
    const Vec3 aim = AimDir(), cam = A::GET_GAMEPLAY_CAM_COORD(), from = Muzzle(aim);
    Fly f;
    f.kind = kind, f.born = now, f.from = from;
    const Vec3 to = Add(cam, Mul(aim, 60.0f));
    f.dir = Unit(V(to.x - from.x, to.y - from.y, to.z - from.z), aim);
    const float size = AmmoSize(), thick = std::min(size, 5.0f);
    f.speed = kind == SH_FLAME ? 24.0f * thick : kind == SH_BALL ? 45.0f : kind == SH_ROCKET ? 80.0f : 40.0f;
    f.stop = f.reach = kind == SH_FLAME ? 18.0f * thick : kind == SH_BALL ? 120.0f : kind == SH_ROCKET ? 250.0f : 70.0f;
    if (kind == SH_FLAME) FlameAim(f);
    else if (lastBoomAt_ && now - lastBoomAt_ < 1500) {
        const Vec3 d = V(lastBoom_.x - from.x, lastBoom_.y - from.y, lastBoom_.z - from.z), u = Unit(d, aim);
        if (u.x * f.dir.x + u.y * f.dir.y + u.z * f.dir.z > 0.9995f) FlyEnd(f, lastBoom_), f.landed = false;
    }
    static constexpr unsigned kTrail[] = {0x75F5CB0Au, 0x75F5CB0Au, 0xA04E3F7Eu, 0x49F42BA9u};
    f.fx[0] = vicat::FxLoop(kTrail[kind - SH_FLAME], from.x, from.y, from.z, (kind == SH_FLAME ? 2.0f : kind == SH_BALL ? 4.0f : 1.0f) * thick);
    if (kind == SH_FLAME || kind == SH_BALL) {
        f.fx[1] = vicat::FxLoop(0xEF0F8DD5u, from.x, from.y, from.z, (kind == SH_FLAME ? 0.8f : 1.6f) * thick);
        if (f.fx[1]) for (const char* k : {"strength", "size"}) A::SET_PARTICLE_FX_LOOPED_EVOLUTION(static_cast<std::int32_t>(f.fx[1]), static_cast<std::int32_t>(vicat::Joaat(k)), 1.0f, true);
    }
    static std::uint64_t said = 0;
    if (now >= said) {
        said = now + 3000;
        char b[160]; std::snprintf(b, sizeof(b), "trainer: flying shot kind %d: effects %08X %08X, %zu in the air, from %.1f %.1f %.1f", kind, f.fx[0], f.fx[1], fly_.size() + 1, from.x, from.y, from.z); Log(b);
    }
    fly_.push_back(f);
}
void FlyEnd(Fly& f, const Vec3& at) {
    const Vec3 d = V(at.x - f.from.x, at.y - f.from.y, at.z - f.from.z);
    const float l = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
    f.solid = true;
    if (l < 0.3f) { f.stop = std::min(f.stop, 0.3f), f.landed = true; return; }
    f.landed = true;
    if (l >= f.stop) { if (f.kind == SH_FLAME) f.dir = Mul(d, 1.0f / l); return; }
    f.dir = Mul(d, 1.0f / l), f.stop = l;
}
void FlyLand(int kind, const Vec3& at) {
    const std::uint64_t now = GetTickCount64();
    for (Fly& f : fly_) if (f.kind == kind && !f.landed && now - f.born < 400) { FlyEnd(f, at); if (kind != SH_FLAME) return; }
}
void Boom(const Vec3& at) { A::ADD_EXPLOSION_WITH_USER_VFX(at, 38, 0, AmmoSize(), true, false, 1.0f); }
void FlyBurn(std::uint64_t now) {
    if (now < burnNext_) return;
    burnNext_ = now + 150;
    if (std::none_of(fly_.begin(), fly_.end(), [](const Fly& f) { return f.kind == SH_FLAME; })) return;
    const float wide = std::clamp(AmmoSize(), 0.7f, 4.0f), away = 20.0f * std::clamp(AmmoSize(), 1.0f, 5.0f) + 6.0f;
    const auto touched = [&](const Vec3& p, float r) {
        for (const Fly& f : fly_) if (f.kind == SH_FLAME && Dist2(FlyPos(f, f.gone), p) < r * r * wide * wide) return true;
        return false;
    };
    for (const Ref& p : Nearby(ctx_, SHVI_ENTITY_PED, away, true)) {
        if (Same(p, ctx_.ped) || !touched(A::GET_ENTITY_COORDS(p, true), 1.7f)) continue;
        if (exists_("IS_ENTITY_ON_FIRE") && A::IS_ENTITY_ON_FIRE(p)) continue;
        A::START_ENTITY_FIRE(p, 75.0f, -1, 0);
    }
    heated_.erase(std::remove_if(heated_.begin(), heated_.end(), [&](const Heated& h) { return now - h.at > 5000; }), heated_.end());
    for (const Ref& v : Nearby(ctx_, SHVI_ENTITY_VEHICLE, away, true)) {
        if ((ctx_.inVehicle && Same(v, ctx_.veh)) || !touched(A::GET_ENTITY_COORDS(v, true), 2.8f)) continue;
        auto it = std::find_if(heated_.begin(), heated_.end(), [&](const Heated& h) { return Same(h.car, v); });
        if (it == heated_.end()) heated_.push_back({v, 1, now});
        else if (it->at = now; ++it->n == 5) A::START_ENTITY_FIRE(v, 1.0f, 0, 0);
    }
}
void FlyTick() {
    const auto clock = std::chrono::steady_clock::now();
    const float dt = std::clamp(std::chrono::duration<float>(clock - flyClock_).count(), 0.0f, 0.05f);
    flyClock_ = clock;
    const std::uint64_t now = GetTickCount64();
    if (now < flameUntil_ && now >= flameNext_ && Valid(ctx_.ped)) flameNext_ = now + 45, FlyStart(SH_FLAME);
    if (fly_.empty()) return;
    std::vector<std::pair<int, Vec3>> ends;
    for (std::size_t i = 0; i < fly_.size();) {
        Fly& f = fly_[i];
        f.gone += f.speed * dt;
        const bool over = f.gone >= f.stop || now - f.born > 6000;
        const Vec3 p = FlyPos(f, std::min(f.gone, f.stop));
        if (over) {
            if (f.kind == SH_FLAME) FlameLand(f, now);
            for (unsigned h : f.fx) vicat::FxRemove(h);
            if (f.boom > 0.0f) { if (f.solid) A::ADD_EXPLOSION_WITH_USER_VFX(p, 38, 0, f.boom, true, false, 1.0f); }
            else if (f.kind != SH_FLAME && (f.solid || f.kind != SH_BALL)) ends.emplace_back(f.kind, p);
            fly_.erase(fly_.begin() + static_cast<std::ptrdiff_t>(i));
            continue;
        }
        for (unsigned h : f.fx) if (h) A::SET_PARTICLE_FX_LOOPED_OFFSETS(static_cast<std::int32_t>(h), p, V(0, 0, 0));
        if (f.kind == SH_FLAME) {
            const float grow = (1.0f + 2.2f * f.gone / std::max(f.reach, 1.0f)) * std::min(AmmoSize(), 5.0f);
            if (f.fx[0]) A::SET_PARTICLE_FX_LOOPED_SCALE(static_cast<std::int32_t>(f.fx[0]), 2.0f * grow);
            if (f.fx[1]) A::SET_PARTICLE_FX_LOOPED_SCALE(static_cast<std::int32_t>(f.fx[1]), 0.8f * grow);
            if (!f.spark && f.gone > 2.0f) f.spark = true, vicat::FxOnce(0x08895FBCu, p.x, p.y, p.z, 1.5f * std::min(AmmoSize(), 5.0f));
        }
        ++i;
    }
    FlyBurn(now);
    for (const auto& [kind, at] : ends) {
        if (kind == SH_BALL) A::ADD_EXPLOSION_WITH_USER_VFX(at, 3, 0, AmmoSize(), true, false, 0.5f);
        if (kind == SH_ROCKET) Boom(at);
        if (kind == SH_FIREWORK) A::ADD_EXPLOSION_WITH_USER_VFX(at, 21, 0, AmmoSize(), true, false, 0.3f), vicat::FxOnce(0x714CBED1u, at.x, at.y, at.z, 2.0f * AmmoSize());
    }
}
