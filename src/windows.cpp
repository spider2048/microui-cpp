#include <algorithm>
#include <cstddef>
#include <string_view>

#include "microui/context.hpp"

namespace microui {

void Context::scrollbar(Container& container,
                        Rect& body,
                        Vec2 contentSize,
                        bool horizontal) {
    const int scrollbarSize = style().scrollbarSize;
    const int majorSize = horizontal ? contentSize.x : contentSize.y;
    const int minorSize = horizontal ? body.w : body.h;
    const int maximumScroll = majorSize - minorSize;

    if (maximumScroll <= 0 || minorSize <= 0) {
        if (horizontal) {
            container.scroll.x = 0;
        } else {
            container.scroll.y = 0;
        }
        return;
    }

    const Id id = getId(horizontal ? "!scrollbarx" : "!scrollbary");
    Rect base = body;
    if (horizontal) {
        base.y = body.bottom();
        base.w = body.w;
        base.h = scrollbarSize;
    } else {
        base.x = body.right();
        base.w = scrollbarSize;
        base.h = body.h;
    }

    updateControl(id, base, Option::None);

    int& scroll = horizontal ? container.scroll.x : container.scroll.y;
    const int mouseDelta = horizontal ? input_.mouseDelta().x : input_.mouseDelta().y;
    const int baseLength = horizontal ? base.w : base.h;
    if (focus() == id && input_.mouseDownState() == MouseButton::Left) {
        scroll += static_cast<int>(static_cast<Real>(mouseDelta) *
                                   static_cast<Real>(majorSize) /
                                   static_cast<Real>(baseLength));
    }
    scroll = clamp(scroll, 0, maximumScroll);

    drawFrame(base, ColorId::ScrollBase);
    Rect thumb = base;
    if (horizontal) {
        thumb.w = std::max(style().thumbSize,
                           static_cast<int>(static_cast<Real>(base.w) *
                                            static_cast<Real>(minorSize) /
                                            static_cast<Real>(majorSize)));
        thumb.x += scroll * (base.w - thumb.w) / maximumScroll;
    } else {
        thumb.h = std::max(style().thumbSize,
                           static_cast<int>(static_cast<Real>(base.h) *
                                            static_cast<Real>(minorSize) /
                                            static_cast<Real>(majorSize)));
        thumb.y += scroll * (base.h - thumb.h) / maximumScroll;
    }
    drawFrame(thumb, ColorId::ScrollThumb);

    if (mouseOver(body)) {
        scrollTarget_ = &container;
    }
}

void Context::scrollbars(Container& container, Rect& body) {
    const int size = style().scrollbarSize;
    Vec2 contentSize = container.contentSize;
    contentSize.x += style().padding * 2;
    contentSize.y += style().padding * 2;

    pushClipRect(body);
    if (contentSize.y > container.body.h) {
        body.w -= size;
    }
    if (contentSize.x > container.body.w) {
        body.h -= size;
    }
    scrollbar(container, body, contentSize, false);
    scrollbar(container, body, contentSize, true);
    popClipRect();
}

void Context::pushContainerBody(Container& container, Rect body, Option options) {
    if (!hasFlag(options, Option::NoScroll)) {
        scrollbars(container, body);
    }
    pushLayout(expand(body, -style().padding), container.scroll);
    container.body = body;
}

void Context::beginRootContainer(Container& container) {
    containerStack_.push_back(&container);
    rootList_.push_back(&container);
    container.head = commands_.pushJump(NoCommand);

    if (container.rect.contains(input_.mousePosition()) &&
        (nextHoverRoot_ == nullptr || container.zindex > nextHoverRoot_->zindex)) {
        nextHoverRoot_ = &container;
    }

    clipStack_.push_back(UnclippedRect);
}

void Context::endRootContainer() {
    Container& container = currentContainer();
    container.tail = commands_.pushJump(NoCommand);
    commands_.at(container.head).as<JumpCommand>().destination = commands_.size();
    popClipRect();
    popContainer();
}

bool Context::beginWindow(std::string_view title, Rect rect, Option options) {
    const Id id = getId(title);
    Container* container = getContainer(id, options);
    if (container == nullptr || !container->open) {
        return false;
    }
    pushIdRaw(id);

    if (container->rect.w == 0) {
        container->rect = rect;
    }
    beginRootContainer(*container);
    Rect frame = container->rect;
    Rect body = frame;

    if (!hasFlag(options, Option::NoFrame)) {
        drawFrame(frame, ColorId::WindowBg);
    }

    if (!hasFlag(options, Option::NoTitle)) {
        Rect titleBar = frame;
        titleBar.h = style().titleHeight;
        drawFrame(titleBar, ColorId::TitleBg);

        const Id titleId = getId("!title");
        updateControl(titleId, titleBar, options);
        drawControlText(title, titleBar, ColorId::TitleText, options);
        if (titleId == focus() && input_.mouseDownState() == MouseButton::Left) {
            container->rect.x += input_.mouseDelta().x;
            container->rect.y += input_.mouseDelta().y;
        }
        body.y += titleBar.h;
        body.h -= titleBar.h;

        if (!hasFlag(options, Option::NoClose)) {
            const Id closeId = getId("!close");
            const Rect closeRect{titleBar.right() - titleBar.h,
                                 titleBar.y,
                                 titleBar.h,
                                 titleBar.h};
            titleBar.w -= closeRect.w;
            drawIcon(Icon::Close, closeRect, style().color(ColorId::TitleText));
            updateControl(closeId, closeRect, options);
            if (input_.mousePressedState() == MouseButton::Left && closeId == focus()) {
                container->open = false;
            }
        }
    }

    pushContainerBody(*container, body, options);

    if (!hasFlag(options, Option::NoResize)) {
        const int size = style().titleHeight;
        const Id resizeId = getId("!resize");
        const Rect resizeRect{frame.right() - size, frame.bottom() - size, size, size};
        updateControl(resizeId, resizeRect, options);
        if (resizeId == focus() && input_.mouseDownState() == MouseButton::Left) {
            container->rect.w = std::max(96, container->rect.w + input_.mouseDelta().x);
            container->rect.h = std::max(64, container->rect.h + input_.mouseDelta().y);
        }
    }

    if (hasFlag(options, Option::AutoSize)) {
        const Rect layoutBody = getLayout().body;
        container->rect.w = container->contentSize.x + (container->rect.w - layoutBody.w);
        container->rect.h = container->contentSize.y + (container->rect.h - layoutBody.h);
    }

    if (hasFlag(options, Option::Popup) &&
        input_.mousePressedState() != MouseButton::None &&
        hoverRoot_ != container) {
        container->open = false;
    }

    pushClipRect(container->body);
    return true;
}

void Context::endWindow() {
    popClipRect();
    endRootContainer();
}

void Context::openPopup(std::string_view name) {
    Container* container = getContainer(name);
    hoverRoot_ = nextHoverRoot_ = container;
    container->rect = Rect{input_.mousePosition().x, input_.mousePosition().y, 1, 1};
    container->open = true;
    bringToFront(*container);
}

bool Context::beginPopup(std::string_view name) {
    constexpr Option popupOptions = Option::Popup | Option::AutoSize | Option::NoResize |
                                    Option::NoScroll | Option::NoTitle | Option::Closed;
    return beginWindow(name, Rect{}, popupOptions);
}

void Context::endPopup() {
    endWindow();
}

bool Context::beginPanel(std::string_view name, Option options) {
    pushId(name);
    Container* container = getContainer(lastId_, options);
    if (container == nullptr) {
        popId();
        return false;
    }
    container->rect = layoutNext();
    if (!hasFlag(options, Option::NoFrame)) {
        drawFrame(container->rect, ColorId::PanelBg);
    }
    containerStack_.push_back(container);
    pushContainerBody(*container, container->rect, options);
    pushClipRect(container->body);
    return container->open;
}

void Context::endPanel() {
    popClipRect();
    popContainer();
}

}  // namespace microui
