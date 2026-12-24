#include "game/CharacterRenderSystem.h"

#include "game/Camera2D.h"
#include "game/RenderContext.h"
#include "game/World.h"
#include "game/WorldComponents.h"
#include "game/live/LiveEntity.h"
#include "game/model/GameAssetPack.h"

#include "Renderer2D.h"
#include "Texture2D.h"
#include "uniscope/d2/AssetPaths.h"

#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace uniscope::game {

struct CharacterRenderSystem::Impl {
    const GameAssetPack* assetPack = nullptr;
    std::unordered_map<std::string, d2::Texture2D> textures;
    std::unordered_set<std::string> failedTextures;
    std::string lastLoadError;

    const d2::Texture2D* textureFor(
        d2::Renderer2D& renderer,
        const std::string& logicalPath) {
        if (!renderer.hasDeviceResources()) {
            return nullptr;
        }
        const auto loaded = textures.find(logicalPath);
        if (loaded != textures.end() && loaded->second.valid()) {
            return &loaded->second;
        }
        if (failedTextures.find(logicalPath) != failedTextures.end()) {
            return nullptr;
        }
        const std::string resolvedPath = d2::AssetPaths::resolve(logicalPath);
        d2::Texture2D texture =
            d2::Texture2D::loadFromFile(resolvedPath, d2::TextureQuality::High);
        if (!texture.valid()) {
            failedTextures.insert(logicalPath);
            lastLoadError = "failed to load character frame texture '" + resolvedPath + "'";
            return nullptr;
        }
        const auto inserted = textures.insert_or_assign(logicalPath, std::move(texture));
        lastLoadError.clear();
        return &inserted.first->second;
    }
};

CharacterRenderSystem::CharacterRenderSystem(const GameAssetPack* assetPack)
    : impl_(std::make_unique<Impl>()) {
    impl_->assetPack = assetPack;
}

CharacterRenderSystem::~CharacterRenderSystem() = default;

std::size_t CharacterRenderSystem::loadedTextureCount() const {
    std::size_t count = 0;
    for (const auto& entry : impl_->textures) {
        if (entry.second.valid()) {
            ++count;
        }
    }
    return count;
}

const std::string& CharacterRenderSystem::lastLoadError() const {
    return impl_->lastLoadError;
}

void CharacterRenderSystem::render(World& world, const RenderContext& context) {
    lastDrawnCount_ = 0;

    if (context.renderer == nullptr || context.camera == nullptr
        || context.framebufferWidth <= 0 || context.framebufferHeight <= 0) {
        return;
    }
    d2::Renderer2D& renderer = *context.renderer;
    if (!renderer.hasDeviceResources() || impl_->assetPack == nullptr) {
        return;
    }

    ComponentPool<LiveEntityComponent>& livePool = world.pool<LiveEntityComponent>();
    if (livePool.size() == 0) {
        return;
    }

    const Camera2D& camera = *context.camera;
    const float renderUnitsPerMeter = camera.renderUnitsPerMeter(context.framebufferHeight);
    const d2::UvRect fullUv{0.0f, 0.0f, 1.0f, 1.0f};

    // Character sprites are unlit flat surfaces so the pixel art shows as authored.
    d2::MaterialParams2D material;
    material.kind = d2::MaterialKind2D::Unlit;
    material.flags = d2::MaterialFlags2D::FlatSurface;

    std::size_t drawnCount = 0;
    renderer.beginSpriteBatch(context.aspect);
    for (const LiveEntityComponent& component : livePool.components()) {
        const LiveEntity* live = component.live;
        if (live == nullptr) {
            continue;
        }
        const TransformComponent* transform =
            world.getComponent<TransformComponent>(live->entity());
        if (transform == nullptr) {
            continue;
        }

        const LiveState& state = live->liveState();
        const CharacterStateDefinition* animation = state.currentState();
        const CharacterModelDefinition* model = state.modelDefinition();
        if (animation == nullptr || model == nullptr) {
            continue;
        }
        const std::string& frameResource = state.currentFrameResource();
        if (frameResource.empty()) {
            continue;
        }

        const std::string logicalPath = impl_->assetPack->resolveResourcePath(frameResource);
        const d2::Texture2D* texture = impl_->textureFor(renderer, logicalPath);
        if (texture == nullptr || !texture->valid()) {
            continue;
        }

        const float texelsPerMeter =
            model->texelsPerMeter > 0.0f ? model->texelsPerMeter : 64.0f;
        const float worldWidth =
            static_cast<float>(texture->width()) / texelsPerMeter * animation->scale;
        const float worldHeight =
            static_cast<float>(texture->height()) / texelsPerMeter * animation->scale;
        if (!(worldWidth > 0.0f) || !(worldHeight > 0.0f)) {
            continue;
        }

        // The normalized pivot (y grows downward in the bitmap) is placed on
        // the entity's world position, so the art's feet sit on the ground point.
        const float centerWorldX =
            transform->position.x + (0.5f - animation->pivot.x) * worldWidth;
        const float centerWorldY =
            transform->position.y + (animation->pivot.y - 0.5f) * worldHeight;
        const float renderX = (centerWorldX - camera.position.x) * renderUnitsPerMeter;
        const float renderY = (centerWorldY - camera.position.y) * renderUnitsPerMeter;
        const float halfWidth = worldWidth * 0.5f * renderUnitsPerMeter;
        const float halfHeight = worldHeight * 0.5f * renderUnitsPerMeter;

        // Only east-facing walk/run frames exist: mirror the sampled UVs
        // horizontally (bit 2 = 0x04) while walking/running west. The idle
        // frame is front-facing and stays unflipped.
        const bool mirrorHorizontally = animation->directional && live->facesWest();
        const int uvOrientation = mirrorHorizontally ? 4 : 0;

        if (renderer.enqueueSprite(
                renderX,
                renderY,
                halfWidth,
                halfHeight,
                *texture,
                fullUv,
                1.0f, 1.0f, 1.0f, 1.0f,
                1.0f, 1.0f, 1.0f,
                0.0f, 0.0f, 0.0f, 0.0f,
                material,
                d2::UvRect{},
                0.0f,
                uvOrientation)) {
            ++drawnCount;
        }
    }
    renderer.flushSpriteBatch();

    lastDrawnCount_ = drawnCount;
}

} // namespace uniscope::game