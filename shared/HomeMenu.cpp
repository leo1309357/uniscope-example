#include "HomeMenu.h"

#include "complexui/CxAction.h"
#include "complexui/CxComponent.h"
#include "complexui/CxContext.h"
#include "complexui/CxInput.h"
#include "complexui/CxTypes.h"
#include "complexui/components/CxButtonGroup.h"
#include "complexui/containers/CxContainer.h"
#include "complexui/containers/CxStackContainer.h"
#include "complexui/input/CxPointer.h"
#include "complexui/layout/CxUiScale.h"

#include "Renderer2D.h"
#include "Texture2D.h"

#include "uniscope/pal/Input.h"
#include "uniscope/pal/Window.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <utility>
#include <vector>

namespace uniscope::example {

namespace {

constexpr const char* kStartLabel = "\xE5\xBC\x80\xE5\xA7\x8B\xE6\xB8\xB8\xE6\x88\x8F"; // 开始游戏
constexpr float kButtonBottomOffset = 0.16f;

// Paints the background texture with "cover" semantics: keep the image
// aspect ratio, scale until both screen axes are covered, and let the
// viewport clip the overflow. This avoids both letterboxing and stretching.
class CxCoverImage final : public complexui::CxComponent {
public:
    void setTexture(std::shared_ptr<d2::Texture2D> texture) {
        texture_ = std::move(texture);
    }

    void setImageLayer(int layer) {
        setLayer(layer);
    }

    complexui::CxMeasureResult measure(const complexui::MeasureContext& ctx) const override {
        (void)ctx;
        const float aspect = textureAspect();
        return {aspect, 1.0f};
    }

    void layout(const complexui::LayoutContext& ctx, const complexui::LayoutRect& bounds) override {
        (void)ctx;
        const float slotWidth = bounds.halfWidth * 2.0f;
        const float slotHeight = bounds.halfHeight * 2.0f;
        float halfWidth = bounds.halfWidth;
        float halfHeight = bounds.halfHeight;
        if (slotWidth > 0.0f && slotHeight > 0.0f) {
            const float slotAspect = slotWidth / slotHeight;
            const float imageAspect = textureAspect();
            if (imageAspect > slotAspect) {
                halfWidth = halfHeight * imageAspect;
            } else {
                halfHeight = halfWidth / imageAspect;
            }
        }
        const complexui::LayoutRect cover{
            bounds.centerX,
            bounds.centerY,
            halfWidth,
            halfHeight,
        };
        setBounds(cover);
        resetCollisionBounds(cover);
    }

    void render(const complexui::RenderContext& ctx) const override {
        if (texture_ == nullptr || !texture_->valid()) {
            return;
        }
        const complexui::LayoutRect& b = bounds();
        ctx.renderer.drawTexturedRect(
            b.centerX,
            b.centerY,
            b.halfWidth,
            b.halfHeight,
            ctx.aspect,
            *texture_);
    }

    bool hitTest(d2::Vec2 point) const override {
        (void)point;
        return false;
    }

    bool isNavigable() const override { return false; }

private:
    float textureAspect() const {
        if (texture_ == nullptr || texture_->height() <= 0) {
            return 1.0f;
        }
        return texture_->aspect();
    }

    std::shared_ptr<d2::Texture2D> texture_;
};

} // namespace

struct HomeMenu::Impl {
    std::string backgroundPath;
    std::shared_ptr<d2::Texture2D> backgroundTexture;
    std::unique_ptr<complexui::CxStackContainer> root;
    CxCoverImage* cover = nullptr;

    bool previousLeftDown = false;
    bool previousGamepadA = false;

    void createTree() {
        root = std::make_unique<complexui::CxStackContainer>();

        auto coverImage = std::make_unique<CxCoverImage>();
        coverImage->setImageLayer(0);
        complexui::CxConstraints coverConstraints;
        coverConstraints.anchor = complexui::CxAnchorPoint::Center;
        coverConstraints.widthPercent = 1.0f;
        coverConstraints.heightPercent = 1.0f;
        coverImage->setConstraints(coverConstraints);
        cover = coverImage.get();
        root->addChild(std::move(coverImage));

        std::vector<complexui::CxButtonSpec> buttons;
        complexui::CxButtonSpec start;
        start.label = kStartLabel;
        start.action = complexui::CxAction::startGame();
        buttons.push_back(std::move(start));

        auto group = std::make_unique<complexui::CxButtonGroup>(
            std::move(buttons),
            complexui::CxFlexDirection::Row);
        group->setLayer(10);
        complexui::CxConstraints groupConstraints;
        groupConstraints.anchor = complexui::CxAnchorPoint::BottomCenter;
        groupConstraints.anchorOffsetY = kButtonBottomOffset;
        group->setConstraints(groupConstraints);
        root->addChild(std::move(group));
    }

    bool ensureBackgroundTexture(d2::Renderer2D& renderer, std::string* error) {
        if (backgroundTexture != nullptr && backgroundTexture->valid()) {
            return true;
        }
        if (!renderer.hasDeviceResources()) {
            if (error != nullptr) {
                *error = "Renderer2D device resources are unavailable (GL context or shaders missing)";
            }
            return false;
        }

        auto loaded = std::make_shared<d2::Texture2D>(
            d2::Texture2D::loadFromFile(backgroundPath, d2::TextureQuality::High));
        if (!loaded->valid()) {
            if (error != nullptr) {
                *error = "failed to load background image: " + backgroundPath;
            }
            return false;
        }
        backgroundTexture = std::move(loaded);
        if (cover != nullptr) {
            cover->setTexture(backgroundTexture);
        }
        return true;
    }
};

HomeMenu::HomeMenu()
    : impl_(std::make_unique<Impl>()) {}

HomeMenu::~HomeMenu() = default;

bool HomeMenu::initialize(
    d2::Renderer2D& renderer,
    const std::string& backgroundPath,
    std::string* error) {
    impl_->backgroundPath = backgroundPath;
    impl_->createTree();
    renderer.restoreDeviceResources();
    return impl_->ensureBackgroundTexture(renderer, error);
}

uniscope::game::GameAction HomeMenu::update(
    pal::IWindow& window,
    d2::Renderer2D& renderer,
    float deltaSeconds) {
    if (impl_->root == nullptr) {
        return uniscope::game::GameAction::none();
    }

    // Rebuild GL resources and re-upload the background when Android recreates
    // its EGL context; Texture2D::valid() reports the stale generation as 0.
    renderer.restoreDeviceResources();
    if (renderer.hasDeviceResources()) {
        if (impl_->backgroundTexture == nullptr || !impl_->backgroundTexture->valid()) {
            impl_->ensureBackgroundTexture(renderer, nullptr);
        }
    }

    const int width = window.framebufferWidth();
    const int height = window.framebufferHeight();
    if (width <= 0 || height <= 0) {
        return uniscope::game::GameAction::none();
    }
    float aspect = window.framebufferAspect();
    if (!(aspect > 0.0f)) {
        aspect = static_cast<float>(width) / static_cast<float>(height);
    }

    complexui::CxUiScale::beginFrameForSetting(
        1,
        complexui::CxUiViewport{width, height, window.displayDensityDpi()});
    complexui::runCxLayout(
        *impl_->root,
        aspect,
        complexui::LayoutRect{0.0f, 0.0f, aspect, 1.0f});

    complexui::CxContext context;
    context.aspect = aspect;
    context.deltaSeconds = std::clamp(deltaSeconds, 0.0f, 0.1f);
    context.framebufferWidth = width;
    context.framebufferHeight = height;
    context.renderer = &renderer;

    complexui::CxInput& input = context.inputStorage;

    const pal::PointerState& pointer = window.pointer();
    const bool leftDown = pointer.cursorValid && pointer.leftDown;
    if (pointer.cursorValid) {
        const d2::Vec2 uiPoint = complexui::screenToUiNorm(
            pointer.cursorX,
            pointer.cursorY,
            width,
            height,
            aspect);
        input.pointer.valid = true;
        input.pointer.x = uiPoint.x;
        input.pointer.y = uiPoint.y;
        input.pointer.leftDown = leftDown;
        input.pointer.leftPressed = leftDown && !impl_->previousLeftDown;
        input.pointer.leftReleased = !leftDown && impl_->previousLeftDown;
    } else {
        input.pointer.valid = false;
        input.pointer.leftDown = false;
        input.pointer.leftPressed = false;
        input.pointer.leftReleased = impl_->previousLeftDown;
    }
    impl_->previousLeftDown = leftDown;

    for (const int keyCode : window.keyPresses()) {
        switch (keyCode) {
        case pal::key::Enter:
        case pal::key::Space:
            input.confirm = true;
            break;
        case pal::key::Up:
        case pal::key::Left:
            input.selectUp = true;
            break;
        case pal::key::Down:
        case pal::key::Right:
            input.selectDown = true;
            break;
        default:
            break;
        }
    }
    const bool gamepadA = window.isGamepadAPressed();
    if (gamepadA && !impl_->previousGamepadA) {
        input.confirm = true;
    }
    impl_->previousGamepadA = gamepadA;

    impl_->root->update(context);

    bool startRequested = false;
    while (std::optional<complexui::CxAction> action = impl_->root->consumeAction()) {
        if (action->kind == complexui::CxActionKind::StartGame) {
            startRequested = true;
        }
    }
    // "开始游戏" 接入创建世界 Action。
    return startRequested ? uniscope::game::GameAction::createWorld() : uniscope::game::GameAction::none();
}

void HomeMenu::render(
    d2::Renderer2D& renderer,
    int framebufferWidth,
    int framebufferHeight,
    float aspect) {
    if (impl_->root == nullptr || framebufferWidth <= 0 || framebufferHeight <= 0) {
        return;
    }
    const complexui::RenderContext context = complexui::makeRenderContext(
        renderer,
        aspect,
        nullptr,
        framebufferWidth,
        framebufferHeight);
    impl_->root->render(context);
}

} // namespace uniscope::example
