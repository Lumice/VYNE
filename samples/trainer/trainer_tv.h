#pragma once
#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <vector>
namespace tvplay {
struct Shared {
    std::mutex m;
    std::vector<std::uint8_t> px;
    int w = 0, h = 0;
    std::uint64_t ver = 0;
    std::atomic<bool> stop{false};
    std::atomic<int> state{0};
    std::atomic<float> volume{1.0f};
    std::string url, err;
};
void Run(std::shared_ptr<Shared> s);
}
