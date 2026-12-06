#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <string_view>

#include <microui/common.hpp>
#include <microui/context.hpp>

#include "renderer.hpp"

namespace microui::demo {

class DemoApp {
public:
    DemoApp();
    ~DemoApp();

    DemoApp(const DemoApp&) = delete;
    DemoApp& operator=(const DemoApp&) = delete;
    DemoApp(DemoApp&&) = delete;
    DemoApp& operator=(DemoApp&&) = delete;

    [[nodiscard]] int run(int frameLimit = 0, int secondLimit = 0);

private:
    void processEvents(bool& running);
    void processFrame();
    void render();

    void testWindow();
    void logWindow();
    void styleWindow();
    void colorSlider(std::uint8_t& value);
    void logButton(std::string_view label, std::string_view message);
    void writeLog(std::string_view text);

    Renderer renderer_;
    Context context_;

    std::string log_{};
    std::string logInput_{};
    bool logUpdated_ = false;
    std::array<float, 3> background_{90.0f, 95.0f, 100.0f};
    std::array<bool, 3> checks_{true, false, true};
    float sliderScratch_ = 0.0f;
};

}  // namespace microui::demo
