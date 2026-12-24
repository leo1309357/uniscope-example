#ifndef UNISCOPE_EXAMPLE_GAME_METRIC_H
#define UNISCOPE_EXAMPLE_GAME_METRIC_H

namespace uniscope::game::metric {

// 地图棋盘单元（Tile）的标准度量。
//
// - 每格边长 1.0 米，面积 1.0 平方米；世界坐标统一以米为单位，y 轴向上，
//   地图西南角为 (0, 0)。
// - 格子 (cellX, cellY) 覆盖 [cellX, cellX + 1) x [cellY, cellY + 1) 米，
//   其中心为 TileMetric::cellCenterX/Y(cellX, cellY)。
// - 默认地图 1000 x 1000 格即 1000 m x 1000 m 的平面。
// - kBasePixelsPerMeter 是镜头缩放 1.0 时屏幕上的基准像素密度，
//   只决定呈现大小，不改变世界度量本身。
struct TileMetric {
    static constexpr float kCellSizeMeters = 1.0f;
    static constexpr float kCellAreaSquareMeters = kCellSizeMeters * kCellSizeMeters;
    static constexpr float kBasePixelsPerMeter = 64.0f;
    static constexpr float kMinZoom = 0.25f;
    static constexpr float kMaxZoom = 4.0f;

    static constexpr float cellCenterX(int cellX) {
        return (static_cast<float>(cellX) + 0.5f) * kCellSizeMeters;
    }

    static constexpr float cellCenterY(int cellY) {
        return (static_cast<float>(cellY) + 0.5f) * kCellSizeMeters;
    }

    static constexpr float cellExtentX(int cellCount) {
        return static_cast<float>(cellCount) * kCellSizeMeters;
    }

    static constexpr float cellExtentY(int cellCount) {
        return static_cast<float>(cellCount) * kCellSizeMeters;
    }
};

} // namespace uniscope::game::metric

#endif