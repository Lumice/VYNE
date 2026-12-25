#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace shvi {

class TrampolineAllocator {
public:
    static constexpr std::uint64_t kWindow = 0x1'0000'0000ull;

    explicit TrampolineAllocator(std::uintptr_t base) : base_(base) {}
    TrampolineAllocator(const TrampolineAllocator&) = delete;
    TrampolineAllocator& operator=(const TrampolineAllocator&) = delete;
    ~TrampolineAllocator();

    void* Allocate(std::size_t size);
    std::optional<std::uint32_t> OffsetOf(const void* p) const;
    bool InRange(const void* p, std::size_t size = 1) const;
    std::uintptr_t Base() const { return base_; }
    std::size_t BlockCount() const { return blocks_.size(); }

private:
    struct Block {
        std::uintptr_t begin;
        std::size_t size, used;
    };
    void* NewBlock(std::size_t minSize);

    std::uintptr_t base_;
    std::vector<Block> blocks_;
};

}
