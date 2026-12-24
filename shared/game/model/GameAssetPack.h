#ifndef UNISCOPE_EXAMPLE_GAME_ASSET_PACK_H
#define UNISCOPE_EXAMPLE_GAME_ASSET_PACK_H

#include "game/model/CharacterModel.h"

#include <memory>
#include <string>
#include <unordered_map>

namespace uniscope::pal {
class IAssetSource;
}

namespace uniscope::game {

// 游戏资源包解析类。
//
// 一个资源包是 resources/assets/<pack>/ 目录（本示例为 gamescence）：
//   - 模型定义：models/character/kanata/model.json
//   - 模型位图：textures/model/character/kanata/<state>/frame-xxxx.png
//   - 地块位图：textures/tile/sand.png
//
// 资源包通过 PAL 的 IAssetSource 读取（Windows 走可执行文件旁的目录，
// Android 走 APK assets），因此同一份代码在两端都能解析 model.json。
// model.json 内的 "frames" 使用相对资源包根的路径（"/" 分隔），
// 由 resolveResourcePath() 拼成相对资源根的逻辑路径后交给 Texture2D 读取。
class GameAssetPack {
public:
    static constexpr const char* kDefaultRoot = "resources/assets/gamescence";

    GameAssetPack() = default;

    // 绑定资源源并设置资源包根目录（相对资源根）。
    void initialize(const pal::IAssetSource& assets, std::string packRoot = kDefaultRoot);

    bool isBound() const { return assets_ != nullptr; }
    const std::string& root() const { return packRoot_; }

    // 把资源包内相对路径（如 "textures/model/character/kanata/walk/frame-0001.png"）
    // 解析为相对资源根的逻辑路径（如 "resources/assets/gamescence/textures/..."）。
    std::string resolveResourcePath(const std::string& packRelativePath) const;

    // 读取资源包内的文本资源。
    bool readText(const std::string& packRelativePath, std::string* out) const;

    // 解析并校验角色模型 JSON（解析结果按路径缓存）。
    // 校验内容：格式版本、角色模型结构、每个 State 的帧资源路径都存在于资源包中。
    // 失败时返回 nullptr 并写入 error。
    std::shared_ptr<const CharacterModelDefinition> loadModelDefinition(
        const std::string& modelJsonPackRelativePath,
        std::string* error = nullptr) const;

private:
    const pal::IAssetSource* assets_ = nullptr;
    std::string packRoot_ = kDefaultRoot;
    mutable std::unordered_map<std::string, std::shared_ptr<const CharacterModelDefinition>>
        modelCache_;
};

} // namespace uniscope::game

#endif