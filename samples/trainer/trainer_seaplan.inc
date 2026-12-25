#pragma once
#include <cstring>
#include <vector>
namespace seaplan {
struct Quad { short x0, y0, x1, y1; unsigned char alpha[8]; float slope, base, z; unsigned char tri, pad[11], ocean, flags, end[2]; };
struct Cell { float lo, hi; short count, first; };
static_assert(sizeof(Quad) == 44 && sizeof(Cell) == 12, "the game's water table layout");
constexpr int kX = 60, kY = 68, kCells = kX * kY;
constexpr float kLow = 0.35f;

inline Quad Whole(const Quad& like, int cell) {
    Quad q = like;
    q.x0 = static_cast<short>(cell / kY * 512 - 19456), q.y0 = static_cast<short>(cell % kY * 512 - 17408);
    q.x1 = static_cast<short>(q.x0 + 512), q.y1 = static_cast<short>(q.y0 + 512);
    q.slope = q.base = 0;
    return q;
}
inline int Flood(Quad* q, int n, Cell* g) {
    std::vector<unsigned char> used(static_cast<std::size_t>(n > 0 ? n : 0), 0);
    const Quad* like = nullptr;
    for (int c = 0; c < kCells; ++c) {
        if (g[c].count < 0 || (g[c].count > 0 && (g[c].first < 0 || g[c].first + g[c].count > n))) return 0;
        for (int k = 0; k < g[c].count; ++k) {
            const Quad& p = q[g[c].first + k];
            if (used[static_cast<std::size_t>(g[c].first + k)]++) return 0;
            const Quad w = Whole(p, c);
            if (p.x0 < w.x0 || p.y0 < w.y0 || p.x1 > w.x1 || p.y1 > w.y1) return 0;
            if (!like && !p.tri && p.ocean == 1 && !(p.flags & 0x0A) && p.z < kLow && !std::memcmp(&p, &w, 8)) like = &p;
        }
    }
    if (!like) return 0;
    const Quad sea = *like;
    struct Run { int first, len; };
    std::vector<Run> spare;
    std::vector<int> wait;
    int whole = 0;
    for (int c = 0; c < kCells; ++c) {
        const Quad w = Whole(sea, c);
        std::vector<Quad> high;
        bool done = false;
        for (int k = 0; k < g[c].count; ++k) {
            const Quad& p = q[g[c].first + k];
            if (p.z >= kLow) high.push_back(p);
            else if (!p.tri && !std::memcmp(&p, &w, 8)) done = true;
        }
        if (done) { ++whole; continue; }
        const int need = static_cast<int>(high.size()) + 1;
        if (need > g[c].count) { wait.push_back(c); continue; }
        for (int k = 0; k < g[c].count; ++k) q[g[c].first + k] = k < need - 1 ? high[static_cast<std::size_t>(k)] : w;
        if (g[c].count > need) spare.push_back({g[c].first + need, g[c].count - need});
        g[c].count = static_cast<short>(need), g[c].lo = w.z;
        if (g[c].hi < w.z) g[c].hi = w.z;
        ++whole;
    }
    for (int c : wait) {
        const int have = g[c].count, need = have + 1;
        Run* best = nullptr;
        for (Run& r : spare) if (r.len >= need && (!best || r.len < best->len)) best = &r;
        if (!best) continue;
        const Quad w = Whole(sea, c);
        const int at = best->first, old = g[c].first;
        for (int k = 0; k < have; ++k) q[at + k] = q[old + k], q[old + k] = w;
        q[at + have] = w;
        best->first += need, best->len -= need;
        if (have) spare.push_back({old, have});
        g[c].hi = have && g[c].hi > w.z ? g[c].hi : w.z;
        g[c].lo = w.z, g[c].first = static_cast<short>(at), g[c].count = static_cast<short>(need);
        ++whole;
    }
    return whole;
}
}
