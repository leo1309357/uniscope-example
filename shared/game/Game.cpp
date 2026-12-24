#include "game/Game.h"

#include "HomeMenu.h"

#include "game/CharacterRenderSystem.h"
#include "game/GameMetric.h"
#include "game/MapPreset.h"
#include "game/TileRenderSystem.h"
#include "game/World.h"
#include "game/WorldComponents.h"
#include "game/live/Player.h"

#include "Renderer2D.h"
#include "uniscope/pal/Assets.h"
#include "uniscope/pal/Window.h"

#include <chrono>
#include <iomanip>
#include <sstream>
#include <utility>

namespace uniscope::game {

namespace {

std::string formatFloat(float value) {
    std::ostringstream stream;
    stream << std::fixed << std::setprecision(1) << value;
    return stream.str();
}

std::string describeModelStates(const CharacterModelDefinition& model) {
    std::string summary;
    for (const CharacterStateDefinition& state : model.states) {
        if (!summary.empty()) {
            summary += ", ";
        }
        summary += state.name + "(" + std::to_string(state.frames.size())
            + " frame" + (state.frames.size() == 1 ? "" : "s")
            + "@" + formatFloat(state.fps) + "fps)";
    }
    return summary;
}

} // namespace

Game::Game() = default;

Game::~Game() = default;

void Game::log(const std::string& message) const {
    if (logCallback_) {
        logCallback_(message);
    }
}

bool Game::initialize(
    d2::Renderer2D& renderer,
    const pal::IAssetSource& assets,
    const std::string& backgroundPath,
    std::string* error) {
    assetPack_.initialize(assets);
    scene_.setAssetPack(&assetPack_);

    menu_ = std::make_unique<example::HomeMenu>();
    std::string menuError;
    if (!menu_->initialize(renderer, backgroundPath, &menuError)) {
        menu_.reset();
        if (error != nullptr) {
            *error = menuError.empty() ? "failed to initialize HomeMenu" : menuError;
        }
        return false;
    }
    state_ = State::MainMenu;
    return true;
}

bool Game::dispatchAction(const GameAction& action, std::string* error) {
    switch (action.kind) {
    case GameActionKind::None:
        return true;

    case GameActionKind::CreateWorld: {
        log("action: CreateWorld");
        // 创建世界使用默认地图作为预设：1000 x 1000 的砂块平地。
        const MapPreset preset = defaultMapPreset();
        const auto startTime = std::chrono::steady_clock::now();
        if (!scene_.createWorld(preset, error)) {
            return false;
        }
        const auto elapsedMs = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - startTime).count();
        state_ = State::Playing;
        loggedFirstWorldFrame_ = false;
        menu_.reset();

        const World* world = scene_.world();
        const TileMapComponent* map = world != nullptr ? world->mapComponent() : nullptr;
        const int mapWidth = map != nullptr ? map->width : 0;
        const int mapHeight = map != nullptr ? map->height : 0;
        const TileDefinition* ground = TileRegistry::instance().find(preset.groundTile);
        log(
            "world created: preset=" + preset.id + " (" + preset.displayName + ")"
            + " map=" + std::to_string(mapWidth) + "x" + std::to_string(mapHeight) + " tiles"
            + " tile=" + formatFloat(metric::TileMetric::kCellSizeMeters) + "m"
            + " extent=" + formatFloat(metric::TileMetric::cellExtentX(mapWidth))
            + "m x " + formatFloat(metric::TileMetric::cellExtentY(mapHeight)) + "m"
            + " ground=" + (ground != nullptr ? ground->name : std::string("<none>"))
            + " entities=" + std::to_string(world != nullptr ? world->entityCount() : 0)
            + " systems=" + std::to_string(world != nullptr ? world->systemCount() : 0)
            + " in " + std::to_string(elapsedMs) + " ms");

        const Player* player = scene_.player();
        if (player != nullptr && player->model() != nullptr) {
            const CharacterModelDefinition& model = *player->model();
            log(
                "player spawned: model=" + model.id + " states=["
                + describeModelStates(model) + "] spawn=("
                + formatFloat(player->position().x) + ", "
                + formatFloat(player->position().y) + ")m walkSpeed="
                + formatFloat(player->walkSpeedMetersPerSecond()) + "m/s runSpeed="
                + formatFloat(player->runSpeedMetersPerSecond()) + "m/s");
        }
        return true;
    }
    }

    if (error != nullptr) {
        *error = "unknown game action";
    }
    return false;
}

void Game::update(
    pal::IWindow& window,
    d2::Renderer2D& renderer,
    float deltaSeconds) {
    renderer.restoreDeviceResources();

    if (state_ == State::MainMenu) {
        if (menu_ == nullptr) {
            return;
        }
        // "开始游戏" 按钮在本帧触发时，HomeMenu 返回 CreateWorld Action。
        const GameAction action = menu_->update(window, renderer, deltaSeconds);
        if (action) {
            std::string error;
            if (!dispatchAction(action, &error)) {
                log("action failed: " + (error.empty() ? std::string("unknown error") : error));
            }
        }
        return;
    }

    if (scene_.hasWorld()) {
        scene_.handleInput(window, deltaSeconds);
        scene_.update(deltaSeconds);
    }
}

void Game::render(
    d2::Renderer2D& renderer,
    int framebufferWidth,
    int framebufferHeight,
    float aspect) {
    if (state_ == State::MainMenu) {
        if (menu_ != nullptr) {
            menu_->render(renderer, framebufferWidth, framebufferHeight, aspect);
        }
        return;
    }

    scene_.render(renderer, framebufferWidth, framebufferHeight, aspect);

    if (!loggedFirstWorldFrame_) {
        loggedFirstWorldFrame_ = true;
        const World* world = scene_.world();
        const TileRenderSystem* tileRender =
            world != nullptr ? world->getSystem<TileRenderSystem>() : nullptr;
        const CharacterRenderSystem* characterRender =
            world != nullptr ? world->getSystem<CharacterRenderSystem>() : nullptr;
        if (tileRender != nullptr) {
            log(
                "world render: visible tiles=" + std::to_string(tileRender->lastVisibleTileCount())
                + " drawn tiles=" + std::to_string(tileRender->lastDrawnTileCount())
                + " tile textures=" + std::to_string(tileRender->loadedTextureCount())
                + " characters=" + std::to_string(
                    characterRender != nullptr ? characterRender->lastDrawnCharacterCount() : 0)
                + " character textures=" + std::to_string(
                    characterRender != nullptr ? characterRender->loadedTextureCount() : 0));
            if (!tileRender->lastLoadError().empty()) {
                log("tile texture error: " + tileRender->lastLoadError());
            }
            if (characterRender != nullptr && !characterRender->lastLoadError().empty()) {
                log("character texture error: " + characterRender->lastLoadError());
            }
        }
    }
}

} // namespace uniscope::game