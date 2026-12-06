#pragma once

#include <algorithm>
#include <cstddef>
#include <initializer_list>
#include <span>
#include <vector>

#include "microui/common.hpp"
#include "microui/style.hpp"

namespace microui {

enum class NextType : unsigned char {
    None,
    Relative,
    Absolute,
};

class Layout {
public:
    Rect body{};
    Rect preset{};
    Vec2 position{};
    Vec2 size{};
    Vec2 max{};
    std::vector<int> widths{};
    int items = 0;
    int itemIndex = 0;
    int nextRow = 0;
    NextType nextType = NextType::None;
    int indent = 0;

    void reset(Rect initialBody, Vec2 scroll) {
        body = Rect{initialBody.x - scroll.x,
                    initialBody.y - scroll.y,
                    initialBody.w,
                    initialBody.h};
        preset = Rect{};
        position = Vec2{};
        size = Vec2{};
        max = Vec2{-0x1000000, -0x1000000};
        std::fill(widths.begin(), widths.end(), 0);
        if (widths.empty()) {
            widths.push_back(0);
        }
        items = 0;
        itemIndex = 0;
        nextRow = 0;
        nextType = NextType::None;
        indent = 0;
        row(1, std::span<const int>{}, 0);
    }

    void row(int itemCount, std::span<const int> rowWidths, int height) {
        const std::size_t count = static_cast<std::size_t>(std::max(itemCount, 0));
        const std::size_t copied = std::min(rowWidths.size(), count);
        if (widths.size() < count) {
            widths.resize(count, 0);
        }
        if (copied > 0) {
            std::copy_n(rowWidths.begin(), copied, widths.begin());
        }
        items = itemCount;
        position = Vec2{indent, nextRow};
        size.y = height;
        itemIndex = 0;
    }

    void row(std::initializer_list<int> rowWidths, int height = 0) {
        row(static_cast<int>(rowWidths.size()), std::span<const int>(rowWidths.begin(), rowWidths.size()), height);
    }

    void width(int value) noexcept { size.x = value; }
    void height(int value) noexcept { size.y = value; }

    void setNext(Rect rect, bool relative) noexcept {
        preset = rect;
        nextType = relative ? NextType::Relative : NextType::Absolute;
    }

    [[nodiscard]] Rect next(const Style& style, Rect& lastRect) {
        Rect result{};

        if (nextType != NextType::None) {
            const NextType type = nextType;
            nextType = NextType::None;
            result = preset;
            if (type == NextType::Absolute) {
                lastRect = result;
                return result;
            }
        } else {
            if (itemIndex == items) {
                row(items, std::span<const int>{}, size.y);
            }

            result.x = position.x;
            result.y = position.y;
            result.w = items > 0 ? widths[static_cast<std::size_t>(itemIndex)] : size.x;
            result.h = size.y;

            if (result.w == 0) {
                result.w = style.size.x + style.padding * 2;
            }
            if (result.h == 0) {
                result.h = style.size.y + style.padding * 2;
            }
            if (result.w < 0) {
                result.w += body.w - result.x + 1;
            }
            if (result.h < 0) {
                result.h += body.h - result.y + 1;
            }

            ++itemIndex;
        }

        position.x += result.w + style.spacing;
        nextRow = std::max(nextRow, result.y + result.h + style.spacing);

        result.x += body.x;
        result.y += body.y;

        max.x = std::max(max.x, result.x + result.w);
        max.y = std::max(max.y, result.y + result.h);

        lastRect = result;
        return result;
    }

    void inheritFrom(const Layout& child) noexcept {
        position.x = std::max(position.x, child.position.x + child.body.x - body.x);
        nextRow = std::max(nextRow, child.nextRow + child.body.y - body.y);
        max.x = std::max(max.x, child.max.x);
        max.y = std::max(max.y, child.max.y);
    }
};

}  // namespace microui
