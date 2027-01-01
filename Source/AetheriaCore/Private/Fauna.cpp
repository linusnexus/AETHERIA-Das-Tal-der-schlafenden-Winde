#include "Aether/Berg.h"
#include "Aether/Folk.h"
// Verhalten der Tiere. Jedes entscheidet nach Tageszeit, Hunger, Herde und Gefahr, was es als Naechstes tut; Warnrufe wecken die anderen.
// Weit weg von allen Figuren rechnet ein Tier nur etwa einmal je Sekunde, bleibt aber in seinem Tag. Es gilt der Gastgeber, Gaeste bekommen Meldungen.
#include "Aether/Fauna.h"
#include "Aether/Game.h"
#include "Aether/Heroes.h"
#include "Aether/Hollow.h"
#include "Aether/HudData.h"
#include "Aether/Isles.h"
#include "Aether/Layout.h"
#include "Arch.h"

namespace aether {
using namespace layout;
static const V3 kUp{0, 0, 1};
static float yawOf(V3 d, V3 other) { return yawOf(len(flat(d)) > 1e-4f ? d : other); }
static V3 slerpDir(V3 a, V3 b, float k) { return norm(rot(slerp({}, Quat::between(a, b), k), a), a); }

const KinDef& kinDef(Kin k) {
	using M = Mood; static const KinDef d[size_t(Kin::Count) + 1] = {
		{"gemse", "Gämse", "Lebt im Rudel am Steilhang über dem Bergsee. Wer zuerst etwas merkt, pfeift durch die Nase, und alle steigen dorthin, wo niemand folgt.", Realm::Valley, .78f, .30f, 1.1f, 8.4f, 5, 34, 15, .50f, .55f, 3.2f, 6.5f, 5, 21, 26, .12f, Kin::Count, {M::Graze, M::Call, M::Sleep}},
		{"murmel", "Murmeltier", "Eine Familie, vier Eingänge, immer jemand auf Wache. Ein Pfiff genügt, dann ist die Wiese leer. Auch die Gämsen hören darauf.", Realm::Valley, .20f, .15f, .8f, 4.7f, 9, 30, 9, .72f, .30f, .4f, 1.f, 7, 18.5f, 13, .25f, Kin::Count, {M::Graze, M::Call, M::Play}},
		{"fuchs", "Rotfuchs", "Schläft am Tag und geht in der Dämmerung los. Er hört eine Maus unter dem Gras und springt ihr auf den Kopf. Meistens.", Realm::Valley, .40f, .18f, 1.35f, 8.2f, 8, 30, 7, .60f, .50f, 1.4f, 4, 16.5f, 9, 55, .16f, Kin::Marmot, {M::Sleep, M::Pounce, M::Stalk}},
		{"adler", "Steinadler", "Kreist über dem Bergsee, ohne einmal zu schlagen. Nachts sitzt er auf seinem Horst am Gipfel.", Realm::Valley, .46f, .35f, 11, 24, .9f, 90, 0, .5f, 1, 0, 0, 7.5f, 18.3f, 46, .22f, Kin::Marmot, {M::Soar, M::Chase, M::Perch}},
		{"silberhase", "Silberhase", "Im silbernen Gras unsichtbar, bis er sich bewegt. Seine langen Ohren tragen ihn bei jedem Sprung ein Stück weiter, als er sollte.", Realm::Sky, .27f, .15f, 1.1f, 8.6f, 11, 24, 6, .62f, .45f, 2.2f, 6, 4.5f, 22, 17, .2f, Kin::Count, {M::Graze, M::Play, M::Sleep}},
		{"nordfuchs", "Nordlichtfuchs", "Sein Schweif ist kein Fell, sondern Licht. Er läuft voraus, setzt sich und wartet, bis man nachkommt.", Realm::Sky, .52f, .20f, 1.7f, 8.8f, 9, 60, 0, .50f, .6f, 4, 9, 0, 24, 30, 0, Kin::Count, {M::Lead, M::Call, M::Rest}},
		{"schleicher", "Wolkenschleicher", "Eine Katze aus Dunst und Hunger. Sie warnt, bevor sie springt. Wer dann zurückweicht, hat verstanden.", Realm::Sky, .86f, .36f, 1.4f, 10.5f, 5, 30, 0, .50f, .7f, 3, 8, 14.5f, 9, 17, .12f, Kin::Hare, {M::Sleep, M::Threat, M::Stalk}},
		{"", "", "", Realm::Valley, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0, 24, 1, 0, Kin::Count, {M::Rest, M::Rest, M::Rest}},
	}; return d[std::min(size_t(k), size_t(Kin::Count))];
}
const char* moodName(Mood m) { static const char* const n[] = {"schläft", "ruht", "frisst Kräuter", "trinkt", "streift umher", "spielt", "horcht auf", "ruft", "flieht", "ist im Bau", "lauscht", "pirscht", "jagt", "springt auf Mäuse", "frisst", "droht", "weicht zurück", "führt", "kreist", "sitzt auf dem Horst"}; return n[std::min(size_t(m), size_t(Mood::Count) - 1)]; }

// ------------------------------------------------------------------ Orte
static const V3 kNest{228.f, 88.f, 0}, kSoar{188.f, 44.f, 136.f}, kChamois{197.f, 92.f, 0}, kDenHigh{122.f, -44.f, 0}, kDenLow{-71.f, 57.f, 0};
const std::vector<V3>& marmotHoles() { static const std::vector<V3> h = {{203, -15, 0}, {210, -25, 0}, {195, -27, 0}, {188, -14, 0}}; return h; }
const std::vector<V3>& foxTrail() { static const std::vector<V3> t = [] { std::vector<V3> p; for (V2 q : {V2{304, 95}, V2{324, 99}, V2{341, 92}, V2{362, 78}, V2{388, 79}, V2{405, 98}}) p.push_back({q.x, q.y, isleTop(1, q.x, q.y)}); for (size_t i = 0; i < 5; ++i) p.push_back(rootWay()[i]); return p; }(); return t; }
bool faunaSite(float x, float y, float m) { for (const V3& h : marmotHoles()) if (len(V2{x - h.x, y - h.y}) < 1.7f + m) return true; for (const V3& d : {kDenHigh, kDenLow}) if (len(V2{x - d.x, y - d.y}) < 2.4f + m) return true; return len(V2{x - kNest.x, y - kNest.y}) < 1.3f + m; }
void buildFauna(World& w) {
	int n = 0; for (const V3& h : marmotHoles()) { // Bau: ein Loch im Hang, davor ein flacher Wall aus hellem Aushub
		const float z = w.terrain.height(h.x, h.y); const V3 nn = w.terrain.normal(h.x, h.y); const Quat q = Quat::between(kUp, nn) * qYaw(yawOf(flat(nn), {1, 0, 0})); Kit k(w.geo("murmelbau" + std::to_string(n)), {{h.x, h.y, z}, q}, 1300 + uint32_t(n)); ++n; k.collide = false; const Col dark{.012f, .009f, .008f, 1};
		{ Mesh& M = k.g[Mat::Rock]; const int S = 26; static const V2 prof[] = {{1.05f, -.09f}, {.80f, .03f}, {.56f, .12f}, {.38f, .14f}, {.28f, .05f}, {.23f, -.16f}}; const uint32_t o = uint32_t(M.v.size()); for (int j = 0; j < 6; ++j) for (int i = 0; i <= S; ++i) { const float a = kTau * float(i % S) / S, front = .5f + .5f * std::cos(a), wob = 1 + .16f * (vnoise(std::cos(a) * 2 + float(n) * 7, std::sin(a) * 2, 5) - .5f); const float r = prof[j].x * wob * (j < 3 ? .72f + .5f * front : 1.f), zz = prof[j].y * (j < 5 ? .55f + .75f * front : 1.f); M.add({k.xf.at({r * std::cos(a), r * std::sin(a), zz}), k.xf.dir(kUp), 0, 0, Col{0, j == 0 ? 0.f : 1.f, 0, j > 3 ? .35f : 1.f}}); if (i && j) { const uint32_t p = o + uint32_t(j) * uint32_t(S + 1) + uint32_t(i), b = p - uint32_t(S + 1); M.quad(b - 1, b, p, p - 1); } } }
		{ Mesh& M = k.g[Mat::Hair]; const uint32_t c = M.add({k.xf.at({0, 0, -.13f}), k.xf.dir(kUp), .5f, .9f, dark}); for (int i = 0; i <= 18; ++i) { const float a = kTau * float(i) / 18; M.add({k.xf.at({.29f * std::cos(a), .29f * std::sin(a), -.10f}), k.xf.dir(kUp), .5f, .9f, dark}); if (i) M.tri(c, c + uint32_t(i), c + uint32_t(i) + 1); } }
		for (int i = 0; i < 5; ++i) { const float a = k.rng.range(-1.3f, 1.3f), r = k.rng.range(.6f, .95f); k.sphere(Mat::Rock, {r * std::cos(a), r * std::sin(a), .04f}, V3{.07f, .06f, .05f} * k.rng.range(.6f, 1.3f), 7, Col{1, 0, 0, 1}); }
	}
	{ const float z = w.terrain.height(kNest.x, kNest.y); Kit k(w.geo("horst"), {{kNest.x, kNest.y, z}, {}}, 1310); k.collide = false; for (int i = 0; i < 120; ++i) { const float a = k.rng.range(0, kTau), l = k.rng.f(), r = .62f + .34f * l; const V3 c{std::cos(a) * r, std::sin(a) * r, .08f + .34f * l}, d = norm(V3{-std::sin(a), std::cos(a), k.rng.range(-.25f, .25f)} + V3{std::cos(a), std::sin(a), 0} * k.rng.range(-.5f, .5f)); const float h = k.rng.range(.28f, .62f); k.tube(Mat::Log, c - d * h, c + d * h, .021f, .012f, 5, k.vary(hex(0x7b6650), .25f), false); } for (int i = 0; i < 26; ++i) { const float a = k.rng.range(0, kTau), r = k.rng.range(0, .55f); k.tube(Mat::Rope, {std::cos(a) * r, std::sin(a) * r, .12f}, {std::cos(a + .8f) * r * .7f, std::sin(a + .8f) * r * .7f, .16f}, .014f, .006f, 4, k.vary(hex(0xb7a878), .2f), false); } k.collide = true; k.colBox({0, 0, .14f}, {.7f, .7f, .16f}, Mat::Log); }
	n = 0; for (const V3& d : {kDenHigh, kDenLow}) { const float z = w.terrain.height(d.x, d.y); Kit k(w.geo("fuchsbau" + std::to_string(n)), {{d.x, d.y, z}, qYaw(n ? -.6f : 1.2f)}, 1320 + uint32_t(n)); ++n; rock(k, {-1.5f, -.75f, .2f}, {1.0f, .72f, .95f}, 1321 + uint32_t(n)); rock(k, {-1.45f, .95f, .1f}, {.85f, .66f, .8f}, 1331 + uint32_t(n)); rock(k, {-1.75f, .1f, 1.05f}, {1.1f, 1.25f, .42f}, 1341 + uint32_t(n)); k.collide = false; for (int i = 0; i < 18; ++i) { const float a = k.rng.range(-2.4f, 2.4f); k.tube(Mat::Rope, {-.7f + .5f * std::cos(a), .1f + .55f * std::sin(a), .03f}, {-.7f + .3f * std::cos(a + 1), .1f + .3f * std::sin(a + 1), .06f}, .016f, .005f, 4, k.vary(hex(0x9b8a5c), .25f), false); } }
}

// ------------------------------------------------------------------ Bestand
static bool within(float h, float a, float b) { return a <= b ? h >= a && h < b : h >= a || h < b; }
static float speedOf(const Player& p) { return len(p.m.v); }
void Game::bornFauna() {
	fauna.clear(); for (auto& a : watchT) for (float& q : a) q = 0; if (!authority) return; faunaRng = Rng(seed * 31u + 5u); Rng& r = faunaRng; uint8_t id = 0, herd = 0;
	auto put = [&](Kin k, V3 at, float scale, bool young) { Beast b; b.id = ++id; b.herd = herd; b.kin = k; b.scale = scale; b.young = young; b.home = at; b.phase = r.range(0, kTau); b.yaw = b.want = b.nyaw = r.range(-kPi, kPi); b.food = r.range(.3f, .9f); b.think = r.range(0, .2f); V3 o; b.p = at; b.p = padNear(b, at, k == Kin::Marmot ? 1.5f : 3.f, o) ? o : V3{at.x, at.y, bodenBei(world, at + V3{0, 0, 1}) + .02f}; if (k != Kin::Marmot && k != Kin::Aurora) b.home = b.p; b.goal = b.np = b.p; fauna.push_back(b); nextMood(fauna.back()); fauna.back().t = r.range(0, 3); };
	auto valley = [&](V3 q) { return V3{q.x, q.y, world.terrain.height(q.x, q.y)}; }; auto garden = [&](float x, float y) { return V3{x, y, isleTop(1, x, y)}; };
	++herd; for (int i = 0; i < 6; ++i) put(Kin::Chamois, valley(kChamois + yawDir(kTau * float(i) / 6) * r.range(3, 8)), i == 5 ? .62f : r.range(.92f, 1.08f), i == 5);
	++herd; for (int i = 0; i < 6; ++i) put(Kin::Marmot, valley(marmotHoles()[size_t(i % kHoles)]), i > 3 ? .68f : r.range(.92f, 1.1f), i > 3);
	++herd; put(Kin::Fox, valley(kDenHigh), 1, false); ++herd; put(Kin::Fox, valley(kDenLow), 1.04f, false);
	++herd; put(Kin::Eagle, valley(kNest) + V3{0, 0, .3f}, 1, false); { Beast& e = fauna.back(); e.home = valley(kNest) + V3{0, 0, .34f}; e.p = e.home; e.v = yawDir(e.yaw) * 8.f; }
	for (V2 q : {V2{322, 110}, V2{356, 66}}) { ++herd; for (int i = 0; i < 3; ++i) put(Kin::Hare, garden(q.x + r.range(-3, 3), q.y + r.range(-3, 3)), i == 2 ? .75f : 1.f, i == 2); }
	++herd; put(Kin::Aurora, foxTrail()[0], 1, false); ++herd; put(Kin::Stalker, garden(438, 104), 1, false);
	for (Beast& b : fauna) { const KinDef& D = kinDef(b.kin); if (within(hour, D.wake, D.sleep)) continue; b.hop = -1; b.speed = 0; if (b.kin == Kin::Marmot) b.p = b.goal = b.np = valley(marmotHoles()[b.id % kHoles]); setMood(b, b.kin == Kin::Marmot ? Mood::Hide : b.kin == Kin::Eagle ? Mood::Perch : Mood::Sleep, 60); b.t = 5; } // wer jetzt schlafen soll, schlaeft schon
}
Beast* Game::beastById(int id) { for (Beast& b : fauna) if (b.id == id) return &b; return nullptr; }

// ------------------------------------------------------------------ Boden und Schritte
static bool barred(const KinDef& D, Kin k, V3 q) { for (const VillageDef& v : villages()) if (v.realm == D.realm && k != Kin::Aurora && len(q.xy() - v.c) < (v.far ? 42 * v.weit : 21)) return true; return D.realm == Realm::Valley ? Terrain::inVolume(q.x, q.y) || len(q.xy() - kSquare.xy()) < 34 : D.realm == Realm::Sky && k != Kin::Aurora && len(q.xy() - kSkyTemple.xy()) < 17; } // Grotte, Dorf und Tempel meiden sie
bool Game::pad(const Beast& b, V3 q, V3& o) const {
	const KinDef& D = kinDef(b.kin); const float up = std::max(D.leap, .8f) + .5f; RayHit h = world.col.ray(q + V3{0, 0, up}, {0, 0, -1}, up * 2 + .6f);
	if (h.hit && h.p.z > q.z + 1.1f) { const RayHit c = world.col.ray(q + V3{0, 0, .9f}, {0, 0, 1}, h.p.z - q.z - .9f); if (c.hit && c.n.z < 0) h = world.col.ray(c.p - V3{0, 0, .05f}, {0, 0, -1}, up * 2 + .6f); } // unter einer Decke: der Boden darunter zaehlt, nicht der darueber
	if (!h.hit || h.n.z < D.minN || (h.flags & kTriMoving)) return false; if (barred(D, b.kin, q) && !barred(D, b.kin, b.p)) return false; const WaterHit w = world.waterAt(h.p + V3{0, 0, .1f}); if (w.z > h.p.z + .10f) return false; o = h.p; return true;
}
bool Game::padNear(const Beast& b, V3 c, float r, V3& o) { for (int k = 0; k < 14; ++k) { const V3 q = c + yawDir(faunaRng.range(0, kTau)) * (r * std::sqrt(faunaRng.f())); if (pad(b, q, o)) return true; } return false; }
bool Game::leapTo(Beast& b, V3 q, float high) { b.hopA = b.p; b.hopB = q; const float d = len(flat(q - b.p)); b.hop = 0; b.hopL = clampf(d / std::max(4.5f, kinDef(b.kin).run * .85f) + .12f + .10f * std::fabs(q.z - b.p.z), .22f, 1.1f); b.hopH = high; b.want = b.yaw = yawOf(q - b.p, yawDir(b.yaw)); b.speed = std::max(b.speed, d / b.hopL); b.ground = false; return true; }
bool Game::walkTo(Beast& b, V3 g, float speed, float dt) { // laeuft der Nase nach, weicht aus, springt ueber Kanten; true: angekommen
	const KinDef& D = kinDef(b.kin); const V3 q = flat(g - b.p); const float l = len(q); if (l < .35f + speed * .10f) { b.speed = damp(b.speed, 0, 9, dt); return true; }
	b.steerT -= dt; if (b.steerT <= 0) { b.steerT = speed > 3 ? .10f : .22f; const float base = yawOf(q), look = .55f + speed * .16f; static const float turns[] = {0, .45f, -.45f, .95f, -.95f, 1.6f, -1.6f, 2.4f, -2.4f}; bool ok = false; const float side = std::sin(b.phase + b.stuck) > 0 ? 1.f : -1.f;
		for (float a : turns) { const V3 d = yawDir(base + a * side); V3 o; const bool flat_ = pad(b, b.p + d * look, o); const float dz = o.z - b.p.z; if (flat_ && std::fabs(dz) < D.step + look * .75f) { const RayHit h = world.col.ray(b.p + V3{0, 0, D.h * b.scale * .7f + .25f}, norm(o - b.p + V3{0, 0, .02f}), look + D.r); if (h.hit && h.n.z < .45f) continue; b.want = base + a * side; ok = true; break; }
			if ((speed > 3.4f ? std::fabs(a) < 1 : speed > 1.2f && a == 0 && b.stuck > .4f) && l > 2.5f) { bool jumped = false; for (float k = .45f; k <= 1.01f && !jumped; k += .27f) { V3 e; if (!pad(b, b.p + d * (D.reach * k), e) || e.z - b.p.z > D.leap || b.p.z - e.z > D.leap * 1.8f) continue; const V3 m = (b.p + e) * .5f + V3{0, 0, std::max(e.z, b.p.z) - (b.p.z + e.z) * .5f + .7f}; if (world.col.ray(b.p + V3{0, 0, .5f}, norm(m - b.p - V3{0, 0, .5f}), dist(m, b.p)).hit || world.col.ray(m, norm(e + V3{0, 0, .4f} - m), dist(e, m) - .3f).hit) continue; jumped = leapTo(b, e, .45f + std::max(0.f, e.z - b.p.z) * .35f + D.reach * k * .10f); } if (jumped) return false; } }
		if (!ok) { b.stuck += .5f; b.want = base + kPi * .6f * side; if (b.stuck > 2.4f) { b.stuck = 0; return true; } speed = 0; } else b.stuck = std::max(0.f, b.stuck - .1f); }
	const float e = wrapPi(b.want - b.yaw), st = clampf(e, -D.turn * dt, D.turn * dt); b.yaw = wrapPi(b.yaw + st); b.turn = damp(b.turn, dt > 1e-4f ? st / dt : 0, 8, dt); const float aim = speed * (std::fabs(e) > 1.2f ? .25f : 1 - .35f * std::fabs(e)); b.speed = damp(b.speed, std::min(aim, .5f + l * 3.f), speed > 3 ? 7 : 5, dt); return false;
}
void Game::settle(Beast& b, float dt) { // Fuesse auf den Boden, Vorwaertsbewegung; ueber Kanten wird gesprungen
	const V3 from = b.p; b.p += yawDir(b.yaw) * (b.speed * dt); RayHit h = world.col.ray(b.p + V3{0, 0, .9f}, {0, 0, -1}, 2.4f); const KinDef& D = kinDef(b.kin);
	if (h.hit && h.n.z <= .3f) { const RayHit low = world.col.ray(b.p + V3{0, 0, .35f}, {0, 0, -1}, 1.9f); if (low.hit && low.n.z > .3f) { b.p += norm(flat(h.n)) * std::min(.8f * dt, .1f); h = low; } } // unter einer schraegen Wand: der Boden darunter traegt, und es rueckt von ihr ab
	if (!h.hit || h.n.z <= .3f) { const RayHit own = world.col.ray(from + V3{0, 0, .9f}, {0, 0, -1}, 2.4f); if (!own.hit || own.n.z <= .3f) for (float r : {.5f, .9f, 1.5f, 2.4f}) { float best = D.leap; V3 q, o; for (int k = 0; k < 8; ++k) if (pad(b, from + yawDir(b.yaw + float(k) * kPi / 4) * r, o) && std::fabs(o.z - from.z) < best) { best = std::fabs(o.z - from.z); q = o; } if (best < D.leap) { b.p = from; b.floor = q.z; leapTo(b, q, .2f); return; } } } // selbst ohne Halt: Satz auf die naechste Stelle, die traegt
	if (std::fabs(b.floor - from.z) > .5f) b.floor = from.z;
	const float dz = h.p.z - b.floor; const bool edge = dt < .5f && std::fabs(dz) > .30f + b.speed * dt * 1.5f; if (!h.hit || h.n.z <= .3f || (h.flags & kTriMoving) || (barred(D, b.kin, b.p) && !barred(D, b.kin, from)) || (edge && dz > D.leap)) { b.p = from; b.speed = 0; b.stuck += .4f; b.want += 2; return; }
	if (edge) { V3 q = h.p, o; if (pad(b, h.p + yawDir(b.yaw) * .45f, o) && std::fabs(o.z - h.p.z) < .3f) q = o; b.p = from; b.floor = q.z; leapTo(b, q, .10f + std::max(0.f, dz) * .3f); return; }
	b.floor = h.p.z; b.p.z = dt > .5f ? h.p.z : clampf(damp(b.p.z, h.p.z, 20, dt), h.p.z - .25f, h.p.z + .25f); b.gait += b.speed * dt;
}
void Game::track(Beast& b) { // merkt sich den Weg von daheim, damit es denselben zurueckgehen kann; Schlaufen fallen weg
	if (b.kin == Kin::Eagle || b.kin == Kin::Aurora || b.kin == Kin::Marmot || b.hop >= 0) return; if (len(flat(b.p - b.home)) < 4) { b.trail.clear(); return; }
	for (size_t k = 0; k < b.trail.size(); ++k) if (dist(b.trail[k], b.p) < 2.2f) { b.trail.resize(k + 1); return; } if (b.trail.size() < 90 && !(b.mood == Mood::Roam && b.stage == 2)) b.trail.push_back(b.p);
}

// ------------------------------------------------------------------ Stimmungen
void Game::setMood(Beast& b, Mood m, float len_) { const char* s = nullptr; if (m == Mood::Call || m == Mood::Threat) s = kinDef(b.kin).key; if (s && b.mood != m) emit(EvKind::Sound, -1, b.eye(), std::string("tier.") + s, {}, 1); b.mood = m; b.t = 0; b.len = len_; b.stage = 0; b.bit = false; }
void Game::warnHerd(Beast& b, V3 from) { // Pfiff: die eigene Art und wer sonst darauf hoert
	for (Beast& o : fauna) if (o.id != b.id && (o.kin == Kin::Chamois || o.kin == Kin::Marmot || o.herd == b.herd) && !o.hidden() && dist(o.p, b.p) < (o.herd == b.herd ? 55.f : 80.f) && o.mood != Mood::Flee && o.warn <= 0) { o.warn = faunaRng.range(.12f, .6f) + dist(o.p, b.p) * .006f; o.from = from; }
}
void Game::flee(Beast& b, V3 from) {
	const KinDef& D = kinDef(b.kin); Rng& r = faunaRng; const V3 away = norm(flat(b.p - from), yawDir(b.yaw)); b.from = from; b.scare = 1; if (b.kin == Kin::Marmot) { float bd = 1e9f; for (const V3& h : marmotHoles()) { const V3 q{h.x, h.y, world.terrain.height(h.x, h.y)}; const float d = dist(q, b.p) - (dot(norm(q - b.p), away) > 0 ? 3.f : 0.f); if (d < bd) { bd = d; b.goal = q; } } setMood(b, Mood::Flee, 12); return; }
	float best = -1e9f; V3 o; b.goal = b.p + away * 12.f; for (int k = 0; k < 14; ++k) { const V3 q = b.p + rot(qYaw(r.range(-1.3f, 1.3f)), away) * r.range(12, 24); if (!pad(b, q, o)) continue; const float s = dist(o, from) - .35f * dist(o, b.home) - 1.5f * std::max(0.f, dist(o, b.home) - D.roam * 1.4f) /* nicht aus der eigenen Gegend hinaus */ + (b.kin == Kin::Chamois ? 1.6f * (o.z - b.p.z) : 0.f) + r.range(0, 5); if (s > best) { best = s; b.goal = o; } } setMood(b, Mood::Flee, b.kin == Kin::Hare ? 5.f : 8.f);
}
void Game::nextMood(Beast& b) {
	const KinDef& D = kinDef(b.kin); Rng& r = faunaRng; const bool up = within(hour, D.wake, D.sleep); V3 o; Beast* lead = nullptr; for (Beast& q : fauna) if (q.herd == b.herd && !q.away) { lead = &q; break; } const bool first = !lead || lead->id == b.id;
	if (b.kin == Kin::Eagle) { if (!up || (b.mood == Mood::Soar && r.f() < .22f)) { if (b.mood == Mood::Perch) { b.t = 0; b.len = 20; } else { b.stage = 0; setMood(b, Mood::Soar, 40); b.stage = 9; /* heim */ } } else { if (b.food < .45f && b.mood == Mood::Soar) for (Beast& q : fauna) if (q.kin == D.prey && !q.hidden() && !q.young && r.f() < .5f) { b.prey = q.id; setMood(b, Mood::Chase, 9); return; } setMood(b, Mood::Soar, r.range(25, 60)); } return; }
	if (b.kin == Kin::Aurora) { if (f.has("himmel.betreten") && !f.has("nordfuchs.halle")) { setMood(b, Mood::Lead, 1e9f); b.goal = foxTrail()[std::min(size_t(f.get("nordfuchs")), foxTrail().size() - 1)]; } else if (r.f() < .5f) setMood(b, Mood::Rest, r.range(8, 20)); else { setMood(b, Mood::Roam, 25); if (padNear(b, V3{kLightTree.x, kLightTree.y, kLightTree.z}, 22, o)) b.goal = o; } return; }
	if (!up) { if (b.kin == Kin::Marmot) { b.goal = marmotHoles()[b.id % kHoles]; b.goal.z = world.terrain.height(b.goal.x, b.goal.y); if (len(flat(b.p - b.goal)) < .7f) setMood(b, Mood::Hide, 60); else { setMood(b, Mood::Roam, 60); b.stage = 1; } return; } if (len(flat(b.p - b.home)) < 4 || b.mood == Mood::Sleep || (b.mood == Mood::Roam && b.stage == 2)) { setMood(b, Mood::Sleep, r.range(50, 90)); return; } b.goal = b.home; setMood(b, Mood::Roam, 60); b.stage = 2; /* wer den Rueckweg nicht findet, legt sich dort hin, wo er ist */ return; }
	if (b.kin != Kin::Marmot && len(flat(b.p - b.home)) > D.roam * 1.5f) { b.goal = b.home; setMood(b, Mood::Roam, 60); b.stage = 2; return; } // verscheucht: auf der eigenen Spur heim
	// Jaeger: Hunger entscheidet
	if (D.prey != Kin::Count && b.food < .42f) { Beast* t = nullptr; float bd = b.kin == Kin::Stalker ? 80.f : 105.f; for (Beast& q : fauna) if (q.kin == D.prey && !q.hidden() && !q.young && dist(q.p, b.p) < bd) { bd = dist(q.p, b.p); t = &q; } if (t) { b.prey = t->id; setMood(b, Mood::Stalk, 60); return; } }
	if (b.kin == Kin::Fox && b.food < .9f && r.f() < .6f) { setMood(b, Mood::Listen, r.range(1.6f, 3.f)); return; }
	if (!first && lead && dist(b.p, lead->goal) > (b.kin == Kin::Chamois ? 13.f : 9.f)) { if (padNear(b, lead->goal, 6, o)) { b.goal = o; setMood(b, Mood::Roam, 30); return; } }
	const float q = r.f(); const bool noon = hour > 10 && hour < 15; if ((b.kin == Kin::Marmot || b.kin == Kin::Hare) && q < (b.young ? .4f : .2f)) for (Beast& m : fauna) if (m.herd == b.herd && m.id != b.id && m.mate < 0 && dist(m.p, b.p) < 14 && (m.mood == Mood::Graze || m.mood == Mood::Rest || m.mood == Mood::Roam)) { const float l = r.range(6, 10); const V3 c = (m.p + b.p) * .5f; for (Beast* k : {&b, &m}) { k->mate = k == &b ? m.id : b.id; k->goal = c; setMood(*k, Mood::Play, l); } return; }
	if (b.kin == Kin::Marmot && q < .5f) { setMood(b, Mood::Alert, r.range(4, 9)); b.from = b.p + yawDir(r.range(-kPi, kPi)) * 20.f; b.stage = 1; /* Wache */ return; } if (q < (noon ? .62f : .30f)) { setMood(b, Mood::Rest, r.range(14, 40)); return; } if (b.food < .85f || q < .75f) { if (b.kin == Kin::Fox || b.kin == Kin::Stalker) { if (b.goal = b.home; !(padNear(b, b.p, 17, o) && dist(o, b.home) < D.roam) || r.f() < .12f) { if (padNear(b, b.home, D.roam, o)) b.goal = o; } else b.goal = o; setMood(b, Mood::Roam, 40); } else { b.goal = b.p; setMood(b, Mood::Graze, r.range(16, 34)); } return; }
	if (padNear(b, first ? b.home : lead->goal, first ? D.roam : 7.f, o)) b.goal = o; setMood(b, Mood::Roam, 40);
}

void Game::sense(Beast& b, float dt) { // Angst vor Figuren, Jaegern und Warnrufen
	const KinDef& D = kinDef(b.kin); if (b.kin == Kin::Eagle || b.kin == Kin::Aurora || b.kin == Kin::Stalker) return; float fear = 0; V3 src; const float deaf = (b.mood == Mood::Sleep ? .6f : 1.f) * (beastKnown(b.kin) == 4 ? .5f : 1.f); // wen man ganz kennt, der laesst einen nahe heran
	for (const Player& P : players) if (P.used) { const float l = dist(P.m.p, b.p); if (l > 60) continue; const float s = speedOf(P), n = gabeOf(f, P.id).still * (P.fight.cur != Strike::None ? 2.f : P.m.mode == Move::Glide || P.m.mode == Move::Air ? 1.35f : s < .3f ? .42f : s < 3.4f ? .85f : s < 4.8f ? 1.15f : 1.6f /* wer rennt, unterwegs 5.6 m/s */); const float k = (1.5f - l / (D.shy * n * deaf)); if (k > fear) { fear = k; src = P.m.p; } }
	for (const Beast& o : fauna) if (kinDef(o.kin).prey == b.kin && !o.hidden() && o.mood != Mood::Sleep && o.mood != Mood::Perch) { const float R = o.kin == Kin::Eagle ? (o.mood == Mood::Chase ? 42.f : 0.f) : o.mood == Mood::Stalk ? 6.5f : o.mood == Mood::Chase || o.mood == Mood::Pounce ? 22.f : 13.f; if (dist(o.p, b.p) < R * (b.mood == Mood::Sleep ? .5f : 1.f)) { fear = std::max(fear, 1.3f); src = o.p; } }
	if (b.warn > 0) { b.warn -= dt; if (b.warn <= 0) { fear = std::max(fear, b.kin == Kin::Marmot ? 1.05f : .8f); if (len(src) < 1) src = b.from; } }
	// Auf dem naechtlichen Heimweg nicht bei jedem Schritt wegen derselben schwachen Unruhe anhalten.
	// Naehe und Jaeger loesen weiterhin sofort die Flucht aus.
	if (b.kin == Kin::Hare && b.mood == Mood::Roam && b.stage == 2 && !within(hour, D.wake, D.sleep) && fear <= 1) return;
	if (b.mood == Mood::Hide || fear < .5f) return; if (fear > 1) { if (b.mood != Mood::Flee) { if ((b.kin == Kin::Chamois || b.kin == Kin::Marmot) && b.scare < .7f) emit(EvKind::Sound, -1, b.eye(), std::string("tier.") + D.key, {}, 1); warnHerd(b, src); flee(b, src); } else b.from = src; }
	else if (b.mood != Mood::Alert && b.mood != Mood::Call && b.mood != Mood::Flee && b.mood != Mood::Chase && b.mood != Mood::Pounce) { b.from = src; setMood(b, Mood::Alert, faunaRng.range(2.4f, 4.5f)); } else if (b.mood == Mood::Alert) { b.from = src; b.stage = 0; if (b.t > .7f && fear > .75f && (b.kin == Kin::Chamois || b.kin == Kin::Marmot)) { setMood(b, Mood::Call, 1.1f); warnHerd(b, src); } }
}

int Game::beastKnown(Kin k) const { const std::string key = std::string("tier.") + kinDef(k).key; int n = f.has(key); for (int i = 0; i < 3; ++i) n += f.has(key + "." + std::to_string(i)); return n; }
bool Game::caught(Beast& q) { // meist geht es gut aus: nie zwei derselben Art am selben Tag
	for (const Beast& o : fauna) if (o.kin == q.kin && o.away) return false; if (q.young || faunaRng.f() > .22f) return false; q.away = true; q.len = day * 24 + hour + 11; q.speed = 0; return true;
}
void Game::tickBeast(Beast& b, float dt) {
	const KinDef& D = kinDef(b.kin); Rng& r = faunaRng; b.t += dt; b.hurt += dt; b.food = std::max(0.f, b.food - D.hunger * dt * hoursPerSec); b.scare = std::max(0.f, b.scare - dt * .1f); const float o0 = b.speed;
	if (b.away) { b.speed = 0; if (day * 24 + hour > b.len && within(hour, D.wake, D.sleep)) { b.away = false; b.p = b.home; b.p.z = b.kin == Kin::Marmot ? world.terrain.height(b.p.x, b.p.y) : b.p.z; b.hp = 6; b.food = .8f; nextMood(b); } return; }
	if (b.hop >= 0) { b.hop += dt / b.hopL; const float u = std::min(b.hop, 1.f); b.p = mix(b.hopA, b.hopB, u) + V3{0, 0, 4 * b.hopH * u * (1 - u)}; b.gait += b.speed * dt * .5f; if (b.hop < 1) return; b.hop = -1; b.ground = true; b.p = b.hopB; if (b.mood == Mood::Flee || b.mood == Mood::Chase) b.speed = D.run * .8f; else b.speed *= .3f; }
	auto stand = [&] { b.speed = damp(b.speed, 0, 8, dt); b.turn = damp(b.turn, 0, 8, dt); }; auto face = [&](V3 at, float rate) { const float e = wrapPi(yawOf(at - b.p, yawDir(b.yaw)) - b.yaw), s = clampf(e, -rate * dt, rate * dt); b.yaw = b.want = wrapPi(b.yaw + s); b.turn = damp(b.turn, dt > 1e-4f ? s / dt : 0, 8, dt); };
	if (b.kin == Kin::Eagle) { flyBeast(b, dt); return; } if (b.kin == Kin::Stalker) { guard(b); if (b.hop >= 0) return; /* eben abgesprungen */ } b.think -= dt; if (b.think <= 0) { const float s = dt > .3f ? dt : .2f; b.think = s; sense(b, s); }
	switch (b.mood) {
	case Mood::Sleep: stand(); if (b.t > b.len) nextMood(b); break;
	case Mood::Rest: stand(); if (b.t > b.len) nextMood(b); break;
	case Mood::Graze: b.food = std::min(1.f, b.food + dt * .012f); if (b.stage == 0) { stand(); if (std::fmod(b.t, 6.f) > 5.f && r.f() < dt * 2) { V3 o; const V3 q = b.p + yawDir(b.yaw + r.range(-.9f, .9f)) * r.range(1.f, 2.2f); if (dist(q, b.home) < D.roam * 1.3f && pad(b, q, o)) { b.goal = o; b.stage = 1; } } } else if (walkTo(b, b.goal, D.walk * .55f, dt)) b.stage = 0; if (b.t > b.len) nextMood(b); break;
	case Mood::Drink: stand(); if (b.t > b.len) nextMood(b); break;
	case Mood::Roam: { const bool back = b.stage == 2; if (back) { while (!b.trail.empty() && len(flat(b.trail.back() - b.p)) < 1.4f) b.trail.pop_back(); b.goal = b.trail.empty() ? b.home : b.trail.back(); } bool there = walkTo(b, b.goal, D.walk * (dist(b.p, back ? b.home : b.goal) > 14 ? 1.9f : 1.f), dt); if (back && there && !b.trail.empty()) { b.trail.pop_back(); there = false; } if (there || b.t > b.len) nextMood(b); break; }
	case Mood::Play: { Beast* m = beastById(b.mate); if (!m || m->mood != Mood::Play || b.t > b.len) { b.mate = -1; nextMood(b); break; } if (b.kin == Kin::Marmot) { if (dist(b.p, m->p) > .62f * (b.scale + m->scale) * .5f + .12f) walkTo(b, m->p, D.walk * 1.5f, dt); else { stand(); face(m->p, 6); } } else { const float a = b.t * 1.9f + (b.id < m->id ? 0 : kPi); const V3 q = b.goal + yawDir(a) * 3.4f; V3 o; walkTo(b, pad(b, q, o) ? o : b.goal, D.run * .55f, dt); } break; }
	case Mood::Alert: stand(); face(b.from, 3); if (b.t > b.len) { b.warn = 0; nextMood(b); } break;
	case Mood::Call: stand(); face(b.from, 3); if (b.t > b.len) { if (b.kin == Kin::Marmot && b.scare > .2f) flee(b, b.from); else setMood(b, Mood::Alert, 3); } break;
	case Mood::Flee: if (walkTo(b, b.goal, D.run, dt) || b.t > b.len) { if (b.kin == Kin::Marmot && len(flat(b.p - b.goal)) < 1.3f) { b.speed = 0; setMood(b, Mood::Hide, r.range(12, 24)); } else { setMood(b, Mood::Alert, r.range(2.5f, 5)); } } break;
	case Mood::Hide: b.speed = 0; b.p.x = damp(b.p.x, b.goal.x, 8, dt); b.p.y = damp(b.p.y, b.goal.y, 8, dt); if (b.t > b.len) { bool clear = within(hour, D.wake, D.sleep); for (const Player& P : players) clear &= !P.used || dist(P.m.p, b.p) > D.shy * 1.15f; for (const Beast& o : fauna) clear &= kinDef(o.kin).prey != b.kin || o.hidden() || o.mood == Mood::Sleep || dist(o.p, b.p) > (o.kin == Kin::Eagle ? (o.mood == Mood::Chase ? 60.f : 0.f) : 24.f); if (clear) { setMood(b, Mood::Alert, r.range(3, 6)); b.from = b.p + yawDir(b.yaw) * 10.f; b.stage = 1; } else b.t = b.len - r.range(2, 6); } break;
	case Mood::Listen: stand(); if (b.t > b.len) { V3 o; bool ok = false; for (float a : {0.f, .5f, -.5f, 1.f, -1.f}) if (pad(b, b.p + yawDir(b.yaw + a) * (2.7f * b.scale), o) && std::fabs(o.z - b.p.z) < .8f) { ok = true; break; } if (ok) { setMood(b, Mood::Pounce, .6f); leapTo(b, o, 1.05f); b.hopL = .62f; } else nextMood(b); } break;
	case Mood::Pounce: stand(); if (b.kin == Kin::Fox) { if (r.f() < .5f) { b.food = std::min(1.f, b.food + .45f); setMood(b, Mood::Eat, r.range(3.5f, 6)); } else { b.food += .06f; setMood(b, Mood::Alert, 1.6f); b.from = b.p + yawDir(b.yaw) * 2.f; } } else { for (size_t i = 0; i < players.size() && !b.bit; ++i) { Player& P = players[i]; if (P.used && dist(P.m.p, b.p) < 1.75f) { b.bit = true; wound(int(i), 1.f, norm(flat(P.m.p - b.p), yawDir(b.yaw)), 8); } } setMood(b, Mood::Recoil, 3); } break;
	case Mood::Eat: stand(); if (b.t > b.len) nextMood(b); break;
	case Mood::Stalk: { Beast* q = beastById(b.prey); if (!q || q->hidden() || b.t > b.len) { b.food = std::min(1.f, b.food + .28f); b.prey = -1; nextMood(b); break; } const float l = dist(q->p, b.p); if (l < 7.5f || ((q->mood == Mood::Flee || q->mood == Mood::Alert) && l < 16)) { setMood(b, Mood::Chase, 5.5f); break; } walkTo(b, q->p, l > 34 ? D.walk * 2.6f : D.walk * .8f, dt); break; }
	case Mood::Chase: { if (b.prey < 0) { nextMood(b); break; } Beast* q = beastById(b.prey); if (!q || q->hidden() || b.t > b.len) { b.food = std::min(1.f, b.food + .15f); b.prey = -1; setMood(b, Mood::Alert, 2.2f); if (q) b.from = q->p; break; } walkTo(b, q->p, D.run, dt); if (dist(q->p, b.p) < .7f + D.r) { b.prey = -1; if (caught(*q)) { b.food = 1; setMood(b, Mood::Eat, 11); } else { b.food += .15f; b.from = q->p; b.speed *= .2f; setMood(b, Mood::Alert, 2.4f); } } break; }
	case Mood::Threat: stand(); break;
	case Mood::Recoil: { const V3 away = b.p - yawDir(b.yaw) * 5.f; if (b.stage == 0) { b.stage = 1; V3 o; b.goal = padNear(b, away, 2.5f, o) ? o : b.home; } if (b.t < .45f) stand(); else if (walkTo(b, b.goal, D.walk * 2.4f, dt) || b.t > 3) setMood(b, Mood::Threat, 1e9f); break; }
	case Mood::Lead: leadOn(b, dt); break;
	default: nextMood(b); break;
	}
	if (b.hop < 0) settle(b, dt); if (b.hop < 0) track(b); (void)o0;
}

void Game::leadOn(Beast& b, float dt) { // Nordlichtfuchs: laeuft voraus, wartet, ruft
	const KinDef& D = kinDef(b.kin); const std::vector<V3>& T = foxTrail(); size_t i = std::min(size_t(f.get("nordfuchs")), T.size() - 1); const Player* P = nullptr; float l = 1e9f; for (const Player& q : players) if (q.used && dist(q.m.p, b.p) < l) { l = dist(q.m.p, b.p); P = &q; } const bool there = len(flat(b.p - T[i])) < 1.3f;
	if (!there) { const V3 q = b.p; walkTo(b, T[i], l < 14 ? D.run * .8f : D.walk * 2, dt); if (b.t > 14 && l > 80) { b.p = T[i]; b.t = 0; } /* weit weg holt er unbemerkt auf */ (void)q; return; } b.speed = damp(b.speed, 0, 9, dt); if (P) { const float e = wrapPi(yawOf(P->m.p - b.p) - b.yaw); b.yaw = b.want = wrapPi(b.yaw + clampf(e, -4 * dt, 4 * dt)); }
	if (l < 5.5f) { if (i + 1 < T.size()) { f.set("nordfuchs", float(i + 1)); b.t = 0; b.goal = T[i + 1]; } else { f.set("nordfuchs.halle", 1); emit(EvKind::Sound, -1, b.eye(), "tier.nordfuchs", {}, 1); setMood(b, Mood::Rest, 30); } } else if (l < 70 && std::fmod(b.t, 11.f) < dt && b.t > 3) emit(EvKind::Sound, -1, b.eye(), "tier.nordfuchs", {}, 1);
}

void Game::guard(Beast& b) { // Wolkenschleicher: Revier. Erst drohen, dann springen, nach jedem Sprung zurueckweichen
	const KinDef& D = kinDef(b.kin); int who = -1; float l = 1e9f; for (size_t i = 0; i < players.size(); ++i) { const Player& P = players[i]; if (!P.used || P.fight.down > 0 || P.fight.home) continue; const float d = dist(P.m.p, b.p); if (dist(P.m.p, b.home) < D.roam + 9 && d < l) { l = d; who = int(i); } } const bool asleep = b.mood == Mood::Sleep; const float notice = asleep ? 5.f : 15.f;
	if (b.mood == Mood::Flee || b.mood == Mood::Pounce || b.hop >= 0) return; if (b.mood == Mood::Threat) { if (who < 0 || l > 19) { setMood(b, Mood::Rest, 8); return; } const V3 q = players[size_t(who)].m.p; const float e = wrapPi(yawOf(q - b.p) - b.yaw); b.yaw = b.want = wrapPi(b.yaw + clampf(e, -.12f, .12f)); if (!peaceful && ((b.t > 2.4f && l < 8.5f) || (b.t > .7f && l < 3.6f))) { V3 o; const V3 at = q + flat(players[size_t(who)].m.v) * .28f; if (pad(b, at, o) && std::fabs(o.z - b.p.z) < 2.5f) { setMood(b, Mood::Pounce, .5f); leapTo(b, o, .75f); b.hopL = clampf(l / 13.f, .34f, .7f); emit(EvKind::Sound, -1, b.eye(), "tier.sprung", {}, 1); } } return; }
	if (b.mood == Mood::Recoil) return; if (who >= 0 && l < notice && std::fabs(players[size_t(who)].m.p.z - b.p.z) < 5) { b.prey = -1; setMood(b, Mood::Threat, 1e9f); }
}
void Game::strikeBeast(Beast& b, int pl, float dmg, V3 dir) {
	if (b.kin != Kin::Stalker || b.hidden() || b.hurt < .22f) return; b.hurt = 0; b.hp -= dmg; if (pl >= 0) players[size_t(pl)].fight.glow = std::min(1.f, players[size_t(pl)].fight.glow + .06f); emit(EvKind::Effect, -1, b.eye(), "klinge.treffer", "schleicher", dmg, dir); if (pl >= 0 && dmg > 0) emit(EvKind::Effect, pl, b.eye(), "schaden", std::to_string(pl), shownHarm(dmg, mod.rpg.level(*this, pl))); // Tiere sind so stark wie die Figur
	if (b.hp <= 0) { emit(EvKind::Effect, -1, b.eye(), "tier.nebel", "schleicher", 1); emit(EvKind::Sound, -1, b.eye(), "tier.nebel"); f.add("schleicher.gewichen", 1); b.away = true; b.len = day * 24 + hour + 14; } else if (b.mood != Mood::Pounce) { V3 o; if (pad(b, b.p + dir * 3.2f, o)) { leapTo(b, o, .5f); b.yaw = b.want = yawOf(-dir); } setMood(b, Mood::Threat, 1e9f); }
}

void Game::flyBeast(Beast& b, float dt) { // Steinadler: kreist im Aufwind, stoesst herab, kehrt zum Horst zurueck
	const KinDef& D = kinDef(b.kin); Rng& r = faunaRng; if (b.mood == Mood::Perch) { b.p = damp(b.p, b.home, 7, dt); b.speed = 0; b.v = {}; b.turn = 0; if (b.t > b.len) { if (within(hour, D.wake, D.sleep)) { setMood(b, Mood::Soar, r.range(30, 60)); b.v = yawDir(b.yaw) * 6.f + V3{0, 0, 3}; } else b.t = 0; } return; } if (b.mood != Mood::Soar && b.mood != Mood::Chase) setMood(b, Mood::Soar, 30);
	V3 to; float sp = D.walk, turn = D.turn; if (b.mood == Mood::Chase) { Beast* q = beastById(b.prey); if (!q || q->hidden() || b.t > b.len) { b.prey = -1; b.food = std::min(1.f, b.food + .2f); setMood(b, Mood::Soar, r.range(20, 40)); return; } to = q->p + V3{0, 0, .4f}; sp = D.run; turn = 1.9f; if (dist(b.p, to) < 2.2f) { if (caught(*q)) { b.food = 1; b.prey = -1; setMood(b, Mood::Soar, 60); b.stage = 9; } else { b.food += .25f; b.prey = -1; b.v.z = 3; setMood(b, Mood::Soar, r.range(25, 45)); } return; } if (dist(b.p, to) < 90 && b.stage == 0) { b.stage = 1; emit(EvKind::Sound, -1, b.p, "tier.adler", {}, 1); } }
	else if (b.stage == 9) { to = b.home + V3{0, 0, clampf(len(flat(b.p - b.home)) * .22f, 0, 12)}; const float l = dist(b.p, b.home); if (l < 14) { sp = 5.5f; turn = 2.6f; } if (l < 1.6f) { setMood(b, Mood::Perch, r.range(18, 45)); b.yaw = r.range(-kPi, kPi); return; } if (b.t > 60) { b.p = b.home; setMood(b, Mood::Perch, 30); return; } }
	else { const float a = std::atan2(b.p.y - kSoar.y, b.p.x - kSoar.x) + .55f, R = 34 + 13 * std::sin(b.phase + float(std::fmod(time, 3600.)) * .05f); to = {kSoar.x + std::cos(a) * R, kSoar.y + std::sin(a) * R, kSoar.z + 9 * std::sin(b.phase + float(std::fmod(time, 3600.)) * .07f)}; if (std::fmod(b.t, 23.f) < dt && b.t > 5) emit(EvKind::Sound, -1, b.p, "tier.adler", {}, .7f); if (b.t > b.len) { nextMood(b); return; } }
	V3 v = len(b.v) > .5f ? b.v : yawDir(b.yaw) * 6.f; const V3 d0 = norm(v), d1 = norm(to - b.p); const float an = std::acos(clampf(dot(d0, d1), -1, 1)), k = an > 1e-3f ? std::min(1.f, turn * dt / an) : 1; const V3 d = norm(slerpDir(d0, d1, k)); const float s = std::max(3.2f, damp(len(v), sp - 5.f * d.z, 1.2f, dt)); b.v = d * s; const float y0 = b.yaw; b.yaw = wrapPi(b.yaw + clampf(wrapPi(yawOf(b.v, yawDir(b.yaw)) - b.yaw), -3.4f * dt, 3.4f * dt)); b.turn = damp(b.turn, dt > 1e-4f ? wrapPi(b.yaw - y0) / dt : 0, 3, dt); b.p += b.v * dt; const float gz = bodenBei(world, b.p) + .5f; if (b.p.z < gz) { b.p.z = gz; b.v.z = std::max(b.v.z, 1.f); } b.speed = s; b.gait += dt;
}

void Game::tickFauna(float dt) {
	if (!authority) { for (Beast& b : fauna) { b.t += dt; b.heard += dt; b.hurt += dt; const V3 want = b.np + b.nv * std::min(b.heard, .3f); b.p = dist(b.p, want) > 7 ? want : damp(b.p, want, 11, dt); b.yaw = wrapPi(b.yaw + wrapPi(b.nyaw - b.yaw) * (1 - std::exp(-11 * dt))); b.gait += (b.airborne() ? 1.f : b.speed) * dt; if (b.hop >= 0) { b.hop += dt / b.hopL; if (b.hop >= 1) b.hop = -1; } } fauna.erase(std::remove_if(fauna.begin(), fauna.end(), [](const Beast& b) { return b.heard > 2.5f; }), fauna.end()); return; }
	if (fauna.empty()) return; for (Beast& b : fauna) { float n = 1e9f; for (const Player& P : players) if (P.used) n = std::min(n, dist(P.m.p, b.p)); const float every = n < (b.kin == Kin::Eagle ? 345.f : 155.f) ? 0.f : n < 230 ? .12f : 1.1f; /* was man sehen kann, laeuft in jedem Bild */ b.lag += dt; if (b.lag < every) continue; const float s = b.lag; b.lag = 0; tickBeast(b, s); }
	bookT += dt; if (bookT < .25f) return; const float s = bookT; bookT = 0; for (size_t i = 0; i < players.size() && i < 4; ++i) { const Player& P = players[i]; if (!P.used) continue; for (const Beast& b : fauna) { // Naturbuch: wer ein Tier eine Weile ruhig ansieht, haelt es fest
		if (b.hidden()) continue; const KinDef& D = kinDef(b.kin); const V3 e = P.m.p + V3{0, 0, 1.5f}, q = b.eye() - e; const float l = len(q); if (l > (b.kin == Kin::Eagle ? 95.f : 34.f) || speedOf(P) > 6 || dot(norm(flat(q)), yawDir(P.m.yaw)) < .5f) continue; const std::string key = std::string("tier.") + D.key; int k = -1; for (int j = 0; j < 3; ++j) if (D.watch[j] == b.mood || (b.mood == Mood::Flee && D.watch[j] == Mood::Call && b.t < 1)) k = j; const bool known = f.has(key); if (known && (k < 0 || f.has(key + "." + std::to_string(k)))) continue; if (world.col.ray(e, norm(q), l - .5f).hit) continue;
		float& T = watchT[i][size_t(b.kin)]; T += s; if (T < (known ? .5f : 1.f)) continue; T = 0; if (!known) { f.set(key, 1); emit(EvKind::Toast, int(i), b.p, std::string("Naturbuch: ") + D.name); } if (k >= 0) { f.set(key + "." + std::to_string(k), 1); if (beastKnown(b.kin) == 4) emit(EvKind::Toast, int(i), b.p, std::string("Naturbuch: ") + D.name + " vollständig" + (D.shy > 0 ? ". Du darfst jetzt näher heran." : "")); else if (known) emit(EvKind::Toast, int(i), b.p, std::string("Naturbuch: ") + D.name + " " + moodName(D.watch[k])); } } }
}
} // namespace aether
