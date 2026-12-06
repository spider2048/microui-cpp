#pragma once

#include "microui/common.hpp"

namespace microui {

class Container {
public:
    CommandIndex head = NoCommand;
    CommandIndex tail = NoCommand;
    Rect rect{};
    Rect body{};
    Vec2 contentSize{};
    Vec2 scroll{};
    int zindex = 0;
    bool open = false;

    [[nodiscard]] bool isRoot() const noexcept { return head != NoCommand; }
};

}  // namespace microui
