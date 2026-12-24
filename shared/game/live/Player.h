#ifndef UNISCOPE_EXAMPLE_GAME_PLAYER_H
#define UNISCOPE_EXAMPLE_GAME_PLAYER_H

#include "game/live/Character.h"

namespace uniscope::game {

// 资源包内 Kanata 的模型定义路径（相对资源包根）。
inline constexpr const char* kKanataModelJsonPath = "models/character/kanata/model.json";

// 玩家输入意图，由场景从键盘采样后交给 Player。
struct PlayerInput {
    float moveX = 0.0f; // -1 = 左 / 西，+1 = 右 / 东
    float moveY = 0.0f; // -1 = 下 / 南，+1 = 上 / 北
    bool run = false;   // 按住 Shift 奔跑
};

// 玩家（LiveEntity -> Character -> Player）：由玩家操控的角色，本示例为 Kanata。
// 它把每帧采样的玩家输入转成 Character 的移动意图。
class Player final : public Character {
public:
    void setInput(const PlayerInput& input) { pendingInput_ = input; }
    const PlayerInput& input() const { return pendingInput_; }

    void update(World& world, float deltaSeconds) override;

private:
    PlayerInput pendingInput_{};
};

} // namespace uniscope::game

#endif