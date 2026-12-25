#pragma once
#include <cstdint>
#include <string>

namespace shvi::probes {

bool StringHashMatchesJoaat(std::uintptr_t fn, std::string* why);

bool CallStringHash(std::uintptr_t fn, const char* s, std::uint32_t* out);

}
