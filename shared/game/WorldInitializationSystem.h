#ifndef UNISCOPE_EXAMPLE_GAME_WORLD_INITIALIZATION_SYSTEM_H
#define UNISCOPE_EXAMPLE_GAME_WORLD_INITIALIZATION_SYSTEM_H

#include "game/MapPreset.h"
#include "game/System.h"

#include <cstddef>
#include <string>

namespace uniscope::game {

class World;

// 世界初始化系统：按地图预设生成整个 ECS 世界。
//
// 生成内容：
//   - 1 个地图实体：TileMapComponent（尺寸 + 行主序 格子 -> 地块实体 索引）；
//   - width * height 个地块实体：TileComponent（地块类型 + 棋盘坐标）
//     与 TransformComponent（按标准度量换算的格子中心世界坐标，单位米）。
class WorldInitializationSystem final : public ISystem {
public:
    const char* name() const override { return "WorldInitializationSystem"; }

    // 清空 world 中既有实体，然后按 preset 生成完整地图。
    // 失败（预设非法 / 地块未注册）时返回 false 并写入 error。
    bool generate(World& world, const MapPreset& preset, std::string* error = nullptr);

    std::size_t lastGeneratedTileCount() const { return lastGeneratedTileCount_; }

private:
    std::size_t lastGeneratedTileCount_ = 0;
};

} // namespace uniscope::game

#endif