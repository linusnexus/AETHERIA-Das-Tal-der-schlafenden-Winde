#include "Aether/Items.h"
#include "Aether/Game.h"

namespace aether {
const char* rarityName(Rarity r) { static const char* n[] = {"Schlicht", "Solide", "Selten", "Kostbar", "Sagenhaft", "Himmelsgewebt"}; return n[size_t(r)]; }
Col rarityCol(Rarity r) { static const Col c[] = {hex(0xb9b3a6), hex(0x6fae6a), hex(0x5a9fd8), hex(0xa779d6), hex(0xf0b548), hex(0xe9f2ee)}; return c[size_t(r)]; }
void Bag::spoils(Game&, const Spoils&) {}
const Gear* Bag::worn(const Game&, int, Slot) const { return nullptr; }
} // namespace aether
