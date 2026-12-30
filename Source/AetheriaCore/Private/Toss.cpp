#include "Aether/Fern.h"
#include "Aether/Toss.h"
#include "Aether/Chute.h"
#include "Aether/Game.h"
#include "Aether/Layout.h"
#include "Arch.h"

namespace aether {
using namespace layout;
static const Col kOakT = hex(0x7a5438), kPineT = hex(0xb08a5c), kIronT = hex(0x3d3835), kTerraT = hex(0xa9684a), kSchnurT = hex(0xc8402c), kLichtT = hex(0xffc864);
static V3 stegDir() { return norm(V3{.18f, -1.f, 0}); }
static const V3 kRackAt = kPott + V3{-5.27f, -.06f, 0};       // Bord an der Westwand, gleich neben der Tuer
static constexpr V2 kDiscHub{41.5f, -21.6f};

V3 throwStand() { return V3{26.7f, -14.7f, kPond.z + .34f} + stegDir() * 2.55f; }
V3 throwGong() { const V3 d = stegDir(), r{-d.y, d.x, 0}; return V3{26.7f, -14.7f, kPond.z + .34f} + d * 2.8f - r * .66f + V3{0, 0, 1.22f}; }
Xf wheelPose(const World& w, float ang) { const V3 h{kDiscHub.x, kDiscHub.y, w.terrain.height(kDiscHub.x, kDiscHub.y) + 2.86f}; return {h, lookQuat(norm(flat(throwStand() - h))) * Quat::axis({1, 0, 0}, ang)}; }
V3 discAt(const World& w, float ang, int i) { const float a = kTau * float(i) / kDiscs; return wheelPose(w, ang).at({.13f, std::cos(a) * kDiscArm, std::sin(a) * kDiscArm}); }
bool wheelCross(const World& w, V3 a, V3 b, V3& at) { const Xf X = wheelPose(w, 0); const V3 p = X.toLocal(a), q = X.toLocal(b); if ((p.x - .13f) * (q.x - .13f) > 0 || p.x == q.x) return false; const float t = (p.x - .13f) / (p.x - q.x); const V3 c = mix(p, q, t); if (len(V2{c.y, c.z}) > kDiscArm + .55f) return false; at = mix(a, b, t); return true; }
bool discGlows(const RangeState& r, int i) { if (r.t < 0) return false; uint32_t h = (uint32_t(r.t / 3.2f) + 1u) * 2654435761u ^ uint32_t(r.seed) * 40503u; h ^= h >> 13; const int a = int(h % kDiscs), b = (a + 2 + int((h >> 8) % 5)) % kDiscs; return i == a || i == b; }
int rangeTier(int p) { return p >= 45 ? 3 : p >= 28 ? 2 : p >= 14 ? 1 : 0; }
V3 potLaunch(V3 from, V3 to) {
	const V3 d = to - from; const float x = len(flat(d)), y = d.z, v = kPotSpeed, g = kPotFall; if (x < .3f) return norm(d, {0, 0, 1}) * v; const float D = v * v * v * v - g * (g * x * x + 2 * y * v * v); const float a = D < 0 ? .72f : std::atan((v * v - std::sqrt(D)) / (g * x)); return norm(flat(d)) * (v * std::cos(a)) + V3{0, 0, v * std::sin(a)};
}

bool tossFoot(float x, float y, float m) { const V2 q{x, y}, a = throwStand().xy(), d = kDiscHub - a; if (len(q - kDiscHub) < 3.1f + m) return true; const float t = clampf(dot(q - a, d) / dot(d, d), 0, 1); return len(q - a - d * t) < 1.3f + m * .5f; }

// ------------------------------------------------------------------ Werfen
int Game::jugs(int pl) const { return pl >= 0 && pl < int(players.size()) ? int(f.get("p." + players[size_t(pl)].id + ".licht") + .5f) : 0; }
bool Game::tossFree(int pl) const { return range.t >= 0 && pl >= 0 && pl < int(players.size()) && dist(players[size_t(pl)].m.p, throwStand()) < 4.5f; } // waehrend der Runde liegt am Steg ein Korb Uebungskruege
const char* Game::tossWhy(int pl) const {
	if (pl < 0 || pl >= int(players.size()) || !f.has("a.lichtkrug")) return ""; const Player& P = players[size_t(pl)]; const Move m = P.m.mode; if (P.fight.down > 0 || P.fight.busy() || parcel.who == pl || P.cast.st != Cast::Idle || (m != Move::Ground && m != Move::Air && m != Move::Slide && m != Move::Glide)) return "";
	if (m == Move::Glide) return "Beide Hände halten den Gleiter."; return jugs(pl) > 0 || tossFree(pl) ? nullptr : "Deine Tasche ist leer. Am Bord neben der Töpferei stehen Lichtkrüge."; }
V3 Game::tossHand(int pl) const { // Austritt aus der linken Hand, nie jenseits einer Wand
	const Mover& m = players[size_t(pl)].m; const V3 fw = norm(flat(players[size_t(pl)].aim), yawDir(m.yaw)), r{-fw.y, fw.x, 0}, c = m.p + V3{0, 0, 1.42f}, o = c + fw * .42f - r * .26f + V3{0, 0, .28f}; const V3 d = o - c; return world.col.ray(c, norm(d), len(d) + .16f).hit ? c : o; }
V3 Game::tossTarget(int pl) const {
	const Player& P = players[size_t(pl)]; const V3 d = norm(P.aim), chest = P.m.p + V3{0, 0, 1.35f}, o = P.eye + d * std::max(0.f, dot(chest - P.eye, d)); const RayHit h = aimRay(o, d, 46); float t = h.hit ? h.t : 34.f;
	auto ball = [&](V3 c, float r) { const float s = dot(c - o, d); if (s > .6f && s < t && len(c - o - d * s) < r) t = s; }; for (const Mob& b : mobs) if (b.st != MobSt::Fade) ball(b.mid(), mobDef(b.kind).r + .12f); if (f.has("a.wurfbahn")) for (int i = 0; i < kDiscs; ++i) if (!range.down[i]) ball(discAt(world, range.ang, i), kDiscR); if (V3 q; f.has("a.wurfbahn") && wheelCross(world, o, o + d * t, q)) return q; return o + d * t; } // am Rad zaehlt die Ebene der Scheiben, auch zwischen ihnen: so laesst sich vorhalten
void Game::tossPath(V3 p, V3 v, std::vector<V3>& pts, V3& end, V3& n) const { // Vorschau der Flugbahn bis zum Aufschlag
	pts.clear(); end = p; n = {0, 0, 1}; const float h = .045f; for (int i = 0; i < 90; ++i) { pts.push_back(p); const V3 q = p + v * h - V3{0, 0, .5f * kPotFall * h * h}, d = q - p; v.z -= kPotFall * h; const RayHit r = world.col.ray(p, norm(d), len(d)); if (r.hit) { end = r.p; n = r.n; pts.push_back(end); return; } if (const WaterHit w = world.waterAt(q); w.in) { end = {q.x, q.y, w.z}; pts.push_back(end); return; } p = end = q; if (p.z < grundlos(p)) return; }
}
bool Game::toss(int pl, V3 target) {
	if (const char* w = tossWhy(pl)) { if (*w) emit(EvKind::Toast, pl, players[size_t(pl)].m.p, w); return false; } Player& P = players[size_t(pl)]; TossState& T = P.toss; if (T.cool > 0) return false;
	const V3 c = P.m.p + V3{0, 0, 1.5f}; T.target = c + clampLen(target - c, 60); if (authority) { if (!tossFree(pl)) f.add("p." + P.id + ".licht", -1); T.out = false; emit(EvKind::Effect, -1, c, "krug.wurf", std::to_string(pl), 0, norm(T.target - c, yawDir(P.m.yaw))); } T.t = 0; T.cool = tossFree(pl) ? .42f : .55f; T.aim = false; return true;
}
void Game::tickToss(float dt) {
	for (size_t i = 0; i < players.size(); ++i) { Player& P = players[i]; TossState& T = P.toss; if (!P.used) { T = TossState{}; continue; } T.t += dt; T.cool = std::max(0.f, T.cool - dt); if (P.ready && (T.aim || T.t < .30f) && P.m.grounded()) P.m.yaw = wrapPi(P.m.yaw + wrapPi(yawOf(norm(flat(T.t < .30f ? T.target - P.m.p : P.aim), yawDir(P.m.yaw))) - P.m.yaw) * (1 - std::exp(-16 * dt)));
		if (!T.out && T.t >= kTossWind) { T.out = true; if (P.fight.down <= 0 && pots.size() < 24) { Pot q; q.id = ++potId; q.pl = int(i); q.p = tossHand(int(i)); q.v = potLaunch(q.p, T.target); q.practice = tossFree(int(i)); pots.push_back(q); } } }
	for (Pot& q : pots) { const int n = std::max(1, int(std::ceil(dt / .02f))); const float h = dt / float(n); for (int s = 0; s < n && !q.done; ++s) { q.t += h; const V3 a = q.p, d = q.v * h - V3{0, 0, .5f * kPotFall * h * h}, b = a + d; q.v.z -= kPotFall * h; /* wie tossPath: die Vorschau stimmt */ const float L = len(d); const V3 u = norm(d);
			auto near = [&](V3 c, float r) { return len(c - a - u * clampf(dot(c - a, u), 0, L)) < r; }; if (!authority) { if (world.col.ray(a, u, L + .05f).hit) q.v = {}; else q.p = b; if (q.t > 6) q.done = true; continue; } // Gast: der Gastgeber meldet den Aufschlag
			if (f.has("a.wurfbahn")) for (int i = 0; i < kDiscs && !q.done; ++i) if (!range.down[i] && near(discAt(world, range.ang, i), kDiscR + .14f)) { hitDisc(q, i); burst(q, discAt(world, range.ang, i), -u, "scheibe"); } if (q.done) break;
			for (const Mob& m : mobs) if (m.st != MobSt::Fade && near(m.mid(), mobDef(m.kind).r + .16f)) { burst(q, b, -u, "wesen"); break; } if (!q.done && nyx.hittable() && near({nyx.p.x, nyx.p.y, clampf(a.z, nyx.p.z + .5f, nyx.p.z + 9.5f)}, kNyxR)) burst(q, b, -u, "wesen"); if (!q.done && aur.hittable() && (near(aur.p, kAurR) || near(aur.head(), kAurHeadR))) burst(q, b, -u, "wesen"); if (q.done) break;
			if (const RayHit r = world.col.ray(a, u, L + .08f); r.hit) { burst(q, r.p + r.n * .06f, r.n, "boden"); break; } if (const WaterHit w = world.waterAt(b); w.in) { burst(q, {b.x, b.y, w.z + .02f}, {0, 0, 1}, "wasser"); break; } q.p = b; if (q.t > 6 || b.z < (realmAt(b) == Realm::Deep ? kDeepFloor : kCloudSea)) q.done = true; } }
	pots.erase(std::remove_if(pots.begin(), pots.end(), [](const Pot& q) { return q.done; }), pots.end()); for (Pool& q : pools) q.t += dt; pools.erase(std::remove_if(pools.begin(), pools.end(), [](const Pool& q) { return q.t > kPoolTime; }), pools.end()); tickRange(dt);
}
void Game::burst(Pot& q, V3 at, V3 n, const char* how) {
	q.done = true; q.p = at; const bool disc = how[0] == 's'; if (q.practice && !disc) range.streak = 0; emit(EvKind::Effect, -1, at, "krug.licht", how, 1, n); addPool(at, n, how); if (disc) return;
	for (Mob& b : mobs) { if (b.st == MobSt::Fade) continue; const float l = std::max(0.f, dist(b.mid(), at) - mobDef(b.kind).r * b.mass()); if (l < kBurstR) strikeMob(b, q.pl, 3.2f * (1 - .5f * l / kBurstR), norm(flat(b.mid() - at), flat(q.v)), 6); }
	if (nyx.hittable() && distXY(nyx.p, at) < kNyxR + kBurstR && std::fabs(at.z - nyx.p.z - 5) < 7) hitNyx(q.pl, 5, 7, at, norm(flat(nyx.p - at), flat(q.v)));
	if (aur.hittable() && std::min(dist(aur.p, at) - kAurR, dist(aur.head(), at) - kAurHeadR) < kBurstR) hitAur(q.pl, 5, 7, at, norm(flat(aur.p - at), flat(q.v)));
}
void Game::addPool(V3 at, V3 n, const std::string& how) { // der Schein bleibt am Boden liegen, auf dem Wasser schwimmt er
	if (how == "scheibe") return; Pool p; p.p = at; p.water = how == "wasser"; if (!p.water) { const RayHit g = world.col.ray(at + n * .25f, {0, 0, -1}, 5.f); if (!g.hit) return; p.p = g.p; } if (pools.size() >= 12) pools.erase(pools.begin()); pools.push_back(p);
}

// ------------------------------------------------------------------ Bord an der Toepferei
void Game::tossInteracts(int pl, const AddFn& add) const {
	const V3 pp = players[size_t(pl)].m.p; if (f.has("a.lichtkrug") && distXY(pp, kRackAt) < 6) { const int have = jugs(pl), rack = int(f.get("lichtkrug") + .5f), cap = bagCap(); const V3 at = kRackAt + V3{-.05f, 0, 1.05f};
		if (rack > 0 && have < cap) { const int n = std::min(rack, cap - have); add("lichtkrug.nehmen", ((n == 1 ? std::string("Einen Lichtkrug") : std::to_string(n) + " Lichtkrüge") + " einstecken").c_str(), at, 1.7f, false, .3f, nullptr); }
		else if (rack + 3 <= kRackCap) add("lichtkrug.fuellen", "Lichtkrüge füllen (3 Krüge, 1 Lichtsplitter)", at, 1.7f, false, .3f, f.get("krug") < 3 ? "Es fehlen drei gebrannte Krüge aus dem Regal der Töpferei." : f.get("lichtsplitter") < 1 ? "Es fehlt ein Lichtsplitter. Nachtwesen lassen sie fallen, und die Wurfbahn belohnt dich damit." : nullptr); }
	if (f.has("a.wurfbahn") && range.t < 0) add("wurfbahn", "Wurfbahn beginnen", throwGong(), 2.f, false, .5f, nullptr);
}
bool Game::tossUse(int pl, const std::string& id, V3 at, bool& ok) {
	const Player& P = players[size_t(pl)]; ok = true;
	if (id == "lichtkrug.nehmen") { const int n = std::min(int(f.get("lichtkrug") + .5f), bagCap() - jugs(pl)); if (n <= 0) return ok = false, true; f.add("lichtkrug", -float(n)); f.add("p." + P.id + ".licht", float(n)); emit(EvKind::Sound, -1, at, "geschirr"); emit(EvKind::Toast, pl, at, "Lichtkrüge in der Tasche: " + std::to_string(jugs(pl)) + " von " + std::to_string(bagCap()) + "."); return true; }
	if (id == "lichtkrug.fuellen") { f.add("krug", -3); f.add("lichtsplitter", -1); f.add("lichtkrug", 3); emit(EvKind::Sound, -1, at, "krug.fuellen"); emit(EvKind::Effect, -1, at, "krug.fuellen"); emit(EvKind::Toast, pl, at, "Ein Splitter reicht für drei Krüge. Sie leuchten durch jeden Riss."); return true; }
	if (id == "wurfbahn") { rangeStart(pl); return true; } return false;
}

// ------------------------------------------------------------------ Wurfbahn: das Scheibenrad am Weiher
void Game::rangeStart(int) {
	const uint8_t s = uint8_t(range.seed + 1); const float a = range.ang, o = range.om; range = RangeState{}; range.seed = s; range.ang = a; range.om = o; range.t = 0; emit(EvKind::Sound, -1, throwGong(), "tonglocke"); emit(EvKind::Effect, -1, throwGong(), "wurfbahn", "an"); if (!f.has("wurfbahn.mal")) emit(EvKind::Step, -1, throwGong(), "Das Scheibenrad", "Leuchtende Scheiben zählen dreifach. Drei Treffer in Folge verdoppeln alles, bis ein Krug danebengeht.");
}
void Game::hitDisc(Pot& q, int i) {
	const bool g = discGlows(range, i); range.down[i] = true; range.ago[i] = 0; int n = 0; if (range.t >= 0 && q.practice) { ++range.streak; ++range.hits; n = (g ? 3 : 1) * (range.streak >= 3 ? 2 : 1); range.pts += n; } emit(EvKind::Effect, -1, discAt(world, range.ang, i), "wurfscheibe", std::to_string(i) + (g ? "l" : ""), float(n), norm(q.v));
}
void Game::tickRange(float dt) {
	if (!f.has("a.wurfbahn")) { if (range.t >= 0) range = RangeState{}; return; } RangeState& R = range; const float want = R.t < 0 ? .25f : R.t < 14 ? .50f : R.t < 29 ? -.68f : .92f; R.om = damp(R.om, want, 1.6f, dt); const float a0 = R.ang; R.ang = std::fmod(R.ang + R.om * dt + 4 * kTau, kTau);
	for (int i = 0; i < kDiscs; ++i) { R.ago[i] += dt; if (!R.down[i] || R.ago[i] < .7f || !authority) continue; const float b = kTau * float(i) / kDiscs, x = std::cos(b + a0), y = std::cos(b + a0 + R.om * dt); if (x * y <= 0 && std::sin(b + R.ang) < 0) { R.down[i] = false; R.ago[i] = 0; } } // unten taucht der Arm in den Trog und kommt mit einer frischen Scheibe heraus
	if (R.t < 0) return; R.t += dt; if (!authority) return; bool here = false; for (const Player& p : players) here |= p.used && dist(p.m.p, throwStand()) < 6; R.away = here ? 0.f : R.away + dt; bool fly = false; for (const Pot& q : pots) fly |= q.practice; if (R.away > 5) { R.t = -1; emit(EvKind::Effect, -1, throwGong(), "wurfbahn", "ab"); return; } if (R.t < kRangeTime || (fly && R.t < kRangeTime + 2)) return;
	R.t = -1; const int p = R.pts, best = int(f.get("wurfbahn.best") + .5f), tag = int(day) + 1; const bool rec = p > best && best > 0; if (p > best) f.set("wurfbahn.best", float(p)); f.add("wurfbahn.mal", 1); if (int(f.get("wurfbahn.tag") + .5f) != tag) { f.set("wurfbahn.tag", float(tag)); f.set("wurfbahn.lohn", 0); }
	const int k = rangeTier(p), had = int(f.get("wurfbahn.lohn") + .5f), gain = std::max(0, k - had) * 2; if (gain) { f.set("wurfbahn.lohn", float(k)); f.add("lichtsplitter", float(gain)); } emit(EvKind::Sound, -1, throwGong(), "tonglocke"); emit(EvKind::Effect, -1, throwGong(), rec ? "bestzeit" : "wurfbahn", "aus");
	const std::string a = "Wurfbahn: " + std::to_string(p) + (p == 1 ? " Punkt" : " Punkte") + (rec ? ", neuer Rekord!" : best > p ? ". Rekord " + std::to_string(best) + "." : "."); emit(EvKind::Toast, -1, throwGong(), a + (gain ? " " + std::to_string(gain) + " Lichtsplitter liegen im Korb." : k == 0 ? " Ab 14 Punkten gibt es Lichtsplitter." : k > 0 && had >= k ? " Der Lohn für heute ist schon verdient." : ""));
}

// ------------------------------------------------------------------ Gestalt
void lightJug(Kit& k, const Xf& at, float s, float lit) { // bauchiger kleiner Krug; das Licht drueckt durch die Risse
	Kit q = k; q.xf = k.xf * at; q.collide = false; const Col c = q.vary(kTerraT, .10f), g = mix(kLichtT, hex(0xfff0c8), .35f) * (.35f + .85f * lit); const std::vector<V2> pr{{0, 0}, {.050f * s, 0}, {.088f * s, .040f * s}, {.098f * s, .088f * s}, {.082f * s, .140f * s}, {.040f * s, .172f * s}, {.042f * s, .205f * s}, {.050f * s, .214f * s}, {.040f * s, .216f * s}, {.030f * s, .186f * s}};
	q.lathe(Mat::Plaster, {}, pr, 16, c); q.lathe(Mat::Glow, {0, 0, .188f * s}, {{.031f * s, 0}, {0, .004f * s}}, 10, g); q.path(Mat::Cloth, {{.047f * s, 0, .180f * s}, {0, .047f * s, .178f * s}, {-.047f * s, 0, .180f * s}, {0, -.047f * s, .178f * s}, {.047f * s, 0, .180f * s}}, .0085f * s, 5, Col{kSchnurT.r, kSchnurT.g, kSchnurT.b, 0});
	auto rad = [&](float z) { for (size_t i = 1; i + 4 < pr.size(); ++i) if (z <= pr[i + 1].y) return mix(pr[i].x, pr[i + 1].x, sat((z - pr[i].y) / std::max(1e-5f, pr[i + 1].y - pr[i].y))); return .04f * s; };
	for (int j = 0; j < 5; ++j) { float a = kTau * (float(j) + q.rng.range(-.2f, .2f)) / 5, z = q.rng.range(.022f, .05f) * s; std::vector<V3> p; for (int i = 0; i < 6; ++i) { const float r = rad(z) + .0012f * s; p.push_back({std::cos(a) * r, std::sin(a) * r, z}); a += q.rng.range(-.34f, .34f); z += q.rng.range(.014f, .026f) * s; if (z > .160f * s) break; } if (p.size() > 2) q.path(Mat::Glow, p, .0050f * s, 5, g, .0016f * s); } k.rng = q.rng;
}
void discGeo(Kit& k, const Xf& at, int i, bool glows, float fresh) { // glasierte Tonscheibe mit Ringen, +X zeigt zum Werfer. fresh 0..1: eben aus dem Trog
	Kit q = k; q.xf = k.xf * at; q.collide = false; const Quat e = Quat::between({0, 0, 1}, {1, 0, 0}); static const uint32_t gl[] = {0x2b6f8c, 0x2f8f8a, 0x4f9470, 0x9a7a3e}; const Col wet = hex(0x6f5648), a = mix(wet, hex(gl[i % 4]), fresh), b = mix(wet, hex(0xe6dcc4), fresh); const float R = kDiscR; const Mat m = fresh > .5f ? Mat::Glaze : Mat::Plaster;
	q.lathe(m, {-.022f, 0, 0}, {{0, 0}, {R * .96f, 0}, {R, .010f}, {R, .030f}, {R * .97f, .040f}, {R * .74f, .036f}}, 26, a, e); q.lathe(m, {-.022f, 0, 0}, {{R * .74f, .036f}, {R * .70f, .040f}, {R * .46f, .038f}}, 24, b, e); q.lathe(m, {-.022f, 0, 0}, {{R * .46f, .038f}, {R * .42f, .042f}, {R * .20f, .040f}}, 20, a, e); q.lathe(m, {-.022f, 0, 0}, {{R * .20f, .040f}, {R * .16f, .046f}, {0, .050f}}, 14, b, e);
	if (glows) { const Col g = mix(kLichtT, hex(0xfff0c8), .3f); q.lathe(Mat::Glow, {-.018f, 0, 0}, {{R * .73f, .036f}, {R * .60f, .044f}, {R * .47f, .036f}}, 26, g, e); q.lathe(Mat::Glow, {-.018f, 0, 0}, {{R * .19f, .040f}, {R * .10f, .054f}, {0, .058f}}, 14, g, e); q.lathe(Mat::Glow, {-.022f, 0, 0}, {{R * 1.005f, .012f}, {R * 1.03f, .020f}, {R * 1.005f, .028f}}, 28, g * .8f, e); }
}
void buildTossDyn(World& w) { // Rad: Felge, Speichen, Klammern und vier Windtuecher. Dreht sich um +X
	Dyn d; d.id = "scheibenrad"; d.rest = wheelPose(w, 0); Kit k(d.geo, {}, 1531); k.collide = false; const Quat e = Quat::between({0, 0, 1}, {1, 0, 0}); auto pt = [](float r, float a, float x = 0) { return V3{x, std::cos(a) * r, std::sin(a) * r}; };
	for (float r : {1.72f, .92f}) { const int n = r > 1 ? 32 : 20; for (int i = 0; i < n; ++i) k.beam(Mat::Timber, pt(r, kTau * float(i) / float(n)), pt(r, kTau * (float(i) + 1.02f) / float(n)), .07f, r > 1 ? .095f : .07f, k.vary(kPineT, .08f), .010f, {1, 0, 0}); }
	for (int i = 0; i < kDiscs; ++i) { const float a = kTau * float(i) / kDiscs; k.beam(Mat::Timber, pt(.16f, a, .035f), pt(kDiscArm - .02f, a, .035f), .075f, .060f, k.vary(kOakT, .08f), .012f, {1, 0, 0}); for (float s : {-1.f, 1.f}) { const V3 t = pt(1, a + kPi * .5f) * (s * .11f); k.path(Mat::Iron, {pt(kDiscArm - .10f, a, .07f) + t * .5f, pt(kDiscArm - .02f, a, .085f) + t, pt(kDiscArm + .12f, a, .095f) + t}, .010f, 6, kIronT, .007f); } }
	k.lathe(Mat::Timber, {-.10f, 0, 0}, {{0, 0}, {.20f, 0}, {.22f, .03f}, {.22f, .15f}, {.19f, .19f}, {0, .20f}}, 18, kOakT, e); k.lathe(Mat::Brass, {.10f, 0, 0}, {{.13f, 0}, {.12f, .03f}, {.06f, .06f}, {0, .07f}}, 18, hex(0xc9a050), e);
	for (int i = 0; i < 4; ++i) { const float a = kTau * (float(i) + .5f) / 4 + kTau / 16; const V3 A = pt(.96f, a - .26f, -.02f), B = pt(1.68f, a - .20f, -.02f), C = pt(1.68f, a + .20f, -.20f), D = pt(.96f, a + .26f, -.20f); Col c = hex(i % 2 ? 0xe6dcc4 : 0x5f8f96); Mesh& M = k.g[Mat::Cloth]; const uint32_t o = uint32_t(M.v.size()); const int N = 6; for (int y = 0; y <= N; ++y) for (int x = 0; x <= N; ++x) { const float u = float(x) / N, v = float(y) / N; V3 p = mix(mix(A, D, u), mix(B, C, u), v); p.x -= .10f * std::sin(kPi * u) * std::sin(kPi * v); c.a = .35f * std::sin(kPi * u) * std::sin(kPi * v); M.add({p, norm(cross(D - A, B - A)), u, v, c}); } for (uint32_t y = 0; y < N; ++y) for (uint32_t x = 0; x < N; ++x) { const uint32_t s = o + y * (N + 1) + x; M.quad(s, s + 1, s + N + 2, s + N + 1); M.quad(s, s + N + 1, s + N + 2, s + 1); } } // Windtuecher zwischen den Ringen
	w.dyn.push_back(std::move(d));
}
void tossWorks(World& w, const Facts& f, Kit& k0) {
	Arch A{w}; Kit k = k0; k.rng = Rng(1533); auto quiet = [&](auto fn) { const bool c0 = k.collide; k.collide = false; fn(); k.collide = c0; }; auto gz = [&](float x, float y) { return w.terrain.height(x, y); };
	if (f.has("a.lichtkrug")) { // schmales Bord unter dem Dachvorsprung
		const V3 o = kRackAt; k.colBox(o + V3{.03f, 0, .82f}, {.17f, .47f, .82f}, Mat::Timber); quiet([&] { for (float y : {-.44f, .44f}) k.box(Mat::Timber, o + V3{.03f, y, .84f}, {.15f, .028f, .84f}, k.vary(kOakT, .08f), .010f); for (float z : {.30f, .78f, 1.26f}) { k.box(Mat::Floor, o + V3{.03f, 0, z}, {.16f, .43f, .018f}, k.vary(kPineT, .08f), .006f); k.box(Mat::Timber, o + V3{-.125f, 0, z + .055f}, {.010f, .43f, .018f}, k.vary(kOakT, .08f), .005f); } k.box(Mat::Shingle, o + V3{-.01f, 0, 1.74f}, {.25f, .56f, .022f}, k.vary(hex(0x6a5040), .08f), .006f, qPitch(.26f)); }); A.light(k, o + V3{-.25f, 0, 1.0f}, 5.f, .75f, hex(0xffc878)); }
	if (!f.has("a.wurfbahn")) return; const Xf H = wheelPose(w, 0); const V3 n = H.dir({1, 0, 0}), r{-n.y, n.x, 0}; auto foot = [&](V3 p) { return V3{p.x, p.y, gz(p.x, p.y)}; }; // Bock hinter dem Rad
	const V3 ax = H.p - n * .48f; for (float s : {-1.f, 1.f}) { const V3 b = foot(ax + r * (s * 1.25f) - n * .15f) - V3{0, 0, .15f}, t = ax - r * (s * .06f) + V3{0, 0, .30f}; k.beam(Mat::Timber, b, t, .17f, .17f, k.vary(kOakT, .08f), .02f); quiet([&] { k.lathe(Mat::Stone, b - V3{0, 0, .05f}, {{0, 0}, {.34f, 0}, {.31f, .22f}, {.20f, .30f}, {0, .30f}}, 10, k.vary(hex(0x8f8980), .1f)); }); }
	{ const V3 b = foot(ax - n * 2.0f) - V3{0, 0, .15f}; k.beam(Mat::Timber, b, ax - n * .10f + V3{0, 0, .05f}, .15f, .15f, k.vary(kOakT, .08f), .02f); quiet([&] { k.lathe(Mat::Stone, b - V3{0, 0, .05f}, {{0, 0}, {.30f, 0}, {.27f, .22f}, {.18f, .30f}, {0, .30f}}, 10, k.vary(hex(0x8f8980), .1f)); k.beam(Mat::Timber, ax + r * .62f - n * .07f - V3{0, 0, 1.38f}, ax - r * .62f - n * .07f - V3{0, 0, 1.38f}, .11f, .11f, k.vary(kOakT, .08f), .015f); k.tube(Mat::Iron, H.p + n * .16f, ax - n * .30f, .045f, .045f, 10, kIronT); k.box(Mat::Timber, ax, {.17f, .15f, .15f}, kOakT, .02f, lookQuat(n)); }); }
	{ // Lehmtrog unter dem Rad: der Schlicker glaenzt, am Rand trocknen Spritzer
		const V3 c = foot(H.p + n * .13f); const Quat q = lookQuat(n); const float hz = .30f, hx = .34f, hy = 1.05f; k.colBox(c + V3{0, 0, hz * .5f}, {hx, hy, hz * .5f + .02f}, Mat::Planks, q); quiet([&] { for (float s : {-1.f, 1.f}) { k.box(Mat::Planks, c + n * (s * hx) + V3{0, 0, hz * .5f}, {.03f, hy, hz * .5f + .02f}, k.vary(kOakT, .08f), .010f, q); k.box(Mat::Planks, c + r * (s * hy) + V3{0, 0, hz * .5f}, {hx, .03f, hz * .5f + .02f}, k.vary(kOakT, .08f), .010f, q); } k.box(Mat::Plaster, c + V3{0, 0, hz - .05f}, {hx - .02f, hy - .02f, .012f}, hex(0x5f4a3e), .004f, q); for (int i = 0; i < 26; ++i) { const V3 p = foot(c + r * k.rng.range(-1.5f, 1.5f) + n * k.rng.range(-.8f, .9f)); k.lathe(Mat::Plaster, p + V3{0, 0, .004f}, {{0, .007f}, {k.rng.range(.02f, .06f), 0}}, 8, k.vary(hex(0x7d6556), .1f)); } for (int i = 0; i < 14; ++i) { const V3 p = foot(c + r * k.rng.range(-1.9f, 1.9f) + n * k.rng.range(.45f, 1.5f)); k.box(Mat::Glaze, p + V3{0, 0, .012f}, {k.rng.range(.03f, .07f), k.rng.range(.02f, .05f), .008f}, glazeAt(k.rng.range(0, 190), k.rng.f()), .003f, qYaw(k.rng.range(0, 6)) * qRoll(k.rng.range(-.2f, .2f))); } }); } // alte Scherben
	quiet([&] { // Wimpel vom Bock zu zwei Stangen, Laternen am Rad
		V3 top[2]; for (int i = 0; i < 2; ++i) { const float s = i ? 1.f : -1.f; const V3 b = foot(H.p + r * (s * 3.5f) + n * .1f); top[i] = b + V3{0, 0, 3.6f}; k.tube(Mat::Timber, b - V3{0, 0, .2f}, top[i], .055f, .040f, 9, k.vary(kPineT, .08f)); k.lathe(Mat::Brass, top[i], {{.05f, 0}, {.06f, .03f}, {0, .11f}}, 10, hex(0xc9a050)); k.tube(Mat::Iron, b + V3{0, 0, 2.1f}, b + V3{0, 0, 2.1f} - r * (s * .34f) + n * .10f, .012f, .012f, 6, kIronT); Kit q = k; A.lantern(q, b + V3{0, 0, 1.78f} - r * (s * .34f) + n * .10f); }
		const V3 m = ax + V3{0, 0, 3.05f}; k.tube(Mat::Timber, ax + V3{0, 0, .2f}, m, .05f, .035f, 8, k.vary(kPineT, .08f)); for (int i = 0; i < 2; ++i) Arch::pennant(k, m, top[i], .40f, 9, kSchnurT, hex(0xe8d9b8)); });
	{ // Steg: Klangscheibe aus Ton am Pfosten, Korb mit Uebungskruegen, Laterne
		const V3 d = stegDir(), rr{-d.y, d.x, 0}, g = throwGong(), base{g.x, g.y, kPond.z + .30f}; k.box(Mat::Timber, base + V3{0, 0, .95f}, {.060f, .060f, .95f}, k.vary(kOakT, .08f), .014f, lookQuat(d)); quiet([&] { const V3 a = base + V3{0, 0, 1.78f}; k.beam(Mat::Timber, a - rr * .05f, a + rr * .46f, .07f, .07f, k.vary(kOakT, .08f), .010f); const V3 c = g + rr * .30f + V3{0, 0, -.02f}; for (float s : {-1.f, 1.f}) k.rope(a + rr * .30f + d * (s * .01f) + rr * (s * .10f), c + rr * (s * .12f) + V3{0, 0, .19f}, 0, .008f, kSchnurT, 3); discGeo(k, {c, lookQuat(-d)}, 1, false, 1); k.tube(Mat::Timber, base + V3{0, 0, .92f} + rr * .07f, base + V3{0, 0, .66f} + rr * .12f, .014f, .014f, 7, kPineT); k.sphere(Mat::Leather, base + V3{0, 0, .62f} + rr * .13f, {.045f, .045f, .045f}, 9, hex(0xb98a5a));
			const V3 b = V3{26.7f, -14.7f, kPond.z + .34f} + d * 2.72f + rr * .50f; k.lathe(Mat::Rope, b, {{0, 0}, {.17f, 0}, {.21f, .10f}, {.22f, .20f}, {.205f, .205f}, {.19f, .10f}, {0, .05f}}, 18, k.vary(hex(0xb89058), .08f)); for (int i = 0; i < 6; ++i) { const float q = kTau * float(i) / 5; lightJug(k, {b + V3{i < 5 ? std::cos(q) * .115f : 0.f, i < 5 ? std::sin(q) * .115f : 0.f, i < 5 ? .10f : .17f}, qYaw(q) * qPitch(i < 5 ? .22f : 0.f)}, .82f, .55f); } }); A.light(k, g + V3{0, 0, .75f}, 6.5f, .8f, hex(0xffc878)); quiet([&] { A.lantern(k, base + V3{0, 0, 1.94f}, false); }); }
	k0.rng = k.rng;
}
void tossStock(const Facts& f, Kit& k) { // gefuellte Kruege auf dem Bord, genau so viele, wie da sind
	if (!f.has("a.lichtkrug")) return; const int n = std::min(int(f.get("lichtkrug") + .5f), kRackCap); for (int i = 0; i < n; ++i) lightJug(k, {kRackAt + V3{.03f, -.28f + .28f * float(i % 3), .30f + .48f * float(2 - i / 3) + .018f}, qYaw(float(i) * 1.9f)}, 1.05f, 1);
}
} // namespace aether
