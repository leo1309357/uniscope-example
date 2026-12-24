#include "game/Tile.h"

#include <utility>

namespace uniscope::game {

namespace tiles {

TileDefinition makeTileSand() {
    TileDefinition definition;
    definition.id = kTileSand;
    definition.name = kTileSandName;
    definition.texturePath = kTileSandTexturePath;
    definition.walkable = true;
    return definition;
}

} // namespace tiles

TileRegistry::TileRegistry() {
    registerTile(tiles::makeTileSand(), nullptr);
}

TileRegistry& TileRegistry::instance() {
    static TileRegistry registry;
    return registry;
}

const TileDefinition* TileRegistry::find(TileId id) const {
    for (const TileDefinition& definition : definitions_) {
        if (definition.id == id) {
            return &definition;
        }
    }
    return nullptr;
}

const TileDefinition* TileRegistry::findByName(const std::string& name) const {
    const auto it = idsByName_.find(name);
    if (it == idsByName_.end()) {
        return nullptr;
    }
    return find(it->second);
}

bool TileRegistry::registerTile(TileDefinition definition, std::string* error) {
    if (definition.id == kInvalidTile) {
        if (error != nullptr) {
            *error = "tile id must not be kInvalidTile";
        }
        return false;
    }
    if (definition.name.empty()) {
        if (error != nullptr) {
            *error = "tile name must not be empty";
        }
        return false;
    }
    if (find(definition.id) != nullptr) {
        if (error != nullptr) {
            *error = "duplicate tile id for " + definition.name;
        }
        return false;
    }
    if (idsByName_.find(definition.name) != idsByName_.end()) {
        if (error != nullptr) {
            *error = "duplicate tile name " + definition.name;
        }
        return false;
    }
    idsByName_.emplace(definition.name, definition.id);
    definitions_.push_back(std::move(definition));
    return true;
}

} // namespace uniscope::game