struct BeastMove { const char* who; const char* dict; const char* clip[2]; int hitMs, restMs; float reach; int pct; float leap; bool knock; };
static const BeastMove& BeastFor(const std::string& n, bool swim) {
#define BD "gameplay@creatures@land@mammal@"
#define BR "gameplay@creatures@land@reptile@"
#define BA "ambient@ai_react@breakouts@creatures@"
#define BN "scripted@non_interactive_events@creatures@air@bird@"
#define BF "gameplay@creatures@air@bird@"
    static const BeastMove kSwim[] = {
        {"crr_alligator", BR "alligator@swimming@surface@melee@attack", {"att_idle_lunge_0", "att_moving_lunge_0"}, 600, 1700, 3.4f, 45, 0, true},
        {"crr_crocodile", BR "alligator@swimming@surface@melee@attack", {"att_idle_lunge_0", "att_moving_lunge_0"}, 600, 1700, 3.4f, 45, 0, true},
        {"crr_caiman", BR "alligator@swimming@surface@melee@attack", {"att_idle_lunge_0", "att_moving_lunge_0"}, 600, 1700, 3.0f, 35, 0, true},
    };
    static const BeastMove k[] = {
        {"crm_dog_chihuahua", BD "dog@small@melee@attack", {"att_stand_bite_low_01", nullptr}, 500, 1300, 1.5f, 10, 2, false},
        {"crm_dog_terrieryorkshire", BD "dog@small@melee@attack", {"att_stand_bite_low_01", nullptr}, 500, 1300, 1.5f, 10, 2, false},
        {"crm_dog_maltese", BD "dog@small@melee@attack", {"att_stand_bite_low_01", nullptr}, 500, 1300, 1.5f, 10, 2, false},
        {"crm_dog_bulldogfrench", BD "dog@small@melee@attack", {"att_stand_bite_low_01", nullptr}, 500, 1300, 1.5f, 12, 2, false},
        {"crm_dog_shepherdgerman", BD "dog@x-large@melee@attack", {"att_stand_bite_med_01", "att_stand_swipe_med_01"}, 550, 1300, 2.0f, 30, 0, true},
        {"crm_dog_rottweiler", BD "dog@x-large@melee@attack", {"att_stand_bite_med_01", "att_stand_swipe_med_01"}, 550, 1300, 2.0f, 34, 0, true},
        {"crm_dog_pinscherdoberman", BD "dog@x-large@melee@attack", {"att_stand_bite_med_01", "att_stand_swipe_high_01"}, 550, 1300, 2.0f, 30, 0, true},
        {"crm_dog_malinoisbelgian", BD "dog@x-large@melee@attack", {"att_stand_bite_med_01", "att_stand_swipe_high_01"}, 550, 1300, 2.0f, 30, 0, true},
        {"crm_dog", BD "dog@medium@melee@attack", {"att_stand_bite_med_01", "att_stand_swipe_high_01"}, 500, 1200, 1.9f, 25, 0, true},
        {"crm_coyote", BD "dog@medium@melee@attack", {"att_stand_bite_med_01", "att_stand_swipe_high_01"}, 500, 1200, 1.9f, 25, 0, true},
        {"crm_fox", BD "dog@small@melee@attack", {"att_stand_bite_low_01", nullptr}, 500, 1300, 1.6f, 15, 2, false},
        {"crm_bear", BD "bear@melee@attack", {"att_swipe_l_animal", "att_swipe_r_animal"}, 550, 1500, 3.0f, 60, 0, true},
        {"crm_tiger", BD "tiger@melee@attack", {"att_swipe_l_animal", "att_swipe_r_animal"}, 600, 1700, 2.8f, 60, 0, true},
        {"crm_panther", BD "tiger@melee@attack", {"att_swipe_l_animal", "att_swipe_r_animal"}, 600, 1700, 2.6f, 50, 2, true},
        {"crm_bobcat", BD "tiger@melee@attack", {"att_swipe_l_animal", "att_swipe_r_animal"}, 600, 1700, 2.0f, 30, 3, true},
        {"crr_alligator", BR "alligator@melee@attack@land", {"att_stand_bite_0", "att_stand_lunge_0"}, 400, 1300, 3.0f, 45, 0, true},
        {"crr_crocodile", BR "alligator@melee@attack@land", {"att_stand_bite_0", "att_stand_lunge_0"}, 400, 1300, 3.0f, 45, 0, true},
        {"crr_caiman", BR "alligator@melee@attack@land", {"att_stand_bite_0", nullptr}, 400, 1100, 2.5f, 35, 0, true},
        {"crr_snake_python", BR "snake@medium@melee@attack", {"att_high_bite_01", nullptr}, 500, 1500, 2.2f, 25, 0, false},
        {"crr_snake", BR "snake@small@melee@attack", {"att_high_bite_01", nullptr}, 450, 1400, 1.7f, 25, 0, false},
        {"crr_turtle_snapping", BR "snappingturtle@melee@attack", {"att_idle_lunge_0", nullptr}, 400, 1200, 1.5f, 20, 0, false},
        {"crf_shark", "gameplay@creatures@water@cartilaginous@shark@melee@attack", {"bump_front_animal", nullptr}, 900, 2600, 4.0f, 55, 4, true},
        {"crm_boar", BA "land@mammal@boar@standard@quick", {nullptr, nullptr}, 300, 1200, 2.2f, 30, 7, true},
        {"crm_deer", BA "land@mammal@deer@standard@quick", {"breakout_quick_graze", nullptr}, 350, 1200, 2.3f, 25, 6, true},
        {"crm_cattle", BA "land@mammal@cow@standard@quick", {"breakout_quick_grazing", nullptr}, 400, 1500, 2.8f, 40, 6, true},
        {"crm_horse", BA "land@mammal@horse@standard@quick", {nullptr, nullptr}, 300, 1500, 2.8f, 40, 7, true},
        {"crm_sheep", BA "land@mammal@sheep@standard@quick", {"breakout_quick_grazing", nullptr}, 300, 1200, 2.0f, 20, 6, true},
        {"crm_goat", BA "land@mammal@sheep@standard@quick", {"breakout_quick_grazing", nullptr}, 300, 1200, 2.0f, 20, 6, true},
        {"crm_cat", BA "land@mammal@cat@standard@quick", {"breakout_quick_claw_sharpen", nullptr}, 350, 900, 1.6f, 12, 4, false},
        {"crm_raccoon", BA "land@mammal@raccoon@standard@quick", {"breakout_quick_digging", nullptr}, 350, 1000, 1.5f, 12, 4, false},
        {"crm_otter", BA "land@mammal@otter@standard@quick", {"breakout_quick_eating", nullptr}, 350, 1000, 1.5f, 12, 4, false},
        {"crb_gull", BN "seagull@land@fighting_over_food", {"loop_bird_01", "loop_bird_02"}, 500, 1300, 1.6f, 10, 3, false},
        {"crb_goose", BN "goose@land@goose_attacks_human", {"loop_goose", nullptr}, 500, 1700, 1.9f, 16, 3, false},
        {"crb_chicken", BN "rooster@land@rooster_vs_rooster", {"rooster1_loop", "rooster2_loop"}, 500, 1300, 1.5f, 10, 3, false},
        {"crb_crow", BF "crow@air@takeoff", {"fwd_0", nullptr}, 400, 1100, 1.6f, 10, 4, false},
        {"crb_duck", BF "duck@air@takeoff", {"fwd_0", nullptr}, 400, 1100, 1.6f, 10, 4, false},
        {"crb_gallinule", BF "gallinule@air@takeoff", {"fwd_0", nullptr}, 400, 1100, 1.6f, 10, 4, false},
        {"crb_heron", BF "heron@air@takeoff", {"fwd_0", nullptr}, 400, 1100, 1.6f, 10, 4, false},
        {"crb_egret", BF "heron@air@takeoff", {"fwd_0", nullptr}, 400, 1100, 1.6f, 10, 4, false},
        {"crb_stork", BF "crane@air@takeoff", {"fwd_0", nullptr}, 400, 1100, 1.6f, 10, 4, false},
        {"crb_parrot", BF "parrot@air@takeoff", {"fwd_0", nullptr}, 400, 1100, 1.6f, 10, 4, false},
        {"crb_parakeet", BF "parrot@air@takeoff", {"fwd_0", nullptr}, 400, 1100, 1.6f, 10, 4, false},
        {"crb_cockatoo", BF "parrot@air@takeoff", {"fwd_0", nullptr}, 400, 1100, 1.6f, 10, 4, false},
        {"crb_pelican", BF "pelican@air@takeoff", {"fwd_0", nullptr}, 400, 1100, 1.6f, 10, 4, false},
        {"crb_pigeon", BF "pigeon@air@takeoff", {"fwd_0", nullptr}, 400, 1100, 1.6f, 10, 4, false},
        {"crb_frigatebird", BF "frigate@air@takeoff", {"fwd_0", nullptr}, 400, 1100, 1.6f, 10, 4, false},
        {"crb_gannet", BF "seagull@air@takeoff", {"fwd_0", nullptr}, 400, 1100, 1.6f, 10, 4, false},
        {"crb_tern", BF "seagull@air@takeoff", {"fwd_0", nullptr}, 400, 1100, 1.6f, 10, 4, false},
        {"crb_woodpecker", BF "woodpecker@air@takeoff", {"fwd_0", nullptr}, 400, 1100, 1.6f, 10, 4, false},
        {"crb_hawk", BF "eagle@air@takeoff", {"fwd_0", nullptr}, 400, 1100, 1.6f, 10, 4, false},
        {"crb_falcon", BF "eagle@air@takeoff", {"fwd_0", nullptr}, 400, 1100, 1.6f, 10, 4, false},
        {"crb_osprey", BF "eagle@air@takeoff", {"fwd_0", nullptr}, 400, 1100, 1.6f, 10, 4, false},
        {"crb_owl", BF "eagle@air@takeoff", {"fwd_0", nullptr}, 400, 1100, 1.6f, 10, 4, false},
        {"crb_caracara", BF "eagle@air@takeoff", {"fwd_0", nullptr}, 400, 1100, 1.6f, 10, 4, false},
        {"crm_rabbit", BD "rabbit@normal@run@start@fast", {"fwd_0", nullptr}, 350, 1000, 1.5f, 12, 5, false},
        {"crm_rat", BD "rat@normal@run@start@fast", {"fwd_0", nullptr}, 350, 1000, 1.5f, 12, 5, false},
        {"crm_squirrel", BD "squirrel@normal@run@start@fast", {"fwd_0", nullptr}, 350, 1000, 1.5f, 12, 5, false},
        {"crm_opossum", BD "opossum@normal@run@start@fast", {"fwd_0", nullptr}, 350, 1000, 1.5f, 12, 5, false},
        {"crm_nutria", "", {nullptr, nullptr}, 350, 1000, 1.5f, 12, 5, false},
        {"crm_muskrat", "", {nullptr, nullptr}, 350, 1000, 1.5f, 12, 5, false},
        {"crm_skunk", BD "skunk@normal@run@start@fast", {"fwd_0", nullptr}, 350, 1000, 1.5f, 12, 5, false},
        {"crm_armadillo", "", {nullptr, nullptr}, 350, 1000, 1.5f, 12, 5, false},
        {"crr_iguana", BA "land@reptile@iguana@bespoke@beggar_with_iguana", {"breakout_quick_iguana", nullptr}, 450, 1300, 1.6f, 12, 3, false},
        {"crr_monitor", BR "monitor@normal@run@start", {"fwd_0", nullptr}, 350, 1200, 1.8f, 18, 5, false},
        {"crb_eagle", BA "air@bird@eagle@standard@quick", {"breakout_quick_eat", nullptr}, 300, 900, 1.7f, 18, 5, false},
        {"crb_swan", BA "air@bird@swan@standard@quick", {"breakout_quick_eat", nullptr}, 350, 1000, 1.8f, 14, 4, false},
        {"crb_turkey", BA "air@bird@turkey@standard@quick", {"breakout_quick_eat", nullptr}, 350, 900, 1.6f, 10, 4, false},
        {"crb_peafowl", BA "air@bird@peafowl@standard@quick", {"breakout_quick_eat", nullptr}, 400, 1100, 1.6f, 10, 4, false},
        {"crb_crane", BA "air@bird@whooping_crane@standard@quick", {"breakout_quick_eat", nullptr}, 350, 1000, 1.9f, 14, 4, false},
        {"crb_flamingo", BA "air@bird@flamingo@standard@quick", {"breakout_quick_eat", nullptr}, 500, 1500, 1.9f, 12, 3, false},
        {"cra_", "gameplay@creatures@land@amphibian@frog@jump", {"jump_low", nullptr}, 400, 1300, 1.6f, 8, 3, false},
        {"crm_whale", "", {nullptr, nullptr}, 350, 1500, 7.0f, 70, 8, true},
        {"crm_dolphin", "", {nullptr, nullptr}, 300, 1200, 3.5f, 30, 8, true},
        {"crm_manatee", "", {nullptr, nullptr}, 300, 1500, 3.5f, 25, 6, true},
        {"crm_pig", "", {nullptr, nullptr}, 300, 1200, 2.0f, 20, 6, true},
        {"crm_chimpanzee", "", {nullptr, nullptr}, 300, 1000, 2.0f, 30, 6, true},
        {"crf_", "", {nullptr, nullptr}, 300, 900, 1.8f, 12, 5, false},
        {"", "", {nullptr, nullptr}, 300, 900, 1.6f, 10, 5, false},
    };
#undef BD
#undef BR
#undef BA
#undef BN
#undef BF
    if (swim) for (const auto& m : kSwim) if (n.rfind(m.who, 0) == 0) return m;
    for (const auto& m : k) if (n.rfind(m.who, 0) == 0) return m;
    return k[std::size(k) - 1];
}
struct BeastGrip;
struct Beast { int want = -1; bool held = false, back = false; float side = 0; std::uint64_t gripLook = 0; Ref chkWho{}; std::uint64_t chkAt = 0; int chkHp = 0, chkWant = 0; const BeastGrip* grip = nullptr; std::uint64_t gripFrom = 0, gripEnd = 0, gripBite = 0, gripLimp = 0; bool gripClip = false; int gripHead = -1; Ref who{}, at{}; unsigned dict = 0, clip = 0; std::uint64_t look = 0, stop = 0; bool menu = false; std::uint64_t own = 0, ownEnd = 0; int hp = 0, dry = 0; std::uint64_t hit = 0, rest = 0, go = 0, end = 0, wait = 0; unsigned turn = 0; bool said = false; };
Beast beastMe_;
std::vector<Beast> beasts_;
std::unordered_map<ModelKey, std::string> beastName_;
bool beastDown_ = true;
int beastLines_ = 0;
const std::string* BeastName(const Ref& p) {
    if (beastName_.empty()) for (const char* n : kPedModelNames) if (n[0] == 'c' && n[1] == 'r' && n[3] == '_') if (const ModelKey m = PedKey(n)) beastName_[m] = n;
    const auto f = beastName_.find(ModelOf(p));
    return f == beastName_.end() ? nullptr : &f->second;
}
bool BeastAble(const Ref& p) {
    return Valid(p) && A::DOES_ENTITY_EXIST(p) && !A::IS_ENTITY_DEAD(p) && !A::IS_PED_RAGDOLL(p) && !A::IS_PED_IN_ANY_VEHICLE(p, false, false, false) && mny::Settled(mny::Ptr(p));
}
static bool BeastOwn(const std::string& n) {
    for (const char* w : {"crm_dog", "crm_coyote", "crm_bear", "crm_tiger", "crm_panther", "crr_alligator", "crr_crocodile", "crr_caiman", "crr_snake", "crr_turtle_snapping", "crf_shark"})
        if (n.rfind(w, 0) == 0) return true;
    return false;
}
int beastWay_ = 0;
bool beastWayOk_ = false, beastWayNone_ = false;
void BeastClip(const Ref& who, unsigned dict, unsigned clip, int way) {
    alignas(16) unsigned char p[0x90] = {};
    const auto f32 = [&](int at, float v) { std::memcpy(p + at, &v, 4); };
    const auto u32 = [&](int at, std::uint32_t v) { std::memcpy(p + at, &v, 4); };
    const auto u64 = [&](int at, std::uint64_t v) { std::memcpy(p + at, &v, 8); };
    u32(0x08, dict), u32(0x0C, clip), f32(0x14, 1.0f), f32(0x18, 1.0f), f32(0x20, 0.125f), f32(0x24, 0.125f), u32(0x28, 0xFFFFFFFFu), f32(0x50, -1.0f);
    if (way == 1) u64(0x38, 0x200000806ull), u64(0x40, 0x44848ull);
    if (way == 2) u64(0x38, 4), u32(0x34, 1u << 9);
    RawNative("PLAY_ENTITY_SCRIPTED_ANIM", {who.lo, who.hi, reinterpret_cast<std::uint64_t>(p)});
}
void BeastMelee(const Ref& who, const Ref& at) {
    alignas(16) unsigned char p[0x50] = {};
    const float far_ = 1.5f, one = 1.0f;
    p[0x20] = 1, p[0x22] = 1, std::memcpy(p + 0x2C, &far_, 4), std::memcpy(p + 0x34, &one, 4);
    std::memcpy(p, &who.lo, 8), std::memcpy(p + 8, &who.hi, 8), std::memcpy(p + 0x10, &at.lo, 8), std::memcpy(p + 0x18, &at.hi, 8);
    RawNative("TASK_MELEE", {reinterpret_cast<std::uint64_t>(p)});
}
bool BeastStrike(Beast& b, const std::string& name, std::uint64_t now) {
    if (!b.menu && BeastOwn(name) && Valid(b.at) && A::DOES_ENTITY_EXIST(b.at) && !A::IS_ENTITY_DEAD(b.at)) {
        b.hp = static_cast<int>(A::GET_ENTITY_HEALTH(b.at));
        if (beastLines_ < 80) ++beastLines_, Log("trainer: animal attack: " + name + ", asking the game for its own attack");
        BeastMelee(b.who, b.at);
        b.wait = 0, b.hit = 0, b.look = 0, b.stop = 0, b.own = now + 500, b.ownEnd = now + 2200, b.rest = now + 900;
        return true;
    }
    const BeastMove& m = BeastFor(name, A::IS_ENTITY_IN_WATER(b.who));
    const char* clip = m.clip[1] && (b.want >= 0 ? b.want == 1 : (b.turn & 1) != 0) ? m.clip[1] : m.clip[0];
    bool played = false;
    if (clip) {
        const unsigned dict = vicat::Joaat(m.dict);
        if (!mny::ClipDictReady(dict)) {
            if (!b.wait) b.wait = now;
            if (now < b.wait + 1500) return false;
        } else {
            BeastClip(b.who, dict, vicat::Joaat(clip), beastWay_);
            played = true, b.dict = dict, b.clip = vicat::Joaat(clip), b.look = beastWayOk_ || beastWayNone_ ? 0 : now + 200;
        }
    }
    b.stop = played ? now + static_cast<std::uint64_t>(m.restMs) : 0;
    b.wait = 0, ++b.turn, b.hit = now + static_cast<std::uint64_t>(m.hitMs), b.rest = now + static_cast<std::uint64_t>(m.restMs);
    if (m.leap > 0) {
        const Vec3 from = A::GET_ENTITY_COORDS(b.who, false);
        const float h = A::GET_ENTITY_HEADING(b.who);
        Vec3 d = V(-std::sin(h), std::cos(h), 0);
        if (Valid(b.at) && A::DOES_ENTITY_EXIST(b.at)) {
            const Vec3 to = A::GET_ENTITY_COORDS(b.at, false);
            const float x = to.x - from.x, y = to.y - from.y, l = std::sqrt(x * x + y * y);
            if (l > 0.2f) d = V(x / l, y / l, std::clamp((to.z - from.z) / l, -0.5f, 0.5f));
        }
        A::SET_ENTITY_VELOCITY(b.who, V(d.x * m.leap, d.y * m.leap, played ? 0.0f : d.z * m.leap + (A::IS_ENTITY_IN_WATER(b.who) ? 0.0f : 1.5f)));
    }
    if (beastLines_ < 80) ++beastLines_, Log("trainer: animal attack: " + name + ", " + (played ? std::string("clip ") + clip : clip ? std::string("clip did not load: ") + clip : std::string("leap")) + (Valid(b.at) ? "" : ", nobody in front"));
    return true;
}
void BeastWatch(Beast& b, const std::string& name, std::uint64_t now) {
    const bool there = Valid(b.at) && A::DOES_ENTITY_EXIST(b.at);
    if (b.own && now >= b.own) {
        b.own = 0;
        const int hp = there ? static_cast<int>(A::GET_ENTITY_HEALTH(b.at)) : 0;
        if (hp >= b.hp && !A::IS_PED_IN_MELEE_COMBAT(b.who)) {
            Log("trainer: animal attack: " + name + ": the game did not start its own attack, the menu's from now on");
            b.menu = true, b.ownEnd = 0, b.rest = 0;
        }
    }
    if (b.ownEnd && now >= b.ownEnd) {
        const int hp = there ? static_cast<int>(A::GET_ENTITY_HEALTH(b.at)) : 0;
        if (beastLines_ < 80) ++beastLines_, Log("trainer: animal attack: " + name + ", the game's own attack: health " + std::to_string(b.hp) + " -> " + std::to_string(hp));
        b.dry = hp < b.hp ? 0 : b.dry + 1;
        if (b.dry >= 2) b.menu = true, Log("trainer: animal attack: " + name + ": the game's own attack hurt nobody twice, the menu's from now on");
        b.ownEnd = 0;
        if (BeastAble(b.who)) A::CLEAR_PED_TASKS(b.who, false, false);
    }
    if (b.look && now >= b.look) {
        const auto d = static_cast<std::int32_t>(b.dict), c = static_cast<std::int32_t>(b.clip);
        const bool says = A::IS_ENTITY_PLAYING_ANIM(b.who, d, c, 1);
        const float at = A::GET_ENTITY_ANIM_CURRENT_TIME(b.who, d, c);
        b.look = 0;
        char t[170];
        std::snprintf(t, sizeof(t), "trainer: animal attack: %s, way %d: %s, at %.2f", name.c_str(), beastWay_, says ? "the clip is running" : "not running", at);
        Log(t);
        if (says || at > 0.001f) beastWayOk_ = true;
        else if (++beastWay_ > 2) beastWay_ = 0, beastWayNone_ = true, Log("trainer: animal attack: the game takes none of the three ways");
        else if (BeastAble(b.who)) BeastClip(b.who, b.dict, b.clip, beastWay_), b.look = now + 200, b.stop = std::max(b.stop, now + 1100);
    }
    if (b.stop && now >= b.stop) {
        b.stop = 0, b.look = 0;
        if (BeastAble(b.who)) A::CLEAR_PED_TASKS(b.who, false, false);
    }
}
struct BeastWalk { Ref who{}; std::uint64_t still = 0, order = 0, since = 0; float dir = 0; bool own = false, help = false, moved = false, failed = false; };
BeastWalk beastWalk_;
void BeastWalkStop() {
    if (beastWalk_.help && Valid(beastWalk_.who) && A::DOES_ENTITY_EXIST(beastWalk_.who) && BeastAble(beastWalk_.who)) A::CLEAR_PED_TASKS(beastWalk_.who, false, false);
    beastWalk_.help = false, beastWalk_.still = 0, beastWalk_.order = 0, beastWalk_.since = 0;
}
void BeastMoveTick(const std::string& name, std::uint64_t now) {
    BeastWalk& w = beastWalk_;
    if (!Same(w.who, ctx_.ped)) w = BeastWalk{}, w.who = ctx_.ped;
    if (w.own) return;
    const mny::Pad pad = mny::ReadPad();
    const auto key = [](int k) { return mny::Key(k) ? 1.0f : 0.0f; };
    const auto stick = [](short v) { const float x = v / 32767.0f; return std::fabs(x) < 0.25f ? 0.0f : x; };
    const float fwd = std::clamp(key('W') - key('S') + stick(pad.ly), -1.0f, 1.0f), side = std::clamp(key('D') - key('A') + stick(pad.lx), -1.0f, 1.0f);
    const bool steer = mny::GameFocused() && fwd * fwd + side * side > 0.06f;
    if (!steer || now < beastMe_.rest || beastMe_.wait || beastMe_.ownEnd || !BeastAble(ctx_.ped)) {
        if (!steer) w.failed = false;
        if (now < beastMe_.rest || beastMe_.wait || beastMe_.ownEnd) w.help = false, w.order = 0, w.since = 0;
        else BeastWalkStop();
        return;
    }
    const float speed = A::GET_ENTITY_SPEED(ctx_.ped);
    if (!w.help) {
        if (speed > 0.35f && !w.moved) { if (!w.still) w.still = now; if (now > w.still + 700) { w.own = true; return; } }
        else if (speed > 0.35f) w.still = 0;
        if (w.failed) return;
        if (speed <= 0.35f) {
            w.still = 0;
            if (!w.since) w.since = now;
            if (!w.moved && now < w.since + 500) return;
            w.help = true, w.order = 0, w.still = 0, w.since = now;
            if (!w.moved) Log("trainer: animal walk: " + name + " does not answer the keys, walking it");
        } else { w.since = 0; return; }
    }
    if (speed > 0.35f && !w.moved && now > w.since + 400) w.moved = true, Log("trainer: animal walk: " + name + " walks now");
    if (!w.moved && now > w.since + 4000) {
        Log("trainer: animal walk: " + name + " did not move with the walk order either");
        BeastWalkStop(), w.failed = true, w.since = 0;
        return;
    }
    const Vec3 d = AimDir(), me = A::GET_ENTITY_COORDS(ctx_.ped, false);
    const float l = std::max(0.01f, std::sqrt(d.x * d.x + d.y * d.y)), fx = d.x / l, fy = d.y / l;
    const float x = fx * fwd + fy * side, y = fy * fwd - fx * side, n = std::max(0.01f, std::sqrt(x * x + y * y)), dir = std::atan2(y, x);
    const float turn = std::fabs(std::remainder(dir - w.dir, 6.2831853f));
    if (w.order && now < w.order + (turn > 0.25f ? 200u : 1500u)) return;
    w.order = now, w.dir = dir;
    const bool run = mny::Key(VK_SHIFT) || (pad.buttons & mny::kPadA);
    const auto two = [](float a, float c) { std::uint32_t p, q; std::memcpy(&p, &a, 4), std::memcpy(&q, &c, 4); return static_cast<std::uint64_t>(q) << 32 | p; };
    const auto low = [](float a) { std::uint32_t p; std::memcpy(&p, &a, 4); return static_cast<std::uint64_t>(p); };
    RawNative("TASK_GO_STRAIGHT_TO_COORD", {ctx_.ped.lo, ctx_.ped.hi, two(me.x + x / n * 12.0f, me.y + y / n * 12.0f), low(me.z),
                                            low(run ? 3.0f : 1.0f) | (20000ull << 32), two(0.0f, 0.25f), low(40000.0f), 0, 0, 0, 0, 0});
}
int beastDmg_ = -1;
void BeastHurt(Beast& b, const Ref& at, int amount) {
    static const bool have = exists_("APPLY_DAMAGE_TO_PED"), pack = exists_("APPLY_PED_DAMAGE_PACK");
    const int hp = static_cast<int>(A::GET_ENTITY_HEALTH(at)), want = std::max(0, hp - amount);
    if (have && beastDmg_ != 0) {
        A::APPLY_DAMAGE_TO_PED(at, amount, -1, b.who, true, 0x4C9EF866u);
        b.chkWho = at, b.chkAt = GetTickCount64() + 200, b.chkHp = hp, b.chkWant = want;
    } else A::SET_ENTITY_HEALTH(at, want, Ref{}, false, false);
    if (pack) A::APPLY_PED_DAMAGE_PACK(at, 0x69B19F4Fu, 0.0f, 1.0f);
}
void BeastCheck(Beast& b, std::uint64_t now) {
    if (!b.chkAt || now < b.chkAt) return;
    b.chkAt = 0;
    if (!Valid(b.chkWho) || !A::DOES_ENTITY_EXIST(b.chkWho)) return;
    const int hp = static_cast<int>(A::GET_ENTITY_HEALTH(b.chkWho));
    const bool dead = A::IS_ENTITY_DEAD(b.chkWho), took = dead || hp < b.chkHp;
    if (beastDmg_ != 1) { beastDmg_ = took ? 1 : 0; Log(took ? "trainer: animal attack: the game's damage call works" : "trainer: animal attack: the game's damage call took nothing, health is set instead"); }
    if (!took) A::SET_ENTITY_HEALTH(b.chkWho, b.chkWant, Ref{}, false, false);
    if ((dead || (!took && b.chkWant <= 0)) && exists_("_ADD_BLOOD_POOLS_FOR_PED")) A::_ADD_BLOOD_POOLS_FOR_PED(b.chkWho);
}
struct BeastGrip { const char* who; const char* dict; const char* clip; int ms; float ahead, up; bool sure; };
static const BeastGrip* BeastGripFor(const std::string& n, bool swim) {
#define BG "gameplay@creatures@land@"
    static const BeastGrip kSwim[] = {
        {"crr_alligator", BG "reptile@alligator@swimming@surface@melee@grapple@deep@kill", "kill_front_animal", 2900, 1.7f, 0.1f, true},
        {"crr_crocodile", BG "reptile@alligator@swimming@surface@melee@grapple@deep@kill", "kill_front_animal", 2900, 1.7f, 0.1f, true},
        {"crr_caiman", BG "reptile@alligator@swimming@surface@melee@grapple@deep@kill", "kill_front_animal", 2900, 1.2f, 0.1f, true},
    };
    static const BeastGrip k[] = {
        {"crr_alligator", BG "reptile@alligator@melee@grapple@kill", "kill_front_animal", 6700, 1.7f, 0.25f, true},
        {"crr_crocodile", BG "reptile@alligator@melee@grapple@kill", "kill_front_animal", 6700, 1.7f, 0.25f, true},
        {"crr_caiman", BG "reptile@alligator@melee@grapple@kill", "kill_front_animal", 6700, 1.2f, 0.2f, true},
        {"crf_shark", "gameplay@creatures@water@cartilaginous@shark@melee@kill", "kill_front_animal", 5000, 1.8f, 0.0f, true},
        {"crm_bear", BG "mammal@bear@melee@kill", "kill_front_animal", 3700, 1.0f, 0.5f, false},
        {"crm_tiger", BG "mammal@tiger@melee@kill", "kill_front_animal", 5000, 1.0f, 0.4f, false},
        {"crm_panther", BG "mammal@tiger@melee@kill", "kill_front_animal", 5000, 0.9f, 0.4f, false},
        {"crm_dog_pinscherdoberman", BG "mammal@dog@x-large@melee@grapple@takedown@fail", "takedown_front_animal", 3700, 0.7f, 0.4f, false},
        {"crm_dog_malinoisbelgian", BG "mammal@dog@x-large@melee@grapple@takedown@fail", "takedown_front_animal", 3700, 0.7f, 0.4f, false},
    };
#undef BG
    if (swim) for (const auto& g : kSwim) if (n.rfind(g.who, 0) == 0) return &g;
    for (const auto& g : k) if (n.rfind(g.who, 0) == 0) return &g;
    return nullptr;
}
static std::string BeastPair(const BeastGrip& g, bool back, bool human) {
    std::string c = g.clip;
    if (const std::size_t p = c.find("front"); back && p != std::string::npos) c.replace(p, 5, "back");
    if (const std::size_t p = c.find("_animal"); human && p != std::string::npos) c.replace(p, 7, "_human");
    return c;
}
void BeastLetGo(Beast& b) {
    if (!b.held) return;
    b.held = false;
    if (Valid(b.at) && A::DOES_ENTITY_EXIST(b.at)) {
        A::DETACH_ENTITY(b.at, true, true);
        if (!A::IS_ENTITY_DEAD(b.at)) mny::Ragdoll(mny::Ptr(b.at), 1500, 3000);
    }
}
bool BeastGrabStart(Beast& b, const std::string& name, int left, int most, std::uint64_t now, bool asked = false) {
    if (b.grip || Same(b.at, ctx_.ped) || !A::IS_PED_HUMAN(b.at) || A::IS_PED_A_PLAYER(b.at) || A::IS_PED_IN_ANY_VEHICLE(b.at, false, false, false)) return false;
    if (A::IS_ENTITY_A_MISSION_ENTITY(b.at) && !TkIsMade(b.at)) return false;
    const BeastGrip* g = BeastGripFor(name, A::IS_ENTITY_IN_WATER(b.who));
    if (!g || (!asked && !g->sure && left > most * 6 / 10)) return false;
    b.grip = g, b.gripFrom = now, b.gripEnd = now + static_cast<std::uint64_t>(g->ms), b.gripBite = now + 700, b.gripLimp = 0, b.gripClip = false, b.gripHead = -1;
    b.stop = 0, b.look = 0, b.hit = 0, b.rest = b.gripEnd + 300;
    const Vec3 fa = A::GET_ENTITY_FORWARD_VECTOR(b.who), fb = A::GET_ENTITY_FORWARD_VECTOR(b.at), pa = A::GET_ENTITY_COORDS(b.who, false), pb = A::GET_ENTITY_COORDS(b.at, false);
    b.back = fa.x * fb.x + fa.y * fb.y > 0.25f, b.held = false, b.gripLook = 0;
    float ga[4] = {}, gb[4] = {}, n[4] = {};
    const bool a = A::GET_GROUND_Z_AND_NORMAL_FOR_3D_COORD(V(pa.x, pa.y, pa.z + 0.5f), reinterpret_cast<std::uint64_t>(ga), reinterpret_cast<std::uint64_t>(n)),
               c = A::GET_GROUND_Z_AND_NORMAL_FOR_3D_COORD(V(pb.x, pb.y, pb.z + 0.5f), reinterpret_cast<std::uint64_t>(gb), reinterpret_cast<std::uint64_t>(n));
    b.side = A::IS_ENTITY_IN_WATER(b.who) ? 0.0f : a && c && !A::IS_PED_RAGDOLL(b.at) ? std::clamp((pb.z - gb[0]) - (pa.z - ga[0]), -0.5f, 1.2f) : 0.3f;
    if (beastLines_ < 80) ++beastLines_, Log("trainer: animal attack: " + name + " has a person in its mouth");
    return true;
}
bool BeastGrabTick(Beast& b, std::uint64_t now) {
    if (!b.grip) return false;
    const bool there = Valid(b.at) && A::DOES_ENTITY_EXIST(b.at), able = BeastAble(b.who);
    if (!there || !able || now >= b.gripEnd) {
        b.grip = nullptr, b.rest = now + 400;
        BeastLetGo(b);
        if (there) {
            A::SET_ENTITY_VELOCITY(b.at, V(0, 0, 0));
            if (able && !A::IS_ENTITY_DEAD(b.at)) BeastHurt(b, b.at, std::max(1, static_cast<int>(A::GET_ENTITY_MAX_HEALTH(b.at, false))) * 2);
            else if (A::IS_ENTITY_DEAD(b.at) && exists_("_ADD_BLOOD_POOLS_FOR_PED")) A::_ADD_BLOOD_POOLS_FOR_PED(b.at);
        }
        if (able) A::CLEAR_PED_TASKS(b.who, false, false);
        return false;
    }
    if (!b.gripClip) {
        const unsigned dict = vicat::Joaat(b.grip->dict);
        if (mny::ClipDictReady(dict)) {
            b.gripClip = true;
            const std::string mine = BeastPair(*b.grip, b.back, false), theirs = BeastPair(*b.grip, b.back, true);
            if (!A::IS_ENTITY_DEAD(b.at)) {
                A::CLEAR_PED_TASKS(b.at, false, false);
                A::ATTACH_ENTITY_TO_ENTITY(b.at, b.who, 0, V(0, b.grip->ahead, b.side), V(0, 0, b.back ? 0.0f : 3.1415927f), false, false, false, false, 2);
                BeastClip(b.at, dict, vicat::Joaat(theirs.c_str()), beastWay_);
                b.held = true, b.gripLook = now + 350;
            }
            BeastClip(b.who, dict, vicat::Joaat(mine.c_str()), beastWay_);
            const bool longer = std::strstr(b.grip->dict, "@deep@") || std::strstr(b.grip->dict, "takedown");
            b.gripEnd = now + static_cast<std::uint64_t>(b.grip->ms) + (b.back ? longer ? 450u : 150u : 0u), b.rest = b.gripEnd + 300;
        } else if (now > b.gripFrom + 1500) b.gripClip = true, b.gripEnd = std::min<std::uint64_t>(b.gripEnd, now + 2000), Log(std::string("trainer: animal attack: grab clip did not load: ") + b.grip->dict);
    }
    const bool dead = A::IS_ENTITY_DEAD(b.at);
    if (b.held && dead) BeastLetGo(b);
    if (b.held && b.gripLook && now >= b.gripLook) {
        b.gripLook = 0;
        const auto d = static_cast<std::int32_t>(vicat::Joaat(b.grip->dict)), c = static_cast<std::int32_t>(vicat::Joaat(BeastPair(*b.grip, b.back, true).c_str()));
        const bool on = (RawNative("IS_ENTITY_ATTACHED_TO_ENTITY", {b.at.lo, b.at.hi, b.who.lo, b.who.hi})[0] & 0xFF) != 0;
        const bool plays = A::IS_ENTITY_PLAYING_ANIM(b.at, d, c, 1) || A::GET_ENTITY_ANIM_CURRENT_TIME(b.at, d, c) > 0.001f;
        const Vec3 me2 = A::GET_ENTITY_COORDS(b.who, false), p2 = A::GET_ENTITY_COORDS(b.at, false);
        char t[200];
        std::snprintf(t, sizeof(t), "trainer: animal attack: the person: %s pair, %.1f m ahead, %.2f m up, held %d, clip %s", b.back ? "back" : "front", std::sqrt((p2.x - me2.x) * (p2.x - me2.x) + (p2.y - me2.y) * (p2.y - me2.y)), p2.z - me2.z, on ? 1 : 0, plays ? "running" : "NOT running, limp instead");
        if (beastLines_ < 120) ++beastLines_, Log(t);
        if (!on || !plays) BeastLetGo(b);
    }
    if (b.held) {
        if (now >= b.gripBite) {
            b.gripBite = now + 900;
            const int hp = static_cast<int>(A::GET_ENTITY_HEALTH(b.at)), most = std::max(1, static_cast<int>(A::GET_ENTITY_MAX_HEALTH(b.at, false)));
            A::SET_ENTITY_HEALTH(b.at, std::max(std::min(hp, most / 10 + 1), hp - most * 12 / 100), Ref{}, false, false);
            if (exists_("APPLY_PED_DAMAGE_PACK")) A::APPLY_PED_DAMAGE_PACK(b.at, 0x69B19F4Fu, 0.0f, 1.0f);
        }
        return true;
    }
    if (!dead && now >= b.gripLimp) b.gripLimp = now + 1500, mny::Ragdoll(mny::Ptr(b.at), 2500, 4000);
    const Vec3 me = A::GET_ENTITY_COORDS(b.who, false), p = A::GET_ENTITY_COORDS(b.at, false);
    const float h = A::GET_ENTITY_HEADING(b.who), fx = -std::sin(h), fy = std::cos(h);
    Vec3 mouth = V(me.x + fx * b.grip->ahead, me.y + fy * b.grip->ahead, me.z + b.grip->up - 0.3f);
    if (b.gripHead) {
        const Vec3 q = A::GET_PED_BONE_COORDS(b.who, 31086, V(0, 0, 0));
        const float ahead = (q.x - me.x) * fx + (q.y - me.y) * fy, far2 = Dist2(q, me);
        const bool ok = far2 > 0.09f && far2 < 16.0f && (b.gripHead == 1 || ahead > 0.25f);
        if (b.gripHead < 0) { b.gripHead = ok ? 1 : 0; char t[120]; std::snprintf(t, sizeof(t), "trainer: animal attack: head %.2f m ahead, %.2f m up: %s", ahead, q.z - me.z, ok ? "used" : "not used"); if (beastLines_ < 80) ++beastLines_, Log(t); }
        if (ok) mouth = V(q.x + fx * 0.25f, q.y + fy * 0.25f, q.z - 0.05f);
    }
    Vec3 v = V((mouth.x - p.x) * 11.0f, (mouth.y - p.y) * 11.0f, (mouth.z - p.z) * 11.0f);
    const float l = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
    if (l > 14.0f) v = Mul(v, 14.0f / l);
    A::SET_ENTITY_VELOCITY(b.at, v);
    if (!dead && now >= b.gripBite) b.gripBite = now + 900, BeastHurt(b, b.at, std::max(1, static_cast<int>(A::GET_ENTITY_MAX_HEALTH(b.at, false)) * 12 / 100));
    return true;
}
void BeastHit(Beast& b, const std::string& name) {
    b.hit = 0;
    if (!Valid(b.at) || !A::DOES_ENTITY_EXIST(b.at) || A::IS_ENTITY_DEAD(b.at)) return;
    const BeastMove& m = BeastFor(name, A::IS_ENTITY_IN_WATER(b.who));
    const float far_ = std::sqrt(Dist2(A::GET_ENTITY_COORDS(b.who, false), A::GET_ENTITY_COORDS(b.at, false)));
    const bool me = Same(b.at, ctx_.ped);
    const bool near_ = far_ <= m.reach + 0.6f;
    const int most = std::max(1, static_cast<int>(A::GET_ENTITY_MAX_HEALTH(b.at, false))), hp = static_cast<int>(A::GET_ENTITY_HEALTH(b.at));
    const Feature* god = Find("player.god");
    const bool safe = me && god && god->on;
    const int left = std::max(0, hp - std::max(1, most * m.pct / (me ? 300 : 100)));
    if (near_ && !safe) {
        const bool grab = !me && b.want < 0 && BeastGrabStart(b, name, left, most, GetTickCount64());
        BeastHurt(b, b.at, grab ? std::max(1, std::min(hp - 1, most * 12 / 100)) : std::max(1, hp - left));
        if (left > 0 && !me && !grab) {
            if (m.knock && A::IS_PED_HUMAN(b.at) && !A::IS_PED_RAGDOLL(b.at) && !A::IS_PED_IN_ANY_VEHICLE(b.at, false, false, false)) mny::Ragdoll(mny::Ptr(b.at), 900, 1800);
            else if (!A::IS_ENTITY_A_MISSION_ENTITY(b.at) && !IsGuard(b.at) && std::none_of(beasts_.begin(), beasts_.end(), [&](const Beast& q) { return Same(q.who, b.at); })) A::TASK_FLEE_PED(b.at, b.who, 5, 0);
        }
    }
    if (beastLines_ < 80) {
        ++beastLines_;
        char t[150];
        std::snprintf(t, sizeof(t), "trainer: animal attack: %s, %.1f m, health %d of %d -> %d", !near_ ? "missed" : safe ? "you cannot be hurt" : "hit", far_, hp, most, near_ && !safe ? left : hp);
        Log(t);
    }
}
void BeastSend(const Ref& who, const Ref& at) {
    if (Same(who, at) || beasts_.size() >= 16 || !BeastAble(who)) return;
    for (Beast& b : beasts_) if (Same(b.who, who)) { b.at = at, b.end = GetTickCount64() + 90000; return; }
    Beast b;
    b.who = who, b.at = at, b.end = GetTickCount64() + 90000;
    A::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(who, true);
    A::SET_PED_FLEE_ATTRIBUTES(who, 0, false);
    A::SET_PED_COMBAT_ATTRIBUTES(who, 8, false), A::SET_PED_COMBAT_ATTRIBUTES(who, 7, true), A::SET_PED_COMBAT_ATTRIBUTES(who, 43, true);
    beasts_.push_back(b);
}
void BeastCalm() {
    for (Beast& b : beasts_) BeastLetGo(b);
    for (const Beast& b : beasts_) if (Valid(b.who) && A::DOES_ENTITY_EXIST(b.who)) A::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(b.who, false);
    beasts_.clear();
}
void AttackOrder(const Ref& who, const Ref& at) {
    if (IsGuard(who) || A::IS_ENTITY_DEAD(who)) return;
    if (BeastName(who)) { BeastSend(who, at); return; }
    if (!A::IS_ENTITY_A_MISSION_ENTITY(who) || TkIsMade(who)) {
        A::SET_PED_FLEE_ATTRIBUTES(who, 0, false);
        A::SET_PED_COMBAT_ATTRIBUTES(who, 8, false), A::SET_PED_COMBAT_ATTRIBUTES(who, 7, true), A::SET_PED_COMBAT_ATTRIBUTES(who, 43, true);
    }
    A::TASK_COMBAT_PED(who, at, 0, 16, -1, 0);
}
std::uint64_t beastHeld_ = 0;
static const char* BeastWord(const char* clip) {
    if (!clip) return "STRIKE";
    static constexpr const char* k[][2] = {{"swipe_l_", "LEFT SWIPE"}, {"swipe_r_", "RIGHT SWIPE"}, {"bite", "BITE"}, {"swipe", "SWIPE"}, {"lunge", "LUNGE"}, {"bump", "RAM"}, {"eat", "PECK"}, {"jump", "JUMP"}};
    for (const auto& w : k) if (std::strstr(clip, w[0])) return w[1];
    return "STRIKE";
}
std::string BeastHint(const std::string& n) {
    const BeastMove& m = BeastFor(n, false);
    std::string s = std::string("ATTACK BUTTON: ") + BeastWord(m.clip[0]);
    if (m.clip[1]) s += std::string("    AIM + ATTACK: ") + BeastWord(m.clip[1]);
    if (BeastGripFor(n, false)) s += "    HOLD ATTACK: GRAB AND KILL";
    if (BirdFor(n)) s += "    SPACE: FLY";
    return s;
}
void BeastTick() {
    const std::uint64_t now = GetTickCount64();
    for (std::size_t i = 0; i < beasts_.size();) {
        Beast& b = beasts_[i];
        const std::string* n = Valid(b.who) && A::DOES_ENTITY_EXIST(b.who) && !A::IS_ENTITY_DEAD(b.who) ? BeastName(b.who) : nullptr;
        BeastCheck(b, now);
        if (n && BeastGrabTick(b, now)) { ++i; continue; }
        const bool there = n && Valid(b.at) && A::DOES_ENTITY_EXIST(b.at) && !A::IS_ENTITY_DEAD(b.at) && now < b.end;
        if (!there) {
            BeastLetGo(b);
            if (n) A::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(b.who, false), A::CLEAR_PED_TASKS(b.who, false, false);
            beasts_.erase(beasts_.begin() + static_cast<std::ptrdiff_t>(i));
            continue;
        }
        ++i;
        if (!b.menu && BeastOwn(*n)) {
            if (now < b.go) continue;
            const int hp = static_cast<int>(A::GET_ENTITY_HEALTH(b.at));
            const bool in = A::IS_PED_IN_COMBAT(b.who, b.at);
            if (b.go) {
                const bool close = Dist2(A::GET_ENTITY_COORDS(b.who, false), A::GET_ENTITY_COORDS(b.at, false)) < 25.0f;
                b.dry = hp < b.hp || !close ? 0 : b.dry + 1;
                if (beastLines_ < 80) ++beastLines_, Log("trainer: animal attack: " + *n + (in ? " fights the game's own way" : " is not fighting") + ", health " + std::to_string(b.hp) + " -> " + std::to_string(hp));
                const Feature* god = Find("player.god");
                if (b.dry >= 2 && !(in && Same(b.at, ctx_.ped) && god && god->on)) {
                    Log("trainer: animal attack: " + *n + ": the menu's attack from now on");
                    b.menu = true, b.go = 0, b.dry = 0;
                    if (BeastAble(b.who)) A::CLEAR_PED_TASKS(b.who, false, false);
                    continue;
                }
            }
            if (!in && BeastAble(b.who)) A::TASK_COMBAT_PED(b.who, b.at, 0, 16, -1, 0);
            b.hp = hp, b.go = now + 5000;
            continue;
        }
        BeastWatch(b, *n, now);
        if (b.hit && now >= b.hit) { BeastHit(b, *n); continue; }
        if (b.hit || now < b.rest || !BeastAble(b.who)) continue;
        const BeastMove& m = BeastFor(*n, false);
        const Vec3 from = A::GET_ENTITY_COORDS(b.who, false), to = A::GET_ENTITY_COORDS(b.at, false);
        if (Dist2(from, to) <= m.reach * m.reach) {
            A::SET_PED_DESIRED_HEADING(b.who, std::atan2(-(to.x - from.x), to.y - from.y));
            if (BeastStrike(b, *n, now)) b.go = 0;
        } else if (now >= b.go) b.go = now + 3000, A::TASK_GO_TO_ENTITY(b.who, b.at, -1, std::max(0.5f, m.reach * 0.6f), 2.0f);
    }
    const Feature* f = Find("player.beast");
    const std::string* n = f && f->on && Valid(ctx_.ped) && !ctx_.inVehicle && !A::IS_ENTITY_DEAD(ctx_.ped) ? BeastName(ctx_.ped) : nullptr;
    if (!n) { BeastLetGo(beastMe_); beastMe_ = Beast{}, beastDown_ = true; return; }
    if (!Same(beastMe_.who, ctx_.ped)) {
        BeastLetGo(beastMe_);
        beastMe_ = Beast{}, beastMe_.who = ctx_.ped, beastMe_.menu = true, beastMe_.want = 0;
        flash_ = BeastHint(*n), flashUntil_ = now + 9000;
        Log("trainer: animal: " + *n + ": " + flash_);
    }
    BeastCheck(beastMe_, now);
    if (BeastGrabTick(beastMe_, now)) { beastDown_ = true; for (const char* c : {"INPUT_ATTACK", "INPUT_ATTACK2", "INPUT_MELEE_ATTACK"}) A::DISABLE_CONTROL_ACTION(0, HashName32(c), false); return; }
    BeastWatch(beastMe_, *n, now);
    if (beastMe_.hit && now >= beastMe_.hit) BeastHit(beastMe_, *n);
    if (gcUp_ || searching_ || GcMenuUp(now)) { beastDown_ = true; beastMe_.wait = 0; BeastWalkStop(); return; }
    if (!ncOn_) BeastMoveTick(*n, now); else beastWalk_.help = false;
    static const std::uint32_t kHit[] = {HashName32("INPUT_ATTACK"), HashName32("INPUT_ATTACK2"), HashName32("INPUT_MELEE_ATTACK"), HashName32("INPUT_MELEE_ATTACK_LIGHT"), HashName32("INPUT_MELEE_ATTACK_HEAVY"), HashName32("INPUT_MELEE_ATTACK_ALTERNATE")};
    for (const std::uint32_t h : kHit) A::DISABLE_CONTROL_ACTION(0, h, false);
    const mny::Pad pad = mny::ReadPad();
    const bool down = mny::GameFocused() && mny::FireHeld(pad), press = down && !beastDown_, aim = mny::AimHeld(pad);
    beastDown_ = down;
    const BeastGrip* const grip = ncOn_ ? nullptr : BeastGripFor(*n, A::IS_ENTITY_IN_WATER(ctx_.ped));
    int ask = -1;
    if (press) beastHeld_ = now;
    if (beastHeld_) {
        if (!grip || aim) ask = aim ? 1 : 0, beastHeld_ = 0;
        else if (!down) ask = 0, beastHeld_ = 0;
        else if (now >= beastHeld_ + 280) ask = 2, beastHeld_ = 0;
    }
    if ((ask < 0 && !beastMe_.wait) || now < beastMe_.rest || !BeastAble(ctx_.ped)) return;
    if (!beastMe_.wait) {
        const BeastMove& m = BeastFor(*n, A::IS_ENTITY_IN_WATER(ctx_.ped));
        const Vec3 me = A::GET_ENTITY_COORDS(ctx_.ped, false), dir = AimDir();
        const float l = std::max(0.01f, std::sqrt(dir.x * dir.x + dir.y * dir.y)), reach = m.reach + 2.5f;
        float best = 1e9f, away = 1e9f;
        beastMe_.at = Ref{}, beastMe_.want = ask == 1 ? 1 : 0;
        for (const Ref& e : Nearby(ctx_, SHVI_ENTITY_PED, reach, true)) {
            if (A::IS_ENTITY_DEAD(e) || IsGuard(e)) continue;
            const Vec3 p = A::GET_ENTITY_COORDS(e, false);
            const float x = p.x - me.x, y = p.y - me.y, d = std::max(0.05f, std::sqrt(x * x + y * y)), front = (x * dir.x + y * dir.y) / (d * l);
            if ((front < 0.3f && d > 1.0f) || d - front >= best) continue;
            best = d - front, away = d, beastMe_.at = e;
        }
        if (ncOn_) {
            if (Valid(beastMe_.at)) beastMe_.hit = now + 150;
            beastMe_.rest = now + 700;
            return;
        }
        if (Valid(beastMe_.at)) {
            const Vec3 p = A::GET_ENTITY_COORDS(beastMe_.at, false);
            A::SET_PED_DESIRED_HEADING(ctx_.ped, std::atan2(-(p.x - me.x), p.y - me.y));
            if (ask == 2 && away <= m.reach + 1.0f && BeastGrabStart(beastMe_, *n, 0, 1, now, true)) return;
        }
        if (ask == 2 && beastLines_ < 120) ++beastLines_, Log("trainer: animal attack: grab asked, " + std::string(Valid(beastMe_.at) ? "this one cannot be grabbed" : "nobody close enough"));
    }
    BeastStrike(beastMe_, *n, now);
}
struct BirdAir { const char* who; const char* sp; const char* flap; int flapMs; const char* glide; int glideMs, upMs; };
static const BirdAir* BirdFor(const std::string& n) {
#define EAG "eagle", "flap@medium", 3600, "glide@medium", 5000, 2300
#define GUL "seagull", "flap@medium", 4067, "glide@medium", 3333, 1867
#define HER "heron", "flap@medium", 5333, "glide", 5333, 2633
#define PAR "parrot", "flap", 3600, "glide", 3333, 2067
#define DUC "duck", "flap@medium", 3667, "glide@medium", 3667, 2033
#define SAN "sandpiper", "flap@medium", 3000, "glide", 3667, 3633
#define SPA "sparrow", "flap@medium", 2667, nullptr, 0, 4000
#define CRA "crane", "flap@medium", 5433, "glide", 5333, 2733
    static const BirdAir k[] = {
        {"crb_eagle", EAG}, {"crb_hawk", EAG}, {"crb_falcon", EAG}, {"crb_osprey", EAG}, {"crb_owl", EAG}, {"crb_vulture", EAG}, {"crb_caracara", EAG},
        {"crb_gull", GUL}, {"crb_gannet", GUL}, {"crb_tern", GUL}, {"crb_cormorant", GUL},
        {"crb_heron", HER}, {"crb_egret", HER}, {"crb_ibis", HER}, {"crb_spoonbill", HER}, {"crb_anhinga", HER},
        {"crb_crane", CRA}, {"crb_stork", CRA},
        {"crb_parrot", PAR}, {"crb_parakeet", PAR}, {"crb_cockatoo", PAR},
        {"crb_duck", DUC}, {"crb_loon", DUC},
        {"crb_sandpiper", SAN}, {"crb_sanderling", SAN}, {"crb_killdeer", SAN},
        {"crb_crow", "crow", "flap", 3533, "glide", 3333, 2933}, {"crb_goose", "goose", "flap", 3800, "glide", 3667, 2500}, {"crb_swan", "swan", "flap", 3633, "glide", 3667, 2533},
        {"crb_pelican", "pelican", "flap", 4000, "glide", 3333, 2967}, {"crb_pigeon", "pigeon", "flap@medium", 2533, "glide@medium", 3667, 1533},
        {"crb_flamingo", "flamingo", "flap@medium", 3267, "glide@medium", 5000, 3067}, {"crb_frigatebird", "frigate", "flap@medium", 4000, "glide", 3333, 2500},
        {"crb_gallinule", "gallinule", "flap@medium", 3867, "glide", 3867, 2100}, {"crb_turkey", "turkey", "flap@medium", 2533, "glide", 3333, 1767},
        {"crb_woodpecker", "woodpecker", "flap", 6600, "glide", 3333, 2167},
        {"crb_sparrow", SPA}, {"crb_cardinal", SPA}, {"crb_chickadee", SPA}, {"crb_finch", SPA}, {"crb_jay", SPA}, {"crb_mockingbird", SPA}, {"crb_oriole", SPA}, {"crb_robin", SPA},
    };
#undef EAG
#undef GUL
#undef HER
#undef PAR
#undef DUC
#undef SAN
#undef SPA
#undef CRA
    for (const auto& b : k) if (n.rfind(b.who, 0) == 0) return &b;
    return nullptr;
}
const BirdAir* birdIs_ = nullptr;
bool birdFly_ = false, birdUp_ = true, birdSaid_ = false;
int birdWay_ = 0;
std::uint64_t birdClip_ = 0, birdSwap_ = 0, birdOff_ = 0, birdFrom_ = 0, birdLow_ = 0;
bool BirdClip(const char* set, const char* clip) {
    const std::string dict = std::string("gameplay@creatures@air@bird@") + birdIs_->sp + "@air@" + set;
    if (!mny::ClipDictReady(vicat::Joaat(dict.c_str()))) return false;
    BeastClip(ctx_.ped, vicat::Joaat(dict.c_str()), vicat::Joaat(clip), beastWay_);
    return true;
}
void BirdLand(std::uint64_t now) {
    birdFly_ = false, birdOff_ = now + 500, birdLow_ = 0;
    if (BeastAble(ctx_.ped)) A::CLEAR_PED_TASKS(ctx_.ped, false, false);
    Log("trainer: bird: landed");
}
void BirdTick() {
    const std::uint64_t now = GetTickCount64();
    const std::string* n = Valid(ctx_.ped) && !ctx_.inVehicle && !A::IS_ENTITY_DEAD(ctx_.ped) ? BeastName(ctx_.ped) : nullptr;
    birdIs_ = n ? BirdFor(*n) : nullptr;
    if (!birdIs_) { birdFly_ = false, birdUp_ = true; return; }
    const mny::Pad pad = mny::ReadPad();
    const bool up = !searching_ && !gcUp_ && (mny::Key(VK_SPACE) || (!gcOwnMenu_ && (pad.buttons & mny::kPadA))), press = up && !birdUp_;
    birdUp_ = up;
    static const std::uint32_t jump = HashName32("INPUT_JUMP");
    A::DISABLE_CONTROL_ACTION(0, jump, false);
    if (!ncOn_ && !birdFly_) {
        mny::ClipDictReady(vicat::Joaat((std::string("gameplay@creatures@air@bird@") + birdIs_->sp + "@air@" + birdIs_->flap).c_str()));
        if (press && now >= birdOff_ && !beastMe_.grip && BeastAble(ctx_.ped)) {
            birdFly_ = true, birdFrom_ = now, birdWay_ = 0, birdClip_ = 0, birdLow_ = 0, birdSaid_ = false;
            BeastWalkStop();
            BirdClip("takeoff", "fwd_0");
            Log("trainer: bird: " + *n + " takes off (" + birdIs_->sp + ")");
        }
        return;
    }
    if (!ncOn_ || ncCarStage_ != 4) return;
    const float v = std::sqrt(ncVel_.x * ncVel_.x + ncVel_.y * ncVel_.y);
    int want = birdIs_->glide && v > 6.0f && ncVel_.z < 1.0f ? 2 : 1;
    if (birdWay_ && want != birdWay_ && now < birdSwap_) want = birdWay_;
    if (want == birdWay_ && now < birdClip_) return;
    if (!BirdClip(want == 2 ? birdIs_->glide : birdIs_->flap, "move")) return;
    if (want != birdWay_) birdSwap_ = now + 900;
    birdWay_ = want, birdClip_ = now + static_cast<std::uint64_t>(want == 2 ? birdIs_->glideMs : birdIs_->flapMs) - 130;
    if (!birdSaid_) birdSaid_ = true, Log(std::string("trainer: bird: wings: ") + (want == 2 ? birdIs_->glide : birdIs_->flap));
}
void BirdFloor(const Vec3& is, std::uint64_t now) {
    float g[4] = {}, n[4] = {}, w[4] = {};
    const bool sink = ncVel_.z < -0.3f;
    if (!A::GET_GROUND_Z_AND_NORMAL_FOR_3D_COORD(V(is.x, is.y, is.z + 1.5f), reinterpret_cast<std::uint64_t>(g), reinterpret_cast<std::uint64_t>(n))) {
        if (A::GET_GROUND_Z_AND_NORMAL_FOR_3D_COORD(V(is.x, is.y, is.z + 25.0f), reinterpret_cast<std::uint64_t>(g), reinterpret_cast<std::uint64_t>(n)) && g[0] > is.z) ncVel_.z = 12.0f;
        birdLow_ = 0;
        return;
    }
    if (exists_("GET_WATER_HEIGHT_NO_WAVES") && A::GET_WATER_HEIGHT_NO_WAVES(V(is.x, is.y, is.z + 1.5f), reinterpret_cast<std::uint64_t>(w)) && w[0] > g[0]) g[0] = w[0];
    const float high = is.z - g[0];
    if (sink && high < 0.6f) ncVel_.z = 0.0f; else if (sink && high < 6.0f) ncVel_.z = std::max(ncVel_.z, -1.0f - high * 2.5f);
    if (high < 0.15f) ncVel_.z = std::max(ncVel_.z, 2.0f);
    if (sink && high < 0.9f && now > birdFrom_ + 1500) { if (!birdLow_) birdLow_ = now; else if (now > birdLow_ + 250) BirdLand(now); } else birdLow_ = 0;
}
