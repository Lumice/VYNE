#pragma once
#include "image.h"
#include "pdata.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace shvi::nativedb {

struct Range { std::uint32_t begin = 0, end = 0; };

struct Handler {
    std::uint32_t rva = 0;
    std::uint32_t cmpRva = 0;
    std::uint64_t id = 0;
    std::uint32_t size = 0;
    std::vector<Range> code;
    std::string flags;
};

struct HandlerScan {
    std::vector<Handler> handlers;
    std::string error;
    std::vector<std::string> notes;
};

HandlerScan FindHandlers(const ImageView& img, const std::vector<RuntimeFn>& pdata);

}

namespace shvi::nativedb {

struct LockInfo {
    std::uint32_t global = 0, acquire = 0, release = 0;
    std::uint32_t votes = 0, voters = 0;
};

struct CensusRow {
    Handler h;
    bool lock = false;
    std::vector<std::optional<std::uint32_t>> callees;
};

struct Census {
    std::vector<CensusRow> rows;
    LockInfo lock;
    std::vector<std::string> notes;
};

std::optional<Census> RunCensus(const ImageView& img, std::string* err);
std::string FormatCensusTsv(const Census& c);

}
