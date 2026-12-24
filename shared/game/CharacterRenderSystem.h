#ifndef UNISCOPE_EXAMPLE_GAME_CHARACTER_RENDER_SYSTEM_H
#define UNISCOPE_EXAMPLE_GAME_CHARACTER_RENDER_SYSTEM_H

#include "game/System.h"

#include <cstddef>
#include <memory>
#include <string>

namespace uniscope::game {

class GameAssetPack;

// 角色渲染系统：把世界中的 LiveEntity（Character / Player）按当前 LiveState
// 的当前帧位图绘制到屏幕。
//
// 纹理按“资源包相对路径 -> 逻辑路径”缓存并按需加载；帧位图尺寸按模型的
// texelsPerMeter 与 State 的 scale 换算为世界米，按 pivot 把角色脚底对齐到
// 实体的世界坐标。State 标记为 directional（贴图朝东）且角色朝西时，
// 通过 uvOrientation = 4 对 UV 做水平镜像来实现向西的精灵翻转。
class CharacterRenderSystem final : public ISystem {
public:
    explicit CharacterRenderSystem(const GameAssetPack* assetPack);
    ~CharacterRenderSystem() override;

    const char* name() const override { return "CharacterRenderSystem"; }

    void render(World& world, const RenderContext& context) override;

    std::size_t lastDrawnCharacterCount() const { return lastDrawnCount_; }
    std::size_t loadedTextureCount() const;
    const std::string& lastLoadError() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
    std::size_t lastDrawnCount_ = 0;
};

} // namespace uniscope::game

#endif