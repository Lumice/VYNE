#pragma once
#include <cstdint>
#include <string_view>

namespace shvi {

constexpr std::uint32_t Joaat(std::string_view s) {
    std::size_t i = 0;
    bool quoted = !s.empty() && s[0] == '"';
    if (quoted) i = 1;
    std::uint32_t h = 0;
    for (; i < s.size(); ++i) {
        char c = s[i];
        if (quoted && c == '"') break;
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
        else if (c == '\\') c = '/';
        h += static_cast<std::uint8_t>(c);
        h += h << 10;
        h ^= h >> 6;
    }
    h += h << 3;
    h ^= h >> 11;
    h += h << 15;
    return h;
}

static_assert(Joaat("adder") == 0xB779A091u);
static_assert(Joaat("a\\b") == Joaat("a/b"));

}
