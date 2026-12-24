#ifndef UNISCOPE_EXAMPLE_GAME_SCENE_H
#define UNISCOPE_EXAMPLE_GAME_SCENE_H

#include "game/Camera2D.h"
#include "game/MapPreset.h"

#include <memory>
#include <string>

namespace uniscope::d2 {
class Renderer2D;
}

namespace uniscope::pal {
class IWindow;
}

namespace uniscope::game {

class GameAssetPack;
class Player;
class World;
struct RenderContext;

// 游戏场景：Scene -> World 结构中的 Scene。
//
// Scene 拥有当前游戏世界的 World（ECS 容器）、玩家角色 Player（LiveEntity
// 层级）与镜头 Camera2D，负责在 CreateWorld 时通过 WorldInitializationSystem
// 生成世界、通过 GameAssetPack 解析 Kanata 模型并生成玩家，并在每帧驱动
// World 的更新与渲染。主菜单阶段场景不含 World。
class Scene {
public:
    Scene();
    ~Scene();

    Scene(const Scene&) = delete;
    Scene& operator=(const Scene&) = delete;

    // 绑定游戏资源包（在 createWorld 之前调用，生命周期由 Game 保证）。
    void setAssetPack(const GameAssetPack* assetPack) { assetPack_ = assetPack; }
    const GameAssetPack* assetPack() const { return assetPack_; }

    // 用给定的地图预设创建并初始化世界（替换任何既有世界）。
    // 同时加载 Kanata 模型并把玩家生成在地图中心。失败时保持原状并写入 error。
    bool createWorld(const MapPreset& preset, std::string* error = nullptr);
    void destroyWorld();

    bool hasWorld() const { return world_ != nullptr; }
    World* world() { return world_.get(); }
    const World* world() const { return world_.get(); }

    Player* player() { return player_.get(); }
    const Player* player() const { return player_.get(); }

    Camera2D& camera() { return camera_; }
    const Camera2D& camera() const { return camera_; }

    // 采样玩家输入（WASD/方向键移动，Shift 奔跑）与镜头缩放（滚轮）。
    void handleInput(pal::IWindow& window, float deltaSeconds);
    void update(float deltaSeconds);
    void render(d2::Renderer2D& renderer, int framebufferWidth, int framebufferHeight, float aspect);

private:
    const GameAssetPack* assetPack_ = nullptr;
    std::unique_ptr<World> world_;
    std::unique_ptr<Player> player_;
    Camera2D camera_;
};

} // namespace uniscope::game

#endif