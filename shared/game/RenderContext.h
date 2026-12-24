#ifndef UNISCOPE_EXAMPLE_GAME_RENDER_CONTEXT_H
#define UNISCOPE_EXAMPLE_GAME_RENDER_CONTEXT_H

#include "game/Camera2D.h"

namespace uniscope::d2 {
class Renderer2D;
}

namespace uniscope::game {

// 传递给 ECS 渲染系统的一帧渲染上下文。
struct RenderContext {
    d2::Renderer2D* renderer = nullptr;
    const Camera2D* camera = nullptr;
    int framebufferWidth = 0;
    int framebufferHeight = 0;
    float aspect = 1.0f;
};

} // namespace uniscope::game

#endif