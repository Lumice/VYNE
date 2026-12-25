#pragma once
#include "image.h"

#include <cstdint>
#include <string>
#include <vector>

namespace shvi::nativedb {

struct RuntimeFn {
    std::uint32_t begin = 0, end = 0, unwind = 0;
    std::uint32_t primary = 0;
};

struct PdataResult {
    std::vector<RuntimeFn> fns;
    std::string error;
};

PdataResult ReadPdata(const ImageView& img);
const RuntimeFn* FindContaining(const std::vector<RuntimeFn>& fns, std::uint32_t rva);
std::vector<const RuntimeFn*> ChunksOf(const std::vector<RuntimeFn>& fns, std::uint32_t primary);

}
