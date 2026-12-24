#ifndef UNISCOPE_EXAMPLE_GAME_LIVE_ENTITY_H
#define UNISCOPE_EXAMPLE_GAME_LIVE_ENTITY_H

#include "game/ecs/Entity.h"
#include "game/live/LiveState.h"
#include "uniscope/d2/Geometry.h"

#include <cstdint>
#include <memory>
#include <string>

namespace uniscope::game {

class World;

// 活体的水平朝向。角色素材只有向东的走/跑贴图：
//   - East：直接绘制；
//   - West：绘制时把精灵水平镜像；
//   - 向北/向南移动不改变该朝向（遵循当前朝向）。
enum class LiveFacing : std::uint8_t {
    East,
    West,
};

// 活体实体基类（LiveEntity -> Character -> Player 的根）。
//
// 负责：世界坐标（米）、朝向、LiveState（模型状态与资源映射）、
// 以及与 ECS 实体（TransformComponent / LiveEntityComponent）的绑定与同步。
class LiveEntity {
public:
    LiveEntity() = default;
    virtual ~LiveEntity() = default;

    LiveEntity(const LiveEntity&) = delete;
    LiveEntity& operator=(const LiveEntity&) = delete;

    // 每帧由 LiveEntitySystem 调用。
    virtual void update(World& world, float deltaSeconds) = 0;

    ecs::Entity entity() const { return entity_; }
    bool isBound() const { return world_ != nullptr && entity_.valid(); }

    d2::Vec2 position() const { return position_; }
    void setPosition(World& world, d2::Vec2 position);

    LiveFacing facing() const { return facing_; }
    void setFacing(LiveFacing facing) { facing_ = facing; }
    bool facesWest() const { return facing_ == LiveFacing::West; }

    LiveState& liveState() { return liveState_; }
    const LiveState& liveState() const { return liveState_; }
    const CharacterModelDefinition* model() const { return liveState_.modelDefinition(); }

protected:
    // 绑定 ECS 实体与模型：以实体当前 TransformComponent 作为初始位置，
    // 并让 LiveState 进入模型的默认状态。
    bool bind(
        World& world,
        ecs::Entity entity,
        std::shared_ptr<const CharacterModelDefinition> model,
        std::string* error);
    // 把当前世界坐标写回 ECS 的 TransformComponent。
    void syncTransform(World& world) const;

    World* world_ = nullptr;
    ecs::Entity entity_{};
    d2::Vec2 position_{0.0f, 0.0f};
    LiveFacing facing_ = LiveFacing::East;
    LiveState liveState_;
};

} // namespace uniscope::game

#endif