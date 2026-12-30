constexpr unsigned kMaxSlot = 0xA239AC32u, kMaxList = wardtabs::kMechList | 0xFF00u;
constexpr int kBtnKind = static_cast<int>(sizeof(wardtabs::kMechBtns) / sizeof(wardtabs::kMechBtns[0]));
constexpr int kBtnKinds = static_cast<int>(sizeof(wardtabs::kForTabs) / sizeof(wardtabs::kForTabs[0])), kBtnN = kBtnKind + kBtnKinds;
constexpr int kBtnPlate = kBtnKind - 2;
static_assert(kBtnKind <= 32 && kBtnN <= 80);
namespace mechplace { extern bool g_free; bool Bare(unsigned ent, unsigned slot); void SetBare(unsigned ent, unsigned slot, bool on); }
bool ForHas(unsigned tab);
const char* BtnWords(int i, bool on) {
    if (i < kBtnKind) return on && wardtabs::kMechBtns[i].on ? wardtabs::kMechBtns[i].on : wardtabs::kMechBtns[i].off;
    static const std::vector<std::string>* const w = [] {
        auto* v = new std::vector<std::string>();
        for (const auto& t : wardtabs::kForTabs) v->push_back(std::string("Remove ") + t.one), v->push_back(std::string("Put Original ") + t.one + " Back");
        return v;
    }();
    return (*w)[static_cast<std::size_t>(i - kBtnKind) * 2 + (on ? 1 : 0)].c_str();
}
int BtnList(int i) { return i < kBtnKind ? wardtabs::kMechBtns[i].list : static_cast<int>(wardtabs::kForGone) + i - kBtnKind; }
constexpr unsigned kBtnPlates[] = {0x44553FCBu, 0xF90904E8u, 0x32124B84u, 0x4D99ED48u, 0x8BC6132Eu, 0xD605AB74u, 0x57DC2F1Fu, 0x0C27B964u, 0xA3B6525Cu, 0x6BA96BCCu, 0xFCAB9B55u, 0xB93E905Au, 0xFF25AE9Fu, 0x75ADC136u, 0x6337906Cu, 0x250BDCB4u, 0x58A8D6C3u, 0x75782114u, 0x73F8482Bu, 0xAAA1F969u, 0xA12D7D79u, 0xA76BEA44u, 0x20E85860u, 0x7EE957D1u, 0x6B65EAC8u, 0x0E47818Eu, 0x6CBB5ABEu, 0x89205935u, 0x17889928u, 0x3A2DDA3Fu, 0x97A0FFA7u, 0x75921307u, 0x6EFAE2E4u, 0x2EB755E7u, 0xC5375714u, 0x09B4D3EFu, 0x80830E8Bu, 0x7C9C7377u, 0x15AA2E91u, 0x4C9D23AEu, 0xB6CBF80Au, 0x893E1CEFu, 0x937F3171u, 0xE59755A4u, 0xF370F157u, 0xF4EFA881u, 0x3D97686Bu, 0xDFBE005Eu, 0x9BC5F51Fu, 0x0BE4D262u, 0xCA58F196u, 0x7D4BBE2Cu, 0xE9C5EE3Fu, 0x0140A7A6u, 0x735C52ACu, 0xE23C92E0u, 0x1116D187u, 0x8B99F1D5u, 0x6ACCED78u, 0xC56E03B4u, 0xA89ECA16u, 0xB770E7BAu, 0x78F898F6u, 0xEBABFE73u, 0xCE6FC3FBu, 0x2A15769Bu, 0xF45F0B2Fu, 0x4C6C3B50u, 0x824E7676u, 0x908D12F3u, 0x0A63869Eu, 0xF4197D50u, 0x6CCE4369u, 0x755656EAu, 0x00054D24u, 0x4B9EE456u, 0x1E4489A2u, 0x15A22D8Cu, 0xC313F6B4u, 0xDC8C29A8u, 0xEE3ECD0Du, 0x8BDD183Cu, 0x7420B620u, 0x44E686D3u, 0x128EECD0u, 0x5F97D291u, 0x9E59FA2Fu, 0xBFDAE213u, 0x1AD504F5u, 0xEA8C70FBu, 0x4CC9B4C5u, 0x4FC63242u, 0xC8035EE2u, 0x5FFA152Cu, 0x515EC512u, 0x10AC7437u, 0x42E5A5DDu};
std::atomic<unsigned> g_btnPart[80];
std::atomic<int> g_btnReady{0}, g_btnAsk{-1};
std::atomic<unsigned> g_maxEnt{0}, g_maxInstead{0}, g_maxDropped{0};
std::atomic<unsigned long long> g_maxDropAt{0}, g_maxAskAt{0};
int MechBtnOf(unsigned part) {
    const int n = g_btnReady.load(std::memory_order_acquire);
    for (int i = 0; part && i < n; ++i) if (g_btnPart[i].load(std::memory_order_relaxed) == part) return i;
    return -1;
}
bool MechIsMax(unsigned part) { return MechBtnOf(part) >= 0; }
int MechPlateSeh(unsigned char* base, unsigned part, void** rec) {
    __try {
        const void* tbl = *reinterpret_cast<void**>(base + 0x0AB83EB8u);
        auto* it = tbl ? static_cast<unsigned char*>(reinterpret_cast<void* (__fastcall*)(const void*, unsigned)>(base + 0x01A1FCE0u)(tbl, part)) : nullptr;
        if (!it || it[0x19] != 1 || *reinterpret_cast<const unsigned*>(*reinterpret_cast<const unsigned char* const*>(it + 0x10) + 0xC) != kMaxSlot) return 0;
        *rec = it;
        const unsigned cat = g_mechCatOrig(part);
        return cat && cat != 0xFFFFFFFFu && (reinterpret_cast<unsigned (*)(unsigned, unsigned)>(base + 0x020A0480u)(cat, 0) & 0xFF) ? 0 : 1;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return -1; }
}
unsigned ForDonor(unsigned slot);
void MechBtnMake() {
    static std::mutex mu;
    std::lock_guard<std::mutex> l(mu);
    if (g_btnReady.load()) return;
    int n = 0;
    std::vector<unsigned> got;
    for (int pass = 0; pass < 2; ++pass) for (unsigned p : kBtnPlates) {
        void* rec = nullptr;
        const auto* of = g_mechSynOf.load();
        if (n >= kBtnN) break;
        if (std::find(got.begin(), got.end(), p) != got.end() || (of && of->count(p))) continue;
        if (const int r = MechPlateSeh(g_mechSizeBase, p, &rec); r != 1 && !(pass && r == 0 && rec)) continue;
        g_btnPart[n].store(p), got.push_back(p), ++n;
    }
    for (int i = 0; i < n; ++i) MechSynAdd(g_mechSizeBase, {got[static_cast<std::size_t>(i)]}, ForDonor(i >= kBtnKind ? wardtabs::kForTabs[i - kBtnKind].slot : BtnList(i) == 1 ? 0xA44B452Au : BtnList(i) == 2 ? 0xE7A4B1F5u : kMaxSlot), BtnWords(i, false), {}, true);
    g_btnReady.store(n, std::memory_order_release);
    char b[110];
    std::snprintf(b, sizeof(b), "trainer: mechanic custom: %d of %d buttons made", n, kBtnN);
    shvi::api()->log(b);
}
void MechBtnTitles() {
    const auto* of = g_mechSynOf.load(std::memory_order_acquire);
    const auto* nm = wardtabs::g_mechNames.load(std::memory_order_acquire);
    const unsigned on = wardhook::mechBtnOn.load();
    for (int i = 0, n = g_btnReady.load(std::memory_order_acquire); of && nm && i < n; ++i) {
        const auto s = of->find(g_btnPart[i].load());
        const auto t = s == of->end() ? nm->end() : nm->find(s->second);
        if (t != nm->end()) t->second->words = BtnWords(i, i < kBtnKind ? (on >> i & 1u) != 0 : mechplace::Bare(g_mechEnt.load(std::memory_order_relaxed), wardtabs::kForTabs[i - kBtnKind].slot));
    }
}
int MechMaxSeh(unsigned char* base, MechArr* out, int n) {
    int in = 0;
    __try {
        for (int i = 0; i < n; ++i) {
            const void* tbl = *reinterpret_cast<void**>(base + 0x0AB83EB8u);
            void* rec = tbl ? reinterpret_cast<void* (__fastcall*)(const void*, unsigned)>(base + 0x01A1FCE0u)(tbl, g_btnPart[i].load()) : nullptr;
            if (!rec) continue;
            ++in;
            bool have = false;
            for (unsigned k = 0; k < out->count && !have; ++k) have = out->data[k] == rec;
            if (have) continue;
            if (out->count + 1 > out->cap || !out->data) {
                auto** d = reinterpret_cast<void** (__fastcall*)(unsigned, unsigned long long)>(base + 0x04D9C140u)(8, 8ull * (out->count + 40));
                if (!d) return in - 1;
                if (out->count) std::memcpy(d, out->data, 8ull * out->count);
                void** old = out->data;
                out->data = d, out->cap = out->count + 40;
                if (old && old != reinterpret_cast<void**>(out + 1)) reinterpret_cast<void (__fastcall*)(void*)>(base + 0x04D9C130u)(old);
            }
            out->data[out->count++] = rec;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) { return -1; }
    return in;
}
void MechMaxGather(unsigned ent, MechArr* out) {
    MechBtnMake();
    MechBtnTitles();
    const int n = g_btnReady.load(), r = MechMaxSeh(g_mechSizeBase, out, n);
    if (g_maxEnt.exchange(ent) == ent) return;
    char b[110];
    std::snprintf(b, sizeof(b), "trainer: mechanic custom: %d of %d buttons in", r, n);
    shvi::api()->log(b);
}
const std::vector<unsigned>* MechMaxList(unsigned which) {
    if (which == 5) wardhook::plateListAt.store(GetTickCount64());
    static const std::vector<unsigned> none;
    static std::mutex mu;
    static std::unordered_map<unsigned, const std::vector<unsigned>*> by;
    const int n = g_btnReady.load(std::memory_order_acquire);
    if (!n || (which >= wardtabs::kForGone && !ForHas(which - wardtabs::kForGone))) return &none;
    std::lock_guard<std::mutex> l(mu);
    const std::vector<unsigned>*& v = by[which];
    if (!v) {
        auto* w = new std::vector<unsigned>();
        for (int i = 0; i < n; ++i) if (static_cast<unsigned>(BtnList(i)) == which) w->push_back(g_btnPart[i].load());
        v = w;
    }
    return v;
}
void MechMaxAsked(unsigned part) { g_btnAsk.store(MechBtnOf(part)), g_maxAskAt.store(GetTickCount64()); }
void MechMaxBought() {
    if (GetTickCount64() - g_maxAskAt.exchange(0) > 3000) return;
    const int i = g_btnAsk.exchange(-1);
    if (i < 0) return;
    if (i == 0) wardhook::mechMaxOut.store(1);
    else if (i >= kBtnPlate && i < kBtnKind) wardhook::mechPlateAsk.store(i - kBtnPlate + 1);
    else if (i < kBtnKind) wardhook::mechBtnAsk.fetch_or(1u << i);
    char b[110];
    std::snprintf(b, sizeof(b), "trainer: mechanic custom: pressed: %s", BtnWords(i, false));
    shvi::api()->log(b);
}
