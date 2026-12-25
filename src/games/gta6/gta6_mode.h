#pragma once
#include "core/online_guard.h"

#include <array>
#include <cstdint>

namespace shvi::gta6 {

inline constexpr std::uint32_t kDefaultGameMode = 0x31B22B23;
inline constexpr std::uint32_t kStoryMode = 0x5B5EEFFE;
inline constexpr std::uint32_t kStoryModeDefault = 0xFF2E93E0;
inline constexpr std::array<std::uint32_t, 5> kOtherContentModes = {0x609AE393, 0x62C09CC6, 0x8D3A6A32,
                                                                     0xA4F76795, 0xC4986FCD};
inline constexpr std::uint32_t kModeCurrentOffset = 0x40;
inline constexpr std::uint32_t kModeRequestedOffset = 0x48;

constexpr bool IsOtherContent(std::uint32_t m) {
    for (auto o : kOtherContentModes)
        if (o == m) return true;
    return false;
}

constexpr GameMode ClassifyMode(bool haveObject, std::uint32_t current, std::uint32_t requested) {
    if (!haveObject || current == 0 || current == kDefaultGameMode) return GameMode::Unknown;
    if (IsOtherContent(current) || IsOtherContent(requested)) return GameMode::Transition;
    if (current == kStoryMode && requested == kStoryMode) return GameMode::Offline;
    if (current == kStoryModeDefault && requested == kStoryModeDefault) return GameMode::Offline;
    return GameMode::Unknown;
}

class TickGate {
public:
    explicit TickGate(std::uint64_t minSpacingUs, std::uint64_t repinAfterUs = 250000)
        : spacing_(minSpacingUs), repin_(repinAfterUs) {}
    bool Allow(std::uint32_t threadId, std::uint64_t nowUs) {
        if (!pinned_) {
            pinned_ = true;
            thread_ = threadId;
        } else if (threadId != thread_) {
            if (nowUs - last_ < repin_) return false;
            thread_ = threadId;
            ++repins_;
        } else if (nowUs - last_ < spacing_) {
            return false;
        }
        last_ = nowUs;
        return true;
    }
    std::uint32_t Thread() const { return thread_; }
    std::uint64_t Repins() const { return repins_; }

private:
    std::uint64_t spacing_;
    std::uint64_t repin_;
    std::uint64_t repins_ = 0;
    std::uint64_t last_ = 0;
    std::uint32_t thread_ = 0;
    bool pinned_ = false;
};

}
