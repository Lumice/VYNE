#include "trainer_mechfit_data.inc"
namespace mechfit {
#include "trainer_mechskin_data.inc"
struct Fit { float S[3]{1, 1, 1}, M[3]{}, K = 0; };
struct Box { float lo[3], hi[3]; };
inline float Cl(float v, float a, float b) { return std::min(std::max(v, a), b); }
template <class T, int N> int Find(const T (&a)[N], T v) { const T* p = std::lower_bound(a, a + N, v); return p != a + N && *p == v ? static_cast<int>(p - a) : -1; }
inline const Part* PartOf(std::uint32_t id) {
    const Part* p = std::lower_bound(kParts, kParts + kPartN, id, [](const Part& a, std::uint32_t v) { return a.id < v; });
    return p != kParts + kPartN && p->id == id ? p : nullptr;
}
inline int CarOfChassis(std::uint32_t id) {
    const auto* p = std::lower_bound(std::begin(kChassis), std::end(kChassis), id, [](const IdCar& a, std::uint32_t v) { return a.id < v; });
    return p != std::end(kChassis) && p->id == id ? p->car : -1;
}
inline bool Owns(const Part& p, int car) {
    if (p.donor == car) return true;
    if (p.own2) for (const IdCar& o : kOwn2) if (o.id == p.id && o.car == car) return true;
    return false;
}
struct Car {
    int n; const std::int16_t* v; const std::int16_t* h;
    explicit Car(int i) : n(i), v(kCarV + i * kCarF), h(kCarH + i * 240) {}
    float f(int i) const { return static_cast<float>(v[i]) * 0.001f; }
    float zf() const { return f(0); } float zr() const { return f(1); } float hw() const { return f(2); } float bot() const { return f(3); } float top() const { return f(4); }
    float af() const { return f(5); } float ar() const { return f(6); } float r0() const { return f(7); } float r1() const { return f(8); } float rw() const { return f(9); }
    float hf() const { return f(10); } float hr() const { return f(11); } float bf() const { return f(12); } float br() const { return f(13); } float bm() const { return f(14); }
    bool seated() const { return v[15] != 0; } bool bike() const { return v[19] != 0; }
    Box reg(int r) const { Box b; const std::int16_t* p = kCarR + (n * kRegN + r) * 6; for (int i = 0; i < 3; ++i) b.lo[i] = static_cast<float>(p[i]) * 0.001f, b.hi[i] = static_cast<float>(p[i + 3]) * 0.001f; return b; }
    const std::int16_t* bone(int mount) const { for (int i = kBoneAt[n]; i < kBoneAt[n + 1]; ++i) if (kBoneOf[i] == mount) return kBoneV + i * 4; return nullptr; }
    bool own(int slot, Box& b) const {
        const int i = Find(kOwnK, static_cast<std::int32_t>(n << 8 | slot));
        if (i < 0) return false;
        for (int k = 0; k < 3; ++k) b.lo[k] = static_cast<float>(kOwnV[i * 6 + k]) * 0.001f, b.hi[k] = static_cast<float>(kOwnV[i * 6 + 3 + k]) * 0.001f;
        return true;
    }
    int at(float z) const { return static_cast<int>(Cl((z - zf()) / (zr() - zf()) * 40.0f, 0.0f, 39.0f)); }
    float surf(const float* lo, const float* hi) const {
        const int a = at(lo[2]), b = std::max(a, at(hi[2]));
        const float far1 = std::max(std::fabs(lo[0]), std::fabs(hi[0])), near1 = std::min(std::fabs(lo[0]), std::fabs(hi[0]));
        const int x1 = std::clamp(static_cast<int>(far1 / hw() * 6.0f - 1e-6f), 0, 5), x0 = lo[0] * hi[0] <= 0.0f ? 0 : std::min(x1, static_cast<int>(near1 / hw() * 6.0f));
        std::int16_t q[240]; int k = 0;
        for (int i = a; i <= b; ++i) for (int j = x0; j <= x1; ++j) q[k++] = h[i * 6 + j];
        const int m = static_cast<int>(0.75f * static_cast<float>(k) - 1e-4f);
        std::nth_element(q, q + m, q + k);
        return static_cast<float>(q[m]) * 0.001f;
    }
    bool rail(float& y) const {
        std::int16_t s[8], m[24];
        for (int i = 0; i < 8; ++i) { const std::int16_t* r = h + (32 + i) * 6; s[i] = std::max({r[3], r[4], r[5]}); for (int j = 0; j < 3; ++j) m[i * 3 + j] = r[j]; }
        std::sort(s, s + 8), std::nth_element(m, m + 12, m + 24);
        y = static_cast<float>(s[6]) * 0.001f;
        return y - static_cast<float>(m[12]) * 0.001f > 0.25f && y < top() - 0.15f * (top() - bot());
    }
    bool bare() const { return static_cast<float>(*std::max_element(h + 34 * 6, h + 240)) * 0.001f < bot() + 0.45f * (top() - bot()); }
    float slope(float z0, float z1) const {
        const int a = at(z0), b = at(z1);
        if (b - a < 3) return 0.0f;
        double sx = 0, sy = 0, sxx = 0, sxy = 0; const double L = zr() - zf(); const int n1 = b - a + 1;
        for (int i = a; i <= b; ++i) { const double x = (i - a) * L / 40.0, y = (h[i * 6] + h[i * 6 + 1] + h[i * 6 + 2] + h[i * 6 + 3]) * 0.00025; sx += x, sy += y, sxx += x * x, sxy += x * y; }
        return static_cast<float>((n1 * sxy - sx * sy) / (n1 * sxx - sx * sx));
    }
};
enum { BF, BR, BON, BOOT, SPL, CAN, DIF, SKI, WL, WR, GRI, MIR, ROOF, BAR, SKID, BED };
struct Panel { std::uint32_t slot; int reg, ey, ez; };
inline constexpr Panel kPanel[] = {{0xE7A4B1F5u, BF, 0, -1}, {0x8D48FD33u, BR, 0, 1}, {0x659DA09Bu, BON, 0, 0}, {0xB55E9119u, BOOT, 0, 0}, {0x473DDC0Cu, SPL, -1, -1}, {0xB32AEA33u, CAN, 0, -1}, {0xE646752Cu, DIF, -1, 1},
    {0x5A4394ABu, SKI, -1, 0}, {0x47F5FA25u, SKI, -1, 0}, {0x15C4CA9Bu, WL, 0, 0}, {0x32418394u, WR, 0, 0}, {0xF7DF3BD4u, GRI, 0, -1}, {0x170C3D78u, MIR, 0, 0}, {0xBC96A7E5u, ROOF, 1, 0}, {0x7057084Cu, BAR, -1, -1},
    {0x731D1927u, SKID, -1, -1}, {0x1C9DD6FEu, BED, -1, 1}};
template <class... T> bool In(std::uint32_t v, T... a) { return ((v == a) || ...); }
inline bool RoofGun(std::uint32_t id) { return In(id, 0x7D49571Eu, 0x07B616D2u, 0x2534D3DBu, 0x341DE5D4u, 0x4DABE7F6u, 0xC94CE5E2u, 0xDF4D406Fu, 0x52122FC6u, 0xCEF41EA2u, 0xF412FAF2u, 0x9CB0E25Fu, 0xC2B52987u); }
inline void Onto(const Part& p, std::uint32_t slot, const Box& b, const Car& D, const Car& R, Fit& f) {
    float gap = In(slot, 0x86795AFCu, 0x626A2997u) ? 0.0f : b.lo[1] - D.surf(b.lo, b.hi);
    const float lim = 0.5f * (b.hi[1] - b.lo[1]);
    if (gap > 0.25f) gap = 0.0f;
    if (gap < -lim - 0.1f) gap = -lim;
    float lo[3], hi[3];
    for (int i = 0; i < 3; ++i) lo[i] = f.S[i] * b.lo[i] + (i == 1 ? 0.0f : f.M[i]), hi[i] = f.S[i] * b.hi[i] + (i == 1 ? 0.0f : f.M[i]);
    f.M[1] = R.surf(lo, hi) + gap * f.S[1] - f.S[1] * b.lo[1];
    (void)p;
}
struct Skin {
    const Car& c; int d; bool deck; float y = 0; int from = 88;
    static constexpr int kA[4] = {88, 20, 20, 88}, kB[4] = {16, 16, 16, 20}, kAt[4] = {0, 1408, 1728, 2048}, kAll = 3808;
    Skin(const Car& car, int dir, bool spoiler) : c(car), d(dir), deck(false) {
        if (dir == 0 && spoiler && c.rail(y)) deck = true, from = std::clamp(static_cast<int>((c.r1() + 0.15f - c.zf()) / (c.zr() - c.zf()) * 88.0f), 0, 87);
    }
    const std::int16_t* row(int i) const { return reinterpret_cast<const std::int16_t*>(kSkin) + static_cast<std::size_t>(c.n) * kAll + kAt[d] + i * kB[d]; }
    float cell(int i, int j) const {
        const std::int16_t* r = row(i);
        float v = static_cast<float>(r[j]) * 0.001f;
        if (deck && i >= from) v = std::max(v, std::min(y, static_cast<float>(*std::max_element(r, r + 16)) * 0.001f));
        return v;
    }
    float at(const float* q) const {
        const float fz = (q[2] - c.zf()) / (c.zr() - c.zf()), fx = std::fabs(q[0]) / c.hw(), fy = (q[1] - c.bot()) / (c.top() - c.bot());
        const float a = Cl((d == 0 || d == 3 ? fz : fy) * kA[d] - 0.5f, 0.0f, kA[d] - 1.001f), b = Cl((d == 3 ? fy : fx) * kB[d] - 0.5f, 0.0f, kB[d] - 1.001f);
        const int i = static_cast<int>(a), j = static_cast<int>(b);
        const float u = a - i, v = b - j;
        return (cell(i, j) * (1 - u) + cell(i + 1, j) * u) * (1 - v) + (cell(i, j + 1) * (1 - u) + cell(i + 1, j + 1) * u) * v;
    }
    float off(const float* q) const { return (d == 0 ? q[1] : d == 1 ? -q[2] : d == 2 ? q[2] : std::fabs(q[0])) - at(q); }
};
inline void Snap(const Part& p, int car, Fit& f) {
    const int id = static_cast<int>(&p - kParts), n = kFeetAt[id + 1] - kFeetAt[id], d = kFeetD[id];
    if (n < 2 || n > 12) return;
    const std::uint32_t s = kSlots[p.slot];
    const Car R(car);
    const bool spo = s == 0x8CB81681u, top = d == 0;
    const bool pan = In(s, 0xE7A4B1F5u, 0x8D48FD33u, 0x659DA09Bu, 0xB55E9119u, 0xBC96A7E5u, 0xF7DF3BD4u, 0x473DDC0Cu, 0xB32AEA33u, 0xE646752Cu, 0x5A4394ABu, 0x47F5FA25u, 0x15C4CA9Bu, 0x32418394u, 0x7057084Cu, 0x731D1927u);
    const Skin skin(R, d, spo);
    float P[12][3], h[12], lo[3] = {9e9f, 9e9f, 9e9f}, hi[3] = {-9e9f, -9e9f, -9e9f}, wide = 0;
    bool left = false, right = false;
    const auto* raw = reinterpret_cast<const std::int16_t*>(kFeet + kFeetAt[id]);
    for (int i = 0; i < n; ++i) {
        for (int k = 0; k < 3; ++k) P[i][k] = static_cast<float>(raw[i * 4 + k]) * 0.001f, lo[k] = std::min(lo[k], P[i][k]), hi[k] = std::max(hi[k], P[i][k]);
        h[i] = static_cast<float>(raw[i * 4 + 3]) * 0.001f, wide += std::fabs(P[i][0]) / n, left |= P[i][0] < 0, right |= P[i][0] > 0;
    }
    const auto pct = [&](const float* v, float q) { float t[12]; std::copy(v, v + n, t); std::sort(t, t + n); return t[std::min(n - 1, static_cast<int>(q * static_cast<float>(n) + 1e-4f))]; };
    const auto gaps = [&](const Fit& t, float* g, float* z) {
        for (int i = 0; i < n; ++i) {
            float q[3];
            for (int k = 0; k < 3; ++k) q[k] = t.S[k] * P[i][k] + t.M[k];
            q[1] += t.K * q[2];
            g[i] = skin.off(q) - h[i] * std::min(1.0f, t.S[1]);
            if (z) z[i] = q[2];
        }
    };
    const auto bad = [&](const Fit& t) { float g[12]; gaps(t, g, nullptr); for (int i = 0; i < n; ++i) g[i] = std::fabs(g[i]); return pct(g, 0.75f); };
    const int ax = d == 0 ? 1 : d == 3 ? 0 : 2, sl = top || d == 3 ? 2 : 1;
    const int z0 = spo ? -7 : top || (d == 3 && pan) || d == 1 || d == 2 ? -3 : 0, z1 = spo ? 5 : -z0;
    const float step = d == 1 || d == 2 ? 0.04f : 0.05f;
    static constexpr float kNarrow[3] = {1.0f, 0.93f, 0.86f}, kDeep[6] = {0.55f, 0.7f, 0.85f, 1.0f, 1.15f, 1.3f};
    float best = 9e9f, by = 0;
    Fit got = f;
    for (int a = 0; a < (spo ? 3 : 1); ++a) for (int b = 0; b < 6; ++b) {
        if (!(pan && d != 3) && b != 3) continue;
        for (int c = z0; c <= z1; ++c) {
            Fit t = f;
            t.S[0] *= kNarrow[a], t.S[ax] *= kDeep[b], t.M[ax] += (1.0f - kDeep[b]) * f.S[ax] * (lo[ax] + hi[ax]) * 0.5f, t.M[sl] += step * c;
            float g[12], z[12];
            gaps(t, g, z);
            if (top) {
                float zm = 0, gm = 0, v = 0, w = 0;
                for (int i = 0; i < n; ++i) zm += z[i] / n, gm += g[i] / n;
                for (int i = 0; i < n; ++i) v += (z[i] - zm) * (z[i] - zm) / n, w += (z[i] - zm) * (g[i] - gm) / n;
                if (v > 0.0016f) {
                    const float k = Cl(f.K - w / v, -0.35f, 0.35f) - f.K;
                    for (int i = 0; i < n; ++i) g[i] += k * (z[i] - zm);
                    t.K = f.K + k, t.M[1] -= k * zm;
                }
            }
            const float sh = pct(g, pan ? 0.4f : 0.7f);
            const float cost = pct(g, 0.9f) - pct(g, 0.1f) + 0.12f * std::fabs(step * c) + 0.06f * std::fabs(t.K - f.K) + 0.25f * (1.0f - kNarrow[a]) + 0.03f * std::fabs(kDeep[b] - 1.0f);
            if (cost < best - 1e-6f) best = cost, by = sh, got = t;
        }
    }
    by = Cl(by, top ? -1.2f : -0.35f, top ? 1.2f : 0.35f);
    if (top) got.M[1] -= by;
    else if (d == 1) got.M[2] += by;
    else if (d == 2) got.M[2] -= by;
    else if (!(left && right)) got.M[0] -= right ? by : -by;
    else if (const float w = wide * got.S[0]; w > 0.2f) got.S[0] *= Cl((w - by) / w, 0.7f, 1.3f);
    if (bad(got) < bad(f) - 0.003f) f = got;
}
inline Fit Calc(const Part& p, int car) {
    const Car D(p.donor), R(car);
    const std::uint32_t s = kSlots[p.slot];
    Fit f;
    float (&S)[3] = f.S, (&M)[3] = f.M;
    Box b;
    for (int i = 0; i < 3; ++i) b.lo[i] = static_cast<float>(p.lo[i]) * 0.001f, b.hi[i] = static_cast<float>(p.hi[i]) * 0.001f;
    const float* lo = b.lo; const float* hi = b.hi;
    const float wx = Cl(R.hw() / D.hw(), 0.6f, 1.6f), sl = static_cast<float>(p.slope) * 0.001f;
    const auto all = [&](float v) { S[0] = S[1] = S[2] = v; };
    const bool gun = In(s, 0xF77D2A3Eu, 0x9A9019BCu, 0xC057654Au, 0xAE14C0C5u);
    const Panel* pn = nullptr;
    for (const Panel& q : kPanel) if (q.slot == s) pn = &q;
    if (pn) {
        const int n = pn->reg;
        const bool hard = n == BON || n == BOOT || n == WL || n == WR || n == GRI;
        Box a, t;
        const bool ownR = R.own(p.slot, t);
        if (!ownR) t = R.reg(n);
        if (!D.own(p.slot, a)) a = hard ? b : D.reg(n);
        if (hard) a = b;
        for (int i = 0; i < 3; ++i) { const float da = a.hi[i] - a.lo[i], db = t.hi[i] - t.lo[i]; S[i] = Cl(da > 0.02f ? db / da : 1.0f, 0.45f, 2.2f); }
        if (n == BON || n == BOOT) S[1] = Cl(S[1], 0.6f, 1.0f);
        if (n == MIR) S[0] = Cl(wx, 0.7f, 1.4f), S[1] = S[2] = Cl(S[0], 0.8f, 1.2f);
        else if (n == GRI) S[1] = Cl(S[1], 0.25f, 1.25f), S[2] = 1.0f;
        else if (In(static_cast<unsigned>(n), SPL + 0u, CAN + 0u, DIF + 0u, BAR + 0u, SKID + 0u, BF + 0u, BR + 0u)) S[0] = Cl(hi[0] - lo[0] < 1.2f * D.hw() ? wx : S[0], 0.6f, 1.6f), S[1] = Cl(S[1], 0.75f, 1.3f), S[2] = Cl(wx, 0.75f, 1.3f);
        else if (n == SKI) S[1] = Cl(wx, 0.8f, 1.25f);
        const int e[3] = {0, pn->ey, pn->ez};
        for (int i = 0; i < 3; ++i) { const auto g = [&](const Box& q) { return e[i] == 0 ? (q.lo[i] + q.hi[i]) * 0.5f : e[i] < 0 ? q.lo[i] : q.hi[i]; }; M[i] = g(t) - S[i] * g(a); }
        if (!(n == BON || n == BOOT || n == WL || n == WR || n == GRI || n == ROOF)) M[0] = 0.0f;
        if (!ownR && (n == BF || n == BR || n == GRI)) M[2] += pn->ez < 0 ? -0.03f : 0.03f;
        if (n == BF || n == BR || n == GRI || n == BAR) {
            const float most = (pn->ez < 0 ? R.hf() : R.hr()) + (n == GRI ? 0.02f : n == BAR ? 0.22f : 0.12f), low = (pn->ez < 0 ? R.bf() : R.br()) - 0.12f;
            float h = S[1] * (hi[1] - lo[1]);
            if (most - low < 0.2f) {}
            else if (h > most - low) S[1] *= (most - low) / h, h = most - low;
            if (most - low >= 0.2f) M[1] = Cl(S[1] * lo[1] + M[1], low, std::max(low, most - h)) - S[1] * lo[1];
        }
        if (n == BON || n == BOOT) {
            const float z0 = S[2] * lo[2] + M[2], z1 = S[2] * hi[2] + M[2], zc = (z0 + z1) * 0.5f;
            f.K = Cl(R.slope(z0, z1) - sl * S[1] / S[2], -0.35f, 0.35f);
            const float q0[3] = {S[0] * lo[0] + M[0], 0, z0}, q1[3] = {S[0] * hi[0] + M[0], 0, z1};
            M[1] = R.surf(q0, q1) + 0.02f - S[1] * (hi[1] - 0.35f * std::fabs(sl) * (hi[2] - lo[2])) - f.K * zc;
        }
    } else if (s == 0x8CB81681u) {
        S[0] = wx, S[1] = S[2] = Cl(wx, 0.8f, 1.25f);
        const bool roof = (lo[2] + hi[2]) * 0.5f < D.zr() - 1.2f && lo[1] > D.bot() + 0.7f * (D.top() - D.bot());
        float rr = 0, dr = 0;
        const bool bed = R.rail(rr), dbed = D.rail(dr);
        if (roof || (!bed && (R.zr() - R.r1() < 0.75f || R.bare()))) M[2] = R.r1() + (roof ? 0.0f : 0.08f) - S[2] * (roof ? D.r1() : hi[2]), Onto(p, s, b, D, R, f);
        else {
            M[2] = R.zr() - S[2] * D.zr();
            M[2] += std::max(0.0f, std::min(R.r1() - 0.15f, R.zr() - 0.9f) - (S[2] * (lo[2] + hi[2]) * 0.5f + M[2]));
            if (!bed && !dbed) Onto(p, s, b, D, R, f);
            else {
                const float gap = Cl(lo[1] - (dbed ? dr : D.surf(lo, hi)), -0.02f, 0.12f), q0[3] = {S[0] * lo[0] + M[0], 0, S[2] * lo[2] + M[2]}, q1[3] = {S[0] * hi[0] + M[0], 0, S[2] * hi[2] + M[2]};
                M[1] = (bed ? rr : R.surf(q0, q1)) + gap * S[1] - S[1] * lo[1];
            }
        }
    } else if (RoofGun(p.id)) {
        const float w = std::max(hi[0] - lo[0], hi[2] - lo[2]);
        const float q = std::min(s != 0xC057654Au ? Cl(1.9f * R.rw() / (hi[0] - lo[0]), 0.45f, 1.15f) : 1.0f, Cl(1.5f * (R.r1() - R.r0()) / (hi[2] - lo[2]), 0.45f, 1.15f)), zc = (R.r0() + R.r1()) * 0.5f, h = 0.25f * q * w;
        all(q), M[0] = -q * (lo[0] + hi[0]) * 0.5f, M[2] = zc - q * (lo[2] + hi[2]) * 0.5f;
        const float q0[3] = {-0.3f, 0, zc - h}, q1[3] = {0.3f, 0, zc + h};
        M[1] = R.surf(q0, q1) + 0.01f - q * sl;
        return f;
    } else if (p.id == 0x42DEF39Bu) {
        const float q = 0.7f;
        all(q), M[2] = R.zf() + 0.1f - q * hi[2] + 0.25f * q * (hi[2] - lo[2]), M[1] = R.bf() + 0.5f * (R.hf() - R.bf()) - q * (lo[1] + hi[1]) * 0.5f;
        return f;
    } else if (gun || (In(s, 0xA44B452Au, 0xFF4FB4A6u, 0x707A6C65u, 0x253270ABu) && lo[1] > D.bot() + 0.6f * (D.top() - D.bot()) && D.r0() - 0.5f < (lo[2] + hi[2]) * 0.5f && (lo[2] + hi[2]) * 0.5f < D.r1() + 0.5f)) {
        const float inn = static_cast<float>(p.inner) * 0.001f;
        if (s != 0xF77D2A3Eu && gun && p.inner >= 0) {
            const float q = Cl(2.0f * R.hw() / 3.2f, 0.55f, 0.8f);
            all(q), S[0] = inn > 0.35f ? Cl(0.93f * R.hw() / inn, 0.3f, 1.6f) : Cl(1.75f * R.hw() / std::max(std::fabs(lo[0]), hi[0]), 0.3f, 1.2f);
            S[0] = std::min(S[0], (R.hw() + 0.85f) / std::max(std::fabs(lo[0]), hi[0]));
            M[2] = R.af() + 0.75f - q * (lo[2] + hi[2]) * 0.5f, M[1] = R.bot() + 0.42f * (R.top() - R.bot()) - q * (lo[1] + hi[1]) * 0.5f;
        } else {
            const float dl = D.r1() - D.r0(), rl = R.r1() - R.r0(), zc = (lo[2] + hi[2]) * 0.5f, t = (zc - (D.r0() + D.r1()) * 0.5f) / dl;
            S[0] = Cl(R.rw() / D.rw(), 0.65f, 1.5f), S[2] = hi[2] - lo[2] > 0.5f * dl ? Cl(rl / dl, 0.55f, 1.6f) : Cl(S[0], 0.7f, 1.4f), S[1] = Cl(S[0], 0.8f, 1.25f);
            M[2] = (R.r0() + R.r1()) * 0.5f + Cl(t, -1.5f, 1.5f) * rl - S[2] * zc, Onto(p, s, b, D, R, f);
        }
    } else if (In(s, 0xF977AF0Du, 0x75705483u, 0x216993EAu, 0xD628C6ADu) && D.seated() && R.seated()) {
        const float ds[3] = {0, D.f(16), D.f(17)}, rs[3] = {0, R.f(16), R.f(17)};
        if (s == 0xF977AF0Du) S[0] = Cl(R.f(18) / D.f(18), 0.75f, 1.25f), S[1] = S[2] = 1.0f;
        else S[0] = Cl(R.hw() / D.hw(), 0.7f, 1.4f), S[1] = Cl((R.top() - rs[1]) / std::max(0.3f, D.top() - ds[1]), 0.7f, 1.35f), S[2] = Cl((R.r1() - R.r0() + 0.6f) / (D.r1() - D.r0() + 0.6f), 0.6f, 1.4f);
        for (int i = 1; i < 3; ++i) M[i] = rs[i] - S[i] * ds[i];
    } else {
        const std::int16_t* db = p.mounts[0] == 255 ? nullptr : D.bone(p.mounts[0]);
        const std::int16_t* rb = p.mounts[0] == 255 ? nullptr : R.bone(p.mounts[0]);
        if (db && rb) {
            all(Cl(wx, 0.8f, 1.25f));
            for (int i = 0; i < 3; ++i) M[i] = static_cast<float>(rb[i]) * 0.001f - S[i] * static_cast<float>(db[i]) * 0.001f;
            bool every = p.mounts[1] != 255;
            for (int i = 1; i < 4 && every && p.mounts[i] != 255; ++i) every = D.bone(p.mounts[i]) && R.bone(p.mounts[i]);
            if (every) M[0] = 0.0f;
        } else {
            const float zc = (lo[2] + hi[2]) * 0.5f, q = Cl(wx, 0.75f, 1.35f);
            all(q);
            if (zc > D.ar() - 0.2f) M[2] = R.zr() - q * D.zr(), M[1] = R.br() - q * D.br();
            else if (zc < D.af() + 0.2f) M[2] = R.zf() - q * D.zf(), M[1] = R.bf() - q * D.bf();
            else M[2] = R.af() + (zc - D.af()) / (D.ar() - D.af()) * (R.ar() - R.af()) - q * zc, M[1] = R.bm() - q * D.bm();
            if (In(s, 0xBA5DEDEEu, 0x86795AFCu, 0x626A2997u, 0x3F7F3587u) && lo[1] > D.surf(lo, hi) - 0.35f * (D.top() - D.bot())) Onto(p, s, b, D, R, f);
        }
    }
    if (In(s, 0x2012E970u, 0x8D608FF1u, 0x11E06EADu, 0x80116E55u) && (lo[2] + hi[2]) * 0.5f > D.ar() - 0.5f) M[1] += std::max(0.0f, R.br() + 0.04f - (S[1] * hi[1] + M[1]));
    float a[3], e[3], c[3];
    for (int i = 0; i < 3; ++i) a[i] = S[i] * lo[i] + M[i], e[i] = S[i] * hi[i] + M[i], c[i] = (a[i] + e[i]) * 0.5f;
    if (std::fabs(c[0]) > R.hw()) M[0] += (c[0] > 0 ? R.hw() : -R.hw()) - c[0];
    if (c[2] < R.zf() - 0.4f) M[2] += R.zf() - 0.4f - c[2];
    if (c[2] > R.zr() + 0.9f) M[2] += R.zr() + 0.9f - c[2];
    if (a[1] + f.K * c[2] > R.top() + 0.05f) M[1] -= a[1] + f.K * c[2] - R.top() - 0.05f;
    if (e[1] + f.K * c[2] < R.bot() - 0.05f) M[1] += R.bot() - 0.05f - e[1] - f.K * c[2];
    Snap(p, car, f);
    return f;
}
struct Fix { float n[3][3], t[3]; };
inline Fix Turn(const Part& p, const Fit& f, int car, int mount, bool hung, float yaw) {
    const Car D(p.donor), R(car);
    const std::int16_t* db = mount < 0 ? nullptr : D.bone(mount);
    float B[3] = {};
    if (db) for (int i = 0; i < 3; ++i) B[i] = static_cast<float>(db[i]) * 0.001f;
    float A[3][3] = {{f.S[0], 0, 0}, {0, f.S[1], f.K * f.S[2]}, {0, 0, f.S[2]}}, v[3] = {f.S[0] * B[0] + f.M[0], 0, f.S[2] * B[2] + f.M[2]};
    v[1] = f.S[1] * B[1] + f.M[1] + f.K * v[2];
    if (yaw != 0.0f) {
        const float cx = f.S[0] * (p.lo[0] + p.hi[0]) * 0.0005f + f.M[0], cz = f.S[2] * (p.lo[2] + p.hi[2]) * 0.0005f + f.M[2], c = std::cos(yaw), s = std::sin(yaw);
        const auto spin = [&](float& x, float& z) { const float x0 = x; x = c * x0 + s * z, z = -s * x0 + c * z; };
        for (int k = 0; k < 3; ++k) spin(A[0][k], A[2][k]);
        v[0] -= cx, v[2] -= cz, spin(v[0], v[2]), v[0] += cx, v[2] += cz;
    }
    const std::int16_t* rb = hung && mount >= 0 ? R.bone(mount) : nullptr;
    if (rb) {
        for (int i = 0; i < 3; ++i) v[i] -= static_cast<float>(rb[i]) * 0.001f;
        if (rb[3] >= 0) {
            const float* w = kBoneR + rb[3] * 9;
            float A2[3][3], v2[3];
            for (int i = 0; i < 3; ++i) { v2[i] = w[i] * v[0] + w[3 + i] * v[1] + w[6 + i] * v[2]; for (int k = 0; k < 3; ++k) A2[i][k] = w[i] * A[0][k] + w[3 + i] * A[1][k] + w[6 + i] * A[2][k]; }
            std::memcpy(A, A2, sizeof(A)), std::memcpy(v, v2, sizeof(v));
        }
    }
    static constexpr int ax[3] = {0, 2, 1};
    static constexpr float sg[3] = {1, -1, 1};
    Fix o;
    for (int j = 0; j < 3; ++j) { o.t[j] = sg[j] * v[ax[j]]; for (int i = 0; i < 3; ++i) o.n[j][i] = sg[j] * sg[i] * A[ax[j]][ax[i]]; }
    return o;
}
inline void Apply(const Fix& x, float* m) {
    float r[4][3] = {};
    for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j) for (int k = 0; k < 3; ++k) r[i][k] += x.n[j][i] * m[j * 4 + k];
    for (int k = 0; k < 3; ++k) r[3][k] = m[12 + k] + x.t[0] * m[k] + x.t[1] * m[4 + k] + x.t[2] * m[8 + k];
    for (int i = 0; i < 4; ++i) for (int k = 0; k < 3; ++k) m[i * 4 + k] = r[i][k];
}
}
