// Die Untere Muehle: bachabwaerts vom Dorf, seit dem grossen Hochwasser verlassen. Der Boden davor ist gelegt wie die Mahlflaeche eines Muehlsteins,
// rundum stecken die ausgedienten Steine. In der Mitte liegt der Haufen, der einmal Mahlgast war.
#include "Aether/Fern.h"
#include "Aether/Arena.h"
#include "Aether/Game.h"
#include "Aether/Outland.h"
#include "Arch.h"
#include "Wardens/Wardens.h"

namespace aether {
const std::vector<ArenaDef>& arenas() {
	static const std::vector<ArenaDef> a = [] { std::vector<ArenaDef> o; ArenaDef d;
#define HUETER_X(id) if (d = ArenaDef{}; id##Kit() && id##Arena(d)) o.push_back(d);
		HUETER(HUETER_X)
#undef HUETER_X
		return o; }(); return a;
}
bool mahlgastArena(ArenaDef& a) { a = {"mahlgast", "untere.muehle", {kMuehlX, kMuehlY}, kMuehlZ, kMuehlR, {1.35f, 1.35f, .9f}, .06f, "Bachabwärts antwortet etwas auf die Glocke. Es klingt wie ein Mühlstein, der sich dreht."}; return true; }
const ArenaDef* arenaOf(const std::string& id) { for (const ArenaDef& a : arenas()) if (id == a.warden) return &a; return nullptr; }
WardenSpot wardenSpot(const Game& g, int i) {
	WardenSpot s; const ArenaDef* a = i < 0 || i >= int(wardenDefs().size()) ? nullptr : arenaOf(wardenDefs()[size_t(i)].id); if (!a) return s; s.p = {a->p.x, a->p.y, a->z}; if (fernAt(s.p) == Fern::Kein) s.p.z = g.world.ground(s.p + V3{0, 0, 3}); /* hinter den Portalen ist der Platz eben auf a->z, und der Schlafende selbst laege dem Strahl im Weg */ s.r = a->r; s.ok = true; return s;
}
float wardenBoden(const Game& g, const WardenSpot& s, V3 p) { return fernAt(s.p) == Fern::Kein ? g.world.ground(p + V3{0, 0, 2}) : s.p.z; }
bool arenaTrail(const Polyline& l) { return l.id.rfind("muehl", 0) == 0 && l.id != "muehlbach"; }
bool arenaSite(const Terrain& t, float x, float y, float m) {
	for (const ArenaDef& a : arenas()) if (len(V2{x, y} - a.p) < a.r + 2.6f + m && fernAt({a.p.x, a.p.y, a.z}) == Fern::Kein) return true; // die Plaetze hinter den Portalen liegen nicht auf dem Land
	if (std::fabs(x - kMuehlHaus.x) < 5.f + m && y - kMuehlHaus.y < 4.f + m && kMuehlHaus.y - y < 5.6f + m) return true;
	for (const Polyline& l : t.trails) if (arenaTrail(l)) { const PolyHit q = Terrain::nearest(l, x, y); if (q.d < q.w + .3f + m) return true; }
	return false;
}

namespace {
constexpr V3 kUp{0, 0, 1};
const Col kBruch = hex(0x9a948a), kMoos = hex(0x6f7a4a), kEiche = hex(0x6b4b33), kGrau = hex(0x8a7a68), kMehl = hex(0xe9dfc8), kEisen = hex(0x3b3634);
struct Muehle {
	World& w; Kit k; const V3 c{kMuehlX, kMuehlY, 0};
	explicit Muehle(World& W) : w(W), k(W.geo("untere.muehle"), {}, 2107) {}
	float gz(float x, float y) const { return w.terrain.height(x, y); } V3 at(float a, float r) const { V3 p = c + yawDir(a) * r; p.z = gz(p.x, p.y); return p; }
	template <class F> void still(F&& f) { const bool c0 = k.collide; k.collide = false; f(); k.collide = c0; }
	void platte(V3 p, float yaw, float hx, float hy, Col f, float hoch = .02f) { k.box(Mat::Stone, {p.x, p.y, gz(p.x, p.y) + hoch - .05f}, {hx, hy, .05f}, k.vary(f, .10f), .018f, Quat::between(kUp, w.terrain.normal(p.x, p.y)) * qYaw(yaw)); }
	// ein Muehlstein: Loch, Luftfurchen, Eisenreif. n zeigt aus der Mahlflaeche
	void stein(V3 p, V3 n, float r, float dick, bool reif) {
		const Quat q = Quat::between(kUp, norm(n)) * qYaw(k.rng.f() * kTau); const Col f = k.vary(kBruch, .10f); k.lathe(Mat::Stone, p - rot(q, V3{0, 0, dick * .5f}), {{r * .17f, 0}, {r * .21f, 0}, {r * .5f, 0}, {r * .8f, 0}, {r - .06f, 0}, {r - .035f, .012f}, {r - .008f, .04f}, {r, .07f}, {r - .012f, dick * .5f}, {r, dick - .07f}, {r - .008f, dick - .04f}, {r - .035f, dick - .012f}, {r - .06f, dick}, {r * .8f, dick}, {r * .5f, dick}, {r * .21f, dick}, {r * .17f, dick}, {r * .15f, dick - .03f}, {r * .15f, .03f}, {r * .17f, 0}}, 26, f, q);
		still([&] { for (int i = 0; i < 8; ++i) for (int j = 0; j < 3; ++j) { const float a = kTau * float(i) / 8 + .26f * float(j), l = r * (.36f - .09f * float(j)), m = r * (.60f + .06f * float(j)); const V3 u = yawDir(a); k.box(Mat::Stone, p + rot(q, u * m + yawDir(a + kPi * .5f) * (.05f * float(j)) + V3{0, 0, dick * .5f - .002f}), {l, .018f, .006f}, f * .42f, 0, q * qYaw(a + .16f)); }
			if (reif) { std::vector<V3> o; for (int i = 0; i <= 28; ++i) o.push_back(p + rot(q, yawDir(kTau * float(i) / 28) * (r + .012f))); k.path(Mat::Iron, o, .026f, 5, hex(0x6a4a38)); } });
	}
	void boden() { // Pflaster in Ringen, davon ausgehend zehn geschwungene Hauptfurchen mit je drei Nebenfurchen
		still([&] {
			for (int j = 0; j < 7; ++j) { const float r = 1.0f + .86f * float(j); const int n = int(kTau * r / .92f); for (int i = 0; i < n; ++i) { if (k.rng.f() < .05f + .045f * float(j)) continue; const float a = kTau * (float(i) + (j & 1 ? .5f : 0.f)) / float(n); platte(at(a, r + k.rng.range(-.04f, .04f)), a + k.rng.range(-.05f, .05f), .385f, kPi * r / float(n) - .035f, mix(kBruch, kMehl, .30f + .25f * k.rng.f()), k.rng.range(.012f, .04f)); } }
			for (int i = 0; i < 10; ++i) { const float a0 = kTau * float(i) / 10; for (int e = 0; e < 4; ++e) { const float von = e == 0 ? 7.25f : 8.2f + 2.5f * float(e), da = .148f * float(e), hw = e == 0 ? .36f : .23f; for (float r = von; r < 17.9f; r += .93f) { if (k.rng.f() < .02f + .007f * r) continue; const float a = a0 + da + (r - 7.f) * .052f; platte(at(a, r + k.rng.range(-.03f, .03f)), a + .052f * r + k.rng.range(-.03f, .03f), .445f, hw * k.rng.range(.92f, 1.06f), mix(kBruch, kMehl, .14f + .16f * k.rng.f()), k.rng.range(.008f, .03f)); } } }
			for (int i = 0; i < 118; ++i) { const float a = kTau * float(i) / 118; if (k.rng.f() < .14f) continue; platte(at(a, 18.35f), a, .30f, .46f, mix(kBruch, kMoos, .3f * k.rng.f()), k.rng.range(.01f, .04f)); } // Rand der Mahlflaeche
			for (int i = 0; i < 26; ++i) { const float a = k.rng.f() * kTau, r = 1.6f + 5 * std::sqrt(k.rng.f()); const V3 p = at(a, r); k.lathe(Mat::Plaster, p - V3{0, 0, .035f}, {{0, 0}, {.34f + .3f * k.rng.f(), 0}, {.2f, .05f}, {0, .065f}}, 9, k.vary(kMehl, .05f), Quat::between(kUp, w.terrain.normal(p.x, p.y)) * qYaw(a)); } }); // Mehl, das keiner mehr zusammenkehrt
	}
	void ring() { // ausgediente Steine stecken im Boden, die Mahlflaeche zur Mitte; Luecken im Osten (Weg) und Suedwesten (Muehle)
		for (int i = 0; i < 15; ++i) { const float a = kTau * (float(i) + .5f) / 15 + k.rng.range(-.05f, .05f); const float ost = std::fabs(wrapPi(a - .03f)), sued = std::fabs(wrapPi(a - 4.45f)); if (ost < .24f || sued < .26f) continue;
			const float r = k.rng.range(.82f, 1.22f), dick = k.rng.range(.24f, .34f); V3 p = at(a, kMuehlR + 1.25f + k.rng.range(-.2f, .45f)); const V3 n = norm(yawDir(a + k.rng.range(-.25f, .25f)) * -1.f + V3{0, 0, k.rng.range(-.05f, .42f)}); p.z += r * k.rng.range(.18f, .62f); stein(p, n, r, dick, i % 3 == 0);
			still([&] { for (int j = 0; j < 5; ++j) { const V3 q = at(a + k.rng.range(-.06f, .06f), kMuehlR + 1.2f + k.rng.range(-.8f, .8f)); k.sphere(Mat::Leather, q, V3{k.rng.range(.10f, .26f), k.rng.range(.10f, .22f), k.rng.range(.06f, .14f)}, 6, k.vary(kBruch * .85f, .15f)); } }); }
		const V3 p = at(2.35f, kMuehlR - 2.2f); stein(p + V3{0, 0, .16f}, V3{.05f, .03f, 1}, 1.15f, .30f, true); stein(p + V3{.16f, -.1f, .47f}, V3{-.06f, .05f, 1}, 1.05f, .30f, false); // ein Stapel, der einmal Ersatz sein sollte
	}
	// Bruchsteinmauer von a nach b, hoehe(t) in Metern; Luecken: von, bis, unten, oben
	struct Loch { float a, b, z0, z1; };
	void mauer(Kit& q, V3 a, V3 b, const std::function<float(float)>& hoehe, const std::vector<Loch>& loch) {
		const V3 d = norm(b - a); const float L = len(b - a), yaw = yawOf(d); const bool c0 = q.collide; q.collide = false;
		for (int row = -1; row < 14; ++row) { const float z = .15f + .29f * float(row); for (float s = (row & 1) ? -.21f : 0.f; s < L;) { const float l = q.rng.range(.36f, .66f), m = std::min(L, s + l * .5f), h = hoehe(m); bool frei = z > h + q.rng.range(-.1f, .12f); for (const Loch& o : loch) frei |= m + l * .3f > o.a && m - l * .3f < o.b && z > o.z0 && z < o.z1; const float e = std::min(L + .1f, s + l); if (!frei) { const bool rand = z + .29f > h; q.box(Mat::Stone, a + d * ((std::max(s, -.1f) + e) * .5f) + V3{0, 0, z} + rot(qYaw(yaw), V3{0, q.rng.range(-.025f, .025f), 0}), {(e - std::max(s, -.1f)) * .5f - .012f, .235f, .138f}, q.vary(mix(kBruch, rand ? kMoos : kMehl, rand ? .45f : .12f), .13f), .03f, qYaw(yaw + q.rng.range(-.02f, .02f))); } s += l; } }
		q.collide = c0; const int n = int(L / .5f); for (int i = 0; i < n; ++i) { const float s = (float(i) + .5f) * L / float(n), h = hoehe(s); bool tuer = false; float sims = 0; for (const Loch& o : loch) if (s > o.a && s < o.b) { if (o.z0 < .3f) tuer = true; else sims = o.z0; } if (tuer || h < .2f) continue; const float hh = sims > 0 ? sims : h; q.colBox(a + d * s + V3{0, 0, hh * .5f - .15f}, {L / float(n) * .5f, .24f, hh * .5f + .15f}, Mat::Stone, qYaw(yaw)); }
	}
	void haus() { // vier Mauerreste um einen Dielenboden; Tuer nach Osten, das Rad liegt im Sueden am Bach
		Kit q(k.g, {{kMuehlHaus.x, kMuehlHaus.y, kMuehlHaus.z + .12f}, {}}, 2113); const float X = 4.f, Y = 3.f; Arch A{w};
		const V3 so{X, -Y, 0}, no{X, Y, 0}, nw{-X, Y, 0}, sw{-X, -Y, 0};
		mauer(q, so, no, [](float s) { return s < 1.7f ? 2.9f : s < 3.4f ? 2.75f - .1f * s : std::max(.5f, 2.2f - .52f * (s - 3.4f)); }, {{1.55f, 2.95f, 0, 2.18f}}); // Tuer
		mauer(q, no, nw, [](float s) { return .55f + .45f * std::sin(s * 1.3f + .4f) * std::sin(s * .7f) + .19f * s; }, {});
		mauer(q, nw, sw, [](float s) { return 2.0f + .52f * s - .10f * s * s + (s > 1.4f && s < 4.4f ? .9f : 0.f); }, {{2.1f, 3.3f, 1.05f, 2.1f}});
		mauer(q, sw, so, [](float s) { return 3.35f - .18f * std::fabs(s - 2.4f) - (s > 5.9f ? .55f * (s - 5.9f) : 0.f); }, {{3.9f, 4.7f, .95f, 1.55f}}); // Loch der Radwelle
		q.box(Mat::Timber, {X, -Y + 2.25f, 2.28f}, {.20f, .95f, .10f}, kEiche, .025f); q.box(Mat::Timber, {-X, .3f, 2.18f}, {.20f, .82f, .08f}, kEiche, .025f);
		{ const float dick = .06f; for (int i = 0; i < 17; ++i) { const float x = -X + .42f + .44f * float(i), y0 = -Y + .3f, y1 = Y - .3f; const float luecke = i == 5 || i == 6 ? 1.5f : i == 12 ? .9f : 0.f; const Col f = q.vary(kGrau, .16f); if (luecke > 0) { const float m = y0 + 1.1f + q.rng.f(); q.box(Mat::Floor, {x, (y0 + m) * .5f, -.03f}, {.205f, (m - y0) * .5f, dick * .5f}, f, .01f); q.box(Mat::Floor, {x, (m + luecke + y1) * .5f, -.03f}, {.205f, (y1 - m - luecke) * .5f, dick * .5f}, f, .01f); } else q.box(Mat::Floor, {x, 0, -.03f}, {.205f, (y1 - y0) * .5f, dick * .5f}, f, .01f); } q.colBox({0, 0, -.12f}, {X - .1f, Y - .1f, .12f}, Mat::Floor); }
		{ const bool c0 = q.collide; q.collide = false;
			q.beam(Mat::Timber, {-3.6f, 2.5f, .5f}, {1.4f, -2.75f, 3.1f}, .20f, .24f, kEiche, .03f); q.beam(Mat::Timber, {-1.9f, -2.8f, 3.15f}, {-3.75f, -.3f, 3.2f}, .15f, .19f, kEiche * .9f, .025f); q.beam(Mat::Timber, {-3.5f, -2.6f, 3.25f}, {-.7f, 1.6f, .10f}, .12f, .16f, kEiche * 1.1f, .02f); // Sparren, die der Regen gebracht hat
			for (int i = 0; i < 34; ++i) { const float a = q.rng.f() * kTau, r = 1.5f * std::sqrt(q.rng.f()); q.box(Mat::Shingle, V3{-2.4f, 1.2f, .03f + .10f * q.rng.f()} + yawDir(a) * r, {.15f, .10f, .012f}, q.vary(hex(0x7d6a58), .22f), .003f, qYaw(a * 3) * qPitch(q.rng.range(-.35f, .35f)) * qRoll(q.rng.range(-.3f, .3f))); }
			q.collide = c0; }
		{ // Mahlgang: der untere Stein liegt noch, der Trichter haengt schief darueber
			const V3 g{1.1f, -1.25f, 0}; q.box(Mat::Timber, g + V3{0, 0, .24f}, {.95f, .85f, .24f}, q.vary(kEiche, .08f), .03f); const V3 p = q.xf.at(g + V3{0, 0, .64f}); stein(p, {0, 0, 1}, .72f, .30f, true); const bool c0 = q.collide; q.collide = false;
			const Quat s = qRoll(.16f) * qPitch(-.12f); const V3 t = g + V3{.1f, .05f, 1.22f}; for (int i = 0; i < 4; ++i) { const float a = kPi * .5f * float(i); q.box(Mat::Planks, t + rot(s, rot(qYaw(a), V3{.30f, 0, .22f})), {.022f, .40f, .30f}, q.vary(kGrau, .10f), .006f, s * qYaw(a) * qPitch(-.42f)); } for (float x : {-1.f, 1.f}) for (float y : {-1.f, 1.f}) q.beam(Mat::Timber, g + V3{x * .62f, y * .56f, .46f}, t + rot(s, V3{x * .44f, y * .44f, .10f}), .06f, .06f, kEiche, .012f);
			for (int i = 0; i < 5; ++i) { const V3 b{-.9f - .48f * float(i % 3) + .2f * float(i / 3), -2.25f + .5f * float(i / 3), .02f}; q.lathe(Mat::Cloth, b, {{0, 0}, {.20f, .01f}, {.25f, .16f}, {.21f, .38f}, {.09f, .46f}, {.13f, .55f}, {0, .54f}}, 11, [&] { Col f = q.vary(hex(0xcbb893), .10f); f.a = 0; return f; }(), qPitch(q.rng.range(-.16f, .16f)) * qYaw(float(i))); } q.collide = c0; }
		{ const bool c0 = q.collide; q.collide = false; q.path(Mat::Iron, {{3.72f, .55f, 1.95f}, {3.42f, .55f, 2.02f}, {3.32f, .55f, 1.94f}}, .014f, 6, kEisen); q.collide = c0; A.lantern(q, {3.32f, .55f, 1.62f}); } // sie brennt noch. Niemand weiss, wer Oel nachfuellt
		Arch::bench(q, {-3.35f, .55f, 0}, .24f, .72f, kGrau);
		w.nav.add("muehle.innen", q.xf.at({1.2f, .75f, .02f})); w.nav.add("muehle.tuer", q.xf.at({X + .9f, -Y + 2.25f, -.05f})); A.place("untere.muehle.haus", "Mahlstube der Unteren Mühle", "untere.muehle", PlaceKind::Room, q.xf.at({1.2f, .75f, .02f}), 0, "muehle.innen");
	}
	void rad() { // unterschlaechtig, aus dem Lager gerutscht: lehnt an der Mauer, die Haelfte der Schaufeln fehlt
		const V3 m{kMuehlHaus.x + .15f, kMuehlHaus.y - 4.45f, 0}; const float R = 2.15f; const V3 o{m.x, m.y, gz(m.x, m.y - .4f) + R * .80f}; const Quat q = qRoll(-.17f) * qPitch(.05f); // Achse entlang y
		auto P = [&](float a, float r, float y) { return o + rot(q, V3{std::cos(a) * r, y, std::sin(a) * r}); };
		still([&] { for (float y : {-.42f, .42f}) for (float r : {R, R * .74f}) { std::vector<V3> v; for (int i = 0; i <= 40; ++i) { if (y < 0 && r > R * .9f && i > 9 && i < 15) { if (v.size() > 1) k.path(Mat::Timber, v, .065f, 6, kEiche * .9f); v.clear(); continue; } v.push_back(P(kTau * float(i) / 40, r, y)); } k.path(Mat::Timber, v, r > R * .9f ? .072f : .05f, 6, kEiche * .92f); }
			for (int i = 0; i < 8; ++i) for (float y : {-.42f, .42f}) if (!(i == 2 && y < 0)) k.beam(Mat::Timber, P(kTau * float(i) / 8, .1f, y), P(kTau * float(i) / 8, R - .05f, y), .085f, .07f, k.vary(kEiche, .10f), .015f);
			for (int i = 0; i < 20; ++i) { if (i == 3 || i == 4 || i == 5 || i == 9 || i == 13 || i == 14 || i == 18) continue; const float a = kTau * float(i) / 20; k.box(Mat::Planks, P(a, R * .90f, 0), {R * .16f, .47f, .022f}, k.vary(kGrau * .9f, .14f), .006f, q * qPitch(-a)); } k.tube(Mat::Log, P(0, 0, -.75f), P(0, 0, 1.9f), .15f, .15f, 12, kEiche); });
		k.colBox(o, {R * .78f, .42f, R * .85f}, Mat::Timber, q); w.nav.add("muehle.rad", {m.x + 3.6f, m.y + .5f, gz(m.x + 3.6f, m.y + .5f)});
	}
	void wegweiser() { V3 p{-103.f, -3.9f, 0}; p.z = gz(p.x, p.y); k.box(Mat::Timber, p + V3{0, 0, 1.15f}, {.07f, .07f, 1.30f}, kEiche, .02f); still([&] { const float y = yawOf(V3{-20.f, 5.f, 0}); k.box(Mat::Planks, p + V3{0, 0, 2.02f} + yawDir(y) * .42f, {.52f, .028f, .13f}, hex(0xb08a5c), .02f, qYaw(y)); for (float s : {-1.f, 1.f}) k.box(Mat::Planks, p + V3{0, 0, 2.02f + s * .055f} + yawDir(y) * .99f, {.13f, .026f, .045f}, hex(0xb08a5c), .01f, qYaw(y) * qPitch(s * .62f)); const V3 r = p + V3{0, 0, 1.62f} + yawDir(y + kPi * .5f) * .08f; k.lathe(Mat::Stone, r, {{.045f, 0}, {.19f, 0}, {.20f, .03f}, {.19f, .06f}, {.045f, .06f}}, 16, kBruch, Quat::between(kUp, yawDir(y + kPi * .5f))); }); } // das Zeichen: ein kleiner Muehlstein
};
}
void mahlgastPlatz(World& w) {
	Muehle M(w); M.boden(); M.ring(); M.haus(); M.rad(); M.wegweiser(); auto punkt = [&](const char* id, float a, float r) { w.nav.add(id, M.at(a, r)); }; punkt("muehle.ost", .03f, 15.5f); punkt("muehle.sued", 4.72f, 14.5f); punkt("muehle.west", 2.9f, 12.f); punkt("muehle.nord", 1.35f, 12.f); punkt("muehle.suedost", 5.4f, 13.f);
	Arch A{w}; A.chain({"muehle.ost", "muehle.nord", "muehle.west", "muehle.sued", "muehle.suedost", "muehle.ost"}); A.chain({"muehle.tuer", "muehle.innen"}); A.chain({"muehle.tuer", "muehle.rad"});
	auto zum = [&](const char* id, const char* weg, bool ende) { int best = -1, n = -1; const std::string pre = std::string("weg.") + weg + "."; for (size_t i = 0; i < w.nav.n.size(); ++i) if (w.nav.n[i].id.rfind(pre, 0) == 0) { const int m = std::atoi(w.nav.n[i].id.c_str() + pre.size()); if (n < 0 || (ende ? m > n : m < n)) { n = m; best = int(i); } } if (best >= 0) w.nav.link(best, w.nav.find(id)); }; zum("muehle.ost", "muehlweg", true); zum("muehle.sued", "muehlgasse", false); zum("muehle.tuer", "muehlgasse", true);
	{ const int z = w.nav.find("weg.muehlweg.0"); int best = -1; for (int i = 0; i < 8; ++i) if (const int r = w.nav.find("dreistegen.r" + std::to_string(i)); r >= 0 && (best < 0 || dist(w.nav.n[size_t(r)].p, w.nav.n[size_t(z)].p) < dist(w.nav.n[size_t(best)].p, w.nav.n[size_t(z)].p))) best = r; if (best >= 0) w.nav.link(best, z); } // der Weg beginnt am Dorfplatz von Dreistegen
	A.place("untere.muehle", "Untere Mühle", "", PlaceKind::Landmark, M.at(.03f, 15.5f), 0, "muehle.ost");
}
void buildArenas(World& w, Fern ort) { // ort: nur die Plaetze dort, Kein: alle im Land
#define HUETER_X(id) if (const FernPlatz* q = fernPlatz(#id); id##Kit() && (q ? fernAt(q->p) : Fern::Kein) == ort) id##Platz(w);
	HUETER(HUETER_X)
#undef HUETER_X
}
} // namespace aether
