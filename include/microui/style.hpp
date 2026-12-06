#pragma once

#include <array>

#include "microui/common.hpp"

namespace microui {

class Style {
public:
    Font font = nullptr;
    Vec2 size{68, 10};
    int padding = 5;
    int spacing = 4;
    int indent = 24;
    int titleHeight = 24;
    int scrollbarSize = 12;
    int thumbSize = 8;

    std::array<Color, ColorCount> colors{
        Color{230, 230, 230, 255},  // Text
        Color{25, 25, 25, 255},     // Border
        Color{50, 50, 50, 255},     // WindowBg
        Color{25, 25, 25, 255},     // TitleBg
        Color{240, 240, 240, 255},  // TitleText
        Color{0, 0, 0, 0},          // PanelBg
        Color{75, 75, 75, 255},     // Button
        Color{95, 95, 95, 255},     // ButtonHover
        Color{115, 115, 115, 255},  // ButtonFocus
        Color{30, 30, 30, 255},     // Base
        Color{35, 35, 35, 255},     // BaseHover
        Color{40, 40, 40, 255},     // BaseFocus
        Color{43, 43, 43, 255},     // ScrollBase
        Color{30, 30, 30, 255},     // ScrollThumb
    };

    [[nodiscard]] static constexpr Style makeDefault() noexcept { return Style{}; }

    [[nodiscard]] constexpr Color& color(ColorId id) noexcept {
        return colors[colorIndex(id)];
    }

    [[nodiscard]] constexpr const Color& color(ColorId id) const noexcept {
        return colors[colorIndex(id)];
    }
};

}  // namespace microui
