#include "game/WorldInitializationSystem.h"

#include "game/GameMetric.h"
#include "game/Tile.h"
#include "game/World.h"
#include "game/WorldComponents.h"

#include <cstdint>
#include <utility>

namespace uniscope::game {

bool WorldInitializationSystem::generate(
    World& world,
    const MapPreset& preset,
    std::string* error) {
    lastGeneratedTileCount_ = 0;

    if (preset.width <= 0 || preset.height <= 0) {
        if (error != nullptr) {
            *error = "map preset '" + preset.id + "' has an empty size ("
                + std::to_string(preset.width) + "x" + std::to_string(preset.height) + ")";
        }
        return false;
    }

    const TileDefinition* groundDefinition =
        TileRegistry::instance().find(preset.groundTile);
    if (groundDefinition == nullptr) {
        if (error != nullptr) {
            *error = "map preset '" + preset.id + "' references an unregistered tile id "
                + std::to_string(static_cast<unsigned>(preset.groundTile));
        }
        return false;
    }
    if (groundDefinition->texturePath.empty()) {
        if (error != nullptr) {
            *error = "tile '" + groundDefinition->name + "' has no texture resource mapped";
        }
        return false;
    }

    const std::uint64_t width = static_cast<std::uint64_t>(preset.width);
    const std::uint64_t height = static_cast<std::uint64_t>(preset.height);
    const std::uint64_t tileCount64 = width * height;
    const std::uint64_t entityCount64 = tileCount64 + 1; // tiles + one map entity
    if (tileCount64 > static_cast<std::uint64_t>(Entity::kInvalidIndex - 1)
        || entityCount64 > static_cast<std::uint64_t>(Entity::kInvalidIndex)) {
        if (error != nullptr) {
            *error = "map preset '" + preset.id + "' has too many cells for the ECS entity index";
        }
        return false;
    }
    const auto tileCount = static_cast<std::size_t>(tileCount64);
    const auto entityCapacity = static_cast<std::size_t>(entityCount64);

    // Regeneration starts from a clean slate so stale entities never leak into
    // the new world.
    world.clearEntities();

    world.reserveEntities(entityCapacity);
    world.reserveComponent<TileComponent>(tileCount, entityCapacity);
    world.reserveComponent<TransformComponent>(tileCount, entityCapacity);
    world.reserveComponent<TileMapComponent>(1, 1);

    // Allocate the map entity first (entity index 0) so its TileMapComponent
    // only needs a one-entry sparse index; tile entities fill the range after it.
    const Entity mapEntity = world.createEntity();

    TileMapComponent map;
    map.width = preset.width;
    map.height = preset.height;
    map.groundTile = preset.groundTile;
    map.cells.resize(tileCount);

    const float cellSize = metric::TileMetric::kCellSizeMeters;
    std::size_t index = 0;
    for (int cellY = 0; cellY < preset.height; ++cellY) {
        for (int cellX = 0; cellX < preset.width; ++cellX) {
            const Entity tileEntity = world.createEntity();

            TileComponent tile;
            tile.tile = preset.groundTile;
            tile.cellX = static_cast<std::int32_t>(cellX);
            tile.cellY = static_cast<std::int32_t>(cellY);
            world.addComponent<TileComponent>(tileEntity, tile);

            TransformComponent transform;
            transform.position = {
                (static_cast<float>(cellX) + 0.5f) * cellSize,
                (static_cast<float>(cellY) + 0.5f) * cellSize,
            };
            world.addComponent<TransformComponent>(tileEntity, transform);

            map.cells[index++] = tileEntity;
        }
    }

    world.addComponent<TileMapComponent>(mapEntity, std::move(map));
    world.setMapEntity(mapEntity);

    lastGeneratedTileCount_ = tileCount;
    return true;
}

} // namespace uniscope::game