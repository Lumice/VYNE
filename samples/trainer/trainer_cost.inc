struct CostRow { const char* name; long long total = 0, top = 0; };
std::vector<CostRow> costRows_;
long long costLast_ = 0, costFrame_ = 0, costTotal_ = 0, costTop_ = 0;
unsigned costFrames_ = 0;
std::uint64_t costAt_ = 0;
static long long CostNow() { LARGE_INTEGER t; QueryPerformanceCounter(&t); return t.QuadPart; }
int CostSlot(const char* n) { costRows_.push_back({n}); return static_cast<int>(costRows_.size()) - 1; }
void CostAdd(int k, long long d) {
    if (k < 0 || k >= static_cast<int>(costRows_.size())) return;
    CostRow& r = costRows_[static_cast<std::size_t>(k)];
    r.total += d, r.top = std::max(r.top, d);
}
void CostMark(int k) { const long long t = CostNow(); CostAdd(k, t - costLast_), costLast_ = t; }
public:
void CostBegin() { costLast_ = costFrame_ = CostNow(); }
void CostEnd() {
    static const long long hz = [] { LARGE_INTEGER f; QueryPerformanceFrequency(&f); return f.QuadPart; }();
    if (!costFrame_) return;
    static const int rest = CostSlot("menu and drawing");
    CostMark(rest);
    const long long d = costLast_ - costFrame_;
    costFrame_ = 0, costTotal_ += d, costTop_ = std::max(costTop_, d), ++costFrames_;
    const std::uint64_t now = GetTickCount64();
    if (!costAt_) costAt_ = now;
    if (now - costAt_ < 60000) return;
    const auto ms = [&](long long v) { return static_cast<double>(v) * 1000.0 / static_cast<double>(hz); };
    const double avg = ms(costTotal_) / costFrames_;
    if (avg > 1.0 || ms(costTop_) > 8.0) {
        std::vector<CostRow> by = costRows_;
        std::sort(by.begin(), by.end(), [](const CostRow& a, const CostRow& b) { return a.total + a.top * 20 > b.total + b.top * 20; });
        char b[120];
        std::snprintf(b, sizeof(b), "trainer: menu cost: %.2f ms a frame, worst %.1f ms, %u frames:", avg, ms(costTop_), costFrames_);
        std::string s = b;
        for (std::size_t i = 0; i < by.size() && i < 6; ++i) std::snprintf(b, sizeof(b), " %s %.2f (worst %.1f);", by[i].name, ms(by[i].total) / costFrames_, ms(by[i].top)), s += b;
        Log(s);
    }
    for (CostRow& r : costRows_) r.total = r.top = 0;
    costTotal_ = costTop_ = 0, costFrames_ = 0, costAt_ = now;
}
private:
