#ifndef UNISCOPE_EXAMPLE_GAME_WORLD_COMPONENTS_H
#define UNISCOPE_EXAMPLE_GAME_WORLD_COMPONENTS_H

#include "game/Tile.h"
#include "game/ecs/Entity.h"
#include "uniscope/d2/Geometry.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace uniscope::game {

class LiveEntity;

// 地块实体组件：该格子是什么 Tile，以及它在地图棋盘上的坐标。
struct TileComponent {
    TileId tile = kInvalidTile;
    std::int32_t cellX = 0;
    std::int32_t cellY = 0;
};

// 位置组件：世界坐标（米）。按标准度量，格子 (x, y) 的中心位于
// (x + 0.5, y + 0.5) 米。
struct TransformComponent {
    d2::Vec2 position{0.0f, 0.0f};
};

// 地图实体组件：地图尺寸与行主序的 “格子 -> 地块实体” 索引。
// 渲染系统先用镜头可见范围裁剪出格子区间，再经此表 O(1) 取得地块实体。
struct TileMapComponent {
    int width = 0;
    int height = 0;
    TileId groundTile = kInvalidTile;
    std::vector<ecs::Entity> cells;

    bool inBounds(int cellX, int cellY) const {
        return cellX >= 0 && cellY >= 0 && cellX < width && cellY < height;
    }

    ecs::Entity entityAt(int cellX, int cellY) const {
        if (!inBounds(cellX, cellY)) {
            return {};
        }
        const std::size_t index =
            static_cast<std::size_t>(cellY) * static_cast<std::size_t>(width)
            + static_cast<std::size_t>(cellX);
        return cells[index];
    }
};

// 活体实体组件：把 ECS 实体关联到 LiveEntity（LiveEntity -> Character -> Player）。
// 指针非拥有；生命周期由 Scene 管理（Scene::player_）。
struct LiveEntityComponent {
    LiveEntity* live = nullptr;
};

} // namespace uniscope::game

#endif