#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <format>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <string_view>

#include "microui/context.hpp"

namespace microui {
namespace {

[[nodiscard]] std::string_view activeText(std::string_view text) noexcept {
    const std::size_t terminator = text.find('\0');
    return terminator == std::string_view::npos ? text : text.substr(0, terminator);
}

[[nodiscard]] std::string formatReal(std::string_view format, Real value) {
    const double formattedValue = static_cast<double>(value);
    return std::vformat(format, std::make_format_args(formattedValue));
}

[[nodiscard]] Real quantizeStep(Real value, Real step) noexcept {
    const Real scaled = (value + step / Real{2}) / step;
    // static_cast<long long> of a float outside the long long range is UB;
    // leave the value unquantized instead.
    constexpr Real limit = Real{9.0e18};
    if (scaled >= -limit && scaled <= limit) {
        return static_cast<Real>(static_cast<long long>(scaled)) * step;
    }
    return value;
}

[[nodiscard]] Result buttonImpl(Context& context,
                                Id id,
                                std::string_view label,
                                bool hasLabel,
                                Icon icon,
                                Rect rect,
                                Option options) {
    Result result = Result::None;
    context.updateControl(id, rect, options);
    if (context.input().mousePressedState() == MouseButton::Left && context.focus() == id) {
        result = result | Result::Submit;
    }
    context.drawControlFrame(id, rect, ColorId::Button, options);
    if (hasLabel) {
        context.drawControlText(label, rect, ColorId::Text, options);
    }
    if (icon != Icon::None) {
        context.drawIcon(icon, rect, context.style().color(ColorId::Text));
    }
    return result;
}

[[nodiscard]] Result editTextbox(Context& context,
                                 Id id,
                                 Rect rect,
                                 Option options,
                                 std::string_view initialText,
                                 std::size_t maxChars,
                                 const std::function<void(std::string_view)>& apply) {
    Result result = Result::None;
    context.updateControl(id, rect, options | Option::HoldFocus);

    std::string current(initialText);
    const std::size_t terminator = current.find('\0');
    if (terminator != std::string::npos) {
        current.resize(terminator);
    }

    if (context.focus() == id) {
        const std::string_view input = context.input().textInput();
        std::size_t added = input.size();
        if (maxChars != NoSizeLimit) {
            const std::size_t used = std::min(current.size(), maxChars);
            added = std::min(maxChars - used, input.size());
        }
        if (added > 0) {
            current.append(input.data(), added);
            result = result | Result::Change;
        }

        if (hasFlag(context.input().keyPressedState(), Key::Backspace) && !current.empty()) {
            do {
                current.pop_back();
                if (current.empty()) {
                    break;
                }
            } while ((static_cast<unsigned char>(current.back()) & 0xc0u) == 0x80u);
            result = result | Result::Change;
        }

        if (hasFlag(context.input().keyPressedState(), Key::Return)) {
            context.setFocus(NoId);
            result = result | Result::Submit;
        }

        apply(current);
    }

    context.drawControlFrame(id, rect, ColorId::Base, options);
    if (context.focus() == id) {
        const Font font = context.style().font;
        const std::string_view shown = current;
        const int textWidthValue = context.textWidth(font, shown);
        const int textHeightValue = context.textHeight(font);
        const int offset = rect.w - context.style().padding - textWidthValue - 1;
        const Vec2 position{rect.x + std::min(offset, context.style().padding),
                            rect.y + (rect.h - textHeightValue) / 2};
        const Color color = context.style().color(ColorId::Text);

        context.pushClipRect(rect);
        context.drawText(font, shown, position, color);
        context.drawRect(Rect{position.x + textWidthValue, position.y, 1, textHeightValue}, color);
        context.popClipRect();
    } else {
        context.drawControlText(activeText(initialText), rect, ColorId::Text, options);
    }

    return result;
}

}  // namespace

void Context::text(std::string_view value) {
    requireTextMetrics();
    const Font font = style().font;
    const Color color = style().color(ColorId::Text);

    layoutBeginColumn();
    int width = -1;
    layoutRow(1, std::span<const int>(&width, 1), textHeight(font));
    std::size_t start = 0;
    std::size_t end = 0;
    std::size_t position = 0;
    do {
        const Rect rect = layoutNext();
        int lineWidth = 0;
        start = end = position;
        do {
            const std::size_t word = position;
            while (position < value.size() && value[position] != '\0' &&
                   value[position] != ' ' && value[position] != '\n') {
                ++position;
            }
            lineWidth += textWidth(font, value.substr(word, position - word));
            if (lineWidth > rect.w && end != start) {
                break;
            }
            if (position < value.size()) {
                lineWidth += textWidth(font, value.substr(position, 1));
            }
            end = position;
            ++position;
        } while (end < value.size() && value[end] != '\0' && value[end] != '\n');

        drawText(font, value.substr(start, end - start), Vec2{rect.x, rect.y}, color);
        position = end + 1;
    } while (end < value.size() && value[end] != '\0');
    layoutEndColumn();
}

void Context::label(std::string_view value) {
    drawControlText(value, layoutNext(), ColorId::Text, Option::None);
}

Result Context::button(std::string_view caption, Icon icon, Option options) {
    return buttonImpl(*this, getId(caption), caption, true, icon, layoutNext(), options);
}

Result Context::button(Icon icon, Option options) {
    return buttonImpl(*this, getIdForValue(icon), std::string_view{}, false, icon, layoutNext(), options);
}

Result Context::checkbox(std::string_view caption, bool& state) {
    return checkbox(getIdForPointer(&state), caption, state);
}

Result Context::checkbox(Id id, std::string_view caption, bool& state) {
    Result result = Result::None;
    Rect rect = layoutNext();
    const Rect box{rect.x, rect.y, rect.h, rect.h};
    updateControl(id, rect, Option::None);

    if (input_.mousePressedState() == MouseButton::Left && focus() == id) {
        result = result | Result::Change;
        state = !state;
    }

    drawControlFrame(id, box, ColorId::Base, Option::None);
    if (state) {
        drawIcon(Icon::Check, box, style().color(ColorId::Text));
    }
    rect = Rect{rect.x + box.w, rect.y, rect.w - box.w, rect.h};
    drawControlText(caption, rect, ColorId::Text, Option::None);
    return result;
}

Result Context::textboxRaw(std::span<char> buffer, Id id, Rect rect, Option options) {
    detail::expect(!buffer.empty(), "microui: textbox buffer needs room for a terminator");
    const std::string_view initial(buffer.data(), buffer.size());

    const auto apply = [buffer](std::string_view text) mutable {
        const std::size_t count = std::min(text.size(), buffer.size() - 1);
        if (count > 0) {
            std::copy_n(text.data(), static_cast<std::ptrdiff_t>(count), buffer.data());
        }
        buffer[count] = '\0';
    };

    return editTextbox(*this, id, rect, options, initial, buffer.size() - 1, apply);
}

Result Context::textboxRaw(std::string& buffer,
                           Id id,
                           Rect rect,
                           Option options,
                           std::size_t maxSize) {
    const std::size_t maxChars = maxSize;
    const auto apply = [&buffer](std::string_view text) {
        buffer.assign(text.begin(), text.end());
    };
    return editTextbox(*this, id, rect, options, buffer, maxChars, apply);
}

Result Context::textbox(std::span<char> buffer, Option options) {
    return textboxRaw(buffer, getIdForPointer(buffer.data()), layoutNext(), options);
}

Result Context::textbox(std::string& buffer, Option options, std::size_t maxSize) {
    return textboxRaw(buffer, getIdForPointer(&buffer), layoutNext(), options, maxSize);
}

bool Context::numberTextbox(Real& value, Rect rect, Id id) {
    if (input_.mousePressedState() == MouseButton::Left &&
        hasFlag(input_.keyDownState(), Key::Shift) &&
        hover() == id) {
        numberEditId_ = id;
        numberEditBuffer_ = formatReal(RealFormat, value);
    }

    if (numberEditId_ == id) {
        const Result result = textboxRaw(numberEditBuffer_, id, rect, Option::None);
        if (hasFlag(result, Result::Submit) || focus() != id) {
            value = static_cast<Real>(std::strtod(numberEditBuffer_.c_str(), nullptr));
            numberEditId_ = NoId;
        } else {
            return true;
        }
    }
    return false;
}

Result Context::slider(Real& value,
                       Real low,
                       Real high,
                       Real step,
                       std::string_view format,
                       Option options) {
    return slider(getIdForPointer(&value), value, low, high, step, format, options);
}

Result Context::slider(Id id,
                       Real& value,
                       Real low,
                       Real high,
                       Real step,
                       std::string_view format,
                       Option options) {
    Result result = Result::None;
    Real last = value;
    Real current = last;
    const Rect base = layoutNext();

    if (numberTextbox(current, base, id)) {
        return result;
    }

    updateControl(id, base, options);
    const Real span = high - low;
    if (focus() == id &&
        (input_.mouseDownState() | input_.mousePressedState()) == MouseButton::Left) {
        // Degenerate ranges would divide by zero and produce infinities.
        if (base.w > 0 && span > Real{0}) {
            current = low + static_cast<Real>(input_.mousePosition().x - base.x) * span /
                                static_cast<Real>(base.w);
            if (step != Real{0}) {
                current = quantizeStep(current, step);
            }
        }
    }

    current = clamp(current, low, high);
    value = current;
    if (last != current) {
        result = result | Result::Change;
    }

    drawControlFrame(id, base, ColorId::Base, options);
    const int width = style().thumbSize;
    const int x = (span > Real{0} && base.w > width)
        ? clamp(static_cast<int>((current - low) * static_cast<Real>(base.w - width) / span),
                0,
                base.w - width)
        : 0;
    const Rect thumb{base.x + x, base.y, width, base.h};
    drawControlFrame(id, thumb, ColorId::Button, options);
    drawControlText(formatReal(format, current), base, ColorId::Text, options);
    return result;
}

Result Context::number(Real& value, Real step, std::string_view format, Option options) {
    return number(getIdForPointer(&value), value, step, format, options);
}

Result Context::number(Id id, Real& value, Real step, std::string_view format, Option options) {
    Result result = Result::None;
    const Rect base = layoutNext();
    const Real last = value;

    if (numberTextbox(value, base, id)) {
        return result;
    }

    updateControl(id, base, options);
    if (focus() == id && input_.mouseDownState() == MouseButton::Left) {
        value += static_cast<Real>(input_.mouseDelta().x) * step;
    }
    if (value != last) {
        result = result | Result::Change;
    }

    drawControlFrame(id, base, ColorId::Base, options);
    drawControlText(formatReal(format, value), base, ColorId::Text, options);
    return result;
}

Result Context::headerImpl(std::string_view caption, bool treeNode, Option options) {
    const Id id = getId(caption);
    const std::optional<std::size_t> index = treeNodePool_.find(id);
    bool active = index.has_value();
    const bool expanded = hasFlag(options, Option::Expanded) ? !active : active;

    int width = -1;
    layoutRow(1, std::span<const int>(&width, 1), 0);
    Rect rect = layoutNext();
    updateControl(id, rect, Option::None);
    active ^= input_.mousePressedState() == MouseButton::Left && focus() == id;

    if (index) {
        if (active) {
            treeNodePool_.update(*index, frame_);
        } else {
            treeNodePool_.clear(*index);
        }
    } else if (active) {
        treeNodePool_.init(id, frame_);
    }

    if (treeNode) {
        if (hover() == id) {
            drawFrame(rect, ColorId::ButtonHover);
        }
    } else {
        drawControlFrame(id, rect, ColorId::Button, Option::None);
    }

    drawIcon(expanded ? Icon::Expanded : Icon::Collapsed,
             Rect{rect.x, rect.y, rect.h, rect.h},
             style().color(ColorId::Text));
    rect.x += rect.h - style().padding;
    rect.w -= rect.h - style().padding;
    drawControlText(caption, rect, ColorId::Text, Option::None);

    return expanded ? Result::Active : Result::None;
}

Result Context::header(std::string_view caption, Option options) {
    return headerImpl(caption, false, options);
}

Result Context::beginTreeNode(std::string_view caption, Option options) {
    const Result result = headerImpl(caption, true, options);
    if (hasFlag(result, Result::Active)) {
        getLayout().indent += style().indent;
        pushIdRaw(lastId_);
        treeNodeStack_.push_back(true);
    }
    return result;
}

void Context::endTreeNode() {
    // endTreeNode must only be called when the matching beginTreeNode
    // returned Result::Active, like the upstream C API.
    detail::expect(!treeNodeStack_.empty(), "microui: tree node stack underflow");
    treeNodeStack_.pop_back();
    getLayout().indent -= style().indent;
    popId();
}

}  // namespace microui
