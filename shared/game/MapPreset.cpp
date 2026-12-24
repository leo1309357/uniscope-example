#include "game/MapPreset.h"

namespace uniscope::game {

MapPreset defaultMapPreset() {
    MapPreset preset;
    preset.id = "default";
    preset.displayName = "默认地图：砂块平地";
    preset.width = 1000;
    preset.height = 1000;
    preset.groundTile = tiles::kTileSand;
    return preset;
}

} // namespace uniscope::game