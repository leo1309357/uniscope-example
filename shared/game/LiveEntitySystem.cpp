#include "game/LiveEntitySystem.h"

#include "game/World.h"
#include "game/WorldComponents.h"
#include "game/live/LiveEntity.h"

namespace uniscope::game {

void LiveEntitySystem::update(World& world, float deltaSeconds) {
    ComponentPool<LiveEntityComponent>& pool = world.pool<LiveEntityComponent>();
    for (LiveEntityComponent& component : pool.components()) {
        if (component.live != nullptr) {
            component.live->update(world, deltaSeconds);
        }
    }
}

} // namespace uniscope::game