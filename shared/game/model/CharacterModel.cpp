#include "game/model/CharacterModel.h"

#include "game/model/Json.h"

#include <cmath>
#include <utility>

namespace uniscope::game {

const CharacterStateDefinition* CharacterModelDefinition::findState(
    const std::string& stateName) const {
    for (const CharacterStateDefinition& state : states) {
        if (state.name == stateName) {
            return &state;
        }
    }
    return nullptr;
}

bool CharacterModelDefinition::validate(std::string* error) const {
    if (id.empty()) {
        if (error != nullptr) {
            *error = "model id must not be empty";
        }
        return false;
    }
    if (type != "character") {
        if (error != nullptr) {
            *error = "unsupported model type '" + type + "' (expected 'character')";
        }
        return false;
    }
    if (!(texelsPerMeter > 0.0f) || !std::isfinite(texelsPerMeter)) {
        if (error != nullptr) {
            *error = "texelsPerMeter must be a positive number";
        }
        return false;
    }
    if (states.empty()) {
        if (error != nullptr) {
            *error = "model must define at least one state";
        }
        return false;
    }
    for (const CharacterStateDefinition& state : states) {
        if (state.name.empty()) {
            if (error != nullptr) {
                *error = "state name must not be empty";
            }
            return false;
        }
        if (!(state.fps > 0.0f) || !std::isfinite(state.fps)) {
            if (error != nullptr) {
                *error = "state '" + state.name + "' fps must be positive";
            }
            return false;
        }
        if (!(state.scale > 0.0f) || !std::isfinite(state.scale)) {
            if (error != nullptr) {
                *error = "state '" + state.name + "' scale must be positive";
            }
            return false;
        }
        if (state.pivot.x < 0.0f || state.pivot.x > 1.0f
            || state.pivot.y < 0.0f || state.pivot.y > 1.0f) {
            if (error != nullptr) {
                *error = "state '" + state.name + "' pivot must be within [0, 1]";
            }
            return false;
        }
        if (state.frames.empty()) {
            if (error != nullptr) {
                *error = "state '" + state.name + "' must map at least one frame resource";
            }
            return false;
        }
        for (const std::string& frame : state.frames) {
            if (frame.empty()) {
                if (error != nullptr) {
                    *error = "state '" + state.name + "' contains an empty frame path";
                }
                return false;
            }
        }
    }
    if (findState(defaultState) == nullptr) {
        if (error != nullptr) {
            *error = "defaultState '" + defaultState + "' is not defined in states";
        }
        return false;
    }
    return true;
}

bool parseCharacterModelDefinition(
    const json::Value& root,
    CharacterModelDefinition* out,
    std::string* error) {
    if (out == nullptr) {
        if (error != nullptr) {
            *error = "model output must not be null";
        }
        return false;
    }
    if (!root.isObject()) {
        if (error != nullptr) {
            *error = "model.json: root must be a JSON object";
        }
        return false;
    }

    CharacterModelDefinition model;

    if (const json::Value* formatVersion = root.find("formatVersion")) {
        if (!formatVersion->isNumber()) {
            if (error != nullptr) {
                *error = "model.json: 'formatVersion' must be a number";
            }
            return false;
        }
        model.formatVersion = static_cast<int>(formatVersion->asNumber());
        if (model.formatVersion != 1) {
            if (error != nullptr) {
                *error = "model.json: unsupported formatVersion "
                    + std::to_string(model.formatVersion);
            }
            return false;
        }
    }

    const json::Value* id = root.find("id");
    if (id == nullptr || !id->isString() || id->asString().empty()) {
        if (error != nullptr) {
            *error = "model.json: 'id' must be a non-empty string";
        }
        return false;
    }
    model.id = id->asString();

    if (const json::Value* name = root.find("name")) {
        if (!name->isString()) {
            if (error != nullptr) {
                *error = "model.json: 'name' must be a string";
            }
            return false;
        }
        model.name = name->asString();
    } else {
        model.name = model.id;
    }

    if (const json::Value* type = root.find("type")) {
        if (!type->isString()) {
            if (error != nullptr) {
                *error = "model.json: 'type' must be a string";
            }
            return false;
        }
        model.type = type->asString();
    }

    if (const json::Value* texelsPerMeter = root.find("texelsPerMeter")) {
        if (!texelsPerMeter->isNumber()) {
            if (error != nullptr) {
                *error = "model.json: 'texelsPerMeter' must be a number";
            }
            return false;
        }
        model.texelsPerMeter = static_cast<float>(texelsPerMeter->asNumber());
    }

    if (const json::Value* defaultState = root.find("defaultState")) {
        if (!defaultState->isString()) {
            if (error != nullptr) {
                *error = "model.json: 'defaultState' must be a string";
            }
            return false;
        }
        model.defaultState = defaultState->asString();
    }

    const json::Value* states = root.find("states");
    if (states == nullptr || !states->isObject()) {
        if (error != nullptr) {
            *error = "model.json: 'states' must be an object mapping state name to resources";
        }
        return false;
    }

    for (const json::Value::Member& member : states->asObject()) {
        const std::string& stateName = member.first;
        const json::Value& stateValue = member.second;
        const std::string prefix = "model.json: state '" + stateName + "': ";

        if (stateName.empty()) {
            if (error != nullptr) {
                *error = "model.json: state name must not be empty";
            }
            return false;
        }
        if (!stateValue.isObject()) {
            if (error != nullptr) {
                *error = prefix + "must be an object";
            }
            return false;
        }

        CharacterStateDefinition state;
        state.name = stateName;

        if (const json::Value* fps = stateValue.find("fps")) {
            if (!fps->isNumber()) {
                if (error != nullptr) {
                    *error = prefix + "'fps' must be a number";
                }
                return false;
            }
            state.fps = static_cast<float>(fps->asNumber());
        }
        if (const json::Value* loop = stateValue.find("loop")) {
            if (!loop->isBool()) {
                if (error != nullptr) {
                    *error = prefix + "'loop' must be a boolean";
                }
                return false;
            }
            state.loop = loop->asBool();
        }
        if (const json::Value* scale = stateValue.find("scale")) {
            if (!scale->isNumber()) {
                if (error != nullptr) {
                    *error = prefix + "'scale' must be a number";
                }
                return false;
            }
            state.scale = static_cast<float>(scale->asNumber());
        }
        if (const json::Value* pivot = stateValue.find("pivot")) {
            if (!pivot->isArray() || pivot->asArray().size() != 2
                || !pivot->asArray()[0].isNumber() || !pivot->asArray()[1].isNumber()) {
                if (error != nullptr) {
                    *error = prefix + "'pivot' must be an array of two numbers [x, y]";
                }
                return false;
            }
            state.pivot.x = static_cast<float>(pivot->asArray()[0].asNumber());
            state.pivot.y = static_cast<float>(pivot->asArray()[1].asNumber());
        }
        if (const json::Value* directional = stateValue.find("directional")) {
            if (!directional->isBool()) {
                if (error != nullptr) {
                    *error = prefix + "'directional' must be a boolean";
                }
                return false;
            }
            state.directional = directional->asBool();
        }

        const json::Value* frames = stateValue.find("frames");
        if (frames == nullptr || !frames->isArray() || frames->asArray().empty()) {
            if (error != nullptr) {
                *error = prefix + "'frames' must be a non-empty array of resource paths";
            }
            return false;
        }
        for (const json::Value& frame : frames->asArray()) {
            if (!frame.isString() || frame.asString().empty()) {
                if (error != nullptr) {
                    *error = prefix + "'frames' entries must be non-empty strings";
                }
                return false;
            }
            state.frames.push_back(frame.asString());
        }

        model.states.push_back(std::move(state));
    }

    if (model.states.empty()) {
        if (error != nullptr) {
            *error = "model.json: 'states' must not be empty";
        }
        return false;
    }

    // When defaultState is omitted, use the first declared state.
    const bool hadDefaultState = root.find("defaultState") != nullptr;
    if (!hadDefaultState) {
        model.defaultState = model.states.front().name;
    }

    if (!model.validate(error)) {
        return false;
    }
    *out = std::move(model);
    return true;
}

} // namespace uniscope::game