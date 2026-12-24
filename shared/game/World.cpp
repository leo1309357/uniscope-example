#include "game/World.h"

#include "game/GameMetric.h"

namespace uniscope::game {

namespace {

std::uint32_t gNextComponentTypeId = 0;

} // namespace

namespace ecs {

ComponentTypeId allocateComponentTypeId() noexcept {
    return gNextComponentTypeId++;
}

} // namespace ecs

World::World() = default;

World::~World() = default;

bool World::aliveIndex(std::uint32_t index) const {
    return index < slots_.size() && slots_[index].alive;
}

bool World::alive(Entity entity) const {
    if (entity.index == Entity::kInvalidIndex || entity.generation == 0
        || entity.index >= slots_.size()) {
        return false;
    }
    const EntitySlot& slot = slots_[entity.index];
    return slot.alive && slot.generation == entity.generation;
}

void World::reserveEntities(std::size_t count) {
    slots_.reserve(count);
    freeIndices_.reserve(count);
}

Entity World::createEntity() {
    if (!freeIndices_.empty()) {
        const std::uint32_t index = freeIndices_.back();
        freeIndices_.pop_back();
        EntitySlot& slot = slots_[index];
        slot.alive = true;
        ++aliveCount_;
        return Entity{index, slot.generation};
    }

    if (slots_.size() >= static_cast<std::size_t>(Entity::kInvalidIndex)) {
        return {};
    }
    const auto index = static_cast<std::uint32_t>(slots_.size());
    slots_.push_back(EntitySlot{1u, true});
    ++aliveCount_;
    return Entity{index, 1u};
}

void World::destroyEntity(Entity entity) {
    if (!alive(entity)) {
        return;
    }
    for (const std::unique_ptr<ecs::IComponentPool>& pool : pools_) {
        if (pool != nullptr) {
            pool->remove(entity.index);
        }
    }
    EntitySlot& slot = slots_[entity.index];
    slot.alive = false;
    // Bump the generation so stale handles to this slot stay invalid when the
    // slot is recycled; 0 is reserved for "no entity".
    ++slot.generation;
    if (slot.generation == 0) {
        slot.generation = 1;
    }
    freeIndices_.push_back(entity.index);
    --aliveCount_;
    if (mapEntity_ == entity) {
        mapEntity_ = {};
    }
}

void World::clearEntities() {
    for (const std::unique_ptr<ecs::IComponentPool>& pool : pools_) {
        if (pool != nullptr) {
            pool->clear();
        }
    }
    slots_.clear();
    freeIndices_.clear();
    aliveCount_ = 0;
    mapEntity_ = {};
}

void World::update(float deltaSeconds) {
    for (const std::unique_ptr<ISystem>& system : systems_) {
        system->update(*this, deltaSeconds);
    }
}

void World::render(const RenderContext& context) {
    for (const std::unique_ptr<ISystem>& system : systems_) {
        system->render(*this, context);
    }
}

TileMapComponent* World::mapComponent() {
    if (!mapEntity_.valid()) {
        return nullptr;
    }
    return getComponent<TileMapComponent>(mapEntity_);
}

const TileMapComponent* World::mapComponent() const {
    if (!mapEntity_.valid()) {
        return nullptr;
    }
    return getComponent<TileMapComponent>(mapEntity_);
}

Entity World::tileEntityAt(int cellX, int cellY) const {
    const TileMapComponent* map = mapComponent();
    if (map == nullptr) {
        return {};
    }
    return map->entityAt(cellX, cellY);
}

const TileComponent* World::tileAt(int cellX, int cellY) const {
    return getComponent<TileComponent>(tileEntityAt(cellX, cellY));
}

d2::Rect World::mapBoundsWorld() const {
    const TileMapComponent* map = mapComponent();
    if (map == nullptr) {
        return {{0.0f, 0.0f}, {0.0f, 0.0f}};
    }
    return {
        {0.0f, 0.0f},
        {
            metric::TileMetric::cellExtentX(map->width),
            metric::TileMetric::cellExtentY(map->height),
        },
    };
}

d2::Vec2 World::mapCenterWorld() const {
    const d2::Rect bounds = mapBoundsWorld();
    return {
        (bounds.min.x + bounds.max.x) * 0.5f,
        (bounds.min.y + bounds.max.y) * 0.5f,
    };
}

} // namespace uniscope::game