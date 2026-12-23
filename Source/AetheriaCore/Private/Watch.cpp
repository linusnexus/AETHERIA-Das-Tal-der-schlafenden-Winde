// Nachtwache: die alte Feuerstelle am Erlenrain und die beiden Wege, sie weiterzufuehren.
// Wachlaternen machen den Stollenweg sicher. Das Lockfeuer ruft die Wesen herbei, in drei Wellen, und gibt mehr zurueck.
#include "Aether/Game.h"
#include "Aether/Layout.h"
#include "Arch.h"

namespace aether {
using namespace layout;
static const Col kStein = hex(0x8f8980), kEisen = hex(0x3a3533), kHolz = hex(0x6a4a34);

bool watchSite(float x, float y, float m) { return len(V2{x, y} - kLure.xy()) < 4.6f + m; }
std::vector<V3> watchPosts(const World& w) { // entlang des Stollenwegs, abwechselnd links und rechts, so dass sich die Lichtkreise beruehren. Nur vor dem Bau der Pfosten fragen, sie zaehlen sonst selbst als Hindernis
	std::vector<V3> o; for (const Polyline& l : w.terrain.trails) if (l.id == "stollenweg") { float next = 5.f, s = 0; int side = 0; for (size_t i = 0; i + 2 < l.pts.size(); ++i) { const V3 a = l.pts[i].p, b = l.pts[i + 1].p; const float L = distXY(a, b); while (next <= s + L && L > 1e-3f) { const float t = (next - s) / L; const V3 d = norm(flat(b - a)), n{-d.y, d.x, 0}; V3 p{}; bool ok = false; for (int k = 0; k < 2 && !ok; ++k) { p = mix(a, b, t) + n * ((side % 2 ? -1.f : 1.f) * (k ? -1.f : 1.f) * 1.45f); p.z = w.terrain.height(p.x, p.y); const RayHit h = w.col.ray(p + V3{0, 0, 5}, {0, 0, -1}, 6); ok = w.waterAt(p + V3{0, 0, .1f}).z < p.z && (!h.hit || h.p.z < p.z + .3f); } if (ok) o.push_back(p); ++side; next += 9.4f; } s += L; } } return o;
}

void buildWatch(World& w) { // immer da: ein Ring aus Steinen, in dem frueher das Wachfeuer brannte
	Kit k(w.geo("feuerstelle"), {}, 1401); const V3 o = kLure; auto gz = [&](float x, float y) { return w.terrain.height(x, y); };
	for (int i = 0; i < 12; ++i) { if (i == 3 || i == 8) continue; const float a = kTau * float(i) / 12 + k.rng.range(-.05f, .05f), r = 1.42f; const V3 p{o.x + std::cos(a) * r, o.y + std::sin(a) * r, 0}; const float hh = k.rng.range(.13f, .22f); k.box(Mat::Stone, {p.x, p.y, gz(p.x, p.y) + hh * .55f}, {.17f, k.rng.range(.26f, .34f), hh}, k.vary(kStein, .14f), .05f, qYaw(a) * qPitch(k.rng.range(-.08f, .08f))); }
	const bool c0 = k.collide; k.collide = false; for (int i = 0; i < 60; ++i) { const float a = k.rng.range(0, kTau), r = 1.15f * std::sqrt(k.rng.f()); const V3 p{o.x + std::cos(a) * r, o.y + std::sin(a) * r, 0}; k.lathe(Mat::Stone, {p.x, p.y, gz(p.x, p.y) - .03f}, {{0, 0}, {.17f, 0}, {.15f, .045f}, {0, .055f}}, 6, k.vary(hex(0x3a3634), .2f), qYaw(a)); }
	const V2 way[] = {{57.6f, -14.9f}, {57.1f, -16.0f}, {56.3f, -17.0f}, {55.9f, -17.6f}}; for (size_t i = 0; i + 1 < std::size(way); ++i) for (int j = 0; j < 2; ++j) { const V2 p = mix(way[i], way[i + 1], (float(j) + .5f) / 2) + V2{j ? .15f : -.15f, 0}; const float r = k.rng.range(.22f, .30f); k.lathe(Mat::Stone, {p.x, p.y, gz(p.x, p.y) - .07f}, {{0, 0}, {r * .96f, 0}, {r, .06f}, {r * .93f, .092f}, {0, .098f}}, 8, k.vary(kStein, .13f), Quat::between({0, 0, 1}, w.terrain.normal(p.x, p.y)) * qYaw(k.rng.range(0, kTau))); }
	k.collide = c0; Arch A{w}; w.nav.add("lockfeuer.vor", {55.9f, -17.4f, gz(55.9f, -17.4f)}); int best = -1; float bd = 1e9f; const int me = w.nav.find("lockfeuer.vor"); for (size_t i = 0; i < w.nav.n.size(); ++i) if (w.nav.n[i].id.rfind("weg.stollenweg.", 0) == 0) if (const float d = dist(w.nav.n[i].p, w.nav.n[size_t(me)].p); d < bd) { bd = d; best = int(i); } if (best >= 0) w.nav.link(me, best);
	A.place("feuerstelle", "Alte Feuerstelle", "", PlaceKind::Landmark, o, 0, "lockfeuer.vor");
}
void watchWorks(World& w, const Facts& f, Kit& k) {
	Arch A{w}; auto quiet = [&](auto fn) { const bool c0 = k.collide; k.collide = false; fn(); k.collide = c0; };
	if (f.has("a.wachlaternen")) for (const V3& p : watchPosts(w)) { // Pfosten mit Arm ueber den Weg; auf dem Dach der Laterne sitzt ein Splitter
		V3 in{}; float bd = 1e9f; for (const Polyline& l : w.terrain.trails) if (l.id == "stollenweg") if (const PolyHit h = Terrain::nearest(l, p.x, p.y); h.d < bd) { bd = h.d; in = norm(flat(h.p - p), {0, 1, 0}); }
		k.box(Mat::Timber, p + V3{0, 0, 1.15f}, {.065f, .065f, 1.35f}, kHolz, .016f, qYaw(yawOf(in))); quiet([&] { k.lathe(Mat::Stone, p - V3{0, 0, .12f}, {{0, 0}, {.27f, 0}, {.25f, .20f}, {.17f, .27f}, {0, .27f}}, 9, k.vary(kStein, .1f)); k.beam(Mat::Timber, p + V3{0, 0, 2.36f}, p + in * .68f + V3{0, 0, 2.36f}, .07f, .07f, kHolz, .012f); k.beam(Mat::Timber, p + V3{0, 0, 1.92f}, p + in * .42f + V3{0, 0, 2.33f}, .05f, .05f, kHolz, .01f); const V3 l = p + in * .56f + V3{0, 0, 1.94f}; k.tube(Mat::Iron, l + V3{0, 0, .30f}, l + V3{0, 0, .39f}, .008f, .008f, 5, kEisen); A.lantern(k, l); k.lathe(Mat::Glow, l + V3{0, 0, .30f}, {{0, 0}, {.024f, .02f}, {.030f, .045f}, {0, .105f}}, 6, hex(0xaef0ea) * .7f); k.lathe(Mat::Brass, p + V3{0, 0, 2.49f}, {{0, 0}, {.075f, 0}, {.055f, .03f}, {.03f, .05f}, {0, .075f}}, 10, hex(0xb8863c)); }); }
	if (f.has("a.lockfeuer")) { // Schale auf Ziegelfuss, vier Pfosten mit Wimpeln halten den Ring zusammen
		const V3 o = kLure; k.colBox(o + V3{0, 0, .28f}, {.62f, .62f, .40f}, Mat::Stone); k.colBox(o + V3{0, 0, .28f}, {.62f, .62f, .40f}, Mat::Stone, qYaw(kPi * .25f)); k.colBox(o + V3{0, 0, .84f}, {.50f, .50f, .17f}, Mat::Iron);
		quiet([&] { for (int row = 0; row < 4; ++row) for (int i = 0; i < 12; ++i) { const float a = kTau * (float(i) + (row % 2 ? .5f : 0.f)) / 12; k.box(Mat::Stone, o + V3{std::cos(a) * .56f, std::sin(a) * .56f, -.02f + .15f * float(row)}, {.105f, .143f, .069f}, k.vary(hex(0xb0694a), .14f), .012f, qYaw(a)); } k.lathe(Mat::Stone, o + V3{0, 0, .505f}, {{0, 0}, {.74f, 0}, {.75f, .05f}, {.70f, .085f}, {0, .085f}}, 24, k.vary(kStein, .08f));
			for (int i = 0; i < 3; ++i) { const V3 d = yawDir(kTau * float(i) / 3 + .4f); k.path(Mat::Iron, {o + d * .52f + V3{0, 0, .59f}, o + d * .44f + V3{0, 0, .70f}, o + d * .50f + V3{0, 0, .86f}}, .028f, 7, kEisen, .022f); } k.lathe(Mat::Iron, o + V3{0, 0, .72f}, {{0, 0}, {.26f, .01f}, {.48f, .10f}, {.62f, .25f}, {.67f, .27f}, {.66f, .295f}, {.60f, .285f}, {.45f, .14f}, {0, .07f}}, 28, kEisen);
			for (int i = 0; i < 26; ++i) { const float a = k.rng.range(0, kTau), r = .44f * std::sqrt(k.rng.f()); k.sphere(Mat::Log, o + V3{std::cos(a) * r, std::sin(a) * r, .85f + .05f * k.rng.f()}, V3{.075f, .06f, .05f}, 7, k.vary(hex(0x2a2422), .3f)); } for (int i = 0; i < 5; ++i) { const float a = kTau * float(i) / 5 + .3f; k.tube(Mat::Log, o + V3{std::cos(a) * .42f, std::sin(a) * .42f, .88f}, o + V3{std::cos(a) * -.10f, std::sin(a) * -.10f, 1.16f}, .042f, .034f, 8, k.vary(hex(0x4a382c), .2f)); } });
		V3 top[4]; for (int i = 0; i < 4; ++i) { const V3 d = yawDir(kPi * .25f + kPi * .5f * float(i)); V3 p = o + d * 3.15f; p.z = w.terrain.height(p.x, p.y); top[i] = p + V3{0, 0, 2.55f}; k.box(Mat::Timber, p + V3{0, 0, 1.2f}, {.075f, .075f, 1.42f}, kHolz, .02f, qYaw(yawOf(d))); quiet([&] { k.lathe(Mat::Stone, p - V3{0, 0, .12f}, {{0, 0}, {.30f, 0}, {.27f, .22f}, {.18f, .30f}, {0, .30f}}, 9, k.vary(kStein, .1f)); k.lathe(Mat::Brass, p + V3{0, 0, 2.60f}, {{0, 0}, {.09f, 0}, {.07f, .03f}, {.10f, .10f}, {.05f, .16f}, {0, .20f}}, 12, hex(0xb8863c)); for (float z : {.72f, 1.02f, 1.32f}) k.box(Mat::Glow, p + V3{0, 0, z} - d * .074f, {.004f, .020f, .055f}, hex(0xffd873) * .30f, 0, qYaw(yawOf(d))); }); }
		quiet([&] { for (int i : {1, 3}) Arch::pennant(k, top[i], top[(i + 1) % 4], .42f, 9, hex(0xc8402c), hex(0xe8d9b8)); }); }
}

// ------------------------------------------------------------------ Lockfeuer: drei Wellen, dann ist der Boden voll Licht
const char* Game::lureWhy() const { return peaceful ? "In friedlichen Nächten bleibt es still." : !mobHour() ? "Erst wenn es dunkel ist, sehen sie das Feuer." : f.get("lichtsplitter") < 1 ? "Das Feuer braucht einen Lichtsplitter." : nullptr; }
bool Game::lureStart(int pl) {
	if (!f.has("a.lockfeuer") || lureWave() > 0 || lureWhy()) return false; f.add("lichtsplitter", -1); f.set("lockfeuer", 1); lureT = -2.2f; lureLeft = 0; emit(EvKind::Effect, -1, kLure + V3{0, 0, 1.1f}, "lockfeuer", "1"); emit(EvKind::Step, -1, kLure, "Das Lockfeuer brennt", "Drei Wellen kommen. Bleib in Bewegung und halte dich ans Licht."); (void)pl; return true;
}
void Game::tickLure(float dt) {
	const int w = lureWave(); if (w <= 0) return; int n = 0; bool here = false; for (const Player& p : players) if (p.used) { ++n; here |= distXY(p.m.p, kLure) < 46 && p.fight.down <= 0 && !p.fight.home; }
	if (!mobHour() || peaceful || !here) { lureAway += dt; if (!mobHour() || peaceful || lureAway > 6) { f.set("lockfeuer", 0); emit(EvKind::Effect, -1, kLure + V3{0, 0, 1.1f}, "lockfeuer", "0"); emit(EvKind::Toast, -1, kLure, "Das Lockfeuer ist niedergebrannt."); } return; } lureAway = 0; const float o = lureT; lureT += dt;
	if (o < 0 && lureT >= 0) { auto put = [&](MobKind k, int c) { for (int i = 0; i < c; ++i) { V3 q; if (mobSpot(kLure, 8.5f, 14.f, q)) if (Mob* b = spawnMob(k, q)) { b->lured = true; ++lureLeft; } } }; lureLeft = 0; if (w == 1) put(MobKind::Soot, 3 + n); else if (w == 2) { put(MobKind::Moth, 1 + n); put(MobKind::Soot, 1 + n); } else { put(MobKind::Stone, n > 2 ? 2 : 1); put(MobKind::Moth, 1 + n / 2); } return; }
	if (lureT < 1) return; int left = 0; for (const Mob& b : mobs) left += b.lured && b.st != MobSt::Fade; lureLeft = left; if (left > 0 && lureT < 150) return;
	if (w < 3) { f.set("lockfeuer", float(w + 1)); lureT = -3.f; emit(EvKind::Effect, -1, kLure + V3{0, 0, 1.1f}, "lockfeuer", std::to_string(w + 1)); return; }
	f.set("lockfeuer", 0); f.add("lockfeuer.mal", 1); emit(EvKind::Effect, -1, kLure + V3{0, 0, 1.1f}, "lockfeuer", "9"); for (int i = 0; i < 6; ++i) if (loot.size() < 40) { Loot l; l.id = ++lootId; l.kind = uint8_t(i < 4 ? 0 : i - 3); l.p = kLure + V3{0, 0, 1.3f}; const float a = kTau * float(i) / 6; l.v = V3{std::cos(a), std::sin(a), 0} * 2.4f + V3{0, 0, 5.f}; loot.push_back(l); }
	emit(EvKind::Step, -1, kLure, f.get("lockfeuer.mal") > 1 ? "Drei Wellen gehalten" : "Die Nacht gehört euch", "Das Feuer gibt zurück, was es gerufen hat. Sammel die Lichter ein, bevor der Morgen kommt.");
}

} // namespace aether
