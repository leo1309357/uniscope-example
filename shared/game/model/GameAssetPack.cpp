#include "game/model/GameAssetPack.h"

#include "game/model/Json.h"
#include "uniscope/pal/Assets.h"

#include <utility>

namespace uniscope::game {

void GameAssetPack::initialize(const pal::IAssetSource& assets, std::string packRoot) {
    assets_ = &assets;
    while (!packRoot.empty() && packRoot.back() == '/') {
        packRoot.pop_back();
    }
    packRoot_ = std::move(packRoot);
    modelCache_.clear();
}

std::string GameAssetPack::resolveResourcePath(const std::string& packRelativePath) const {
    if (packRelativePath.empty()) {
        return {};
    }
    const bool absolute = packRelativePath.front() == '/';
    if (absolute || packRoot_.empty()) {
        return packRelativePath;
    }
    return packRoot_ + "/" + packRelativePath;
}

bool GameAssetPack::readText(const std::string& packRelativePath, std::string* out) const {
    if (assets_ == nullptr || out == nullptr) {
        return false;
    }
    return assets_->readText(resolveResourcePath(packRelativePath), out);
}

std::shared_ptr<const CharacterModelDefinition> GameAssetPack::loadModelDefinition(
    const std::string& modelJsonPackRelativePath,
    std::string* error) const {
    if (assets_ == nullptr) {
        if (error != nullptr) {
            *error = "asset pack is not bound to an asset source";
        }
        return nullptr;
    }

    const auto cached = modelCache_.find(modelJsonPackRelativePath);
    if (cached != modelCache_.end()) {
        return cached->second;
    }

    const std::string logicalJsonPath = resolveResourcePath(modelJsonPackRelativePath);
    std::string text;
    if (!assets_->readText(logicalJsonPath, &text)) {
        if (error != nullptr) {
            *error = "failed to read model definition '" + logicalJsonPath + "'";
        }
        return nullptr;
    }

    json::Value root;
    std::string parseError;
    if (!json::parse(text, &root, &parseError)) {
        if (error != nullptr) {
            *error = logicalJsonPath + ": " + parseError;
        }
        return nullptr;
    }

    auto definition = std::make_shared<CharacterModelDefinition>();
    std::string modelError;
    if (!parseCharacterModelDefinition(root, definition.get(), &modelError)) {
        if (error != nullptr) {
            *error = logicalJsonPath + ": " + modelError;
        }
        return nullptr;
    }

    // Resource mapping validation: every frame listed by every state must exist
    // inside the pack, otherwise the model would render with holes later.
    for (const CharacterStateDefinition& state : definition->states) {
        for (const std::string& frame : state.frames) {
            const std::string logicalFramePath = resolveResourcePath(frame);
            if (!assets_->exists(logicalFramePath)) {
                if (error != nullptr) {
                    *error = logicalJsonPath + ": state '" + state.name
                        + "' maps missing frame resource '" + logicalFramePath + "'";
                }
                return nullptr;
            }
        }
    }

    modelCache_.emplace(modelJsonPackRelativePath, definition);
    return definition;
}

} // namespace uniscope::game