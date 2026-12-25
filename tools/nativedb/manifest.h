#pragma once
#include "census.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace shvi::nativedb {

struct InputRec {
    std::string role, name, sha256;
    std::uint64_t size = 0;
    std::string pin;
};

struct OutputRec {
    std::string path, sha256;
    std::uint64_t size = 0;
};

struct BuildInfo {
    std::uint32_t key = 0;
    std::uint16_t machine = 0;
    std::uint32_t imageSize = 0;
    std::uint32_t handlers = 0;
    std::optional<LockInfo> lock;
};

std::string FormatManifest(const BuildInfo& b, std::vector<InputRec> inputs, std::vector<OutputRec> outputs);

std::string Utf8Basename(const std::wstring& path);

bool WriteFileAtomic(const std::wstring& path, const std::string& bytes);

}
