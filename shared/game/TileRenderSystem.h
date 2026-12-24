#ifndef UNISCOPE_EXAMPLE_GAME_TILE_RENDER_SYSTEM_H
#define UNISCOPE_EXAMPLE_GAME_TILE_RENDER_SYSTEM_H

#include "game/System.h"

#include <cstddef>
#include <memory>
#include <string>

namespace uniscope::game {

// 地块渲染系统：按 Tile 定义把位图（TileSand -> sand.png）批渲染到屏幕。
//
// 每帧用镜头可见世界矩形换算出可见格子区间，只遍历该区间内的地块实体，
// 再把格子中心（TransformComponent，米）换算成 Renderer2D 的视口高度
// 归一化坐标并入同一精灵批次提交。因此 1000 x 1000 的地图每帧只绘制
// 屏幕内的几十到几百块地块。
class TileRenderSystem final : public ISystem {
public:
    TileRenderSystem();
    ~TileRenderSystem() override;

    const char* name() const override { return "TileRenderSystem"; }

    void render(World& world, const RenderContext& context) override;

    // 释放已缓存的 GPU 纹理（下次 render 时按需重新加载）。
    void releaseTextures();

    std::size_t lastVisibleTileCount() const { return lastVisibleTileCount_; }
    std::size_t lastDrawnTileCount() const { return lastDrawnTileCount_; }
    std::size_t loadedTextureCount() const;
    const std::string& lastLoadError() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
    std::size_t lastVisibleTileCount_ = 0;
    std::size_t lastDrawnTileCount_ = 0;
};

} // namespace uniscope::game

#endif