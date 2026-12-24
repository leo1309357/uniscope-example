#include "game/live/Player.h"

namespace uniscope::game {

void Player::update(World& world, float deltaSeconds) {
    setMoveInput(pendingInput_.moveX, pendingInput_.moveY, pendingInput_.run);
    Character::update(world, deltaSeconds);
}

} // namespace uniscope::game