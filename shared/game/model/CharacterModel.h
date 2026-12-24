#ifndef UNISCOPE_EXAMPLE_GAME_CHARACTER_MODEL_H
#define UNISCOPE_EXAMPLE_GAME_CHARACTER_MODEL_H

#include "uniscope/d2/Geometry.h"

#include <cstddef>
#include <string>
#include <vector>

namespace uniscope::game {

namespace json {
class Value;
}

// 角色模型的一个状态（State）的资源映射：逐帧位图 + 播放参数 + 绘制锚点。
//
// 对应 model.json 中 "states" 下的一项，例如 "idle" / "walk" / "run"。
struct CharacterStateDefinition {
    std::string name;                 // 状态名："idle" / "walk" / "run"
    float fps = 8.0f;                 // 逐帧动画帧率
    bool loop = true;                 // 是否循环播放
    float scale = 1.0f;               // 绘制缩放（叠加在 texelsPerMeter 之上）
    d2::Vec2 pivot{0.5f, 1.0f};       // 归一化锚点（x 从左 0，y 从上 0）：对齐到实体世界坐标
    bool directional = false;         // true = 贴图朝向为东，角色朝西时水平镜像翻转
    std::vector<std::string> frames;  // 帧位图路径，相对资源包根目录（resources/assets/gamescence）

    std::size_t frameCount() const { return frames.size(); }
};

// 角色模型定义：由资源包内 model.json 解析得到。
struct CharacterModelDefinition {
    int formatVersion = 1;
    std::string id;                   // 模型标识，例如 "kanata"
    std::string name;                 // 展示名
    std::string type = "character";   // 模型类型
    float texelsPerMeter = 64.0f;     // 纹理像素到世界米的换算：64 texel = 1 m = 1 个地图格
    std::string defaultState = "idle";
    std::vector<CharacterStateDefinition> states;

    const CharacterStateDefinition* findState(const std::string& stateName) const;
    bool validate(std::string* error = nullptr) const;
};

// 解析 model.json 的 JSON DOM。成功返回 true 并写入 out。
bool parseCharacterModelDefinition(
    const json::Value& root,
    CharacterModelDefinition* out,
    std::string* error = nullptr);

} // namespace uniscope::game

#endif