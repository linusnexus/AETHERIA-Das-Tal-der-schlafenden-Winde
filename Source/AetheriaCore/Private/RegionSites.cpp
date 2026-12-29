// Was an den Toren, Wegsteinen und Rastplaetzen steht. Licht und Sturm zeichnet die Buehne (Show), hier ist nur Stein, Holz, Eisen und Tuch.
#include "Regions/Regions.h"
#include "Aether/Folk.h"
#include "Aether/World.h"
#include "Aether/Aurelion.h"
#include "Aether/Fern.h"
#include "Arch.h"

namespace aether {
Col rahmenLicht(int region);
namespace {
constexpr V3 kUp{0, 0, 1};
const Col kStein = hex(0x9b978c), kFlechte = hex(0x87906a), kEisen = hex(0x3a3532), kHolz = hex(0x6d5038), kSeil = hex(0x8c7a5c);
struct Bau {
	World& w; Kit k; float gz(V3 p) const { return w.terrain.height(p.x, p.y); } V3 fuss(V3 p) const { p.z = gz(p); return p; }
	template <class F> void still(F&& f) { const bool c = k.collide; k.collide = false; f(); k.collide = c; }
	Bau(World& W, const char* id, uint32_t seed) : w(W), k(W.geo(id), {}, seed) {}
	// Findling, von Hand zugerichtet: unten breit, oben schmal, eine Seite glatt
	void stele(V3 fuss_, float yaw, float hoch, float breit, float dick, float neig, Col f) {
		const Quat q = qYaw(yaw) * qPitch(neig); constexpr int n = 6; for (int i = 0; i < n; ++i) { const float a = float(i) / n, b = float(i + 1) / n, w0 = breit * (1.f - .34f * a * a) * k.rng.range(.96f, 1.03f), d0 = dick * (1.f - .22f * a) * k.rng.range(.94f, 1.05f); const V3 c = fuss_ + rot(q, V3{k.rng.range(-.02f, .02f), 0, hoch * (a + b) * .5f - .25f}); k.box(Mat::Stone, c, {d0, w0, hoch / n * .5f + .02f}, k.vary(mix(f, kFlechte, .5f * sqr(1.f - a) * k.rng.f()), .06f), .05f * std::min(1.f, dick * 4), q * qYaw(k.rng.range(-.02f, .02f))); }
	}
	void tor(const GateDef& g) { // zwei hohe Windsteine mit Auge, dazwischen ein Seil mit Wimpeln; dahinter steht der Sturm
		const V3 f = yawDir(g.yaw), s{-f.y, f.x, 0}; V3 oben[2]; for (int i = 0; i < 2; ++i) { const float e = i ? 1.f : -1.f; const V3 b = fuss(g.p + s * (e * 4.3f)); const float H = i ? 6.4f : 5.8f; stele(b, g.yaw, H, .74f, .42f, .03f * e, kStein); const V3 kopf = b + V3{0, 0, H - .1f};
			k.lathe(Mat::Stone, kopf - f * .30f, {{.36f, 0}, {.62f, 0}, {.70f, .08f}, {.72f, .30f}, {.70f, .52f}, {.62f, .60f}, {.36f, .60f}, {.33f, .30f}, {.36f, 0}}, 26, k.vary(kStein, .05f), Quat::between(kUp, f)); // Steinring: durch sein Auge pfeift der Gegenwind
			still([&] { for (int j = 0; j < 5; ++j) { const float a = kPi * (.15f + .175f * float(j)); const V3 u = s * std::cos(a) + kUp * std::sin(a); k.tube(Mat::Iron, kopf + u * .36f, kopf - u * .36f, .007f, .007f, 4, kEisen); } // Saiten im Auge
				for (int j = 0; j < 9; ++j) { const float a = kTau * k.rng.f(); const V3 q = fuss(b + yawDir(a) * k.rng.range(.8f, 1.7f)); k.sphere(Mat::Leather, q, V3{k.rng.range(.14f, .34f), k.rng.range(.12f, .3f), k.rng.range(.08f, .2f)}, 7, k.vary(kStein * .85f, .12f)); } });
			oben[i] = kopf - s * (e * .5f) - V3{0, 0, .75f}; }
		still([&] { const int n = 16; auto P = [&](float t) { V3 p = mix(oben[0], oben[1], t); p.z -= 1.05f * 4 * t * (1 - t); return p; }; std::vector<V3> l; for (int i = 0; i <= n; ++i) l.push_back(P(float(i) / n)); k.path(Mat::Rope, l, .022f, 6, kSeil);
			for (int i = 1; i < 10; ++i) { const float t = float(i) / 10.f; const V3 a = P(t - .032f), b = P(t + .032f), c = P(t) - V3{0, 0, k.rng.range(.55f, .72f)}; const Col c0 = i % 3 == 0 ? hex(0xe8dcc2) : i % 3 == 1 ? hex(0xc8402c) : hex(0x7d8a86); Col u = k.vary(c0, .06f), v = u; u.a = 0; v.a = .9f; Mesh& M = k.g[Mat::Cloth]; const uint32_t q = uint32_t(M.v.size()); M.add({a, f, 0, 0, u}); M.add({b, f, 1, 0, u}); M.add({c, f, .5f, 1, v}); if (dot(cross(b - a, c - a), f) > 0) M.tri(q, q + 1, q + 2); else M.tri(q, q + 2, q + 1); } });
	}
	void wegstein(const GateDef& g) { // schulterhoch, die glatte Seite zum Weg, darauf der Pfeil des Landes und drei Kerben
		const V3 b = fuss(g.stone), f = yawDir(g.stoneYaw), s{-f.y, f.x, 0}; k.lathe(Mat::Stone, b - V3{0, 0, .3f}, {{.92f, 0}, {.92f, .36f}, {.84f, .44f}, {0, .46f}}, 9, k.vary(kStein * .92f, .05f)); stele(b + V3{0, 0, .2f}, g.stoneYaw, 1.95f, .46f, .20f, -.05f, kStein);
		still([&] { const V3 m = b + V3{0, 0, 1.34f} + f * .215f; const Col hell = hex(0xd9d2bf); const V3 ziel = norm(flat(g.p - g.stone)); const float e = dot(ziel, s) >= 0 ? 1.f : -1.f; for (float z : {.0f, .13f, .26f}) k.box(Mat::Plaster, m + V3{0, 0, z - .32f}, {.012f, .20f - .04f * z, .014f}, hell, .004f, qYaw(g.stoneYaw)); k.box(Mat::Plaster, m + V3{0, 0, .14f}, {.012f, .20f, .016f}, hell, .004f, qYaw(g.stoneYaw)); for (float a : {-1.f, 1.f}) k.box(Mat::Plaster, m + s * (e * .14f) + V3{0, 0, .14f + .05f * a}, {.012f, .085f, .015f}, hell, .004f, qYaw(g.stoneYaw) * qRoll(-.75f * a * e)); });
	}
	void rast(const RestDef& r, bool boden) { // Steinkreis mit offener Seite, in der Mitte eine Laterne auf einem Pfahl: sie brennt erst, wenn jemand sie entzuendet
		const V3 c = boden ? fuss(r.p) : r.p; auto at = [&](V3 p) { if (boden) p.z = gz(p); else p.z = c.z; return p; };
		for (int i = 0; i < 13; ++i) { const float a = kTau * (float(i) + .5f) / 13; if (std::fabs(wrapPi(a)) < .62f) continue; const V3 p = at(c + yawDir(r.yaw + a) * k.rng.range(2.25f, 2.42f)); const float h = k.rng.range(.30f, .52f); k.box(Mat::Stone, p + V3{0, 0, h * .5f - .12f}, {k.rng.range(.18f, .25f), k.rng.range(.34f, .46f), h * .5f + .12f}, k.vary(mix(kStein, kFlechte, .35f * k.rng.f()), .08f), .07f, qYaw(r.yaw + a + k.rng.range(-.12f, .12f)) * qPitch(k.rng.range(-.1f, .1f))); }
		still([&] { for (int j = 0; j < 3; ++j) { const float R = .62f + .52f * float(j); const int n = 7 + 6 * j; for (int i = 0; i < n; ++i) { const float a = kTau * (float(i) + .5f * float(j & 1)) / float(n); const V3 p = at(c + yawDir(r.yaw + a) * R); k.box(Mat::Stone, p + V3{0, 0, -.03f}, {.22f, R * kPi / float(n) * .9f, .05f}, k.vary(kStein * .94f, .10f), .02f, Quat::between(kUp, boden ? w.terrain.normal(p.x, p.y) : kUp) * qYaw(r.yaw + a)); } } });
		k.lathe(Mat::Stone, c - V3{0, 0, .25f}, {{.40f, 0}, {.40f, .45f}, {.34f, .52f}, {.12f, .55f}}, 10, k.vary(kStein, .05f)); const V3 o = c + V3{0, 0, .28f}; k.beam(Mat::Timber, o, o + V3{0, 0, .86f}, .11f, .11f, kHolz, .02f); const V3 l = o + V3{0, 0, .84f};
		k.lathe(Mat::Iron, l, {{0, 0}, {.17f, 0}, {.20f, .03f}, {.17f, .06f}, {.02f, .06f}}, 8, kEisen); still([&] { for (int i = 0; i < 4; ++i) { const V3 u = yawDir(r.yaw + kPi * (.25f + .5f * float(i))) * .15f; k.tube(Mat::Iron, l + u + V3{0, 0, .05f}, l + u + V3{0, 0, .46f}, .013f, .013f, 5, kEisen); } k.lathe(Mat::Glass, l + V3{0, 0, .06f}, {{.13f, 0}, {.15f, .12f}, {.13f, .38f}}, 12, {.5f, .5f, 1, 1}); k.lathe(Mat::Plaster, l + V3{0, 0, .06f}, {{.055f, 0}, {.05f, .16f}, {0, .17f}}, 9, hex(0xe7d9b4)); });
		k.lathe(Mat::Iron, l + V3{0, 0, .45f}, {{.23f, 0}, {.21f, .04f}, {.08f, .16f}, {.05f, .22f}, {0, .24f}}, 8, kEisen);
	}
	// Portalrahmen: ein Ring aus Steinkeilen auf zwei runden Stufen, darin Kupfer und Zeichen; die Krone sagt, wohin es geht. Das Licht im Rahmen zeichnet die Buehne
	void rahmen(V3 p, float yaw, int region) {
		const V3 f = yawDir(yaw), s{-f.y, f.x, 0}; const Col stein = region == kRegSturm ? hex(0x6b7484) : region == kRegKristall ? hex(0x7c86a0) : region == kRegStadt ? hex(0x7c7470) : region == kRegSpiegel ? hex(0xa4a8b0) : hex(0x45454e), metall = region == kRegSturm ? hex(0xb06a3c) : region == kRegStadt ? hex(0xb0903c) : hex(0x9aa0a8), licht = rahmenLicht(region);
		k.lathe(Mat::Stone, p - kUp * .5f, {{2.95f, 0}, {2.95f, .60f}, {2.85f, .66f}, {2.35f, .66f}, {2.35f, .78f}, {2.25f, .83f}, {0, .83f}}, 26, k.vary(stein, .05f), {}, 22); const V3 m = p + kUp * 2.5f; constexpr float R = 2.05f; constexpr int n = 17;
		for (int i = 0; i < n; ++i) { const float a = kTau * (float(i) + .5f) / n; const V3 u = s * std::cos(a) + kUp * std::sin(a), q = f * -1.f; const bool blech = i % 4 == 2; k.box(blech ? Mat::Brass : Mat::Stone, m + u * (R + (blech ? .02f : k.rng.range(-.03f, .05f))), {k.rng.range(.30f, .36f), (R + .34f) * kPi / n * .97f, blech ? .30f : .27f}, k.vary(blech ? metall : stein, .07f), .05f, lookQuat(u, q)); }
		still([&] { for (float y : {-1.f, 1.f}) { std::vector<V3> v; for (int i = 0; i <= 44; ++i) { const float a = kTau * float(i) / 44; v.push_back(m + (s * std::cos(a) + kUp * std::sin(a)) * (R - .38f) + f * (.17f * y)); } k.path(Mat::Brass, v, .05f, 6, k.vary(metall, .05f), .05f); for (int i = 0; i < 12; ++i) { const float a = kTau * (float(i) + .25f) / 12; const V3 u = s * std::cos(a) + kUp * std::sin(a), t = kUp * std::cos(a) - s * std::sin(a), o = m + u * (R + .02f) + f * (y * .31f); if (o.z < p.z + .5f) continue; k.path(Mat::Glow, {o - t * .10f - u * .10f, o + u * .12f, o + t * .10f - u * .04f, o + t * .02f + u * .02f * float(i % 3)}, .016f, 4, licht, .016f); } }
			for (int i = 0; i < 9; ++i) { const float a = kTau * k.rng.f(); const float r = k.rng.range(2.6f, 3.3f); k.sphere(Mat::Leather, p + yawDir(a) * r + kUp * .05f, V3{k.rng.range(.12f, .3f), k.rng.range(.12f, .26f), k.rng.range(.08f, .18f)}, 6, k.vary(stein * .8f, .12f)); }
			const V3 t = m + kUp * (R + .3f); switch (region) { // die Krone
			case kRegSturm: for (float y : {-1.f, 0.f, 1.f}) { const V3 o = t + s * (y * .55f) - kUp * (.12f * std::fabs(y)); const float h = y == 0 ? 1.9f : 1.15f; k.path(Mat::Brass, {o, o + kUp * (h * .4f) + s * .14f, o + kUp * (h * .45f) - s * .08f, o + kUp * h}, .075f, 6, metall, .012f); k.sphere(Mat::Glow, o + kUp * h, {.05f, .05f, .12f}, 6, licht); } break;
			case kRegKristall: crystals(k, t - kUp * .1f, kUp, 1.2f, 6, {licht.r, licht.g, licht.b, 1}); break;
			case kRegStadt: for (int i = -3; i <= 3; ++i) k.lathe(Mat::Brass, t + s * (.22f * float(i)), {{.04f, -.1f}, {.09f, .15f}, {.09f, 1.5f - .22f * std::fabs(float(i))}, {.07f, 1.52f - .22f * std::fabs(float(i))}, {0, 1.3f - .22f * std::fabs(float(i))}}, 10, k.vary(metall, .08f)); break;
			case kRegSpiegel: k.sphere(Mat::Glaze, t + kUp * .45f, {.42f, .42f, .42f}, 18, hex(0xdfe6ee)); break;
			default: for (int i = 0; i < 14; ++i) { const float a = kTau * k.rng.f(); const V3 u = s * std::cos(a) + kUp * std::sin(a); k.path(Mat::Rope, {m + u * (R + .2f), m + u * (R + .9f) + f * k.rng.range(-.3f, .3f), m + u * k.rng.range(3.f, 4.2f) + kUp * k.rng.range(-.2f, .8f)}, .018f, 4, hex(0xd8d4c8), .004f); } } });
	}
};
} // namespace
Col rahmenLicht(int region) { return region == kRegSturm ? hex(0xa8d0ff) : region == kRegKristall ? hex(0xc8f0ff) : region == kRegStadt ? hex(0xffd890) : region == kRegSpiegel ? hex(0xe8f0f4) : hex(0xfff0c8); }
static void sonnenrandSteg(World& w) { // der Rahmen ins Sturmreich steht auf einer eigenen Scholle neben dem Vorplatz des Sonnenrads
	Bau b(w, "himmel.portal", 9601); Kit& k = b.k; const V3 p = portals()[0].p, t = kCrownFore, d = norm(flat(p - t)), q{-d.y, d.x, 0}; const V3 a = t + d * 5.0f, e = p - d * 3.9f; const Col hell = hex(0xdcd4c6); rock(k, p - kUp * 3.1f, {4.6f, 4.3f, 3.1f}, 9602, Mat::Rock, true); b.still([&] { rock(k, p - kUp * 6.4f, {3.f, 2.7f, 3.6f}, 9603); crystals(k, p - kUp * 9.4f, kUp * -1.f, 2.2f, 5, {.66f, .82f, 1.f, .8f}); });
	k.lathe(Mat::Marble, p - kUp * .7f, {{0, 0}, {4.3f, 0}, {4.3f, .62f}, {4.2f, .70f}, {0, .70f}}, 34, k.vary(hell, .03f), {}, 26); const int n = 7; for (int i = 0; i < n; ++i) { const float x = (float(i) + .5f) / float(n); const V3 c = mix(a, e, x); k.box(Mat::Marble, c - kUp * .14f, {len(e - a) / float(n) * .5f - .015f, 1.35f, .14f}, k.vary(hell, .05f), .03f, qYaw(yawOf(d))); if (i % 2 == 0) b.still([&] { rock(k, c - kUp * .75f, {.6f, 1.1f, .55f}, uint32_t(9610 + i)); }); }
	const uint8_t f0 = k.flags; k.flags = kTriThin; for (float y : {-1.f, 1.f}) { for (float x : {0.f, .5f, 1.f}) b.still([&] { const V3 o = mix(a, e, x) + q * (y * 1.28f); k.lathe(Mat::Marble, o, {{.13f, 0}, {.09f, .1f}, {.07f, .5f}, {.10f, .9f}, {.12f, 1.f}, {0, 1.02f}}, 10, hell); }); b.still([&] { k.tube(Mat::Brass, a + q * (y * 1.28f) + kUp * .95f, e + q * (y * 1.28f) + kUp * .95f, .035f, .035f, 7, hex(0xd9a445)); }); k.colBox(mix(a, e, .5f) + q * (y * 1.3f) + kUp * .5f, {len(e - a) * .5f, .04f, .5f}, Mat::Marble, qYaw(yawOf(d))); } k.flags = f0;
}
static void buildWays(World& w) { // Wegpunkte auf allen Landwegen; wo sich Wege treffen, treffen sie sich an einem Ort
	std::vector<std::pair<V2, int>> ends; const size_t old = w.nav.n.size(); auto at = [&](V2 p) { for (const auto& [q, i] : ends) if (len(V2{q.x - p.x, q.y - p.y}) < 1.5f) return i; const LandSite* site = nullptr; for (const LandSite& s : landSites()) if (len(V2{s.p.x - p.x, s.p.y - p.y}) < 1.5f) site = &s;
		const int i = w.nav.add(site ? "land." + std::string(site->id) : "land.kreuz." + std::to_string(ends.size()), {p.x, p.y, w.terrain.height(p.x, p.y)}); ends.push_back({p, i}); if (site) if (const int hof = w.nav.find(std::string(site->id) + ".hof"); hof >= 0) w.nav.link(i, hof); /* Bauten eines Kampfplatzes haengen an <ort>.hof */ if (site && std::string(site->kind) == "tal") { int best = -1; float bd = 40.f; for (size_t k = 0; k < old; ++k) if (!w.nav.n[k].to.empty()) if (const float d = distXY(w.nav.n[k].p, w.nav.n[size_t(i)].p); d < bd) { bd = d; best = int(k); } if (best >= 0) w.nav.link(best, i); } return i; };
	int k = 0; for (const LandWay& l : landWays()) { int prev = at(l.pts[0]); float s = 0; const std::string pre = "land.weg" + std::to_string(k++) + "."; int j = 0; for (size_t i = 1; i < l.pts.size(); ++i) { const V2 p = l.pts[i], q = l.pts[i - 1]; s += len(V2{p.x - q.x, p.y - q.y}); const bool last = i + 1 == l.pts.size(); int here = -1; if (last) here = at(p); else { for (const LandSite& t : landSites()) if (len(V2{t.p.x - p.x, t.p.y - p.y}) < 1.5f) here = at(p); if (here < 0 && s > 11.f) { V2 z = p; const V2 d = (p - q) * (1 / std::max(.01f, len(p - q))); for (float e = 0; e < 9 && folkSite(Realm::Valley, z.x, z.y, .8f); e += .5f) for (float side : {e, -e}) if (const V2 c{p.x - d.y * side, p.y + d.x * side}; !folkSite(Realm::Valley, c.x, c.y, .8f)) { z = c; break; } /* der Weg ins Hochtal streift ein Haus von Valdoria: man geht aussen herum */ here = w.nav.add(pre + std::to_string(j++), {z.x, z.y, w.terrain.height(z.x, z.y)}); } } if (here >= 0) { w.nav.link(prev, here); prev = here; s = 0; } } }
}
V3 restFlame(int i) { const RestDef& r = rests()[size_t(i)]; return r.p + V3{0, 0, 1.36f}; }
void buildFernTor(World& o, Fern f) { // Rueckrahmen und Rastlichter an einem Ort hinter den Portalen
	uint32_t n = 0; for (const RestDef& r : rests()) { const uint32_t s = 9400u + 11u * n++; if (fernAt(r.p) != f) continue; Bau b(o, (std::string(fernDef(f).id) + "rast").c_str(), s); b.rast(r, false); }
	for (size_t i = 0; i < portals().size(); ++i) if (const PortalDef& p = portals()[i]; portalBuilt(int(i)) && fernAt(p.back) == f) { Bau b(o, (std::string(fernDef(f).id) + "portal").c_str(), 9550u + uint32_t(i)); b.rahmen(p.back, p.backYaw, p.region); }
}
void buildRegions(World& w) {
	buildWays(w); uint32_t n = 0; for (const GateDef& g : gates()) { Bau b(w, "tore", 9100u + 7u * n++); b.tor(g); b.wegstein(g); }
	n = 0; for (const RestDef& r : rests()) { const uint32_t s = 9400u + 11u * n++; if (fernAt(r.p) != Fern::Kein) continue; Bau b(w, r.region == kRegUmbrael ? "tiefe.rastlichter" : "rastlichter", s); b.rast(r, r.region < int(kLands)); }
	sonnenrandSteg(w); for (size_t i = 0; i < portals().size(); ++i) if (portalBuilt(int(i))) { const PortalDef& p = portals()[i]; { Bau b(w, realmAt(p.p) == Realm::Sky ? "himmel.portal" : realmAt(p.p) == Realm::Deep ? "tiefe.portal" : "tore", 9500u + uint32_t(i)); b.rahmen(p.p, p.yaw, p.region); } }
}
} // namespace aether
