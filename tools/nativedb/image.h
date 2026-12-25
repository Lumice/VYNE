#pragma once
#include "core/pe.h"

#include <array>
#include <cstdint>
#include <vector>

namespace shvi::nativedb {

struct ImageView {
    const std::uint8_t* base = nullptr;
    std::uint32_t size = 0;
    std::uint32_t timeDateStamp = 0;
    std::uint16_t machine = 0;
    std::vector<pe::Section> sections;
    std::array<IMAGE_DATA_DIRECTORY, IMAGE_NUMBEROF_DIRECTORY_ENTRIES> dirs{};
    bool pe32plus = false;

    const pe::Section* SectionOf(std::uint32_t rva) const;
    bool Readable(std::uint32_t rva, std::uint32_t n) const;
    bool Executable(std::uint32_t rva) const;
    std::uint32_t Avail(std::uint32_t rva) const;
    const std::uint8_t* At(std::uint32_t rva) const { return base + rva; }
};

ImageView ViewOf(const pe::MappedImage& m);
ImageView ViewOfBytes(const std::uint8_t* mapped, std::uint32_t size);

}
