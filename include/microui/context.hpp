#pragma once

#include <cstddef>
#include <deque>
#include <functional>
#include <initializer_list>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "microui/command_list.hpp"
#include "microui/common.hpp"
#include "microui/container.hpp"
#include "microui/input.hpp"
#include "microui/layout.hpp"
#include "microui/pool.hpp"
#include "microui/style.hpp"

namespace microui {

class Context {
public:
    using TextWidthFunction = std::function<int(Font, std::string_view)>;
    using TextHeightFunction = std::function<int(Font)>;
    using DrawFrameFunction = std::function<void(Context&, Rect, ColorId)>;

    Context();
    Context(const Context&) = delete;
    Context& operator=(const Context&) = delete;
    Context(Context&&) = delete;
    Context& operator=(Context&&) = delete;
    ~Context() = default;

    void setTextWidth(TextWidthFunction function);
    void setTextHeight(TextHeightFunction function);
    void setDrawFrame(DrawFrameFunction function = {});

    [[nodiscard]] int textWidth(Font font, std::string_view text) const {
        requireTextMetrics();
        return textWidth_(font, text);
    }

    [[nodiscard]] int textHeight(Font font) const {
        requireTextMetrics();
        return textHeight_(font);
    }

    [[nodiscard]] Style& style() noexcept { return *style_; }
    [[nodiscard]] const Style& style() const noexcept { return *style_; }
    // Stores a pointer: the Style object must outlive every use of this
    // Context (or until resetStyle() is called).
    void setStyle(Style& style) noexcept { style_ = &style; }
    void resetStyle() noexcept { style_ = &ownedStyle_; }

    void beginFrame();
    void endFrame();
    void begin() { beginFrame(); }
    void end() { endFrame(); }

    [[nodiscard]] CommandList& commands() noexcept { return commands_; }
    [[nodiscard]] const CommandList& commands() const noexcept { return commands_; }
    [[nodiscard]] InputState& input() noexcept { return input_; }
    [[nodiscard]] const InputState& input() const noexcept { return input_; }

    [[nodiscard]] std::deque<Container>& containers() noexcept { return containers_; }
    [[nodiscard]] const std::deque<Container>& containers() const noexcept { return containers_; }

    [[nodiscard]] Id focus() const noexcept { return focus_; }
    [[nodiscard]] Id hover() const noexcept { return hover_; }
    [[nodiscard]] Id lastId() const noexcept { return lastId_; }
    [[nodiscard]] Rect lastRect() const noexcept { return lastRect_; }
    [[nodiscard]] int frame() const noexcept { return frame_; }
    [[nodiscard]] Id numberEditId() const noexcept { return numberEditId_; }
    [[nodiscard]] const std::string& numberEditBuffer() const noexcept { return numberEditBuffer_; }

    void setFocus(Id id) noexcept {
        focus_ = id;
        updatedFocus_ = true;
    }

    [[nodiscard]] Id getId(std::string_view data);
    [[nodiscard]] Id getIdBytes(std::span<const std::byte> bytes);

    template <class T>
    [[nodiscard]] Id getIdForValue(const T& value) {
        return getIdBytes(std::as_bytes(std::span<const T>(&value, 1)));
    }

    template <class T>
    [[nodiscard]] Id getIdForPointer(const T* pointer) {
        return getIdBytes(std::as_bytes(std::span<const T* const>(&pointer, 1)));
    }

    void pushId(std::string_view data);
    void pushIdBytes(std::span<const std::byte> bytes);

    template <class T>
    void pushIdValue(const T& value) {
        pushIdBytes(std::as_bytes(std::span<const T>(&value, 1)));
    }

    template <class T>
    void pushIdPointer(const T* pointer) {
        pushIdBytes(std::as_bytes(std::span<const T* const>(&pointer, 1)));
    }

    void popId();

    void pushClipRect(Rect rect);
    void popClipRect();
    [[nodiscard]] Rect clipRect() const;
    [[nodiscard]] Clip checkClip(Rect rect) const;

    [[nodiscard]] Container& currentContainer();
    [[nodiscard]] Container* getContainer(std::string_view name);
    [[nodiscard]] Container* getContainer(Id id, Option options = Option::None);
    void bringToFront(Container& container) noexcept;

    void setClip(Rect rect);
    void drawRect(Rect rect, Color color);
    void drawBox(Rect rect, Color color);
    void drawText(Font font, std::string_view text, Vec2 position, Color color);
    void drawIcon(Icon id, Rect rect, Color color);

    void layoutBeginColumn();
    void layoutEndColumn();
    void layoutRow(int items, std::span<const int> widths, int height = 0);
    void layoutRow(std::span<const int> widths, int height = 0);
    void layoutRow(std::initializer_list<int> widths, int height = 0);
    void layoutWidth(int width);
    void layoutHeight(int height);
    void layoutSetNext(Rect rect, bool relative);
    [[nodiscard]] Rect layoutNext();

    void drawControlFrame(Id id, Rect rect, ColorId colorId, Option options);
    void drawControlText(std::string_view text, Rect rect, ColorId colorId, Option options);
    [[nodiscard]] bool mouseOver(Rect rect) const;
    void updateControl(Id id, Rect rect, Option options);

    void text(std::string_view value);
    void label(std::string_view text);
    [[nodiscard]] Result button(std::string_view label,
                                Icon icon = Icon::None,
                                Option options = Option::AlignCenter);
    [[nodiscard]] Result button(Icon icon, Option options = Option::AlignCenter);
    [[nodiscard]] Result checkbox(std::string_view label, bool& state);
    // Explicit-id variants: prefer these when the referenced object may move
    // (pointer-derived ids change when its address changes).
    [[nodiscard]] Result checkbox(Id id, std::string_view label, bool& state);

    [[nodiscard]] Result textboxRaw(std::span<char> buffer, Id id, Rect rect,
                                     Option options = Option::None);
    [[nodiscard]] Result textboxRaw(std::string& buffer, Id id, Rect rect,
                                     Option options = Option::None,
                                     std::size_t maxSize = NoSizeLimit);
    [[nodiscard]] Result textbox(std::span<char> buffer, Option options = Option::None);
    [[nodiscard]] Result textbox(std::string& buffer, Option options = Option::None,
                                 std::size_t maxSize = NoSizeLimit);

    [[nodiscard]] Result slider(Real& value,
                                Real low,
                                Real high,
                                Real step = Real{0},
                                std::string_view format = SliderFormat,
                                Option options = Option::AlignCenter);
    [[nodiscard]] Result slider(Id id,
                                Real& value,
                                Real low,
                                Real high,
                                Real step = Real{0},
                                std::string_view format = SliderFormat,
                                Option options = Option::AlignCenter);
    [[nodiscard]] Result number(Real& value,
                                Real step,
                                std::string_view format = SliderFormat,
                                Option options = Option::AlignCenter);
    [[nodiscard]] Result number(Id id,
                                Real& value,
                                Real step,
                                std::string_view format = SliderFormat,
                                Option options = Option::AlignCenter);

    [[nodiscard]] Result header(std::string_view label, Option options = Option::None);
    [[nodiscard]] Result beginTreeNode(std::string_view label, Option options = Option::None);
    void endTreeNode();

    [[nodiscard]] bool beginWindow(std::string_view title, Rect rect, Option options = Option::None);
    void endWindow();
    void openPopup(std::string_view name);
    [[nodiscard]] bool beginPopup(std::string_view name);
    void endPopup();
    [[nodiscard]] bool beginPanel(std::string_view name, Option options = Option::None);
    void endPanel();

private:
    static void defaultDrawFrame(Context& context, Rect rect, ColorId colorId);
    void drawFrame(Rect rect, ColorId colorId);
    void requireTextMetrics() const;

    [[nodiscard]] Id hashFromStack(Id seed, std::span<const std::byte> bytes) noexcept;
    void pushIdRaw(Id id);

    void pushLayout(Rect body, Vec2 scroll);
    [[nodiscard]] Layout& getLayout();
    void popContainer();

    void beginRootContainer(Container& container);
    void endRootContainer();
    void pushContainerBody(Container& container, Rect body, Option options);
    void scrollbars(Container& container, Rect& body);
    void scrollbar(Container& container, Rect& body, Vec2 contentSize, bool horizontal);

    [[nodiscard]] bool inHoverRoot() const;
    [[nodiscard]] Result headerImpl(std::string_view label, bool treeNode, Option options);
    [[nodiscard]] bool numberTextbox(Real& value, Rect rect, Id id);

    TextWidthFunction textWidth_;
    TextHeightFunction textHeight_;
    DrawFrameFunction drawFrame_;

    Style ownedStyle_ = Style::makeDefault();
    Style* style_ = &ownedStyle_;

    Id hover_ = NoId;
    Id focus_ = NoId;
    Id lastId_ = NoId;
    Rect lastRect_{};
    int lastZindex_ = 0;
    bool updatedFocus_ = false;
    int frame_ = 0;

    Container* hoverRoot_ = nullptr;
    Container* nextHoverRoot_ = nullptr;
    Container* scrollTarget_ = nullptr;

    std::string numberEditBuffer_{};
    Id numberEditId_ = NoId;

    CommandList commands_;
    std::vector<Container*> rootList_;
    std::vector<Container*> containerStack_;
    std::vector<Rect> clipStack_;
    std::vector<Id> idStack_;
    std::vector<bool> treeNodeStack_;
    std::vector<Layout> layoutStack_;

    Pool containerPool_;
    std::deque<Container> containers_;
    Pool treeNodePool_;

    InputState input_;
};

}  // namespace microui
