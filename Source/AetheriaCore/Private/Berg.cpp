#include "Aether/Berg.h"
#include "Aether/Outer.h"

namespace aether {
bool bergTief(V3 p) {
	if (p.z < 40.f || p.z > 175.f) return false; if (p.x > kLochX0 + .5f && p.x < kLochX1 && p.y > kLochY0 && p.y < kLochY1) return p.z < 123.f && p.z > 101.f; // Torgang und Loggia
	return p.x > kLochX0 && p.z < landGround(p.x, p.y) - .35f;
}
float bergSpiegel() { static const float z = [] { const LandSite* s = landSite("dorf.zwerge"); return s ? s->z + kSchachtSpiegel : -1e9f; }(); return z; }
float& bergTor() { static float auf = 1; return auf; }
} // namespace aether
