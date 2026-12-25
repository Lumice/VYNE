#pragma once
#include <atomic>
#include <cstdint>
#include <deque>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace webplay {
inline constexpr int kW = 540, kH = 960;
struct Cmd {
    enum Kind { Navigate, Script, Back, Forward, Reload } kind = Navigate;
    std::string text;
};
struct Shared {
    std::mutex m;
    std::vector<std::uint8_t> px;
    std::uint64_t ver = 0;
    std::deque<Cmd> cmds;
    std::string url, title, err, dataDir;
    std::atomic<bool> stop{false};
    std::atomic<int> state{0};
};
void Run(std::shared_ptr<Shared> s);
inline void Push(Shared& s, Cmd::Kind k, std::string text = {}) {
    std::lock_guard<std::mutex> g(s.m);
    if (s.cmds.size() < 64) s.cmds.push_back({k, std::move(text)});
}
}
