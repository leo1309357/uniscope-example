#include "game/live/LiveEntity.h"

#include "game/World.h"
#include "game/WorldComponents.h"

#include <utility>

namespace uniscope::game {

bool LiveEntity::bind(
    World& world,
    Entity entity,
    std::shared_ptr<const CharacterModelDefinition> model,
    std::string* error) {
    if (!world.alive(entity)) {
        if (error != nullptr) {
            *error = "cannot bind live entity to a dead ECS entity";
        }
        return false;
    }
    if (model == nullptr) {
        if (error != nullptr) {
            *error = "cannot bind live entity without a model definition";
        }
        return false;
    }
    if (!liveState_.setModel(std::move(model))) {
        if (error != nullptr) {
            *error = "model definition has no usable default state";
        }
        return false;
    }

    world_ = &world;
    entity_ = entity;
    facing_ = LiveFacing::East;
    if (const TransformComponent* transform = world.getComponent<TransformComponent>(entity)) {
        position_ = transform->position;
    } else {
        position_ = {0.0f, 0.0f};
    }
    syncTransform(world);
    return true;
}

void LiveEntity::setPosition(World& world, d2::Vec2 position) {
    position_ = position;
    if (world_ == &world) {
        syncTransform(world);
    }
}

void LiveEntity::syncTransform(World& world) const {
    if (!entity_.valid()) {
        return;
    }
    if (TransformComponent* transform = world.getComponent<TransformComponent>(entity_)) {
        transform->position = position_;
    }
}

} // namespace uniscope::game