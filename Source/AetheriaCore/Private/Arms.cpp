#include "Aether/Arms.h"
#include "Aether/Game.h"

namespace aether {
Arm Arms::arm(const Game&, int) const { return Arm::Sword; }
Took Arms::guard(Game&, int, const Bite&) { return Took::None; }
} // namespace aether
