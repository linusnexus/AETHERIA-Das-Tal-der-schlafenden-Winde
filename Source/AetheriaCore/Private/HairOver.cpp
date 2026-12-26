// Haar und Bart liegen auf der Kleidung statt darin: was in Ruhelage unter dem Stoff steckt, wandert auf seine Aussenseite. Die Ketten ziehen mit, darum bleibt es auch in Bewegung draussen.
#include "Aether/HeroStage.h"
#include "Aether/Wear.h"
#include <unordered_map>

namespace aether {
namespace {
constexpr float kCell = .045f;
struct Tuchpunkt { V3 p, n; };
struct Feld { // Aussenseite des Stoffs um Hals und Schultern, in Zellen
	std::unordered_map<int64_t, std::vector<Tuchpunkt>> m; static int64_t key(int x, int y, int z) { return int64_t(x + 4096) << 32 | int64_t(y + 4096) << 16 | int64_t(z + 4096); } static int c(float v) { return int(std::floor(v / kCell)); }
	// tief: wie weit p unter der Aussenseite liegt (unter 0: darueber), n: hinaus. Mittel der naechsten Punkte, damit benachbarte Haare gleich ausweichen
	bool at(V3 p, float& tief, V3& n) const {
		V3 np, nn; float ws = 0; for (int x = -1; x <= 1; ++x) for (int y = -1; y <= 1; ++y) for (int z = -1; z <= 1; ++z) if (const auto i = m.find(key(c(p.x) + x, c(p.y) + y, c(p.z) + z)); i != m.end()) for (const Tuchpunkt& t : i->second) { const float d2 = len2(t.p - p); if (d2 > kCell * kCell) continue; const float w = 1 / (d2 * d2 + 1e-8f); np += t.p * w; nn += t.n * w; ws += w; }
		if (ws <= 0 || len2(nn) < 1e-12f) return false; n = norm(nn); tief = dot(np * (1 / ws) - p, n); return true;
	}
};
}
std::shared_ptr<const HairMesh> hairOver(const std::shared_ptr<const HairMesh>& h, const WearMesh* cloth, const BodyFit& f) {
	if (!h || !cloth || cloth->lod.empty()) return h; const V3 hals = f.rest[size_t(BodyBone::Neck)].p, brust = f.rest[size_t(BodyBone::Spine2)].p; const float oben = f.chin.z + .03f, unten = brust.z - .12f; Feld F; const float S = f.height / kOldTall;
	for (const SkinVertex& v : cloth->lod[0].v) { if (v.p.z > oben || v.p.z < unten || std::fabs(v.p.y) > .26f * S) continue; const float k = sat((v.p.z - brust.z) / std::max(.05f, hals.z - brust.z)); const V3 mitte{mix(brust.x, hals.x, k), std::clamp(v.p.y, -.10f * S * (1 - k), .10f * S * (1 - k)), v.p.z - .03f}; if (dot(v.n, norm(v.p - mitte)) < .15f) continue; /* Futter und Umschlag */ F.m[Feld::key(Feld::c(v.p.x), Feld::c(v.p.y), Feld::c(v.p.z))].push_back({v.p, v.n}); }
	if (F.m.empty()) return h; float most = 0; auto out = [&](V3 p, float luft) { V3 o = p; for (int k = 0; k < 3; ++k) { float t; V3 n; if (!F.at(p, t, n)) break; const float zu = t + luft; if (zu <= 0 || t > .055f) break; p += n * (zu * .8f); } most = std::max(most, dist(p, o)); return p; };
	auto r = std::make_shared<HairMesh>(*h); for (SkinLod& L : r->lod) for (SkinVertex& v : L.v) if (v.p.z < oben && v.p.z > unten) v.p = out(v.p, .004f + .004f * float(int(v.u) % 3)); // Lagen bleiben uebereinander
	for (HairChain& c : r->chain) { for (int k = 1; k < c.count; ++k) { V3& p = r->bones[size_t(c.first + k)].rest.p; if (p.z < oben && p.z > unten) p = out(p, c.r); } if (c.tip.z < oben && c.tip.z > unten) c.tip = out(c.tip, c.r); }
	if (most < .0015f) return h; char z[24]; std::snprintf(z, sizeof z, "@%08x", unsigned(std::hash<std::string>{}(cloth->id) & 0xffffffffu)); r->id += z; return r;
}
} // namespace aether
