#ifndef UNISCOPE_EXAMPLE_GAME_LIVE_STATE_H
#define UNISCOPE_EXAMPLE_GAME_LIVE_STATE_H

#include "game/model/CharacterModel.h"

#include <cstddef>
#include <memory>
#include <string>

namespace uniscope::game {

// 角色模型的运行时状态名，与 model.json 中 "states" 的键一致。
namespace live_states {
inline constexpr const char* kIdle = "idle";
inline constexpr const char* kWalk = "walk";
inline constexpr const char* kRun = "run";
} // namespace live_states

// LiveState：管理角色模型的状态与资源映射的运行时对象。
//
// - 持有 CharacterModelDefinition（每个 State -> 帧位图资源列表的映射）；
// - 维护当前 State、当前帧索引与帧计时，负责逐帧动画推进；
// - 向渲染层给出当前帧的资源路径（相对资源包根，由 GameAssetPack 换算）。
class LiveState {
public:
    LiveState() = default;
    explicit LiveState(std::shared_ptr<const CharacterModelDefinition> model);
    ~LiveState() = default;

    LiveState(const LiveState&) = delete;
    LiveState& operator=(const LiveState&) = delete;

    // 绑定模型并进入模型的 defaultState。模型非法时返回 false。
    bool setModel(std::shared_ptr<const CharacterModelDefinition> model);

    const std::shared_ptr<const CharacterModelDefinition>& model() const { return model_; }
    const CharacterModelDefinition* modelDefinition() const { return model_.get(); }

    // 切换状态。状态不存在时返回 false 且保持原状态；
    // 重复设置当前状态不会打断播放进度。
    bool setState(const std::string& stateName);

    // 从当前状态的第一帧重新播放。
    void restart();

    // 按 deltaSeconds 推进逐帧动画。
    void update(float deltaSeconds);

    const std::string& currentStateName() const;
    const CharacterStateDefinition* currentState() const { return currentState_; }
    std::size_t currentFrameIndex() const { return frameIndex_; }
    // 当前状态、当前帧对应的位图资源路径（相对资源包根）；无可用帧时为空。
    const std::string& currentFrameResource() const;
    // 非循环状态播放到最后一帧后为 true。
    bool finished() const { return finished_; }

private:
    std::shared_ptr<const CharacterModelDefinition> model_;
    const CharacterStateDefinition* currentState_ = nullptr;
    std::size_t frameIndex_ = 0;
    float frameElapsedSeconds_ = 0.0f;
    bool finished_ = false;
};

} // namespace uniscope::game

#endif