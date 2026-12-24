#ifndef UNISCOPE_EXAMPLE_GAME_MAP_PRESET_H
#define UNISCOPE_EXAMPLE_GAME_MAP_PRESET_H

#include "game/Tile.h"

#include <string>

namespace uniscope::game {

// 地图预设：世界初始化系统据此生成 World 的地块。
struct MapPreset {
    std::string id;           // 机器标识，例如 "default"
    std::string displayName;  // 展示名称
    int width = 1000;         // X 方向格数（Tile 数）
    int height = 1000;        // Y 方向格数（Tile 数）
    TileId groundTile = kInvalidTile; // 铺满整张平地的地块类型
};

// 默认地图预设：1000 x 1000 平面大小的砂块平地（全部为 TileSand）。
// 按 TileMetric 标准度量，即 1000 m x 1000 m。
MapPreset defaultMapPreset();

} // namespace uniscope::game

#endif