#include "spiel.h"
#include "Aether/Hamlet.h"
#include <map>
TEST(zaehl_tmp, "Zaehlen: Dreiecke je Stueck in Heimholz") {
	const World& w = protoGame().world; for (size_t v = 0; v < villages().size(); ++v) { if (hamletOf(v) < 0) continue; std::map<int, int> cnt; for (const BlockSet& b : w.sets) if (b.village == int(v)) ++cnt[b.block]; size_t f = 0, r = 0; for (const auto& c : cnt) { const Block& b = w.blocks[size_t(c.first)]; f += b.full.triangles() * c.second; r += b.room.triangles() * c.second; printf("    %-22s x%d  Huelle %6zu  Einrichtung %6zu  fern %5zu\n", b.id.c_str(), c.second, b.full.triangles(), b.room.triangles(), b.away.triangles()); } printf("  %s: Huelle %zu Einrichtung %zu\n", villages()[v].id, f, r); }
}
