constexpr int kForTabsN = static_cast<int>(sizeof(wardtabs::kForTabs) / sizeof(wardtabs::kForTabs[0]));
constexpr int kForMost = 240;
struct ForSet { std::vector<void*> recs; std::unordered_map<unsigned, std::vector<void*>> of; std::unordered_map<unsigned, const std::vector<unsigned>*> lists; };
std::mutex g_forMu;
std::unordered_map<unsigned long long, ForSet*> g_forSets;
thread_local unsigned g_forOnly = 0;
thread_local int g_forSkip = 0;
std::atomic<unsigned> g_forMine{0}, g_forOwn{0};
int ForTabOf(unsigned slot) { for (int i = 0; i < kForTabsN; ++i) if (wardtabs::kForTabs[i].slot == slot) return i; return -1; }
bool ForVisit() { return wardtabs::MechOpened() && (wardhook::menuUp.load(std::memory_order_relaxed) || wardhook::mechHoldSince.load(std::memory_order_relaxed)); }
unsigned ForCarSeh(unsigned ent) {
    __try {
        const auto* v = reinterpret_cast<const unsigned char* (__fastcall*)(unsigned)>(g_mechSizeBase + 0x04E68150u)(ent);
        return v ? *reinterpret_cast<const unsigned*>(v + 0x2E0) : 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return 0; }
}
void* ForRecSeh(unsigned part, unsigned slot) {
    __try {
        const void* tbl = *reinterpret_cast<void**>(g_mechSizeBase + 0x0AB83EB8u);
        auto* it = tbl ? static_cast<unsigned char*>(reinterpret_cast<void* (__fastcall*)(const void*, unsigned)>(g_mechSizeBase + 0x01A1FCE0u)(tbl, part)) : nullptr;
        return it && it[0x19] == 1 && *reinterpret_cast<const unsigned*>(it + 0x20) == part && *reinterpret_cast<const unsigned*>(*reinterpret_cast<const unsigned char* const*>(it + 0x10) + 0xC) == slot ? it : nullptr;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
}
int MechCatSeh(unsigned char* base, unsigned item, unsigned* cat, int* valid);
void MechVisAdd(unsigned id);
bool ForGunSlot(unsigned s) { return s == 0xF77D2A3Eu || s == 0x9A9019BCu || s == 0xC057654Au || s == 0xAE14C0C5u; }
unsigned ForDonor(unsigned slot) {
    static std::mutex mu;
    static std::unordered_map<unsigned, unsigned> known;
    std::lock_guard<std::mutex> l(mu);
    const auto k = known.find(slot);
    if (k != known.end()) return k->second;
    const auto of = [](unsigned s) {
        const int t = ForTabOf(s);
        for (int i = t < 0 ? 0 : wardtabs::kForTabs[t].first; t >= 0 && i < wardtabs::kForTabs[t].first + wardtabs::kForTabs[t].n; ++i) {
            unsigned cat = 0;
            int v = 0;
            if (MechCatSeh(g_mechSizeBase, wardtabs::kForParts[i].id, &cat, &v) == 1 && cat && cat != 0xFFFFFFFFu && v && !MechSynGet(cat) && MechRowSeh(g_mechSizeBase, cat)) return cat;
        }
        return 0u;
    };
    unsigned d = of(slot);
    const unsigned next[] = {slot == 0xB55E9119u ? 0x8CB81681u : slot == 0xAE14C0C5u || slot == 0x9A9019BCu ? 0xE7A4B1F5u : slot == kMaxSlot ? 0x659DA09Bu : 0xA44B452Au, 0xE7A4B1F5u, 0x8CB81681u, 0x659DA09Bu};
    for (unsigned s : next) if (!d) d = of(s);
    if (!d) d = kMechSynDonor;
    known.emplace(slot, d);
    char b[110];
    std::snprintf(b, sizeof(b), "trainer: other cars' parts: made entries of slot %08X copy %08X", slot, d);
    shvi::api()->log(b);
    return d;
}
namespace mechplace { bool CarKnown(unsigned vehicle, bool* bike); bool OnBike(unsigned part, bool* bike); bool TooBig(unsigned part, unsigned vehicle); }
const ForSet* ForGet(unsigned car, int tab) {
    std::lock_guard<std::mutex> l(g_forMu);
    ForSet*& s = g_forSets[(static_cast<unsigned long long>(car) << 8) | static_cast<unsigned>(tab)];
    if (s) return s;
    s = new ForSet();
    const auto* e = std::end(wardtabs::kForCars);
    const auto* c = std::lower_bound(std::begin(wardtabs::kForCars), e, car, [](const wardtabs::ForCar& a, unsigned h) { return a.car < h; });
    if (c == e || c->car != car) {
        static std::atomic<int> said{0};
        char b[120];
        std::snprintf(b, sizeof(b), "trainer: other cars' parts: vehicle %08X is not in the list, nothing offered", car);
        if (said.fetch_add(1) < 3) shvi::api()->log(b);
        return s;
    }
    const auto& t = wardtabs::kForTabs[tab];
    if (t.slot == 0x3F7F3587u) return s;
    bool bike = false, theirs = false;
    const bool known = mechplace::CarKnown(car, &bike), gun = known && ForGunSlot(t.slot);
    std::vector<int> pick;
    for (int rank = 0; rank < 12 && static_cast<int>(pick.size()) < kForMost; ++rank)
        for (int i = t.first; i < t.first + t.n && static_cast<int>(pick.size()) < kForMost; ++i) {
            const auto& p = wardtabs::kForParts[i];
            if (p.rank == rank && (gun || (c->fits[p.need >> 5] >> (p.need & 31) & 1u)) && (!known || !mechplace::OnBike(p.id, &theirs) || theirs == bike) && (!known || !mechplace::TooBig(p.id, car))) pick.push_back(i);
        }
    std::sort(pick.begin(), pick.end());
    std::unordered_map<unsigned, std::vector<unsigned>> by;
    std::vector<unsigned> bare;
    std::unordered_map<unsigned, int> place;
    for (int i : pick) {
        const auto& p = wardtabs::kForParts[i];
        void* r = ForRecSeh(p.id, t.slot);
        if (!r) continue;
        unsigned cat = 0;
        int v = 0;
        if (MechCatSeh(g_mechSizeBase, p.id, &cat, &v) != 1) continue;
        if (!cat || cat == 0xFFFFFFFFu || !v) bare.push_back(p.id), place.emplace(p.id, static_cast<int>(place.size()) + 1);
        else MechVisAdd(cat);
        s->recs.push_back(r), s->of[p.donor].push_back(r), by[p.donor].push_back(p.id);
    }
    if (!bare.empty()) MechSynAdd(g_mechSizeBase, bare, ForDonor(t.slot), t.one, place);
    for (auto& b : by) s->lists.emplace(b.first, new std::vector<unsigned>(std::move(b.second)));
    char b[170];
    std::snprintf(b, sizeof(b), "trainer: other cars' parts: vehicle %08X, %s: %zu parts of %zu cars (%zu without an entry)", car, t.title, s->recs.size(), s->lists.size(), bare.size());
    shvi::api()->log(b);
    return s;
}
int ForAppendSeh(const void* const* add, unsigned n, MechArr* out) {
    static thread_local void* fresh[kForMost];
    unsigned k = 0;
    __try {
        for (unsigned i = 0; i < n && k < kForMost; ++i) {
            bool have = false;
            for (unsigned j = 0; j < out->count && !have; ++j) have = out->data[j] == add[i];
            if (!have) fresh[k++] = const_cast<void*>(add[i]);
        }
        if (!k) return 0;
        const unsigned need = out->count + k;
        if (need > out->cap || !out->data) {
            auto** d = reinterpret_cast<void** (__fastcall*)(unsigned, unsigned long long)>(g_mechSizeBase + 0x04D9C140u)(8, 8ull * need);
            if (!d) return 0;
            if (out->count) std::memcpy(d, out->data, 8ull * out->count);
            void** old = out->data;
            out->data = d, out->cap = need;
            if (old && old != reinterpret_cast<void**>(out + 1)) reinterpret_cast<void (__fastcall*)(void*)>(g_mechSizeBase + 0x04D9C130u)(old);
        }
        std::memcpy(out->data + out->count, fresh, 8ull * k);
        out->count = need;
        return static_cast<int>(k);
    } __except (EXCEPTION_EXECUTE_HANDLER) { return -1; }
}
void ForGather(unsigned ent, unsigned slot, MechArr* out) {
    const int tab = ForTabOf(slot);
    if (tab < 0 || g_forSkip || !g_mechCatOrig || !ForVisit()) return;
    const unsigned car = ForCarSeh(ent);
    const ForSet* s = car ? ForGet(car, tab) : nullptr;
    const std::vector<void*>* add = s ? &s->recs : nullptr;
    if (s && (g_forOnly >> 16) == (wardtabs::kForList >> 16)) { const auto it = s->of.find(g_forOnly & 0xFFu); add = it == s->of.end() ? nullptr : &it->second; }
    if (add && !add->empty() && ForAppendSeh(add->data(), static_cast<unsigned>(add->size()), out) < 0) {
        static std::atomic<int> said{0};
        if (!said.exchange(1)) shvi::api()->log("trainer: other cars' parts: the list could not be made longer");
    }
}
const std::vector<unsigned>* ForList(unsigned id) {
    static const std::vector<unsigned> none;
    const int tab = static_cast<int>((id >> 8) & 0xFFu);
    const unsigned ent = g_mechEnt.load(std::memory_order_relaxed), car = ent && tab < kForTabsN && ForVisit() ? ForCarSeh(ent) : 0;
    if (!car) return &none;
    MechAsked(wardtabs::kForTabs[tab].slot);
    const ForSet* s = ForGet(car, tab);
    const auto it = s->lists.find(id & 0xFFu);
    return it == s->lists.end() ? &none : it->second;
}
bool ForHas(unsigned tab) {
    const unsigned ent = g_mechEnt.load(std::memory_order_relaxed), car = ent && tab < static_cast<unsigned>(kForTabsN) && ForVisit() ? ForCarSeh(ent) : 0;
    return car && !ForGet(car, static_cast<int>(tab))->recs.empty();
}
void MechKeepRead(unsigned ent, bool once);
int ForSlotsSeh(const unsigned* add, unsigned n, MechSlotArr* out) {
    unsigned fresh[64], k = 0;
    __try {
        for (unsigned i = 0; i < n && k < 64; ++i) {
            bool have = false;
            for (unsigned j = 0; j < out->count && !have; ++j) have = out->data[j] == add[i];
            if (!have) fresh[k++] = add[i];
        }
        if (!k) return 0;
        const unsigned need = out->count + k;
        if (need > out->cap || !out->data) {
            auto* d = reinterpret_cast<unsigned* (__fastcall*)(unsigned, unsigned long long)>(g_mechSizeBase + 0x04D9C140u)(4, 4ull * need);
            if (!d) return 0;
            if (out->count) std::memcpy(d, out->data, 4ull * out->count);
            unsigned* old = out->data;
            out->data = d, out->cap = need;
            if (old) reinterpret_cast<void (__fastcall*)(void*)>(g_mechSizeBase + 0x04D9C130u)(old);
        }
        std::memcpy(out->data + out->count, fresh, 4ull * k);
        out->count = need;
        return static_cast<int>(k);
    } __except (EXCEPTION_EXECUTE_HANDLER) { return -1; }
}
void ForSlots(unsigned ent, MechSlotArr* out) {
    if (!g_mechCatOrig || !ForVisit()) return;
    const unsigned car = ForCarSeh(ent);
    if (!car) return;
    MechKeepRead(ent, true);
    std::vector<unsigned> want{kMaxSlot};
    for (int t = 0; t < kForTabsN; ++t) if (!ForGet(car, t)->recs.empty()) want.push_back(wardtabs::kForTabs[t].slot);
    const int n = ForSlotsSeh(want.data(), static_cast<unsigned>(want.size()), out);
    static std::atomic<int> told{0};
    if (told.fetch_add(1) < 12) {
        char b[150];
        std::snprintf(b, sizeof(b), "trainer: other cars' parts: %zu kinds for vehicle %08X, %d of them new to it (asked so far: %u VYNE's tabs, %u its own)", want.size() - 1, car, n, g_forMine.load(), g_forOwn.load());
        shvi::api()->log(b);
    }
}
