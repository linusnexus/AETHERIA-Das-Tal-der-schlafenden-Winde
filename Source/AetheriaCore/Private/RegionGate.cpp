// Tore: eine Wand aus Sturmwolken um jedes verschlossene Land, der Gegenwind darin, die Gasse zum Glasgrat und die Portale.
#include "Aether/Archiv.h"
#include "Aether/Fernwelt.h"
#include "Aether/Gerippe.h"
#include "Aether/Mond.h"
#include "Aether/Sturm.h"
#include "Regions/Regions.h"
#include "Aether/Game.h"
#include "Aether/Layout.h"

namespace aether {
// ------------------------------------------------------------------ Tore und Wegsteine, Lage aus dem Verzeichnis der Plaetze
static float wayYaw(V2 p, V2 toward) { // Richtung des Wegs am Tor, ins Land hinein
	float best = 1e9f; V2 d{}; for (const LandWay& w : landWays()) for (size_t i = 0; i + 1 < w.pts.size(); ++i) { const V2 a = w.pts[i], u = w.pts[i + 1] - a; const float L = len(u); if (L < .5f) continue; const float t = sat(dot(p - a, u) / (L * L)), q = len(p - a - u * t) - (dot(u, toward) > 0 && t < .5f ? 1.f : 0.f); if (q < best) { best = q; d = u * (1 / L); } }
	if (best > 12) d = toward * (1 / std::max(1e-3f, len(toward))); if (dot(d, toward) < 0) d = d * -1.f; return std::atan2(d.y, d.x);
}
const std::vector<GateDef>& gates() {
	static const std::vector<GateDef> v = [] {
		std::vector<GateDef> o; for (const LandSite& s : landSites()) if (std::string(s.kind) == "tor") {
			GateDef g; g.id = std::string(s.id).substr(4); g.region = int(s.land); g.p = {s.p.x, s.p.y, landHeight(s.p.x, s.p.y)}; const float r = len(s.p); const V2 m = landDef(s.land).mid - s.p, rad_ = s.p * (1 / std::max(1.f, r)), t = r < 360 ? rad_ * .75f + m * (.25f / std::max(1.f, len(m))) : m; g.yaw = wayYaw(s.p, t);
			const V3 f = yawDir(g.yaw), side{-f.y, f.x, 0}; const LandSite* q = landSite("stein." + g.id); V2 st = q ? q->p : (g.p - f * 5.f + side * 4.2f).xy(); g.stone = {st.x, st.y, landHeight(st.x, st.y)}; g.stoneYaw = yawOf(flat(g.p - f * 6.f - g.stone)); o.push_back(std::move(g)); }
		return o; }();
	return v;
}

// ------------------------------------------------------------------ Gasse: Der Glasgrat oeffnet vor den Aschelanden, der Weg dorthin beginnt aber am Aschetor
constexpr uint32_t kLane = 1u << 16;
static const std::vector<V2>& lane() { // kuerzester Weg ueber das Wegenetz vom Aschetor zum Tor des Glasgrats und ein Stueck weiter
	static const std::vector<V2> v = [] {
		std::vector<V2> p; std::vector<std::vector<std::pair<int, float>>> e; auto link = [&](int a, int b) { const float d = len(p[size_t(a)] - p[size_t(b)]); e[size_t(a)].push_back({b, d}); e[size_t(b)].push_back({a, d}); };
		for (const LandWay& w : landWays()) for (size_t i = 0; i < w.pts.size(); ++i) { p.push_back(w.pts[i]); e.push_back({}); if (i) link(int(p.size()) - 2, int(p.size()) - 1); }
		for (size_t a = 0; a < p.size(); ++a) for (size_t b = a + 1; b < p.size(); ++b) if (std::fabs(p[a].x - p[b].x) < 7 && std::fabs(p[a].y - p[b].y) < 7) link(int(a), int(b));
		const LandSite *from = landSite("tor.asche"), *gate = landSite("tor.glas"), *to = landSite("dorf.glas"); if (!from || !gate) return std::vector<V2>{};
		auto near = [&](V2 q) { size_t b = 0; for (size_t i = 0; i < p.size(); ++i) if (len(p[i] - q) < len(p[b] - q)) b = i; return b; };
		auto route = [&](V2 a, V2 b) { const size_t s = near(a), t = near(b); std::vector<float> c(p.size(), 1e9f); std::vector<int> prev(p.size(), -1); std::vector<uint8_t> done(p.size(), 0); c[s] = 0; for (;;) { size_t k = p.size(); for (size_t i = 0; i < p.size(); ++i) if (!done[i] && c[i] < 1e8f && (k == p.size() || c[i] < c[k])) k = i; if (k == p.size() || k == t) break; done[k] = 1; for (const auto& [j, d] : e[k]) if (c[k] + d < c[size_t(j)]) { c[size_t(j)] = c[k] + d; prev[size_t(j)] = int(k); } }
			std::vector<V2> o; if (c[t] > 1e8f) return std::vector<V2>{a, b}; for (int k = int(t); k >= 0; k = prev[size_t(k)]) o.push_back(p[size_t(k)]); std::reverse(o.begin(), o.end()); return o; };
		std::vector<V2> o = route(from->p, gate->p); const V2 in = from->p * (1 / len(from->p)); o.insert(o.begin(), from->p - in * 40.f); if (to) { const std::vector<V2> q = route(gate->p, to->p); o.insert(o.end(), q.begin(), q.end()); } return o; }();
	return v;
}
static float laneDist(float x, float y) { float d = 1e9f; const auto& l = lane(); for (size_t i = 0; i + 1 < l.size(); ++i) { const V2 a = l[i], u = l[i + 1] - a, q{x - a.x, y - a.y}; const float t = sat(dot(q, u) / std::max(1e-3f, dot(u, u))); d = std::min(d, len(q - u * t)); } return d; }

uint32_t shutLands(const Facts& f) {
	uint32_t b = 0; for (size_t k = 1; k < kLands; ++k) if (!f.has(std::string("tor.") + landDef(Land(k)).id)) b |= 1u << k; const uint32_t ash = 1u << int(Land::Asche), glass = 1u << int(Land::Glas); if ((b & ash) && !(b & glass)) b |= kLane; return b;
}
static float stormRaw(uint32_t shut, float x, float y) {
	float w[kLands]; landMix(x, y, w); float s = 0; for (size_t k = 1; k < kLands; ++k) if (shut >> k & 1) s += w[k]; if (s > 0 && (shut & kLane)) s *= smooth(24.f, 58.f, laneDist(x, y)); return sat(s);
}
float stormAt(uint32_t shut, float x, float y, V2* in) {
	if (in) *in = {}; const float r = std::sqrt(x * x + y * y); if (!(shut & 0x1feu) || r < 285.f) return 0; const float s = stormRaw(shut, x, y); if (!in || s <= 0) return s;
	constexpr float h = 3; V2 g{stormRaw(shut, x + h, y) - stormRaw(shut, x - h, y), stormRaw(shut, x, y + h) - stormRaw(shut, x, y - h)}; const V2 o{x / r, y / r}; const float l = len(g), flat_ = 1 - smooth(.004f, .03f, l); // mitten drin gibt es kein Gefaelle mehr: dann heisst hinein schlicht weg vom Tal
	g = l > 1e-5f ? g * (1 / l) : V2{}; g = g * (1 - flat_) + o * flat_; *in = g * (1 / std::max(1e-3f, len(g))); return s;
}
float gateWind(uint32_t shut, V3 from, V3& p, V3& v, float dt) {
	if (!shut || realmAt(p) != Realm::Valley || p.z < -30.f) return 0; V2 in; const float s = stormAt(shut, p.x, p.y, &in); if (s <= kStormEdge) return 0;
	const float k = smooth(kStormEdge, kStormHold, s), most = mix(6.f, -3.4f, k); const V3 n{in.x, in.y, 0}; const float went = dot(p - from, n), over_ = went - most * dt; // most: so schnell kommt man hier noch hinein, tiefer drin traegt der Wind hinaus
	if (over_ > 0) p -= n * std::min(over_, std::max(0.f, went) + 3.4f * dt); const float vn = dot(v, n); if (vn > most) v -= n * ((vn - most) * (1 - std::exp(-6 * dt))); return k;
}

// ------------------------------------------------------------------ Portale
const std::vector<PortalDef>& portals() {
	static const std::vector<PortalDef> v = {
		{"sturmreich", kRegSturm, "Am Rand des Sonnenrads", {486.f, 128.f, 352.f}, -kPi * .5f, kSturmAn, kPi * .5f, kSturmTor, -kPi * .5f},
		{"kristall", kRegKristall, "Am Schwarzen See", {196.f, 46.f, -401.f}, 0, kKristallAn, 0, kKristallTor, kPi},
		{"stadt", kRegStadt, "Hinter der Thronhalle", {132.f, 238.f, -404.f}, kPi, kStadtAn, kPi, kStadtTor, 0},
		{"spiegel", kRegSpiegel, "Am Ufer des Bergsees", {150.f, 60.f, 73.f}, 0, kSpiegelAn, yawOf({-12, 3, 0}), kSpiegelTor, yawOf({5, -4, 0})},
		{"leere", kRegLeere, "Am Siegelstein, wo der Faden riss", {157.9f, 36.2f, 73.f}, 1.88f, kLeereAn, yawOf({6, 4, 0}), kLeereTor, yawOf({-6, -4, 0})},
		{"gerippe", kRegGerippe, "Im Grasmeer, zwischen gebleichten Knochen", {-610.f, -624.f, 23.54f}, kPi * .5f, kGerippeAn, 0, kGerippeTor, kPi},
		{"archiv", kRegArchiv, "Bei Stundenbrunn, wo ein Buch offen im Sand liegt", {629.f, -378.f, 56.99f}, -.46f, kArchivAn, 0, kArchivTor, kPi},
		{"mond", kRegMond, "Am Bergsee, wo der Mond im Wasser steht", {154.f, 22.f, 72.95f}, .4f, kMondAn, 0, kMondTor, kPi}};
	return v;
}
bool portalBuilt(int i) { return i <= 7; } // je Ort freischalten, sobald er steht
const char* portalZu(int i) { // Welten im Rohbau: der Rahmen steht, laesst aber niemanden durch. Wer seine Welt fertig hat, nimmt genau seine Zeile weg
	switch (i) {
	// ---- gerippe
	case 5: return "Der Rahmen ist aus Knochen und warm wie eine Hand. Dahinter atmet etwas, aber es lässt noch niemanden durch.";
	// ---- archiv
	case 6: return "Die Seiten rascheln, doch auf der nächsten steht noch nichts. Dieses Kapitel wird erst geschrieben.";
	// ---- mond
	case 7: return "Der Mond steht im Rahmen wie im Wasser. Noch ist er nur ein Bild davon, und die Hand greift ins Nasse.";
	default: return nullptr; }
}
} // namespace aether
