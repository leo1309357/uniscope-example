#ifndef UNISCOPE_EXAMPLE_GAME_ECS_ENTITY_H
#define UNISCOPE_EXAMPLE_GAME_ECS_ENTITY_H

#include <cstdint>

namespace uniscope::game::ecs {

// Lightweight generational handle to an entity owned by a World.
//
// `index` addresses the entity's slot; `generation` is bumped every time the
// slot is recycled, so a stale handle can never reach a newer entity that
// happens to reuse the same index.
struct Entity {
    static constexpr std::uint32_t kInvalidIndex = 0xFFFFFFFFu;

    std::uint32_t index = kInvalidIndex;
    std::uint32_t generation = 0;

    constexpr bool valid() const noexcept {
        return index != kInvalidIndex && generation != 0;
    }

    friend constexpr bool operator==(const Entity& left, const Entity& right) noexcept {
        return left.index == right.index && left.generation == right.generation;
    }

    friend constexpr bool operator!=(const Entity& left, const Entity& right) noexcept {
        return !(left == right);
    }
};

} // namespace uniscope::game::ecs

#endif