#pragma once
#include "census.h"

#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace shvi::nativedb {

struct IdaRow {
    std::uint32_t rva = 0;
    std::uint64_t id = 0;
    std::optional<std::uint32_t> size;
    std::optional<bool> lock;
    std::vector<std::optional<std::uint32_t>> callees;
    bool x = false;
};

struct DumpRow {
    std::uint64_t id = 0;
    std::uint32_t rva = 0;
};

struct CompareResult {
    std::map<std::string, std::vector<std::string>> byCategory;
    std::size_t unexplained = 0;
    std::size_t failures = 0;
};

const std::vector<std::string>& CompareCategories();

std::optional<Census> ParseCensusTsv(std::string_view text, std::string* err);
std::optional<std::vector<IdaRow>> ParseIdaCensus(std::string_view text, std::string* err);
std::optional<std::vector<DumpRow>> ParseDumpTable(std::string_view text, std::string* err);

CompareResult CompareCensus(const Census& ours, const std::vector<IdaRow>& ida, const std::vector<DumpRow>& dump);
std::string FormatCompareMd(const CompareResult& r);

}
