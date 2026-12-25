static constexpr const char* kEncLoaded = "_0xFCB8DFE9665755DB";
struct EncLook { ModelKey model; unsigned outfit; };
std::vector<EncLook> encLooks_;
static constexpr std::size_t kExtraLook = 0x100000;
std::vector<EncLook> extraLooks_;
static constexpr std::uint64_t kEncTag = 0x454E430000000000ull;
static bool IsEnc(ModelKey k) { return (static_cast<std::uint64_t>(k) & 0xFFFFFFFF00000000ull) == kEncTag; }
const EncLook* EncOf(ModelKey k) const {
    const std::size_t i = static_cast<std::uint32_t>(k);
    if (IsEnc(k) && i >= kExtraLook) return i - kExtraLook < extraLooks_.size() ? &extraLooks_[i - kExtraLook] : nullptr;
    return IsEnc(k) && i < encLooks_.size() ? &encLooks_[i] : nullptr;
}
ModelKey PedBase(ModelKey k) const { const EncLook* e = EncOf(k); return e ? e->model : IsEnc(k) ? ModelKey{0} : k; }
static const char* EncWords(const std::string& code) {
    static const std::map<std::string, const char*> w = {
        {"polcc", "Furry: Chase, Apex, Spirit"}, {"abufo", "UFO woman"}, {"bdcr", "Beefslap, Sweatjuicy"}, {"bprfd", "Jackson Strap"}, {"bshu", "Criminal"},
        {"bkglf", "Old man"}, {"brjmp", "Jumper"}, {"cnvst", "Store clerk, gator"}, {"couch", "Couch woman"}, {"crsea", "Jimmy, drug owner"}, {"csagg", "Store robber, clerk"},
        {"csout", "Store clerk"}, {"duist", "Drag queen, drunk, rich girl"}, {"duit", "Caleb, boss, husband"}, {"elklt", "Pilot, guard, gang"}, {"emmob", "Scooter lady"},
        {"flrob", "Robber"}, {"fmhe", "Husband"}, {"fwypr", "Protester"}, {"gasfu", "Gas station, truck driver"}, {"ha", "Hunter"}, {"murder", "Hunter, murder"},
        {"haufw", "Ghost"}, {"lgtow", "Lifeguard, Manny"}, {"mstvl", "Valet"}, {"nkdjn", "Gene"}, {"panch", "Workout man, panther"}, {"pracq", "Raph, Shayna"},
        {"rncow", "Farmer, cow"}, {"sdliv", "Sahara, Leo, pirate"}, {"senvg", "Senior"}, {"sepco", "Alan, Janet"}, {"sexrb", "Robot"}, {"smgrb", "Robbers"},
        {"stahk", "Bear"}, {"stawc", "Mother, streamer"}, {"stick", "Kolt"}, {"stinf", "Photo"}, {"stveh", "Tiger, swamp"}, {"trapf", "Fire"}, {"tubed", "Tied up"},
        {"vnldr", "Criminals"}, {"vrge", "Harper"}, {"yards", "Keys owner"}, {"atmcr", "ATM"}, {"atmfb", "ATM"}, {"atmfc", "ATM"}, {"atmff", "ATM"}, {"atmfn", "ATM"}, {"atmrb", "ATM"}, {"atss", "ATM"}};
    const auto it = w.find(code);
    return it == w.end() ? nullptr : it->second;
}
static int EncOutfits(ModelKey model, unsigned* out, int max) {
#ifdef _WIN32
    __try {
        if (!mny::Base()) return 0;
        const auto* t = mny::Fn<const unsigned*(*)(std::uint64_t)>(0xFB4C70)(static_cast<std::uint64_t>(model));
        if (!t || !t[1] || t[1] > 256) return 0;
        const auto* e = *reinterpret_cast<const unsigned char* const*>(t + 2);
        int n = 0;
        for (unsigned i = 0; e && i < t[1] && n < max; ++i) if (const unsigned h = *reinterpret_cast<const unsigned*>(e + 32ull * i)) out[n++] = h;
        return n;
    } __except (1) { return 0; }
#else
    (void)model; (void)out; (void)max; return 0;
#endif
}
bool encBuilt_ = false;
void EncAddRows() {
    Feature* m = Find("spawn.pedmodel");
    if (!m || pedModels_.empty() || std::any_of(pedModels_.begin(), pedModels_.end(), [](ModelKey k) { return IsEnc(k); })) return;
#ifdef _WIN32
    if (!encBuilt_) {
        int models = 0;
        for (const char* n : kPedModelNames) {
            if (std::strncmp(n, "ie_", 3) != 0) continue;
            const ModelKey k = PedKey(n);
            unsigned ids[64];
            const int c = k ? EncOutfits(k, ids, 64) : 0;
            if (c <= 0) continue;
            ++models;
            const std::string s = n + 3;
            const std::string code = s.substr(0, s.find('_'));
            const char* words = EncWords(code);
            const char* sex = s.find("_f_") != std::string::npos ? "woman" : "man";
            for (int i = 0; i < c; ++i) {
                char b[160];
                const char* who = code != "polcc" ? nullptr : ids[i] == 0xA4B6B621u ? "Chase, furry with Apex and Spirit" : ids[i] == 0xCD3AE3E5u ? "Apex, furry with Chase and Spirit" : ids[i] == 0x7CF5B63Fu ? "Spirit, furry with Chase and Apex" : "Furry with Chase, Apex and Spirit";
                std::snprintf(b, sizeof(b), "[Encounter] %s, %s %d of %d (%s)", who ? who : words ? words : code.c_str(), sex, i + 1, c, n);
                encLabels_.emplace_back(b);
                encLooks_.push_back({k, ids[i]});
            }
            if (code == "polcc")
                for (int i = 0; i < c; ++i) { char b[96]; std::snprintf(b, sizeof(b), "trainer: encounter: furry %d of %d = outfit %08X", i + 1, c, ids[i]); Log(b); }
        }
        if (encLooks_.empty()) return;
        encBuilt_ = true;
        Log("trainer: encounter: " + std::to_string(encLooks_.size()) + " people of " + std::to_string(models) + " encounter models listed");
    }
#endif
    for (std::size_t i = 0; i < encLooks_.size(); ++i) pedModels_.push_back(static_cast<ModelKey>(kEncTag | i)), m->options.push_back(encLabels_[i]);
    ++listVersion;
}
std::vector<std::string> encLabels_;
struct EncJob {
    int step = 0;
    ModelKey key = 0;
    std::uint64_t task = 0, pin = 0, until = 0;
    Ref fit{};
};
EncJob enc_;
#include "trainer_encvoices.inc"
struct EncVoiceJob { Ref ped; unsigned voice; std::uint64_t at; int n; };
std::vector<EncVoiceJob> encVoice_;
unsigned EncVoiceOf(const EncLook& e) const {
    if (static_cast<std::uint64_t>(e.model) == 0xC10B46C5B409C8E8ull && e.outfit == 0x7CF5B63Fu) return 0xA3FD8D3Du;
    int models = 0;
    for (const EncLook& l : encLooks_) models += l.outfit == e.outfit;
    if (models > 1) return 0;
    const auto* end = kEncVoices + std::size(kEncVoices);
    const auto* v = std::lower_bound(kEncVoices, end, e.outfit, [](const unsigned (&r)[2], unsigned o) { return r[0] < o; });
    return v != end && (*v)[0] == e.outfit ? (*v)[1] : 0;
}
void EncVoiceFor(Ref ped, ModelKey model) {
    const EncLook* e = enc_.step == 4 ? EncOf(enc_.key) : nullptr;
    if (!e || e->model != model) return;
    if (const unsigned v = EncVoiceOf(*e)) encVoice_.push_back({ped, v, GetTickCount64() + 200, 0});
    else Log("trainer: encounter voice: the game's files have no own voice for this look");
}
void EncVoiceTick() {
    const std::uint64_t now = GetTickCount64();
    for (std::size_t i = 0; i < encVoice_.size();) {
        EncVoiceJob& j = encVoice_[i];
        if (now < j.at) { ++i; continue; }
        if (!Valid(j.ped) || !exists_("_0x86D46EAE7127A875")) { encVoice_.erase(encVoice_.begin() + static_cast<std::ptrdiff_t>(i)); continue; }
        const bool ask = exists_("GET_AMBIENT_VOICE_NAME_HASH");
        const unsigned had = ask ? static_cast<unsigned>(RawNative("GET_AMBIENT_VOICE_NAME_HASH", {j.ped.lo, j.ped.hi})[0]) : 0;
        if (had != j.voice) RawNative("_0x86D46EAE7127A875", {j.ped.lo, j.ped.hi, j.voice});
        const unsigned has = ask ? static_cast<unsigned>(RawNative("GET_AMBIENT_VOICE_NAME_HASH", {j.ped.lo, j.ped.hi})[0]) : 0;
        char b[140];
        std::snprintf(b, sizeof(b), "trainer: encounter voice: wanted %08X, had %08X, now %08X", j.voice, had, has);
        Log(b);
        if (++j.n >= 2) { encVoice_.erase(encVoice_.begin() + static_cast<std::ptrdiff_t>(i)); continue; }
        j.at = now + 1500, ++i;
    }
}
void EncUnpin() { if (enc_.pin) unpinScript_(enc_.pin), enc_.pin = 0; }
void EncRelease() {
    if (enc_.fit.lo && shvi::native_exists("_0x73D9CF64D8561193")) RawNative("_0x73D9CF64D8561193", {enc_.fit.lo, enc_.fit.hi});
    enc_.fit = Ref{};
}
void EncStart(ModelKey key) {
    if (enc_.step == 4 && enc_.key == key && enc_.fit.lo) { enc_.step = 3, enc_.until = GetTickCount64() + 30000; return; }
    EncUnpin(), EncRelease();
    enc_ = EncJob{};
    enc_.step = 1, enc_.key = key, enc_.until = GetTickCount64() + 30000;
}
void EncPlain(const char* why) {
    Log(std::string("trainer: encounter: ") + why + ", spawning any look of that model");
    const ModelKey m = PedBase(enc_.key);
    EncUnpin(), EncRelease();
    enc_.step = 0;
    flash_ = "THAT LOOK DID NOT LOAD, SPAWNED ANOTHER ONE", flashUntil_ = GetTickCount64() + 3000;
    SpawnPed(ctx_, m);
}
void EncTick() {
    if (!enc_.step || !Valid(ctx_.ped)) return;
    const EncLook* e = EncOf(enc_.key);
    if (!e) { enc_.step = 0; return; }
    const std::uint64_t now = GetTickCount64();
    if (enc_.step == 4) { if (now >= enc_.until) EncRelease(), enc_.step = 0; return; }
    if (now >= enc_.until) { EncPlain(enc_.step == 3 ? "the game would not make the ped" : "the outfit did not load in 30 s"); return; }
    if (enc_.step == 1) {
        std::uint64_t a[3] = {static_cast<std::uint64_t>(e->model), e->outfit, 0}, task = 0;
        if (callScript_(kNativeModule, 0x1395Cu, a, 3, &task, 1) != SHVI_OK || !task || FailedAtOnce(task)) return;
        enc_.task = task;
        std::uint64_t pin = 0;
        if (pinScript_(task, &pin) == SHVI_OK) enc_.pin = pin;
        enc_.step = 2;
        return;
    }
    if (enc_.step == 2) {
        if (FailedAtOnce(enc_.task)) { EncUnpin(); enc_.step = 1; return; }
        Ref fit{};
        if (!ReadTaskResult(enc_.task, &fit) || !fit.lo) return;
        if (shvi::native_exists(kEncLoaded) && !(RawNative(kEncLoaded, {fit.lo, fit.hi})[0] & 0xFF)) return;
        enc_.fit = fit;
        EncUnpin();
        char b[140];
        std::snprintf(b, sizeof(b), "trainer: encounter: outfit %08X loaded: %llX:%llX", e->outfit, static_cast<unsigned long long>(fit.lo), static_cast<unsigned long long>(fit.hi));
        Log(b);
        enc_.step = 3;
    }
    const Vec3 p = Add(Ahead(ctx_), pedOff_);
    std::uint64_t a[12] = {static_cast<std::uint64_t>(e->model), PackXY(p), shvi_f2u(p.z), shvi_f2u(A::GET_ENTITY_HEADING(ctx_.ped)), 0, 1, 0, enc_.fit.lo, enc_.fit.hi, 1, 0, 0};
    std::uint64_t task = 0;
    const int rc = callScript_(kNativeModule, 0x18224u, a, 12, &task, 1);
    if (rc != SHVI_OK || !task || FailedAtOnce(task)) return;
    StartSpawnWatch(SHVI_ENTITY_PED, e->model, p);
    watch_.task = task;
    LogScriptCall("encounter ped creation", e->model, rc, task);
    PinWatchedTask();
    enc_.step = 4, enc_.until = now + 10000;
}
Vec3 pedOff_{};
struct PedWait { ModelKey key; int at; };
std::vector<PedWait> pedLine_;
int pedLineN_ = 0;
bool pedBusy_ = false;
std::vector<std::pair<Ref, std::uint64_t>> pedLife_;
int pedAskN_ = 0, pedAskV_ = 0;
ModelKey PedVersion(ModelKey key, int v) {
    unsigned ids[64];
    const ModelKey m = PedBase(key);
    const int c = m && v > 0 ? EncOutfits(m, ids, 64) : 0;
    if (v < 1 || v > c) { flash_ = c > 1 ? "THAT PED HAS " + std::to_string(c) + " VERSIONS: SPAWNED ANY" : "THAT PED HAS ONLY ONE VERSION", flashUntil_ = GetTickCount64() + 3000; return 0; }
    for (std::size_t i = 0; i < extraLooks_.size(); ++i) if (extraLooks_[i].model == m && extraLooks_[i].outfit == ids[v - 1]) return static_cast<ModelKey>(kEncTag | (kExtraLook + i));
    extraLooks_.push_back({m, ids[v - 1]});
    return static_cast<ModelKey>(kEncTag | (kExtraLook + extraLooks_.size() - 1));
}
void PedMany(ModelKey key, int version, int count) {
    if (!key) { SpawnPed(ctx_, key); return; }
    if (version > 0) if (const ModelKey k = PedVersion(key, version)) key = k;
    count = std::clamp(count, 1, 30);
    for (int i = 0; i < count && pedLine_.size() < 60; ++i) pedLine_.push_back({key, pedLineN_++});
    if (count > 1) Log("trainer: ped line: " + std::to_string(count) + " asked, " + std::to_string(pedLine_.size()) + " waiting");
    PedLineTick();
}
void PedLineTick() {
    const std::uint64_t now = GetTickCount64();
    for (std::size_t i = 0; i < pedLife_.size();) {
        if (now < pedLife_[i].second) { ++i; continue; }
        const Feature* ai = Find("spawn.pedai");
        if (ai && ai->i < 2 && Valid(pedLife_[i].first) && exists_("TASK_WANDER_STANDARD")) GivePedLife(pedLife_[i].first, ai->i);
        pedLife_.erase(pedLife_.begin() + static_cast<std::ptrdiff_t>(i));
    }
    if (pedLine_.empty() && !pedBusy_) return;
    if (retry_.active || (enc_.step >= 1 && enc_.step <= 3) || !Valid(ctx_.ped)) return;
    if (watch_.active) {
        Ref made{};
        if (!watch_.task || !ReadTaskResult(watch_.task, &made) || !Valid(made)) return;
        lastSpawned_ = made;
        if (pedBusy_) pedLife_.push_back({made, now + 1500});
        EndWatch();
        return;
    }
    pedBusy_ = !pedLine_.empty();
    if (!pedBusy_) { pedLineN_ = 0, pedOff_ = Vec3{}; return; }
    const PedWait w = pedLine_.front();
    pedLine_.erase(pedLine_.begin());
    const Vec3 f = A::GET_ENTITY_FORWARD_VECTOR(ctx_.ped);
    static constexpr float kSide[5] = {0.0f, 1.4f, -1.4f, 2.8f, -2.8f};
    const float s = kSide[w.at % 5], d = static_cast<float>(w.at / 5) * 1.5f;
    pedOff_ = V(f.y * s + f.x * d, -f.x * s + f.y * d, 0.0f);
    SpawnPed(ctx_, w.key);
}
int qVer_ = 0, qCount_ = 1, qNum_ = 0;
void QuickPedNumbers() {
    qVer_ = 0, qCount_ = 1, qNum_ = 0;
    std::vector<int> bare;
    std::string q = quickQuery_;
    for (int k = 0; k < 2; ++k) {
        while (!q.empty() && q.back() == ' ') q.pop_back();
        const std::size_t sp = q.rfind(' ');
        if (sp == std::string::npos) break;
        std::string t = q.substr(sp + 1);
        char kind = 0;
        if (t.size() > 1 && (t[0] == 'x' || t[0] == 'v')) kind = t[0], t.erase(0, 1);
        else if (t.size() > 1 && t.back() == 'x') kind = 'x', t.pop_back();
        if (t.empty() || t.size() > 2 || t[0] == '0' || !std::all_of(t.begin(), t.end(), [](char c) { return c >= '0' && c <= '9'; })) break;
        const int n = std::atoi(t.c_str());
        if (kind == 'x') qCount_ = n; else if (kind == 'v') qVer_ = n; else bare.insert(bare.begin(), n);
        q.erase(sp);
    }
    if (bare.size() == 2) qVer_ = bare[0], qCount_ = bare[1];
    else if (bare.size() == 1) { if (qCount_ > 1) qVer_ = bare[0]; else if (qVer_) qCount_ = bare[0]; else qNum_ = bare[0]; }
    qCount_ = std::clamp(qCount_, 1, 30);
    while (!q.empty() && q.back() == ' ') q.pop_back();
    quickQuery_ = q;
}
void QuickPedFilter(std::vector<std::pair<int, int>>& ranked) {
    if (ranked.empty()) return;
    auto enc = [&](int j) { return j < static_cast<int>(pedModels_.size()) && IsEnc(pedModels_[static_cast<std::size_t>(j)]); };
    const Feature* m = Find("spawn.pedmodel");
    if (qNum_) {
        const std::string has = " " + std::to_string(qNum_) + " of ";
        bool version = false;
        if (m && enc(ranked[0].second)) for (const auto& r : ranked) version |= enc(r.second) && m->options[static_cast<std::size_t>(r.second)].find(has) != std::string::npos;
        if (version) qVer_ = qNum_; else qCount_ = std::clamp(qNum_, 1, 30);
        qNum_ = 0;
    }
    if (!qVer_ || !m) return;
    const std::string want = " " + std::to_string(qVer_) + " of ";
    std::vector<std::pair<int, int>> keep;
    for (const auto& r : ranked) if (!enc(r.second) || m->options[static_cast<std::size_t>(r.second)].find(want) != std::string::npos) keep.push_back(r);
    if (!keep.empty()) ranked.swap(keep);
}
std::string QuickPedNote(int j) {
    std::string s;
    if (qVer_ && j < static_cast<int>(pedModels_.size()) && !IsEnc(pedModels_[static_cast<std::size_t>(j)])) s += " v" + std::to_string(qVer_);
    if (qCount_ > 1) s += " x" + std::to_string(qCount_);
    return s;
}
