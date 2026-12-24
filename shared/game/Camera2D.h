#ifndef UNISCOPE_EXAMPLE_GAME_CAMERA2D_H
#define UNISCOPE_EXAMPLE_GAME_CAMERA2D_H

#include "game/GameMetric.h"
#include "uniscope/d2/Geometry.h"

#include <algorithm>

namespace uniscope::game {

// 2D 镜头：位置使用世界标准度量（米），zoom = 1.0 时屏幕每米
// TileMetric::kBasePixelsPerMeter 像素。
class Camera2D {
public:
    d2::Vec2 position{0.0f, 0.0f}; // 镜头中心的世界坐标（米）
    float zoom = 1.0f;

    float pixelsPerMeter() const {
        return metric::TileMetric::kBasePixelsPerMeter * zoom;
    }

    d2::Rect visibleWorldRect(int framebufferWidth, int framebufferHeight) const {
        if (framebufferWidth <= 0 || framebufferHeight <= 0) {
            return {position, position};
        }
        const float ppm = pixelsPerMeter();
        const float halfWidth = static_cast<float>(framebufferWidth) * 0.5f / ppm;
        const float halfHeight = static_cast<float>(framebufferHeight) * 0.5f / ppm;
        return {
            {position.x - halfWidth, position.y - halfHeight},
            {position.x + halfWidth, position.y + halfHeight},
        };
    }

    // 世界米 -> Renderer2D 的“屏幕高度归一化坐标”（屏幕高 = 2.0，
    // y 向上；x 分量由渲染器再除以宽高比）。
    float renderUnitsPerMeter(int framebufferHeight) const {
        if (framebufferHeight <= 0) {
            return 1.0f;
        }
        return 2.0f * pixelsPerMeter() / static_cast<float>(framebufferHeight);
    }

    void setZoom(float newZoom) {
        zoom = std::clamp(
            newZoom,
            metric::TileMetric::kMinZoom,
            metric::TileMetric::kMaxZoom);
    }

    void zoomBy(float factor) {
        setZoom(zoom * factor);
    }
};

} // namespace uniscope::game

#endif