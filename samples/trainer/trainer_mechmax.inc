constexpr unsigned kMaxSlot = 0xA239AC32u, kMaxList = wardtabs::kMechList | 0xFF00u;
std::atomic<unsigned> g_maxPart{0}, g_maxEnt{0}, g_maxInstead{0}, g_maxDropped{0};
std::atomic<unsigned long long> g_maxDropAt{0}, g_maxAskAt{0};
bool MechIsMax(unsigned part) { return part && part == g_maxPart.load(std::memory_order_relaxed); }
int MechMaxSeh(unsigned char* base, unsigned ent, MechArr* out, unsigned* part) {
    struct { unsigned cap, count; unsigned* data; } all{};
    const auto release = reinterpret_cast<void (__fastcall*)(void*)>(base + 0x04D9C130u);
    int done = 0;
    __try {
        reinterpret_cast<void (__fastcall*)(unsigned, unsigned, void*)>(base + 0x03817190u)(ent, kMaxSlot, &all);
        const void* tbl = *reinterpret_cast<void**>(base + 0x0AB83EB8u);
        unsigned char* rec = nullptr;
        for (unsigned i = 0; all.data && tbl && i < all.count; ++i) {
            auto* it = static_cast<unsigned char*>(reinterpret_cast<void* (__fastcall*)(const void*, unsigned)>(base + 0x01A1FCE0u)(tbl, all.data[i]));
            if (!it || it[0x19] != 1) continue;
            const unsigned cat = g_mechCatOrig(all.data[i]);
            if (cat && cat != 0xFFFFFFFFu && (reinterpret_cast<unsigned (*)(unsigned, unsigned)>(base + 0x020A0480u)(cat, 0) & 0xFF)) continue;
            rec = it, *part = all.data[i];
            break;
        }
        if (all.data) release(all.data);
        if (!rec) return 0;
        for (unsigned k = 0; k < out->count; ++k) if (out->data[k] == rec) return 1;
        if (out->count + 1 > out->cap || !out->data) {
            auto** d = reinterpret_cast<void** (__fastcall*)(unsigned, unsigned long long)>(base + 0x04D9C140u)(8, 8ull * (out->count + 8));
            if (!d) return 0;
            if (out->count) std::memcpy(d, out->data, 8ull * out->count);
            void** old = out->data;
            out->data = d, out->cap = out->count + 8;
            if (old && old != reinterpret_cast<void**>(out + 1)) release(old);
        }
        out->data[out->count++] = rec;
        done = 1;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return -1; }
    return done;
}
void MechMaxGather(unsigned ent, MechArr* out) {
    unsigned part = 0;
    const int r = MechMaxSeh(g_mechSizeBase, ent, out, &part);
    if (r == 1 && part) {
        MechSynAdd(g_mechSizeBase, {part}, kMechSynDonor, "Max Out Vehicle Parts", {}, true);
        g_maxPart.store(part);
    }
    if (g_maxEnt.exchange(ent) == ent) return;
    char b[110];
    std::snprintf(b, sizeof(b), "trainer: mechanic custom: max out button %s (part %08X)", r == 1 ? "in" : r ? "NOT in, the list could not be read" : "NOT in, no free part on this car", part);
    shvi::api()->log(b);
}
const std::vector<unsigned>* MechMaxList() {
    static const std::vector<unsigned> none;
    static std::mutex mu;
    static std::unordered_map<unsigned, const std::vector<unsigned>*> by;
    const unsigned p = g_maxPart.load();
    if (!p) return &none;
    std::lock_guard<std::mutex> l(mu);
    const std::vector<unsigned>*& v = by[p];
    if (!v) v = new std::vector<unsigned>{p};
    return v;
}
void MechMaxAsked() { g_maxAskAt.store(GetTickCount64()); }
void MechMaxBought() {
    if (GetTickCount64() - g_maxAskAt.exchange(0) > 3000) return;
    wardhook::mechMaxOut.store(1);
    shvi::api()->log("trainer: mechanic custom: max out pressed");
}
