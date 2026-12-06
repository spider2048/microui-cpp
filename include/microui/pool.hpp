#pragma once

#include <cstddef>
#include <deque>
#include <optional>

#include "microui/common.hpp"

namespace microui {

struct PoolItem {
    Id id = NoId;
    int lastUpdate = 0;
};

class Pool {
public:
    static constexpr std::size_t DefaultCapacity = 256;

    explicit Pool(std::size_t capacity = DefaultCapacity) noexcept
        : capacity_(capacity == 0 ? 1 : capacity) {}

    [[nodiscard]] std::size_t capacity() const noexcept { return capacity_; }

    [[nodiscard]] std::optional<std::size_t> find(Id id) const noexcept {
        for (std::size_t i = 0; i < items_.size(); ++i) {
            if (items_[i].id == id) {
                return i;
            }
        }
        return std::nullopt;
    }

    std::size_t init(Id id, int frame) {
        std::optional<std::size_t> chosen;
        for (std::size_t i = 0; i < items_.size(); ++i) {
            if (items_[i].id == NoId) {
                chosen = i;
                break;
            }
        }
        if (!chosen) {
            if (items_.size() < capacity_) {
                items_.push_back(PoolItem{});
                chosen = items_.size() - 1;
            } else {
                // Pool is full: recycle the least-recently-updated item, like
                // the upstream mu_pool_init eviction.
                chosen = 0;
                for (std::size_t i = 1; i < items_.size(); ++i) {
                    if (items_[i].lastUpdate < items_[*chosen].lastUpdate) {
                        chosen = i;
                    }
                }
            }
        }
        items_[*chosen].id = id;
        update(*chosen, frame);
        return *chosen;
    }

    void update(std::size_t index, int frame) {
        detail::expect(index < items_.size(), "microui: pool index out of range");
        items_[index].lastUpdate = frame;
    }

    void clear(std::size_t index) {
        detail::expect(index < items_.size(), "microui: pool index out of range");
        items_[index] = PoolItem{};
    }

    [[nodiscard]] std::size_t size() const noexcept { return items_.size(); }
    [[nodiscard]] bool empty() const noexcept { return items_.empty(); }

    [[nodiscard]] PoolItem& operator[](std::size_t index) {
        detail::expect(index < items_.size(), "microui: pool index out of range");
        return items_[index];
    }

    [[nodiscard]] const PoolItem& operator[](std::size_t index) const {
        detail::expect(index < items_.size(), "microui: pool index out of range");
        return items_[index];
    }

private:
    std::deque<PoolItem> items_{};
    std::size_t capacity_ = DefaultCapacity;
};

}  // namespace microui
