#ifndef UNISCOPE_EXAMPLE_GAME_ACTION_H
#define UNISCOPE_EXAMPLE_GAME_ACTION_H

#include <cstdint>

namespace uniscope::game {

// 主菜单 / UI 产生的游戏动作，由 Game::dispatchAction 统一执行。
enum class GameActionKind : std::uint8_t {
    None = 0,
    // 创建世界：使用默认地图预设（1000 x 1000 砂块平地）。
    CreateWorld,
};

struct GameAction {
    GameActionKind kind = GameActionKind::None;

    static constexpr GameAction none() noexcept {
        return GameAction{GameActionKind::None};
    }

    static constexpr GameAction createWorld() noexcept {
        return GameAction{GameActionKind::CreateWorld};
    }

    constexpr explicit operator bool() const noexcept {
        return kind != GameActionKind::None;
    }

    friend constexpr bool operator==(const GameAction& left, const GameAction& right) noexcept {
        return left.kind == right.kind;
    }

    friend constexpr bool operator!=(const GameAction& left, const GameAction& right) noexcept {
        return !(left == right);
    }
};

} // namespace uniscope::game

#endif