#pragma once
#include "game_profile.h"
#include "pe.h"
#include "shvi/shvi.h"

#include <windows.h>

#include <cstdint>
#include <string>
#include <string_view>

namespace shvi {

struct VictoryTitleInfo {
    std::uint32_t struct_size;
    std::uint32_t version;
    void* image_base;
    std::uint64_t image_size;
    const wchar_t* exe_path;
};
static_assert(sizeof(VictoryTitleInfo) == 32);

inline constexpr std::uint32_t kVictoryTitleInfoVersion = 1;

inline int ValidateTitleInfo(const VictoryTitleInfo* info) {
    if (!info) return SHVI_E_INVALID_ARG;
    if (info->struct_size < sizeof(VictoryTitleInfo)) return SHVI_E_ABI_MISMATCH;
    if (info->version != kVictoryTitleInfoVersion) return SHVI_E_ABI_MISMATCH;
    if (!info->image_base || !info->exe_path || !*info->exe_path) return SHVI_E_INVALID_ARG;
    return SHVI_OK;
}

inline HostInfo HostInfoFromTitle(HMODULE base, std::wstring_view exePath, std::uint64_t imageSize = 0) {
    HostInfo h;
    h.exe = base;
    h.imageSize = imageSize;
    h.exePath.assign(exePath);
    auto slash = h.exePath.find_last_of(L"\\/");
    h.exeDir = slash == std::wstring::npos ? std::wstring() : h.exePath.substr(0, slash);
    h.dataDir = h.exeDir + L"\\shvi";
    h.exeName = slash == std::wstring::npos ? h.exePath : h.exePath.substr(slash + 1);
    if (auto v = pe::GetModuleVersion(base)) h.version = *v;
    return h;
}

}
