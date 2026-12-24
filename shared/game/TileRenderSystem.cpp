#include "game/TileRenderSystem.h"

#include "game/Camera2D.h"
#include "game/GameMetric.h"
#include "game/RenderContext.h"
#include "game/Tile.h"
#include "game/World.h"
#include "game/WorldComponents.h"

#include "Renderer2D.h"
#include "Texture2D.h"
#include "uniscope/d2/AssetPaths.h"

#include <algorithm>
#include <cmath>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace uniscope::game {

struct TileRenderSystem::Impl {
    std::unordered_map<TileId, d2::Texture2D> textures;
    std::unordered_set<TileId> failedTextures;
    std::string lastLoadError;

    void ensureTextures(d2::Renderer2D& renderer) {
        // Loading needs a current GL context and the renderer's device resources.
        if (!renderer.hasDeviceResources()) {
            return;
        }
        for (const TileDefinition& definition : TileRegistry::instance().definitions()) {
            const auto loaded = textures.find(definition.id);
            if (loaded != textures.end() && loaded->second.valid()) {
                continue;
            }
            if (failedTextures.find(definition.id) != failedTextures.end()) {
                continue;
            }
            if (definition.texturePath.empty()) {
                failedTextures.insert(definition.id);
                lastLoadError = "tile '" + definition.name + "' has no texture resource mapped";
                continue;
            }
            const std::string resolvedPath = d2::AssetPaths::resolve(definition.texturePath);
            d2::Texture2D texture =
                d2::Texture2D::loadFromFile(resolvedPath, d2::TextureQuality::High);
            if (!texture.valid()) {
                failedTextures.insert(definition.id);
                lastLoadError =
                    "failed to load tile texture '" + definition.name + "' from " + resolvedPath;
                continue;
            }
            textures.insert_or_assign(definition.id, std::move(texture));
            lastLoadError.clear();
        }
    }

    const d2::Texture2D* textureFor(TileId id) const {
        const auto it = textures.find(id);
        if (it == textures.end()) {
            return nullptr;
        }
        return &it->second;
    }
};

TileRenderSystem::TileRenderSystem()
    : impl_(std::make_unique<Impl>()) {}

TileRenderSystem::~TileRenderSystem() = default;

void TileRenderSystem::releaseTextures() {
    impl_->textures.clear();
    impl_->failedTextures.clear();
}

std::size_t TileRenderSystem::loadedTextureCount() const {
    std::size_t count = 0;
    for (const auto& entry : impl_->textures) {
        if (entry.second.valid()) {
            ++count;
        }
    }
    return count;
}

const std::string& TileRenderSystem::lastLoadError() const {
    return impl_->lastLoadError;
}

void TileRenderSystem::render(World& world, const RenderContext& context) {
    lastVisibleTileCount_ = 0;
    lastDrawnTileCount_ = 0;

    if (context.renderer == nullptr || context.camera == nullptr
        || context.framebufferWidth <= 0 || context.framebufferHeight <= 0) {
        return;
    }
    d2::Renderer2D& renderer = *context.renderer;
    if (!renderer.hasDeviceResources()) {
        return;
    }

    impl_->ensureTextures(renderer);

    const TileMapComponent* map = world.mapComponent();
    if (map == nullptr || map->width <= 0 || map->height <= 0 || map->cells.empty()) {
        return;
    }

    const Camera2D& camera = *context.camera;
    const float cellSize = metric::TileMetric::kCellSizeMeters;
    const float mapWidthMeters = metric::TileMetric::cellExtentX(map->width);
    const float mapHeightMeters = metric::TileMetric::cellExtentY(map->height);
    const d2::Rect visible =
        camera.visibleWorldRect(context.framebufferWidth, context.framebufferHeight);

    // The camera is completely outside the map: nothing to draw.
    if (visible.max.x < 0.0f || visible.max.y < 0.0f
        || visible.min.x > mapWidthMeters || visible.min.y > mapHeightMeters) {
        return;
    }

    const float epsilon = 1.0e-4f;
    const int minCellX = std::clamp(
        static_cast<int>(std::floor(visible.min.x / cellSize)), 0, map->width - 1);
    const int maxCellX = std::clamp(
        static_cast<int>(std::floor((visible.max.x - epsilon) / cellSize)), 0, map->width - 1);
    const int minCellY = std::clamp(
        static_cast<int>(std::floor(visible.min.y / cellSize)), 0, map->height - 1);
    const int maxCellY = std::clamp(
        static_cast<int>(std::floor((visible.max.y - epsilon) / cellSize)), 0, map->height - 1);

    const float renderUnitsPerMeter = camera.renderUnitsPerMeter(context.framebufferHeight);
    const float halfSize = cellSize * 0.5f * renderUnitsPerMeter;
    const d2::UvRect fullUv{0.0f, 0.0f, 1.0f, 1.0f};

    // Ground tiles are unlit flat surfaces: the bitmap is shown as authored.
    d2::MaterialParams2D material;
    material.kind = d2::MaterialKind2D::Unlit;
    material.flags = d2::MaterialFlags2D::FlatSurface;

    std::size_t visibleCount = 0;
    std::size_t drawnCount = 0;

    renderer.beginSpriteBatch(context.aspect);
    for (int cellY = minCellY; cellY <= maxCellY; ++cellY) {
        const std::size_t rowOffset =
            static_cast<std::size_t>(cellY) * static_cast<std::size_t>(map->width);
        for (int cellX = minCellX; cellX <= maxCellX; ++cellX) {
            const Entity tileEntity =
                map->cells[rowOffset + static_cast<std::size_t>(cellX)];
            const TileComponent* tile = world.getComponent<TileComponent>(tileEntity);
            if (tile == nullptr) {
                continue;
            }
            ++visibleCount;

            const d2::Texture2D* texture = impl_->textureFor(tile->tile);
            if (texture == nullptr || !texture->valid()) {
                continue;
            }

            float worldX = metric::TileMetric::cellCenterX(cellX);
            float worldY = metric::TileMetric::cellCenterY(cellY);
            if (const TransformComponent* transform =
                    world.getComponent<TransformComponent>(tileEntity)) {
                worldX = transform->position.x;
                worldY = transform->position.y;
            }

            const float renderX = (worldX - camera.position.x) * renderUnitsPerMeter;
            const float renderY = (worldY - camera.position.y) * renderUnitsPerMeter;
            if (renderer.enqueueSprite(
                    renderX,
                    renderY,
                    halfSize,
                    halfSize,
                    *texture,
                    fullUv,
                    1.0f, 1.0f, 1.0f, 1.0f,
                    1.0f, 1.0f, 1.0f,
                    0.0f, 0.0f, 0.0f, 0.0f,
                    material)) {
                ++drawnCount;
            }
        }
    }
    renderer.flushSpriteBatch();

    lastVisibleTileCount_ = visibleCount;
    lastDrawnTileCount_ = drawnCount;
}

} // namespace uniscope::game