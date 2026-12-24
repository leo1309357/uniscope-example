#include "game/live/Character.h"

#include "game/World.h"
#include "game/live/LiveState.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace uniscope::game {

namespace {

constexpr float kInputDeadzone = 0.001f;

} // namespace

bool Character::initializeCharacter(
    World& world,
    Entity entity,
    std::shared_ptr<const CharacterModelDefinition> model,
    std::string* error) {
    if (!bind(world, entity, std::move(model), error)) {
        return false;
    }
    moveInputX_ = 0.0f;
    moveInputY_ = 0.0f;
    runRequested_ = false;
    moving_ = false;
    currentSpeedMps_ = 0.0f;
    if (!selectState(live_states::kIdle)) {
        if (error != nullptr) {
            *error = "character model '" + liveState_.model()->id
                + "' does not define an idle state";
        }
        return false;
    }
    liveState_.restart();
    syncTransform(world);
    return true;
}

void Character::setWalkSpeedMetersPerSecond(float speed) {
    if (speed > 0.0f && std::isfinite(speed)) {
        walkSpeedMps_ = speed;
    }
}

void Character::setRunSpeedMetersPerSecond(float speed) {
    if (speed > 0.0f && std::isfinite(speed)) {
        runSpeedMps_ = speed;
    }
}

void Character::setMoveInput(float moveX, float moveY, bool run) {
    moveInputX_ = std::clamp(moveX, -1.0f, 1.0f);
    moveInputY_ = std::clamp(moveY, -1.0f, 1.0f);
    runRequested_ = run;
}

bool Character::selectState(const char* primary, const char* fallback) {
    if (primary != nullptr && liveState_.setState(primary)) {
        return true;
    }
    if (fallback != nullptr && liveState_.setState(fallback)) {
        return true;
    }
    return false;
}

void Character::update(World& world, float deltaSeconds) {
    if (!isBound()) {
        return;
    }
    const float dt = std::max(deltaSeconds, 0.0f);

    float directionX = moveInputX_;
    float directionY = moveInputY_;
    const float inputLength = std::sqrt(directionX * directionX + directionY * directionY);
    moving_ = inputLength > kInputDeadzone;
    currentSpeedMps_ = 0.0f;

    if (moving_) {
        directionX /= inputLength;
        directionY /= inputLength;

        // Horizontal input decides which way Kanata faces; vertical-only input
        // keeps the current facing ("向北/向南遵循当前角色的朝向").
        if (moveInputX_ < -kInputDeadzone) {
            setFacing(LiveFacing::West);
        } else if (moveInputX_ > kInputDeadzone) {
            setFacing(LiveFacing::East);
        }

        currentSpeedMps_ = runRequested_ ? runSpeedMps_ : walkSpeedMps_;
        d2::Vec2 next{
            position_.x + directionX * currentSpeedMps_ * dt,
            position_.y + directionY * currentSpeedMps_ * dt,
        };
        const d2::Rect bounds = world.mapBoundsWorld();
        next.x = std::clamp(next.x, bounds.min.x, bounds.max.x);
        next.y = std::clamp(next.y, bounds.min.y, bounds.max.y);
        position_ = next;

        if (runRequested_) {
            selectState(live_states::kRun, live_states::kWalk);
        } else {
            selectState(live_states::kWalk, live_states::kIdle);
        }
    } else {
        selectState(live_states::kIdle);
    }

    liveState_.update(dt);
    syncTransform(world);
}

} // namespace uniscope::game