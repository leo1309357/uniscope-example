#ifndef UNISCOPE_EXAMPLE_GAME_TILE_H
#define UNISCOPE_EXAMPLE_GAME_TILE_H

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace uniscope::game {

using TileId = std::uint16_t;
inline constexpr TileId kInvalidTile = 0xFFFFu;

// 一种地块（Tile）的静态定义：Tile 系统的基本单元。
// 实体通过 TileComponent 引用 TileId，渲染系统再按 texturePath 找位图。
struct TileDefinition {
    TileId id = kInvalidTile;
    std::string name;         // 例如 "TileSand"
    std::string texturePath;  // 相对资源根（桌面 = 可执行文件目录，Android = APK assets）
    bool walkable = true;
};

// Tile 注册表：保存全部可作为地图棋盘单元的地块定义。
// 进程内单例，首次访问时自动注册内置地块（TileSand）。
class TileRegistry {
public:
    static TileRegistry& instance();

    const TileDefinition* find(TileId id) const;
    const TileDefinition* findByName(const std::string& name) const;
    const std::vector<TileDefinition>& definitions() const { return definitions_; }
    bool contains(TileId id) const { return find(id) != nullptr; }

    bool registerTile(TileDefinition definition, std::string* error = nullptr);

private:
    TileRegistry();

    std::vector<TileDefinition> definitions_;
    std::unordered_map<std::string, TileId> idsByName_;
};

namespace tiles {

// 内置地块 TileSand：砂块平地，位图映射到 sand.png。
inline constexpr TileId kTileSand = 1;
inline constexpr const char* kTileSandName = "TileSand";
inline constexpr const char* kTileSandTexturePath =
    "resources/assets/gamescence/textures/tile/sand.png";

TileDefinition makeTileSand();

} // namespace tiles

} // namespace uniscope::game

#endif