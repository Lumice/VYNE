#pragma once
#include <windows.h>

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace shvi::pe {

struct Region {
    std::uintptr_t begin = 0;
    std::size_t size = 0;
    bool Contains(std::uintptr_t p, std::size_t n = 1) const {
        return p >= begin && n <= size && p - begin <= size - n;
    }
};

struct Section {
    std::string name;
    Region range;
    std::uint32_t characteristics = 0;
    bool Executable() const { return (characteristics & IMAGE_SCN_MEM_EXECUTE) != 0; }
};

struct Module {
    Region image;
    std::vector<Section> sections;

    static std::optional<Module> FromLoaded(HMODULE mod);
    static std::optional<Module> FromRange(std::uintptr_t base, std::size_t size);
    std::vector<Region> ExecutableRegions() const;
};

struct MappedImage {
    Module module;
    std::uintptr_t preferredBase = 0;
    std::uint32_t timeDateStamp = 0;
    std::uint32_t entryRva = 0;
    bool relocated = false;

    bool MakeExecutable();
    std::uintptr_t FromPreferred(std::uintptr_t va) const {
        return va - preferredBase + module.image.begin;
    }

    struct Free { void operator()(void* p) const; };
    std::unique_ptr<void, Free> memory;
};
std::optional<MappedImage> MapImageFile(const std::wstring& path, std::string* error);

struct FileVersion {
    std::uint16_t major = 0, minor = 0, build = 0, revision = 0;
    std::string ToString() const;
};
std::optional<FileVersion> GetModuleVersion(HMODULE mod);

class ImageFile {
public:
    bool Load(const std::wstring& path, std::string* error);
    std::uint16_t Machine() const { return machine_; }
    std::vector<std::string> Imports() const;
    std::vector<std::string> DelayImports() const;
    std::vector<std::string> ExportNames() const;

private:
    std::optional<std::size_t> RvaToOffset(std::uint32_t rva) const;
    std::string StringAtRva(std::uint32_t rva) const;
    const IMAGE_DATA_DIRECTORY* Directory(int index) const;

    std::vector<std::uint8_t> data_;
    std::uint16_t machine_ = 0;
    std::size_t sectionsOffset_ = 0;
    std::uint16_t sectionCount_ = 0;
    std::size_t dirOffset_ = 0;
    std::uint32_t dirCount_ = 0;
};

}
