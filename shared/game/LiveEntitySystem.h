#ifndef UNISCOPE_EXAMPLE_GAME_LIVE_ENTITY_SYSTEM_H
#define UNISCOPE_EXAMPLE_GAME_LIVE_ENTITY_SYSTEM_H

#include "game/System.h"

namespace uniscope::game {

// 活体系统：每帧驱动世界中全部 LiveEntity（LiveEntity -> Character -> Player），
// 由角色自身更新 LiveState 动画、世界坐标并同步到 ECS 的 TransformComponent。
class LiveEntitySystem final : public ISystem {
public:
    const char* name() const override { return "LiveEntitySystem"; }
    void update(World& world, float deltaSeconds) override;
};

} // namespace uniscope::game

#endif