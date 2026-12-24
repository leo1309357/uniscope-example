#include "game/Scene.h"

#include "game/CharacterRenderSystem.h"
#include "game/LiveEntitySystem.h"
#include "game/RenderContext.h"
#include "game/TileRenderSystem.h"
#include "game/World.h"
#include "game/WorldComponents.h"
#include "game/WorldInitializationSystem.h"
#include "game/live/Player.h"
#include "game/model/GameAssetPack.h"

#include "Renderer2D.h"
#include "uniscope/pal/Input.h"
#include "uniscope/pal/Window.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace uniscope::game {

namespace {

// 镜头跟随玩家的平滑系数（1/s）。
constexpr float kCameraFollowResponse = 12.0f;

} // namespace

Scene::Scene() = default;

Scene::~Scene() {
    destroyWorld();
}

bool Scene::createWorld(const MapPreset& preset, std::string* error) {
    if (assetPack_ == nullptr || !assetPack_->isBound()) {
        if (error != nullptr) {
            *error = "scene has no bound game asset pack";
        }
        return false;
    }

    auto world = std::make_unique<World>();
    WorldInitializationSystem& initSystem =
        world->addSystem<WorldInitializationSystem>();
    world->addSystem<TileRenderSystem>();
    world->addSystem<LiveEntitySystem>();
    world->addSystem<CharacterRenderSystem>(assetPack_);

    if (!initSystem.generate(*world, preset, error)) {
        return false;
    }

    // 加载玩家角色 Kanata 的模型定义（各 State 的帧资源映射由 model.json 决定）。
    std::shared_ptr<const CharacterModelDefinition> kanataModel =
        assetPack_->loadModelDefinition(kKanataModelJsonPath, error);
    if (kanataModel == nullptr) {
        return false;
    }

    auto player = std::make_unique<Player>();
    const Entity playerEntity = world->createEntity();
    const d2::Vec2 spawnPosition = world->mapCenterWorld();
    world->addComponent<TransformComponent>(
        playerEntity, TransformComponent{spawnPosition});
    world->addComponent<LiveEntityComponent>(
        playerEntity, LiveEntityComponent{player.get()});
    if (!player->initializeCharacter(*world, playerEntity, std::move(kanataModel), error)) {
        return false;
    }

    world_ = std::move(world);
    player_ = std::move(player);

    camera_ = Camera2D{};
    camera_.position = player_->position();
    camera_.zoom = 1.0f;
    return true;
}

void Scene::destroyWorld() {
    // Player 持有 World 的指针：先销毁 Player，再销毁 World。
    player_.reset();
    world_.reset();
    camera_ = Camera2D{};
}

void Scene::handleInput(pal::IWindow& window, float deltaSeconds) {
    (void)deltaSeconds;
    if (world_ == nullptr) {
        return;
    }

    const pal::PointerState& pointer = window.pointer();
    if (pointer.cursorValid && pointer.scrollY != 0.0) {
        camera_.zoomBy(std::pow(1.1f, static_cast<float>(pointer.scrollY)));
    }

    if (player_ == nullptr) {
        return;
    }

    PlayerInput input;
    if (window.isKeyPressed(pal::key::A) || window.isKeyPressed(pal::key::Left)) {
        input.moveX -= 1.0f;
    }
    if (window.isKeyPressed(pal::key::D) || window.isKeyPressed(pal::key::Right)) {
        input.moveX += 1.0f;
    }
    if (window.isKeyPressed(pal::key::S) || window.isKeyPressed(pal::key::Down)) {
        input.moveY -= 1.0f;
    }
    if (window.isKeyPressed(pal::key::W) || window.isKeyPressed(pal::key::Up)) {
        input.moveY += 1.0f;
    }
    input.run = window.isKeyPressed(pal::key::LeftShift)
        || window.isKeyPressed(pal::key::RightShift);
    player_->setInput(input);
}

void Scene::update(float deltaSeconds) {
    if (world_ == nullptr) {
        return;
    }
    world_->update(deltaSeconds);

    // 镜头平滑跟随玩家（玩家由 LiveEntitySystem 更新坐标）。
    if (player_ != nullptr) {
        const d2::Vec2 target = player_->position();
        const float dt = std::max(deltaSeconds, 0.0f);
        const float blend = 1.0f - std::exp(-kCameraFollowResponse * dt);
        camera_.position.x += (target.x - camera_.position.x) * blend;
        camera_.position.y += (target.y - camera_.position.y) * blend;

        // Keep the camera center inside the map's world bounds.
        const d2::Rect bounds = world_->mapBoundsWorld();
        camera_.position.x = std::clamp(camera_.position.x, bounds.min.x, bounds.max.x);
        camera_.position.y = std::clamp(camera_.position.y, bounds.min.y, bounds.max.y);
    }
}

void Scene::render(
    d2::Renderer2D& renderer,
    int framebufferWidth,
    int framebufferHeight,
    float aspect) {
    if (world_ == nullptr || framebufferWidth <= 0 || framebufferHeight <= 0) {
        return;
    }
    float safeAspect = aspect;
    if (!(safeAspect > 0.0f)) {
        safeAspect = static_cast<float>(framebufferWidth) / static_cast<float>(framebufferHeight);
    }
    RenderContext context;
    context.renderer = &renderer;
    context.camera = &camera_;
    context.framebufferWidth = framebufferWidth;
    context.framebufferHeight = framebufferHeight;
    context.aspect = safeAspect;
    world_->render(context);
}

} // namespace uniscope::game