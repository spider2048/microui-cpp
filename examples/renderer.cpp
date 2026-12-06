#include "renderer.hpp"

#include <algorithm>
#include <cstddef>
#include <stdexcept>

#include "atlas.hpp"

namespace microui::demo {
namespace {

[[noreturn]] void fail(const char* message) {
    throw std::runtime_error(message);
}

}  // namespace

Renderer::Renderer(int width, int height)
    : width_(std::max(1, width)), height_(std::max(1, height)) {
    if (SDL_InitSubSystem(SDL_INIT_VIDEO) != 0) {
        fail("microui demo: unable to initialize SDL video");
    }

    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    window_ = SDL_CreateWindow(nullptr,
                               SDL_WINDOWPOS_UNDEFINED,
                               SDL_WINDOWPOS_UNDEFINED,
                               width_,
                               height_,
                               SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
    if (window_ == nullptr) {
        destroy();
        fail("microui demo: unable to create SDL window");
    }

    context_ = SDL_GL_CreateContext(window_);
    if (context_ == nullptr || SDL_GL_MakeCurrent(window_, context_) != 0) {
        destroy();
        fail("microui demo: unable to create OpenGL context");
    }
    try {
        setupGl();
    } catch (...) {
        destroy();
        throw;
    }
}

Renderer::~Renderer() {
    destroy();
}

void Renderer::destroy() noexcept {
    if (textureId_ != 0) {
        glDeleteTextures(1, &textureId_);
        textureId_ = 0;
    }
    if (context_ != nullptr) {
        SDL_GL_DeleteContext(context_);
        context_ = nullptr;
    }
    if (window_ != nullptr) {
        SDL_DestroyWindow(window_);
        window_ = nullptr;
    }
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
}

void Renderer::setupGl() {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_CULL_FACE);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_SCISSOR_TEST);
    glEnable(GL_TEXTURE_2D);
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glEnableClientState(GL_COLOR_ARRAY);

    glGenTextures(1, &textureId_);
    glBindTexture(GL_TEXTURE_2D, textureId_);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D,
                 0,
                 GL_ALPHA,
                 static_cast<GLsizei>(atlas::Width),
                 static_cast<GLsizei>(atlas::Height),
                 0,
                 GL_ALPHA,
                 GL_UNSIGNED_BYTE,
                 atlas::texture.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    if (glGetError() != GL_NO_ERROR) {
        fail("microui demo: OpenGL initialization failed");
    }
}

void Renderer::flush() {
    if (bufferIndex_ == 0) {
        return;
    }

    glViewport(0, 0, width_, height_);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0.0, width_, height_, 0.0, -1.0, +1.0);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glTexCoordPointer(2, GL_FLOAT, 0, texBuf_.data());
    glVertexPointer(2, GL_FLOAT, 0, vertBuf_.data());
    glColorPointer(4, GL_UNSIGNED_BYTE, 0, colorBuf_.data());
    glDrawElements(GL_TRIANGLES,
                   static_cast<GLsizei>(bufferIndex_ * 6),
                   GL_UNSIGNED_INT,
                   indexBuf_.data());

    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();

    bufferIndex_ = 0;
}

void Renderer::pushQuad(Rect destination, Rect source, Color color) {
    if (bufferIndex_ == BufferSize) {
        flush();
    }

    const std::size_t texvertIndex = bufferIndex_ * 8;
    const std::size_t colorIndex = bufferIndex_ * 16;
    const std::size_t indexIndex = bufferIndex_ * 6;
    const GLuint vertexIndex = static_cast<GLuint>(bufferIndex_ * 4);
    ++bufferIndex_;

    const float textureWidth = static_cast<float>(atlas::Width);
    const float textureHeight = static_cast<float>(atlas::Height);
    const float left = static_cast<float>(source.x) / textureWidth;
    const float top = static_cast<float>(source.y) / textureHeight;
    const float right = static_cast<float>(source.x + source.w) / textureWidth;
    const float bottom = static_cast<float>(source.y + source.h) / textureHeight;
    texBuf_[texvertIndex + 0] = left;
    texBuf_[texvertIndex + 1] = top;
    texBuf_[texvertIndex + 2] = right;
    texBuf_[texvertIndex + 3] = top;
    texBuf_[texvertIndex + 4] = left;
    texBuf_[texvertIndex + 5] = bottom;
    texBuf_[texvertIndex + 6] = right;
    texBuf_[texvertIndex + 7] = bottom;

    vertBuf_[texvertIndex + 0] = static_cast<GLfloat>(destination.x);
    vertBuf_[texvertIndex + 1] = static_cast<GLfloat>(destination.y);
    vertBuf_[texvertIndex + 2] = static_cast<GLfloat>(destination.x + destination.w);
    vertBuf_[texvertIndex + 3] = static_cast<GLfloat>(destination.y);
    vertBuf_[texvertIndex + 4] = static_cast<GLfloat>(destination.x);
    vertBuf_[texvertIndex + 5] = static_cast<GLfloat>(destination.y + destination.h);
    vertBuf_[texvertIndex + 6] = static_cast<GLfloat>(destination.x + destination.w);
    vertBuf_[texvertIndex + 7] = static_cast<GLfloat>(destination.y + destination.h);

    for (std::size_t i = 0; i < 4; ++i) {
        const std::size_t offset = colorIndex + i * 4;
        colorBuf_[offset + 0] = color.r;
        colorBuf_[offset + 1] = color.g;
        colorBuf_[offset + 2] = color.b;
        colorBuf_[offset + 3] = color.a;
    }

    indexBuf_[indexIndex + 0] = vertexIndex + 0;
    indexBuf_[indexIndex + 1] = vertexIndex + 1;
    indexBuf_[indexIndex + 2] = vertexIndex + 2;
    indexBuf_[indexIndex + 3] = vertexIndex + 2;
    indexBuf_[indexIndex + 4] = vertexIndex + 3;
    indexBuf_[indexIndex + 5] = vertexIndex + 1;
}

void Renderer::resize(int width, int height) {
    width_ = std::max(1, width);
    height_ = std::max(1, height);
}

void Renderer::clear(Color color) {
    flush();
    glClearColor(color.r / 255.0f,
                 color.g / 255.0f,
                 color.b / 255.0f,
                 color.a / 255.0f);
    glClear(GL_COLOR_BUFFER_BIT);
}

void Renderer::setClip(Rect rect) {
    flush();
    glScissor(rect.x,
              height_ - rect.y - rect.h,
              std::max(0, rect.w),
              std::max(0, rect.h));
}

void Renderer::drawRect(Rect rect, Color color) {
    pushQuad(rect, atlas::white(), color);
}

void Renderer::drawText(std::string_view text, Vec2 position, Color color) {
    int x = position.x;
    for (const char value : text) {
        const auto character = static_cast<unsigned char>(value);
        if (character == '\0') {
            break;
        }
        if ((character & 0xc0) == 0x80) {
            continue;
        }
        const Rect source = atlas::glyph(character);
        pushQuad(Rect{x, position.y, source.w, source.h}, source, color);
        x += source.w;
    }
}

void Renderer::drawIcon(Icon icon, Rect rect, Color color) {
    const std::size_t index = static_cast<std::size_t>(icon);
    if (index == static_cast<std::size_t>(Icon::None) || index >= atlas::IconCount) {
        return;
    }
    const Rect source = atlas::rects[index];
    const int x = rect.x + (rect.w - source.w) / 2;
    const int y = rect.y + (rect.h - source.h) / 2;
    pushQuad(Rect{x, y, source.w, source.h}, source, color);
}

int Renderer::textWidth(std::string_view text) const noexcept {
    int width = 0;
    for (const char value : text) {
        const auto character = static_cast<unsigned char>(value);
        if (character == '\0') {
            break;
        }
        if ((character & 0xc0) == 0x80) {
            continue;
        }
        width += atlas::glyph(character).w;
    }
    return width;
}

void Renderer::present() {
    flush();
    SDL_GL_SwapWindow(window_);
}

}  // namespace microui::demo
