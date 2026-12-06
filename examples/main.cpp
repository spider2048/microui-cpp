#include <SDL.h>

#include <cerrno>
#include <climits>
#include <cstdlib>
#include <exception>
#include <string_view>

#include "demo_app.hpp"

namespace {

[[nodiscard]] bool parseCount(const char* text, int& out) {
    if (text == nullptr || *text == '\0') {
        return false;
    }
    errno = 0;
    char* end = nullptr;
    const long value = std::strtol(text, &end, 10);
    if (errno != 0 || end == text || *end != '\0' ||
        value < 0 || value > INT_MAX) {
        return false;
    }
    out = static_cast<int>(value);
    return true;
}

}  // namespace

int main(int argc, char** argv) {
    try {
        int frameLimit = 0;
        int secondLimit = 0;
        for (int i = 1; i < argc; ++i) {
            const std::string_view argument(argv[i]);
            if ((argument == "--seconds" || argument == "--frames") && i + 1 < argc) {
                int value = 0;
                if (!parseCount(argv[++i], value)) {
                    return 2;
                }
                if (argument == "--seconds") {
                    secondLimit = value;
                } else {
                    frameLimit = value;
                }
            } else if (!argument.empty() && argument[0] != '-') {
                if (!parseCount(argv[i], frameLimit)) {
                    return 2;
                }
            } else {
                return 2;
            }
        }

        microui::demo::DemoApp app;
        return app.run(frameLimit, secondLimit);
    } catch (const std::exception& error) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,
                                 "microui demo",
                                 error.what(),
                                 nullptr);
        return 1;
    }
}
