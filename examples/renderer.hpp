#pragma once

#include <SDL.h>
#include <SDL_opengl.h>

#include <array>
#include <cstddef>
#include <string_view>

#include <microui/common.hpp>

namespace microui::demo {

class Renderer {
public:
    explicit Renderer(int width = 800, int height = 600);
    ~Renderer();

    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;
    Renderer(Renderer&&) = delete;
    Renderer& operator=(Renderer&&) = delete;

    void clear(Color color);
    void setClip(Rect rect);
    void drawRect(Rect rect, Color color);
    void drawText(std::string_view text, Vec2 position, Color color);
    void drawIcon(Icon icon, Rect rect, Color color);
    void present();
    void resize(int width, int height);

    [[nodiscard]] int textWidth(std::string_view text) const noexcept;
    [[nodiscard]] int textHeight() const noexcept { return 18; }

    [[nodiscard]] SDL_Window* window() const noexcept { return window_; }
    [[nodiscard]] int width() const noexcept { return width_; }
    [[nodiscard]] int height() const noexcept { return height_; }

private:
    static constexpr std::size_t BufferSize = 16384;

    void setupGl();
    void flush();
    void pushQuad(Rect destination, Rect source, Color color);
    void destroy() noexcept;

    SDL_Window* window_ = nullptr;
    SDL_GLContext context_ = nullptr;
    GLuint textureId_ = 0;
    int width_ = 0;
    int height_ = 0;
    std::size_t bufferIndex_ = 0;

    std::array<GLfloat, BufferSize * 8> texBuf_{};
    std::array<GLfloat, BufferSize * 8> vertBuf_{};
    std::array<GLubyte, BufferSize * 16> colorBuf_{};
    std::array<GLuint, BufferSize * 6> indexBuf_{};
};

}  // namespace microui::demo
