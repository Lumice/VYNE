#pragma once
#include <cstddef>
#include <vector>
namespace pedmesh {
using ReadFn = bool (*)(void* dst, unsigned long long src, std::size_t n);
void SetReader(ReadFn fn);
struct View { float m[12]; };
bool FitView(const float (*world)[3], const float (*screen)[2], int n, const float cam[3], const float right[3], const float fwd[3], const float up[3], View& out);
struct Span { float x, y, w, h; };
int Prepare(unsigned long long ped, unsigned long long skeleton);
void Begin();
bool Add(unsigned long long ped, unsigned long long skeleton, const float ent[12], const View& v, float dist);
void End(std::vector<Span>& out);
void Stop();
struct Stats { int models, waiting, failed; };
Stats Now();
}
