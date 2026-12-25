#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>

namespace shvi {

class Crossmap {
public:
    std::size_t Parse(std::string_view text, std::size_t* bad = nullptr);
    bool LoadFile(const std::wstring& path, std::string* error = nullptr);

    std::uint64_t Map(std::uint64_t hash) const {
        auto it = map_.find(hash);
        return it == map_.end() ? hash : it->second;
    }
    std::size_t size() const { return map_.size(); }

private:
    std::unordered_map<std::uint64_t, std::uint64_t> map_;
};

}
