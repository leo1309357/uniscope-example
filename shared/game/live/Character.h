#ifndef UNISCOPE_EXAMPLE_GAME_CHARACTER_H
#define UNISCOPE_EXAMPLE_GAME_CHARACTER_H

#include "game/live/LiveEntity.h"

namespace uniscope::game {

// 角色（LiveEntity -> Character）：在活体基础上增加平面移动与状态切换。
//
// 移动意图来自 8 向输入：
//   - 无移动输入 -> idle；
//   - 移动且未奔跑 -> walk，速度 walkSpeedMetersPerSecond（默认 3.0 m/s）；
//   - 移动且奔跑 -> run，速度 runSpeedMetersPerSecond（默认 6.0 m/s）。
// 朝向只由水平输入分量决定（向左 = West，向右 = East），
// 仅上下移动时保持当前朝向。
class Character : public LiveEntity {
public:
    static constexpr float kDefaultWalkSpeedMetersPerSecond = 3.0f;
    static constexpr float kDefaultRunSpeedMetersPerSecond = 6.0f;

    bool initializeCharacter(
        World& world,
        ecs::Entity entity,
        std::shared_ptr<const CharacterModelDefinition> model,
        std::string* error = nullptr);

    void update(World& world, float deltaSeconds) override;

    // 设置移动意图：moveX/moveY 取 -1..1（对角输入会被归一化），run = 奔跑。
    void setMoveInput(float moveX, float moveY, bool run);

    float walkSpeedMetersPerSecond() const { return walkSpeedMps_; }
    void setWalkSpeedMetersPerSecond(float speed);
    float runSpeedMetersPerSecond() const { return runSpeedMps_; }
    void setRunSpeedMetersPerSecond(float speed);

    bool isMoving() const { return moving_; }
    bool isRunning() const { return moving_ && runRequested_; }
    float currentSpeedMetersPerSecond() const { return currentSpeedMps_; }

protected:
    // 依次尝试切换到 primary / fallback 状态；都不存在时返回 false。
    bool selectState(const char* primary, const char* fallback = nullptr);

    float moveInputX_ = 0.0f;
    float moveInputY_ = 0.0f;
    bool runRequested_ = false;
    bool moving_ = false;
    float currentSpeedMps_ = 0.0f;
    float walkSpeedMps_ = kDefaultWalkSpeedMetersPerSecond;
    float runSpeedMps_ = kDefaultRunSpeedMetersPerSecond;
};

} // namespace uniscope::game

#endif