#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_set>

namespace shvi {

class Denylist {
public:
    std::size_t Parse(std::string_view text, std::size_t* badLines = nullptr);
    bool LoadFile(const std::wstring& path, std::size_t* badLines = nullptr);
    void Add(std::uint64_t hash) { set_.insert(hash); }
    bool Contains(std::uint64_t hash) const { return set_.count(hash) != 0; }
    std::size_t size() const { return set_.size(); }

private:
    std::unordered_set<std::uint64_t> set_;
};

}
