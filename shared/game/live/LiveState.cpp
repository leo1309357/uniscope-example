#include "game/live/LiveState.h"

#include <utility>

namespace uniscope::game {

LiveState::LiveState(std::shared_ptr<const CharacterModelDefinition> model) {
    setModel(std::move(model));
}

bool LiveState::setModel(std::shared_ptr<const CharacterModelDefinition> model) {
    if (model == nullptr) {
        return false;
    }
    std::string validationError;
    if (!model->validate(&validationError)) {
        return false;
    }
    const CharacterStateDefinition* defaultState = model->findState(model->defaultState);
    if (defaultState == nullptr) {
        return false;
    }
    model_ = std::move(model);
    currentState_ = defaultState;
    frameIndex_ = 0;
    frameElapsedSeconds_ = 0.0f;
    finished_ = false;
    return true;
}

bool LiveState::setState(const std::string& stateName) {
    if (model_ == nullptr) {
        return false;
    }
    if (currentState_ != nullptr && currentState_->name == stateName) {
        return true;
    }
    const CharacterStateDefinition* state = model_->findState(stateName);
    if (state == nullptr) {
        return false;
    }
    currentState_ = state;
    frameIndex_ = 0;
    frameElapsedSeconds_ = 0.0f;
    finished_ = false;
    return true;
}

void LiveState::restart() {
    frameIndex_ = 0;
    frameElapsedSeconds_ = 0.0f;
    finished_ = false;
}

void LiveState::update(float deltaSeconds) {
    if (currentState_ == nullptr || currentState_->frames.empty()
        || finished_ || !(deltaSeconds > 0.0f)) {
        return;
    }
    const float frameDuration = 1.0f / currentState_->fps;
    const std::size_t frameCount = currentState_->frames.size();
    frameElapsedSeconds_ += deltaSeconds;
    while (frameElapsedSeconds_ >= frameDuration) {
        frameElapsedSeconds_ -= frameDuration;
        if (frameIndex_ + 1 < frameCount) {
            ++frameIndex_;
        } else if (currentState_->loop) {
            frameIndex_ = 0;
        } else {
            frameIndex_ = frameCount - 1;
            frameElapsedSeconds_ = 0.0f;
            finished_ = true;
            break;
        }
    }
}

const std::string& LiveState::currentStateName() const {
    static const std::string kEmpty;
    return currentState_ != nullptr ? currentState_->name : kEmpty;
}

const std::string& LiveState::currentFrameResource() const {
    static const std::string kEmpty;
    if (currentState_ == nullptr || frameIndex_ >= currentState_->frames.size()) {
        return kEmpty;
    }
    return currentState_->frames[frameIndex_];
}

} // namespace uniscope::game