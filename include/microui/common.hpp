#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>

namespace microui {

namespace detail {

[[noreturn]] inline void fail(const char* message) {
    throw std::logic_error(message);
}

constexpr void expect(bool condition, const char* message) {
    if (!condition) {
        fail(message);
    }
}

}  // namespace detail

inline constexpr std::string_view Version = "2.02";

inline constexpr std::string_view RealFormat = "{:.3g}";
inline constexpr std::string_view SliderFormat = "{:.2f}";

using Id = std::uint64_t;
inline constexpr Id NoId = 0;

inline constexpr Id HashInitial = 14695981039346656037ull;
inline constexpr Id HashPrime = 1099511628211ull;

[[nodiscard]] constexpr Id hashBytes(Id seed, std::span<const std::byte> bytes) noexcept {
    Id result = seed;
    for (const std::byte value : bytes) {
        result ^= static_cast<Id>(std::to_integer<unsigned char>(value));
        result *= HashPrime;
    }
    return result;
}

[[nodiscard]] constexpr Id hashText(Id seed, std::string_view text) noexcept {
    Id result = seed;
    for (const char value : text) {
        result ^= static_cast<Id>(static_cast<unsigned char>(value));
        result *= HashPrime;
    }
    return result;
}

[[nodiscard]] consteval Id idFromLiteral(std::string_view text) noexcept {
    return hashText(HashInitial, text);
}

using Real = float;
using Font = void*;
using CommandIndex = std::size_t;
inline constexpr CommandIndex NoCommand = std::numeric_limits<CommandIndex>::max();
inline constexpr std::size_t NoSizeLimit = std::numeric_limits<std::size_t>::max();

enum class Clip : int {
    None = 0,
    Part = 1,
    All = 2,
};

enum class CommandType : int {
    Jump = 1,
    Clip,
    Rect,
    Text,
    Icon,
    Count,
};

enum class ColorId : int {
    Text,
    Border,
    WindowBg,
    TitleBg,
    TitleText,
    PanelBg,
    Button,
    ButtonHover,
    ButtonFocus,
    Base,
    BaseHover,
    BaseFocus,
    ScrollBase,
    ScrollThumb,
    Count,
};

inline constexpr std::size_t ColorCount = static_cast<std::size_t>(ColorId::Count);

enum class Icon : int {
    None = 0,
    Close = 1,
    Check,
    Collapsed,
    Expanded,
    Count,
};

enum class Result : unsigned {
    None = 0u,
    Active = 1u << 0,
    Submit = 1u << 1,
    Change = 1u << 2,
};

enum class Option : unsigned {
    None = 0u,
    AlignCenter = 1u << 0,
    AlignRight = 1u << 1,
    NoInteract = 1u << 2,
    NoFrame = 1u << 3,
    NoResize = 1u << 4,
    NoScroll = 1u << 5,
    NoClose = 1u << 6,
    NoTitle = 1u << 7,
    HoldFocus = 1u << 8,
    AutoSize = 1u << 9,
    Popup = 1u << 10,
    Closed = 1u << 11,
    Expanded = 1u << 12,
};

enum class MouseButton : unsigned {
    None = 0u,
    Left = 1u << 0,
    Right = 1u << 1,
    Middle = 1u << 2,
};

enum class Key : unsigned {
    None = 0u,
    Shift = 1u << 0,
    Ctrl = 1u << 1,
    Alt = 1u << 2,
    Backspace = 1u << 3,
    Return = 1u << 4,
};

template <class E>
    requires std::is_enum_v<E>
[[nodiscard]] constexpr E operator|(E lhs, E rhs) noexcept {
    using U = std::underlying_type_t<E>;
    return static_cast<E>(static_cast<U>(lhs) | static_cast<U>(rhs));
}

template <class E>
    requires std::is_enum_v<E>
[[nodiscard]] constexpr E operator&(E lhs, E rhs) noexcept {
    using U = std::underlying_type_t<E>;
    return static_cast<E>(static_cast<U>(lhs) & static_cast<U>(rhs));
}

template <class E>
    requires std::is_enum_v<E>
[[nodiscard]] constexpr E operator~(E value) noexcept {
    using U = std::underlying_type_t<E>;
    return static_cast<E>(~static_cast<U>(value));
}

template <class E>
    requires std::is_enum_v<E>
constexpr E& operator|=(E& lhs, E rhs) noexcept {
    lhs = lhs | rhs;
    return lhs;
}

template <class E>
    requires std::is_enum_v<E>
constexpr E& operator&=(E& lhs, E rhs) noexcept {
    lhs = lhs & rhs;
    return lhs;
}

template <class E>
    requires std::is_enum_v<E>
[[nodiscard]] constexpr bool hasFlag(E value, E flag) noexcept {
    using U = std::underlying_type_t<E>;
    return (static_cast<U>(value) & static_cast<U>(flag)) != U{0};
}

template <class E>
    requires std::is_enum_v<E>
[[nodiscard]] constexpr bool hasAny(E value, E mask) noexcept {
    return hasFlag(value, mask);
}

template <class E>
    requires std::is_enum_v<E>
[[nodiscard]] constexpr E without(E value, E flag) noexcept {
    return value & ~flag;
}

[[nodiscard]] constexpr std::size_t colorIndex(ColorId id) noexcept {
    return static_cast<std::size_t>(id);
}

[[nodiscard]] constexpr ColorId controlColor(ColorId base, bool focused, bool hovered) noexcept {
    const int offset = focused ? 2 : (hovered ? 1 : 0);
    return static_cast<ColorId>(static_cast<int>(base) + offset);
}

struct Vec2 {
    int x = 0;
    int y = 0;

    constexpr Vec2() noexcept = default;
    constexpr Vec2(int x_, int y_) noexcept : x(x_), y(y_) {}

    friend constexpr bool operator==(const Vec2&, const Vec2&) noexcept = default;
};

struct Rect {
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;

    constexpr Rect() noexcept = default;
    constexpr Rect(int x_, int y_, int w_, int h_) noexcept
        : x(x_), y(y_), w(w_), h(h_) {}

    [[nodiscard]] constexpr int right() const noexcept { return x + w; }
    [[nodiscard]] constexpr int bottom() const noexcept { return y + h; }

    [[nodiscard]] constexpr bool contains(Vec2 point) const noexcept {
        return point.x >= x && point.x < x + w && point.y >= y && point.y < y + h;
    }

    friend constexpr bool operator==(const Rect&, const Rect&) noexcept = default;
};

struct Color {
    std::uint8_t r = 0;
    std::uint8_t g = 0;
    std::uint8_t b = 0;
    std::uint8_t a = 0;

    constexpr Color() noexcept = default;
    constexpr Color(int r_, int g_, int b_, int a_) noexcept
        : r(static_cast<std::uint8_t>(r_)),
          g(static_cast<std::uint8_t>(g_)),
          b(static_cast<std::uint8_t>(b_)),
          a(static_cast<std::uint8_t>(a_)) {}

    friend constexpr bool operator==(const Color&, const Color&) noexcept = default;
};

inline constexpr Rect UnclippedRect{0, 0, 0x1000000, 0x1000000};

[[nodiscard]] constexpr Rect expand(Rect rect, int amount) noexcept {
    return Rect{rect.x - amount,
                rect.y - amount,
                rect.w + amount * 2,
                rect.h + amount * 2};
}

[[nodiscard]] constexpr Rect intersect(Rect first, Rect second) noexcept {
    const int x1 = std::max(first.x, second.x);
    const int y1 = std::max(first.y, second.y);
    int x2 = std::min(first.right(), second.right());
    int y2 = std::min(first.bottom(), second.bottom());
    if (x2 < x1) {
        x2 = x1;
    }
    if (y2 < y1) {
        y2 = y1;
    }
    return Rect{x1, y1, x2 - x1, y2 - y1};
}

template <class T>
[[nodiscard]] constexpr T clamp(T value, T low, T high) noexcept {
    return std::min(high, std::max(low, value));
}


}  // namespace microui