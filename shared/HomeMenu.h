#ifndef UNISCOPE_EXAMPLE_HOME_MENU_H
#define UNISCOPE_EXAMPLE_HOME_MENU_H

#include <memory>
#include <string>

#include "game/GameAction.h"

namespace uniscope::d2 {
class Renderer2D;
}

namespace uniscope::pal {
class IWindow;
}

namespace uniscope::example {

// Minimal ComplexUI main menu: the user-supplied background image fills the
// screen (aspect-preserving cover) and a single "开始游戏" button is anchored
// at the bottom. The host owns the window/loop; update() consumes the current
// PAL input frame, layout()s and updates the CxUI tree, and render() draws it
// between Renderer2D::beginFrame()/endFrame().
class HomeMenu {
public:
    HomeMenu();
    ~HomeMenu();

    HomeMenu(const HomeMenu&) = delete;
    HomeMenu& operator=(const HomeMenu&) = delete;

    // backgroundPath is the real filesystem path on desktop and the APK asset
    // path on Android. The GL context must be current.
    bool initialize(
        d2::Renderer2D& renderer,
        const std::string& backgroundPath,
        std::string* error = nullptr);

    // Call after window.beginInputFrame() and before window.clearFrameEdges().
    // Returns the game action triggered this frame; the "开始游戏" button is
    // wired to GameAction::createWorld(), otherwise GameAction::none().
    uniscope::game::GameAction update(
        pal::IWindow& window,
        d2::Renderer2D& renderer,
        float deltaSeconds);

    // Call between Renderer2D::beginFrame() and Renderer2D::endFrame().
    void render(
        d2::Renderer2D& renderer,
        int framebufferWidth,
        int framebufferHeight,
        float aspect);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace uniscope::example

#endif
