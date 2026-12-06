#pragma once

#include <string>
#include <string_view>

#include "microui/common.hpp"

namespace microui {

class InputState {
public:
    friend class Context;

    void mouseMove(int x, int y) noexcept { mousePosition_ = Vec2{x, y}; }

    void mouseDown(int x, int y, MouseButton button) noexcept {
        mouseMove(x, y);
        mouseDown_ = mouseDown_ | button;
        mousePressed_ = mousePressed_ | button;
    }

    void mouseUp(int x, int y, MouseButton button) noexcept {
        mouseMove(x, y);
        mouseDown_ = without(mouseDown_, button);
    }

    void scroll(int x, int y) noexcept {
        scrollDelta_.x += x;
        scrollDelta_.y += y;
    }

    void keyDown(Key key) noexcept {
        keyPressed_ = keyPressed_ | key;
        keyDown_ = keyDown_ | key;
    }

    void keyUp(Key key) noexcept { keyDown_ = without(keyDown_, key); }

    void addText(std::string_view text) {
        if (text.empty()) {
            return;
        }
        // Multiple addText calls in one frame concatenate, like upstream C
        // overwrites the terminator in its fixed input buffer.
        if (!inputText_.empty() && inputText_.back() == '\0') {
            inputText_.pop_back();
        }
        inputText_.append(text);
        inputText_.push_back('\0');
    }

    [[nodiscard]] Vec2 mousePosition() const noexcept { return mousePosition_; }
    [[nodiscard]] Vec2 lastMousePosition() const noexcept { return lastMousePosition_; }
    [[nodiscard]] Vec2 mouseDelta() const noexcept { return mouseDelta_; }
    [[nodiscard]] Vec2 scrollDelta() const noexcept { return scrollDelta_; }

    [[nodiscard]] MouseButton mouseDownState() const noexcept { return mouseDown_; }
    [[nodiscard]] MouseButton mousePressedState() const noexcept { return mousePressed_; }
    [[nodiscard]] Key keyDownState() const noexcept { return keyDown_; }
    [[nodiscard]] Key keyPressedState() const noexcept { return keyPressed_; }

    [[nodiscard]] std::string_view textInput() const noexcept { return activeText(); }

private:
    void beginFrame() noexcept {
        mouseDelta_ = Vec2{mousePosition_.x - lastMousePosition_.x,
                           mousePosition_.y - lastMousePosition_.y};
    }

    void endFrame() noexcept {
        keyPressed_ = Key::None;
        inputText_.clear();
        mousePressed_ = MouseButton::None;
        scrollDelta_ = Vec2{};
        lastMousePosition_ = mousePosition_;
    }

    [[nodiscard]] std::string_view activeText() const noexcept {
        const std::size_t terminator = inputText_.find('\0');
        return std::string_view(inputText_.data(), terminator == std::string::npos ? inputText_.size() : terminator);
    }

    Vec2 mousePosition_{};
    Vec2 lastMousePosition_{};
    Vec2 mouseDelta_{};
    Vec2 scrollDelta_{};
    MouseButton mouseDown_ = MouseButton::None;
    MouseButton mousePressed_ = MouseButton::None;
    Key keyDown_ = Key::None;
    Key keyPressed_ = Key::None;
    std::string inputText_{};
};

}  // namespace microui
