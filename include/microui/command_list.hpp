#pragma once

#include <cstddef>
#include <deque>
#include <iterator>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

#include "microui/common.hpp"

namespace microui {

struct JumpCommand {
    CommandIndex destination = NoCommand;
};

struct ClipCommand {
    Rect rect{};
};

struct RectCommand {
    Rect rect{};
    Color color{};
};

struct TextCommand {
    Font font = nullptr;
    std::string_view text{};
    Vec2 position{};
    Color color{};
};

struct IconCommand {
    Icon id = Icon::None;
    Rect rect{};
    Color color{};
};

class Command {
public:
    using Storage = std::variant<JumpCommand, ClipCommand, RectCommand, TextCommand, IconCommand>;

    template <class T, class... Args>
    explicit Command(std::in_place_type_t<T>, Args&&... args)
        : storage_(std::in_place_type<T>, std::forward<Args>(args)...) {}

    [[nodiscard]] CommandType type() const noexcept {
        switch (storage_.index()) {
            case 0: return CommandType::Jump;
            case 1: return CommandType::Clip;
            case 2: return CommandType::Rect;
            case 3: return CommandType::Text;
            case 4: return CommandType::Icon;
            default: return CommandType::Count;
        }
    }

    template <class T>
    [[nodiscard]] T& as() {
        return std::get<T>(storage_);
    }

    template <class T>
    [[nodiscard]] const T& as() const {
        return std::get<T>(storage_);
    }

    [[nodiscard]] const Storage& storage() const noexcept { return storage_; }

private:
    Storage storage_;
};

class CommandList {
public:
    CommandList() = default;
    CommandList(const CommandList&) = delete;
    CommandList& operator=(const CommandList&) = delete;
    CommandList(CommandList&&) = delete;
    CommandList& operator=(CommandList&&) = delete;

    class ConstIterator {
    public:
        using iterator_category = std::forward_iterator_tag;
        using value_type = Command;
        using difference_type = std::ptrdiff_t;
        using pointer = const Command*;
        using reference = const Command&;

        ConstIterator(const CommandList& list, CommandIndex index) noexcept
            : list_(&list), index_(index) {
            skipJumps();
        }

        [[nodiscard]] reference operator*() const { return list_->at(index_); }
        [[nodiscard]] pointer operator->() const { return &list_->at(index_); }

        ConstIterator& operator++() {
            detail::expect(index_ != NoCommand, "microui: cannot advance past end of command list");
            index_ += 1;
            skipJumps();
            return *this;
        }

        [[nodiscard]] ConstIterator operator++(int) {
            ConstIterator copy = *this;
            ++(*this);
            return copy;
        }

        [[nodiscard]] bool operator==(const ConstIterator& other) const noexcept {
            return list_ == other.list_ && index_ == other.index_;
        }

    private:
        void skipJumps() {
            const CommandIndex size = list_->size();
            CommandIndex hops = 0;
            while (index_ < size) {
                const Command& command = list_->at(index_);
                if (command.type() != CommandType::Jump) {
                    return;
                }
                detail::expect(++hops <= size + 1, "microui: cyclic command jump");
                const CommandIndex destination = command.as<JumpCommand>().destination;
                if (destination == NoCommand || destination >= size) {
                    index_ = size;
                    return;
                }
                index_ = destination;
            }
            index_ = size;
        }

        const CommandList* list_ = nullptr;
        CommandIndex index_ = NoCommand;
    };

    using const_iterator = ConstIterator;

    void clear() noexcept {
        commands_.clear();
        // Keep the allocated text blocks and just reset their sizes so
        // frames do not churn the allocator; storeText() refills from the
        // last (emptied) block.
        for (std::string& block : textBlocks_) {
            block.clear();
        }
    }
    void reserve(std::size_t count) { commands_.reserve(count); }

    [[nodiscard]] std::string_view storeText(std::string_view text) {
        static constexpr std::size_t TextBlockSize = 16 * 1024;
        if (textBlocks_.empty() ||
            textBlocks_.back().size() + text.size() > textBlocks_.back().capacity()) {
            std::string block;
            block.reserve(text.size() > TextBlockSize ? text.size() : TextBlockSize);
            textBlocks_.push_back(std::move(block));
        }

        std::string& block = textBlocks_.back();
        const std::size_t offset = block.size();
        block.append(text.data(), text.size());
        return std::string_view(block.data() + offset, text.size());
    }

    [[nodiscard]] std::size_t size() const noexcept { return commands_.size(); }
    [[nodiscard]] bool empty() const noexcept { return commands_.empty(); }

    [[nodiscard]] Command& at(CommandIndex index) {
        detail::expect(index < commands_.size(), "microui: command index out of range");
        return commands_[index];
    }

    [[nodiscard]] const Command& at(CommandIndex index) const {
        detail::expect(index < commands_.size(), "microui: command index out of range");
        return commands_[index];
    }

    template <class T, class... Args>
    CommandIndex emplace(Args&&... args) {
        const CommandIndex index = commands_.size();
        commands_.emplace_back(std::in_place_type<T>, std::forward<Args>(args)...);
        return index;
    }

    CommandIndex pushJump(CommandIndex destination) {
        return emplace<JumpCommand>(JumpCommand{destination});
    }

    [[nodiscard]] const_iterator begin() const noexcept { return ConstIterator(*this, 0); }
    [[nodiscard]] const_iterator end() const noexcept { return ConstIterator(*this, commands_.size()); }

    [[nodiscard]] const Command* nextCommand(std::optional<CommandIndex>& index) const {
        if (!index.has_value()) {
            index = 0;
        } else {
            if (*index == NoCommand || *index >= commands_.size()) {
                return nullptr;
            }
            *index += 1;
        }

        CommandIndex hops = 0;
        while (*index < commands_.size()) {
            const Command& command = commands_[*index];
            if (command.type() != CommandType::Jump) {
                return &command;
            }
            detail::expect(++hops <= commands_.size() + 1, "microui: cyclic command jump");
            const CommandIndex destination = command.as<JumpCommand>().destination;
            if (destination == NoCommand || destination >= commands_.size()) {
                *index = commands_.size();
                return nullptr;
            }
            *index = destination;
        }
        return nullptr;
    }

private:
    std::vector<Command> commands_;
    std::deque<std::string> textBlocks_{};
};

}  // namespace microui
