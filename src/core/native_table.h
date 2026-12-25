#pragma once
#include "engine_call.h"

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace shvi {

struct NativeEntry {
    std::string name;
    std::uint32_t rva = 0;
    std::uint64_t id = 0;
    int args = -1;
    std::string ret;
    std::vector<std::string> params;
    std::string confidence;
    bool deny = false;
};

struct NativeTable {
    std::uint32_t peTimestamp = 0;
    std::string exe, version;
    std::vector<NativeEntry> natives;
};

bool ParseNativeTable(std::string_view json, NativeTable* out, std::string* error, std::size_t* skipped = nullptr);
bool LoadNativeTableFile(const std::wstring& path, NativeTable* out, std::string* error);

struct NativeBindReport {
    bool refused = false;
    std::size_t bound = 0, denied = 0, idMismatch = 0, outOfImage = 0;
    std::string log;
};

using HandlerIdReader = std::function<std::optional<std::uint64_t>(std::uintptr_t)>;

NativeBindReport BindNativeTable(const NativeTable& t, std::uint32_t build, std::uintptr_t imageBase,
                                 std::size_t imageSize, const HandlerIdReader& readId, EngineTable& out);

}
