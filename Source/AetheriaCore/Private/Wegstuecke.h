// Abstand zum naechsten Stueck vieler Wege. Rechnet wie len(q - (a + ab * t)) je Stueck, zieht die Wurzel aber erst am Ende: der kleinste Abstand hat auch das kleinste Quadrat.
#pragma once
#include "Aether/Math.h"
#include <vector>

namespace aether {
struct Wegstuecke {
	struct Stueck { V2 a, ab; float l2; }; std::vector<Stueck> s;
	explicit Wegstuecke(const std::vector<std::vector<V2>>& wege) { for (const auto& l : wege) for (size_t i = 0; i + 1 < l.size(); ++i) { const V2 ab = l[i + 1] - l[i]; s.push_back({l[i], ab, dot(ab, ab)}); } }
	float dist(V2 q) const { float d = 1e18f; for (const Stueck& k : s) { const V2 e = q - (k.a + k.ab * sat(dot(q - k.a, k.ab) / k.l2)); d = std::min(d, dot(e, e)); } return std::sqrt(d); }
};
} // namespace aether
