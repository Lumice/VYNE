#pragma once
#include "pe.h"

#include <cstdint>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace shvi::scan {

using pe::Region;

struct Pattern {
    std::vector<std::uint8_t> bytes;
    std::vector<std::uint8_t> mask;
    static std::optional<Pattern> Parse(std::string_view ida);
    std::size_t size() const { return bytes.size(); }
};

std::vector<std::uintptr_t> FindAll(const Pattern& p, std::span<const Region> regions,
                                    std::size_t maxHits = 8);

enum class OpKind { Add, Rip, Deref, ReadI32 };
struct Op {
    OpKind kind;
    std::int32_t value = 0;
};
constexpr Op Add(std::int32_t n) { return {OpKind::Add, n}; }
constexpr Op Rip(std::int32_t trailing = 0) { return {OpKind::Rip, trailing}; }
constexpr Op Deref() { return {OpKind::Deref}; }
constexpr Op ReadI32() { return {OpKind::ReadI32}; }

struct Candidate {
    std::string_view pattern;
    std::vector<Op> ops;
    std::string_view note;
};

struct Target {
    std::string_view name;
    std::vector<Candidate> candidates;
    bool required = true;
    std::function<bool(std::uintptr_t)> validate;
};

struct Hit {
    std::uintptr_t value = 0;
    int candidate = -1;
};

class Scanner {
public:
    Scanner(Region image, std::vector<Region> code) : image_(image), code_(std::move(code)) {}
    explicit Scanner(const pe::Module& m) : Scanner(m.image, m.ExecutableRegions()) {}

    std::optional<Hit> Resolve(const Target& t, std::string* log = nullptr) const;

private:
    std::optional<std::uintptr_t> Apply(std::uintptr_t at, const std::vector<Op>& ops, bool* isValue) const;
    Region image_;
    std::vector<Region> code_;
};

struct Report {
    std::unordered_map<std::string, Hit> hits;
    std::vector<std::string> missingRequired;
    std::string log;
    bool Ok() const { return missingRequired.empty(); }
    std::uintptr_t Get(std::string_view name) const {
        auto it = hits.find(std::string(name));
        return it == hits.end() ? 0 : it->second.value;
    }
};

Report ResolveAll(const Scanner& s, std::span<const Target> targets);

}
