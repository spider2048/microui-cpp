#include "demo_app.hpp"

#include <SDL.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdio>
#include <format>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>

#include <microui/command_list.hpp>
#include <microui/common.hpp>

namespace microui::demo {
namespace {

MouseButton mapMouseButton(std::uint8_t button) noexcept {
    switch (button) {
        case SDL_BUTTON_LEFT: return MouseButton::Left;
        case SDL_BUTTON_RIGHT: return MouseButton::Right;
        case SDL_BUTTON_MIDDLE: return MouseButton::Middle;
        default: return MouseButton::None;
    }
}

Key mapKey(SDL_Keycode key) noexcept {
    switch (key) {
        case SDLK_LSHIFT:
        case SDLK_RSHIFT: return Key::Shift;
        case SDLK_LCTRL:
        case SDLK_RCTRL: return Key::Ctrl;
        case SDLK_LALT:
        case SDLK_RALT: return Key::Alt;
        case SDLK_RETURN: return Key::Return;
        case SDLK_BACKSPACE: return Key::Backspace;
        default: return Key::None;
    }
}

std::string positionText(const Rect& rect) {
    return std::to_string(rect.x) + ", " + std::to_string(rect.y);
}

std::string sizeText(const Rect& rect) {
    return std::to_string(rect.w) + ", " + std::to_string(rect.h);
}

std::string colorText(float red, float green, float blue) {
    return std::format("#{:02X}{:02X}{:02X}",
                       static_cast<int>(clamp(red, 0.0f, 255.0f)),
                       static_cast<int>(clamp(green, 0.0f, 255.0f)),
                       static_cast<int>(clamp(blue, 0.0f, 255.0f)));
}

inline constexpr std::array<std::pair<std::string_view, ColorId>, ColorCount> ColorLabels{{
    {"text:", ColorId::Text},
    {"border:", ColorId::Border},
    {"windowbg:", ColorId::WindowBg},
    {"titlebg:", ColorId::TitleBg},
    {"titletext:", ColorId::TitleText},
    {"panelbg:", ColorId::PanelBg},
    {"button:", ColorId::Button},
    {"buttonhover:", ColorId::ButtonHover},
    {"buttonfocus:", ColorId::ButtonFocus},
    {"base:", ColorId::Base},
    {"basehover:", ColorId::BaseHover},
    {"basefocus:", ColorId::BaseFocus},
    {"scrollbase:", ColorId::ScrollBase},
    {"scrollthumb:", ColorId::ScrollThumb},
}};

}  // namespace

DemoApp::DemoApp() {
    context_.setTextWidth([this](Font, std::string_view text) {
        return renderer_.textWidth(text);
    });
    context_.setTextHeight([this](Font) {
        return renderer_.textHeight();
    });
    SDL_StartTextInput();
}

DemoApp::~DemoApp() {
    SDL_StopTextInput();
}

int DemoApp::run(int frameLimit, int secondLimit) {
    bool running = true;
    int frame = 0;
    const Uint64 start = SDL_GetPerformanceCounter();
    for (;;) {
        if (!running) {
            break;
        }
        if (frameLimit > 0 && frame >= frameLimit) {
            break;
        }
        if (secondLimit > 0) {
            const auto elapsed = static_cast<double>(SDL_GetPerformanceCounter() - start) /
                                 static_cast<double>(SDL_GetPerformanceFrequency());
            if (elapsed >= static_cast<double>(secondLimit)) {
                break;
            }
        }

        ++frame;
        processEvents(running);
        processFrame();
        render();
    }
    if (frameLimit > 0 || secondLimit > 0) {
        std::printf("frames=%d\n", frame);
    }
    return 0;
}

void DemoApp::processEvents(bool& running) {
    SDL_Event event{};
    while (SDL_PollEvent(&event) != 0) {
        switch (event.type) {
            case SDL_QUIT:
                running = false;
                break;
            case SDL_WINDOWEVENT:
                if (event.window.event == SDL_WINDOWEVENT_RESIZED ||
                    event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) {
                    renderer_.resize(event.window.data1, event.window.data2);
                }
                break;
            case SDL_MOUSEMOTION:
                context_.input().mouseMove(event.motion.x, event.motion.y);
                break;
            case SDL_MOUSEWHEEL:
                context_.input().scroll(0, event.wheel.y * -30);
                break;
            case SDL_TEXTINPUT:
                context_.input().addText(event.text.text);
                break;
            case SDL_MOUSEBUTTONDOWN: {
                const MouseButton button = mapMouseButton(event.button.button);
                if (button != MouseButton::None) {
                    context_.input().mouseDown(event.button.x, event.button.y, button);
                }
                break;
            }
            case SDL_MOUSEBUTTONUP: {
                const MouseButton button = mapMouseButton(event.button.button);
                if (button != MouseButton::None) {
                    context_.input().mouseUp(event.button.x, event.button.y, button);
                }
                break;
            }
            case SDL_KEYDOWN: {
                const Key key = mapKey(event.key.keysym.sym);
                if (key != Key::None) {
                    context_.input().keyDown(key);
                }
                break;
            }
            case SDL_KEYUP: {
                const Key key = mapKey(event.key.keysym.sym);
                if (key != Key::None) {
                    context_.input().keyUp(key);
                }
                break;
            }
            default:
                break;
        }
    }
}

void DemoApp::processFrame() {
    context_.begin();
    styleWindow();
    logWindow();
    testWindow();
    context_.end();
}

void DemoApp::render() {
    renderer_.clear(Color{static_cast<int>(background_[0]),
                          static_cast<int>(background_[1]),
                          static_cast<int>(background_[2]),
                          255});

    for (const Command& command : context_.commands()) {
        std::visit(
            [this](const auto& data) {
                using CommandData = std::decay_t<decltype(data)>;
                if constexpr (std::is_same_v<CommandData, ClipCommand>) {
                    renderer_.setClip(data.rect);
                } else if constexpr (std::is_same_v<CommandData, RectCommand>) {
                    renderer_.drawRect(data.rect, data.color);
                } else if constexpr (std::is_same_v<CommandData, TextCommand>) {
                    renderer_.drawText(data.text, data.position, data.color);
                } else if constexpr (std::is_same_v<CommandData, IconCommand>) {
                    renderer_.drawIcon(data.id, data.rect, data.color);
                }
            },
            command.storage());
    }

    renderer_.present();
}

void DemoApp::logButton(std::string_view label, std::string_view message) {
    if (hasFlag(context_.button(label), Result::Submit)) {
        writeLog(message);
    }
}

void DemoApp::testWindow() {
    if (!context_.beginWindow("Demo Window", Rect{40, 40, 300, 450})) {
        return;
    }

    Container& window = context_.currentContainer();
    window.rect.w = std::max(window.rect.w, 240);
    window.rect.h = std::max(window.rect.h, 300);

    if (hasFlag(context_.header("Window Info"), Result::Active)) {
        const Rect info = context_.currentContainer().rect;
        context_.layoutRow({54, -1}, 0);
        context_.label("Position:");
        context_.label(positionText(info));
        context_.label("Size:");
        context_.label(sizeText(info));
    }

    if (hasFlag(context_.header("Test Buttons", Option::Expanded), Result::Active)) {
        context_.layoutRow({86, -110, -1}, 0);
        context_.label("Test buttons 1:");
        logButton("Button 1", "Pressed button 1");
        logButton("Button 2", "Pressed button 2");
        context_.label("Test buttons 2:");
        logButton("Button 3", "Pressed button 3");
        if (hasFlag(context_.button("Popup"), Result::Submit)) {
            context_.openPopup("Test Popup");
        }
        if (context_.beginPopup("Test Popup")) {
            (void)context_.button("Hello");
            (void)context_.button("World");
            context_.endPopup();
        }
    }

    if (hasFlag(context_.header("Tree and Text", Option::Expanded), Result::Active)) {
        context_.layoutRow({140, -1}, 0);
        context_.layoutBeginColumn();
        const Result test1 = context_.beginTreeNode("Test 1");
        if (hasFlag(test1, Result::Active)) {
            const Result test1a = context_.beginTreeNode("Test 1a");
            if (hasFlag(test1a, Result::Active)) {
                context_.label("Hello");
                context_.label("world");
                context_.endTreeNode();
            }
            const Result test1b = context_.beginTreeNode("Test 1b");
            if (hasFlag(test1b, Result::Active)) {
                logButton("Button 1", "Pressed button 1");
                logButton("Button 2", "Pressed button 2");
                context_.endTreeNode();
            }
            context_.endTreeNode();
        }
        const Result test2 = context_.beginTreeNode("Test 2");
        if (hasFlag(test2, Result::Active)) {
            context_.layoutRow({54, 54}, 0);
            logButton("Button 3", "Pressed button 3");
            logButton("Button 4", "Pressed button 4");
            logButton("Button 5", "Pressed button 5");
            logButton("Button 6", "Pressed button 6");
            context_.endTreeNode();
        }
        const Result test3 = context_.beginTreeNode("Test 3");
        if (hasFlag(test3, Result::Active)) {
            constexpr std::array<std::string_view, 3> CheckboxLabels{
                "Checkbox 1", "Checkbox 2", "Checkbox 3"};
            for (std::size_t i = 0; i < checks_.size(); ++i) {
                (void)context_.checkbox(CheckboxLabels[i], checks_[i]);
            }
            context_.endTreeNode();
        }
        context_.layoutEndColumn();

        context_.layoutBeginColumn();
        context_.layoutRow({-1}, 0);
        context_.text("Lorem ipsum dolor sit amet, consectetur adipiscing "
                      "elit. Maecenas lacinia, sem eu lacinia molestie, mi risus faucibus "
                      "ipsum, eu varius magna felis a nulla.");
        context_.layoutEndColumn();
    }

    if (hasFlag(context_.header("Background Color", Option::Expanded), Result::Active)) {
        context_.layoutRow({-78, -1}, 74);
        context_.layoutBeginColumn();
        context_.layoutRow({46, -1}, 0);
        context_.label("Red:");
        (void)context_.slider(background_[0], 0.0f, 255.0f);
        context_.label("Green:");
        (void)context_.slider(background_[1], 0.0f, 255.0f);
        context_.label("Blue:");
        (void)context_.slider(background_[2], 0.0f, 255.0f);
        context_.layoutEndColumn();

        const Rect preview = context_.layoutNext();
        context_.drawRect(preview,
                          Color{static_cast<int>(background_[0]),
                                static_cast<int>(background_[1]),
                                static_cast<int>(background_[2]),
                                255});
        context_.drawControlText(colorText(background_[0], background_[1], background_[2]),
                                 preview,
                                 ColorId::Text,
                                 Option::AlignCenter);
    }

    context_.endWindow();
}

void DemoApp::logWindow() {
    if (!context_.beginWindow("Log Window", Rect{350, 40, 300, 200})) {
        return;
    }

    context_.layoutRow({-1}, -25);
    if (context_.beginPanel("Log Output")) {
        Container& panel = context_.currentContainer();
        context_.layoutRow({-1}, -1);
        context_.text(log_);
        if (logUpdated_) {
            panel.scroll.y = panel.contentSize.y;
            logUpdated_ = false;
        }
        context_.endPanel();
    }

    context_.layoutRow({-70, -1}, 0);
    bool submitted = false;
    if (hasFlag(context_.textbox(logInput_), Result::Submit)) {
        context_.setFocus(context_.lastId());
        submitted = true;
    }
    if (hasFlag(context_.button("Submit"), Result::Submit)) {
        submitted = true;
    }
    if (submitted) {
        writeLog(logInput_);
        logInput_.clear();
    }

    context_.endWindow();
}

void DemoApp::colorSlider(std::uint8_t& value) {
    context_.pushIdPointer(&value);
    sliderScratch_ = static_cast<float>(value);
    (void)context_.slider(sliderScratch_,
                          0.0f,
                          255.0f,
                          0.0f,
                          "{:.0f}",
                          Option::AlignCenter);
    value = static_cast<std::uint8_t>(clamp(sliderScratch_, 0.0f, 255.0f));
    context_.popId();
}

void DemoApp::styleWindow() {
    if (!context_.beginWindow("Style Editor", Rect{350, 250, 300, 240})) {
        return;
    }

    const int sw = static_cast<int>(context_.currentContainer().body.w * 0.14f);
    context_.layoutRow({80, sw, sw, sw, sw, -1}, 0);
    for (const auto& [label, id] : ColorLabels) {
        context_.label(label);
        Color& color = context_.style().color(id);
        colorSlider(color.r);
        colorSlider(color.g);
        colorSlider(color.b);
        colorSlider(color.a);
        context_.drawRect(context_.layoutNext(), color);
    }
    context_.endWindow();
}

void DemoApp::writeLog(std::string_view text) {
    if (!log_.empty()) {
        log_.push_back('\n');
    }
    log_.append(text);
    logUpdated_ = true;
}

}  // namespace microui::demo
