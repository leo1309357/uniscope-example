#ifndef UNISCOPE_EXAMPLE_GAME_GAME_H
#define UNISCOPE_EXAMPLE_GAME_GAME_H

#include "game/GameAction.h"
#include "game/Scene.h"
#include "game/model/GameAssetPack.h"

#include <functional>
#include <memory>
#include <string>

namespace uniscope::d2 {
class Renderer2D;
}

namespace uniscope::example {
class HomeMenu;
}

namespace uniscope::pal {
class IAssetSource;
class IWindow;
}

namespace uniscope::game {

// 游戏宿主控制器：串联主菜单与游戏场景。
//
// 流程：主菜单 “开始游戏” -> HomeMenu 返回 CreateWorld Action ->
// Game::dispatchAction(CreateWorld) -> 用默认地图预设调用
// Scene::createWorld() -> WorldInitializationSystem 生成 ECS 世界，
// GameAssetPack 解析 kanata/model.json -> Player（LiveEntity -> Character ->
// Player）生成在地图中心 -> 切换到 Playing，每帧由玩家输入驱动移动并渲染。
class Game {
public:
    using LogCallback = std::function<void(const std::string&)>;

    enum class State {
        MainMenu,
        Playing,
    };

    Game();
    ~Game();

    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;

    // GL 上下文必须已 current；assets 用于解析游戏资源包（model.json 等）。
    bool initialize(
        d2::Renderer2D& renderer,
        const pal::IAssetSource& assets,
        const std::string& backgroundPath,
        std::string* error = nullptr);
    void setLogCallback(LogCallback callback) { logCallback_ = std::move(callback); }

    // 每帧在主循环 beginInputFrame() 之后、clearFrameEdges() 之前调用。
    void update(pal::IWindow& window, d2::Renderer2D& renderer, float deltaSeconds);

    // 在 Renderer2D::beginFrame()/endFrame() 之间调用。
    void render(
        d2::Renderer2D& renderer,
        int framebufferWidth,
        int framebufferHeight,
        float aspect);

    // 执行游戏 Action。CreateWorld 使用默认地图预设创建 Scene 的 World。
    bool dispatchAction(const GameAction& action, std::string* error = nullptr);

    State state() const { return state_; }
    bool inGame() const { return state_ == State::Playing; }
    Scene& scene() { return scene_; }
    const Scene& scene() const { return scene_; }

private:
    void log(const std::string& message) const;

    State state_ = State::MainMenu;
    std::unique_ptr<example::HomeMenu> menu_;
    GameAssetPack assetPack_;
    Scene scene_;
    LogCallback logCallback_;
    bool loggedFirstWorldFrame_ = false;
};

} // namespace uniscope::game

#endif