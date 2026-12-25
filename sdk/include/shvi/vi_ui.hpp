#pragma once
#include "shvi.hpp"
#include "ui.hpp"

#include <cstdint>

namespace shvi::vi {

namespace engine {
inline constexpr std::uint64_t UI_DRAW_RECT = sdk::EngineHash("UI_DRAW_RECT");
inline constexpr std::uint64_t UI_DRAW_TEXT = sdk::EngineHash("UI_DRAW_TEXT");
inline constexpr std::uint64_t UI_DRAW_RRECT = sdk::EngineHash("UI_DRAW_RRECT");
inline constexpr std::uint64_t UI_DISABLE_MENU_CONTROLS = sdk::EngineHash("UI_DISABLE_MENU_CONTROLS");
}

constexpr std::uint32_t PackRgba(const ui::Color& c) {
    return (std::uint32_t(c.r) << 24) | (std::uint32_t(c.g) << 16) | (std::uint32_t(c.b) << 8) | std::uint32_t(c.a);
}

class EngineBackend final : public ui::Backend {
public:
    void Draw(const ui::DrawCmd& c) override {
        if (c.kind == ui::DrawCmd::RoundRect) {
            invoke<void>(engine::UI_DRAW_RRECT, c.x, c.y, c.w, c.h, PackRgba(c.color), PackRgba(c.color2), c.radius, c.thickness);
            return;
        }
        if (c.kind == ui::DrawCmd::Rect) {
            invoke<void>(engine::UI_DRAW_RECT, c.x, c.y, c.w, c.h, PackRgba(c.color));
            return;
        }
        int align = c.align == ui::Align::Left ? 0 : c.align == ui::Align::Center ? 1 : 2;
        invoke<void>(engine::UI_DRAW_TEXT, c.text.c_str(), c.x, c.y, c.scale, c.font, PackRgba(c.color), align);
    }
};

inline void DisableMenuControls() { invoke<void>(engine::UI_DISABLE_MENU_CONTROLS); }

}
