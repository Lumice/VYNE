#pragma once
#include <string>

namespace shvi::log {

void Init(const std::wstring& path);
void Write(const char* fmt, ...);

}

#define SHVI_LOG(...) ::shvi::log::Write(__VA_ARGS__)
