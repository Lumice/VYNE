#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace shvi::nativedb::test {

inline constexpr std::uint32_t kSynthTimeDateStamp = 0x5EED0001;
inline constexpr std::uint32_t kSynthLockGlobal = 0x6000;
inline constexpr std::uint32_t kSynthAcquire = 0x1000;
inline constexpr std::uint32_t kSynthRelease = 0x1010;
inline constexpr std::uint32_t kSynthC1 = 0x1020;
inline constexpr std::uint32_t kSynthC2 = 0x1030;
inline constexpr std::uint32_t kSynthC3 = 0x1900;

std::vector<std::uint8_t> BuildSynthPe();

struct SynthExpect {
    std::uint32_t rva;
    std::uint64_t id;
    bool lock;
    std::vector<std::optional<std::uint32_t>> callees;
    std::string flags;
};
const std::vector<SynthExpect>& SynthExpected();

std::uint32_t SynthSizeOf(std::uint32_t rva);

}
