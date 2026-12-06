#include "microui/context.hpp"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace microui {

Context::Context() {
    textWidth_ = [](Font, std::string_view) { return 0; };
    textHeight_ = [](Font) { return 0; };
    drawFrame_ = &Context::defaultDrawFrame;
}

void Context::setTextWidth(TextWidthFunction function) {
    textWidth_ = std::move(function);
}

void Context::setTextHeight(TextHeightFunction function) {
    textHeight_ = std::move(function);
}

void Context::setDrawFrame(DrawFrameFunction function) {
    drawFrame_ = function ? std::move(function) : DrawFrameFunction{&Context::defaultDrawFrame};
}

void Context::requireTextMetrics() const {
    detail::expect(static_cast<bool>(textWidth_), "microui: text width callback is not set");
    detail::expect(static_cast<bool>(textHeight_), "microui: text height callback is not set");
}

void Context::beginFrame() {
    requireTextMetrics();
    commands_.clear();
    rootList_.clear();
    scrollTarget_ = nullptr;
    hoverRoot_ = nextHoverRoot_;
    nextHoverRoot_ = nullptr;
    input_.beginFrame();
    ++frame_;
}

void Context::endFrame() {
    detail::expect(containerStack_.empty(), "microui: container stack is not empty");
    detail::expect(clipStack_.empty(), "microui: clip stack is not empty");
    detail::expect(idStack_.empty(), "microui: id stack is not empty");
    detail::expect(treeNodeStack_.empty(), "microui: tree node stack is not empty");
    detail::expect(layoutStack_.empty(), "microui: layout stack is not empty");

    if (scrollTarget_ != nullptr) {
        scrollTarget_->scroll.x += input_.scrollDelta().x;
        scrollTarget_->scroll.y += input_.scrollDelta().y;
    }

    if (!updatedFocus_) {
        focus_ = NoId;
    }
    updatedFocus_ = false;

    if (hasAny(input_.mousePressedState(), MouseButton::Left | MouseButton::Right | MouseButton::Middle) &&
        nextHoverRoot_ != nullptr &&
        nextHoverRoot_->zindex < lastZindex_ &&
        nextHoverRoot_->zindex >= 0) {
        bringToFront(*nextHoverRoot_);
    }

    input_.endFrame();

    std::stable_sort(rootList_.begin(), rootList_.end(),
                     [](const Container* lhs, const Container* rhs) {
                         return lhs->zindex < rhs->zindex;
                     });

    for (std::size_t i = 0; i < rootList_.size(); ++i) {
        Container* container = rootList_[i];
        if (i == 0) {
            commands_.at(container->head).as<JumpCommand>().destination = container->head + 1;
        } else {
            Container* previous = rootList_[i - 1];
            commands_.at(previous->tail).as<JumpCommand>().destination = container->head + 1;
        }
        if (i + 1 == rootList_.size()) {
            commands_.at(container->tail).as<JumpCommand>().destination = commands_.size();
        }
    }
}

Id Context::hashFromStack(Id seed, std::span<const std::byte> bytes) noexcept {
    const Id parent = idStack_.empty() ? seed : idStack_.back();
    lastId_ = hashBytes(parent, bytes);
    return lastId_;
}

Id Context::getId(std::string_view data) {
    return hashFromStack(HashInitial,
                         std::as_bytes(std::span<const char>(data.data(), data.size())));
}

Id Context::getIdBytes(std::span<const std::byte> bytes) {
    return hashFromStack(HashInitial, bytes);
}

void Context::pushId(std::string_view data) {
    pushIdRaw(getId(data));
}

void Context::pushIdBytes(std::span<const std::byte> bytes) {
    pushIdRaw(getIdBytes(bytes));
}

void Context::pushIdRaw(Id id) {
    idStack_.push_back(id);
}

void Context::popId() {
    detail::expect(!idStack_.empty(), "microui: id stack underflow");
    idStack_.pop_back();
}

Rect Context::clipRect() const {
    detail::expect(!clipStack_.empty(), "microui: clip stack is empty");
    return clipStack_.back();
}

void Context::pushClipRect(Rect rect) {
    clipStack_.push_back(intersect(rect, clipRect()));
}

void Context::popClipRect() {
    detail::expect(!clipStack_.empty(), "microui: clip stack underflow");
    clipStack_.pop_back();
}

Clip Context::checkClip(Rect rect) const {
    const Rect clip = clipRect();
    if (rect.x > clip.right() || rect.right() < clip.x ||
        rect.y > clip.bottom() || rect.bottom() < clip.y) {
        return Clip::All;
    }
    if (rect.x >= clip.x && rect.right() <= clip.right() &&
        rect.y >= clip.y && rect.bottom() <= clip.bottom()) {
        return Clip::None;
    }
    return Clip::Part;
}

Container& Context::currentContainer() {
    detail::expect(!containerStack_.empty(), "microui: container stack is empty");
    return *containerStack_.back();
}

Container* Context::getContainer(Id id, Option options) {
    const std::optional<std::size_t> index = containerPool_.find(id);
    if (index) {
        Container& container = containers_[*index];
        if (container.open || !hasFlag(options, Option::Closed)) {
            containerPool_.update(*index, frame_);
        }
        return &container;
    }
    if (hasFlag(options, Option::Closed)) {
        return nullptr;
    }

    const std::size_t previousSize = containers_.size();
    const std::size_t fresh = containerPool_.init(id, frame_);
    if (fresh >= previousSize) {
        containers_.resize(fresh + 1);
    }
    Container& container = containers_[fresh];
    container = Container{};
    container.open = true;
    bringToFront(container);
    return &container;
}

Container* Context::getContainer(std::string_view name) {
    return getContainer(getId(name), Option::None);
}

void Context::bringToFront(Container& container) noexcept {
    container.zindex = ++lastZindex_;
}

void Context::setClip(Rect rect) {
    commands_.emplace<ClipCommand>(ClipCommand{rect});
}

void Context::drawRect(Rect rect, Color color) {
    const Rect clipped = intersect(rect, clipRect());
    if (clipped.w > 0 && clipped.h > 0) {
        commands_.emplace<RectCommand>(RectCommand{clipped, color});
    }
}

void Context::drawBox(Rect rect, Color color) {
    drawRect(Rect{rect.x + 1, rect.y, rect.w - 2, 1}, color);
    drawRect(Rect{rect.x + 1, rect.bottom() - 1, rect.w - 2, 1}, color);
    drawRect(Rect{rect.x, rect.y, 1, rect.h}, color);
    drawRect(Rect{rect.right() - 1, rect.y, 1, rect.h}, color);
}

void Context::drawText(Font font, std::string_view text, Vec2 position, Color color) {
    requireTextMetrics();
    const Rect rect{position.x, position.y, textWidth_(font, text), textHeight_(font)};
    const Clip clipped = checkClip(rect);
    if (clipped == Clip::All) {
        return;
    }
    if (clipped == Clip::Part) {
        setClip(clipRect());
    }
    const std::string_view storedText = commands_.storeText(text);
    commands_.emplace<TextCommand>(TextCommand{font, storedText, position, color});
    if (clipped != Clip::None) {
        setClip(UnclippedRect);
    }
}

void Context::drawIcon(Icon id, Rect rect, Color color) {
    const Clip clipped = checkClip(rect);
    if (clipped == Clip::All) {
        return;
    }
    if (clipped == Clip::Part) {
        setClip(clipRect());
    }
    commands_.emplace<IconCommand>(IconCommand{id, rect, color});
    if (clipped != Clip::None) {
        setClip(UnclippedRect);
    }
}

void Context::defaultDrawFrame(Context& context, Rect rect, ColorId colorId) {
    context.drawRect(rect, context.style().color(colorId));
    if (colorId == ColorId::ScrollBase ||
        colorId == ColorId::ScrollThumb ||
        colorId == ColorId::TitleBg) {
        return;
    }
    if (context.style().color(ColorId::Border).a != 0) {
        context.drawBox(expand(rect, 1), context.style().color(ColorId::Border));
    }
}

void Context::drawFrame(Rect rect, ColorId colorId) {
    drawFrame_(*this, rect, colorId);
}

void Context::pushLayout(Rect body, Vec2 scroll) {
    Layout layout;
    layout.reset(body, scroll);
    layoutStack_.push_back(layout);
}

Layout& Context::getLayout() {
    detail::expect(!layoutStack_.empty(), "microui: layout stack is empty");
    return layoutStack_.back();
}

void Context::popContainer() {
    Container& container = currentContainer();
    Layout& layout = getLayout();
    container.contentSize.x = layout.max.x - layout.body.x;
    container.contentSize.y = layout.max.y - layout.body.y;

    detail::expect(!containerStack_.empty(), "microui: container stack underflow");
    detail::expect(!layoutStack_.empty(), "microui: layout stack underflow");
    detail::expect(!idStack_.empty(), "microui: id stack underflow");
    containerStack_.pop_back();
    layoutStack_.pop_back();
    idStack_.pop_back();
}

void Context::layoutBeginColumn() {
    const Rect rect = layoutNext();
    pushLayout(rect, Vec2{});
}

void Context::layoutEndColumn() {
    detail::expect(layoutStack_.size() > 1, "microui: layout stack underflow");
    const Layout child = layoutStack_.back();
    layoutStack_.pop_back();
    getLayout().inheritFrom(child);
}

void Context::layoutRow(int items, std::span<const int> widths, int height) {
    getLayout().row(items, widths, height);
}

void Context::layoutRow(std::span<const int> widths, int height) {
    layoutRow(static_cast<int>(widths.size()), widths, height);
}

void Context::layoutRow(std::initializer_list<int> widths, int height) {
    layoutRow(static_cast<int>(widths.size()),
              std::span<const int>(widths.begin(), widths.size()), height);
}

void Context::layoutWidth(int width) {
    getLayout().width(width);
}

void Context::layoutHeight(int height) {
    getLayout().height(height);
}

void Context::layoutSetNext(Rect rect, bool relative) {
    getLayout().setNext(rect, relative);
}

Rect Context::layoutNext() {
    return getLayout().next(style(), lastRect_);
}

bool Context::inHoverRoot() const {
    auto index = containerStack_.size();
    while (index > 0) {
        --index;
        if (containerStack_[index] == hoverRoot_) {
            return true;
        }
        if (containerStack_[index]->head != NoCommand) {
            break;
        }
    }
    return false;
}

void Context::drawControlFrame(Id id, Rect rect, ColorId colorId, Option options) {
    if (hasFlag(options, Option::NoFrame)) {
        return;
    }
    drawFrame(rect, controlColor(colorId, focus() == id, hover() == id));
}

void Context::drawControlText(std::string_view text, Rect rect, ColorId colorId, Option options) {
    requireTextMetrics();
    const Font font = style().font;
    const int width = textWidth_(font, text);
    pushClipRect(rect);
    Vec2 position{};
    position.y = rect.y + (rect.h - textHeight_(font)) / 2;
    if (hasFlag(options, Option::AlignCenter)) {
        position.x = rect.x + (rect.w - width) / 2;
    } else if (hasFlag(options, Option::AlignRight)) {
        position.x = rect.right() - width - style().padding;
    } else {
        position.x = rect.x + style().padding;
    }
    drawText(font, text, position, style().color(colorId));
    popClipRect();
}

bool Context::mouseOver(Rect rect) const {
    return rect.contains(input_.mousePosition()) &&
           clipRect().contains(input_.mousePosition()) &&
           inHoverRoot();
}

void Context::updateControl(Id id, Rect rect, Option options) {
    const bool mouseOverRect = mouseOver(rect);

    if (focus() == id) {
        updatedFocus_ = true;
    }
    if (hasFlag(options, Option::NoInteract)) {
        return;
    }
    if (mouseOverRect && input_.mouseDownState() == MouseButton::None) {
        hover_ = id;
    }

    if (focus() == id) {
        if (hasAny(input_.mousePressedState(),
                   MouseButton::Left | MouseButton::Right | MouseButton::Middle) &&
            !mouseOverRect) {
            setFocus(NoId);
        }
        if (input_.mouseDownState() == MouseButton::None &&
            !hasFlag(options, Option::HoldFocus)) {
            setFocus(NoId);
        }
    }

    if (hover_ == id) {
        if (hasAny(input_.mousePressedState(),
                   MouseButton::Left | MouseButton::Right | MouseButton::Middle)) {
            setFocus(id);
        } else if (!mouseOverRect) {
            hover_ = NoId;
        }
    }
}

}  // namespace microui
