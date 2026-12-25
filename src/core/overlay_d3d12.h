#pragma once
#include "overlay_drawlist.h"

#include <cstdint>

struct IDXGISwapChain3;
struct ID3D12Device;
struct ID3D12CommandQueue;
struct ID3D12GraphicsCommandList;

namespace shvi::overlay {

inline constexpr float kTextScale = 0.06f;

enum class QueueSource { None, Creation, ExecuteFallback };

struct Status {
    bool attached;
    QueueSource source;
    std::uint64_t frames;
    std::uint32_t width, height, format;
    bool disabled;
};

bool Install(DrawList* list);
Status GetStatus();

struct PresentContext {
    std::uint32_t width, height, format, backBufferIndex;
    IDXGISwapChain3* swapChain;
    ID3D12Device* device;
    ID3D12CommandQueue* queue;
    ID3D12GraphicsCommandList* list;
};
using PresentFn = void (*)(const PresentContext&, void* user);
int RegisterPresent(PresentFn fn, void* user);
int UnregisterPresent(PresentFn fn, void* user);

void SetTestPattern(bool on);

void SetEnabled(bool on);

inline constexpr std::uint32_t kStaleFrameMs = 500;

namespace testing {
void FaultNextFrame();
}

struct Slots {
    int scPresent, scPresent1, scResizeBuffers, scResizeBuffers1, fCreateSwapChain, fCreateForHwnd,
        fCreateForCoreWindow, fCreateForComposition, qExecuteCommandLists;
};
Slots VtableSlots();

}
