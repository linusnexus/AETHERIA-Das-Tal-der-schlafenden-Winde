// Drei verbundene Welten: Luft, Netze, Kollision, Uebergaenge hin und zurueck, Wege, Speichern, Koop
#include "Aether/Hollow.h"
#include "Aether/Isles.h"
#include "Aether/Show.h"
#include "lan.h"
#include "spiel.h"
#include <algorithm>
#include <unordered_map>

static Game& worlds(std::initializer_list<const char*> k = {"himmel.offen", "umbrael.offen"}) { Game& g = fresh(); for (const char* q : k) g.f.set(q, 1); g.refresh(); return g; }
static const char* mode(const Mover& m) { static const char* const n[] = {"Boden", "Luft", "Gleiter", "Klettern", "Ueberstieg", "Wasser", "Rutschen", "Seil", "Rinne", "Sitz"}; return n[size_t(m.mode) % 10]; }
static V3 onIsle(size_t i, float x, float y) { return {x, y, isleTop(i, x, y) + .1f}; }
static V3 inDeep(float x, float y) { return {x, y, hollowFloor(x, y) + .4f}; }
// laeuft mit normaler Eingabe die Punkte ab; Rueckgabe: letzter erreichter Punkt
static size_t walk(Game& g, const std::vector<V3>& way, int& back) { // Hoehe spielt keine Rolle, nur ob man ankommt
	Player& P = g.players[0]; size_t i = 0; float t = 0; back = 0; while (i < way.size() && t < 40) { const V3 d = flat(way[i] - P.m.p); if (len(d) < 1.2f) { ++i; t = 0; continue; } P.in = {}; P.in.wish = norm(d); P.m.events.clear(); g.tick(1 / 30.f); for (auto& e : P.m.events) back += e.e == Ev::Respawn; t += 1 / 30.f; } return i;
}
static std::vector<V3> dense(const std::vector<V2>& l) { std::vector<V3> o; for (V2 q : l) o.push_back({q.x, q.y, 0}); return o; }

TEST(r_air, "Welten: Luft geht ohne Sprung ineinander ueber, im Tal bleibt alles wie frueher") {
	Air o = airAt({0, 0, -460}, {.3f, .2f, .8f}, 12, .5f, .6f); for (float z = -459.5f; z < 520; z += .5f) { const Air a = airAt({0, 0, z}, {.3f, .2f, .8f}, 12, .5f, .6f); const float d = std::max({std::fabs(a.heaven - o.heaven), std::fabs(a.abyss - o.abyss), std::fabs(a.fog.r - o.fog.r), std::fabs(a.sun.r - o.sun.r) * .5f, std::fabs(a.over - o.over)}); CHECK(d < .06f, "Sprung %.3f bei %.1f m", d, z); CHECK(std::isfinite(a.fogK) && a.fogK > 0 && a.fogK < .2f, "Dunst %f bei %.1f", a.fogK, z); o = a; }
	for (float z : {15.f, 60.f, 150.f, 200.f}) { const Air a = airAt({0, 0, z}, {.3f, .2f, .8f}, 12, 0, 0); CHECK(a.heaven == 0 && a.abyss == 0 && a.veil == 0 && std::fabs(a.fogK - .00095f) < 1e-6f, "bei %.0f m ist nicht mehr reine Talluft", z); }
	CHECK(realmAt(100.f) == Realm::Valley && realmAt(300.f) == Realm::Sky && realmAt(-300.f) == Realm::Deep, "Welt nach Hoehe"); Game& g = worlds(); g.rain = g.wet = 1; CHECK(g.rainAt({0, 0, 40}) == 1 && g.rainAt({0, 0, 340}) == 0 && g.wetAt({120, 30, -380}) == 0, "Regen unter dem Fels oder ueber den Wolken"); g.rain = g.wet = 0;
}

TEST(r_mesh, "Welten: Inseln sind rundum geschlossen, die Hoehle hat keine Loecher") {
	int n = 0; for (const Geo& g : protoGame().world.geos) { const bool isle = g.id.rfind("himmel.insel", 0) == 0; if (!isle && g.id != "tiefe.fels" && g.id != "tiefe.schlund" && g.id != "tiefe.thronfels") continue; ++n; const Mesh& M = g.m[size_t(Mat::Rock)]; std::unordered_map<uint64_t, int> e; e.reserve(M.i.size()); for (size_t k = 0; k + 2 < M.i.size(); k += 3) for (int q = 0; q < 3; ++q) { const uint32_t a = M.i[k + size_t(q)], b = M.i[k + size_t((q + 1) % 3)]; ++e[(uint64_t(std::min(a, b)) << 32) | std::max(a, b)]; }
		int open = 0, rim = 0; V3 at; for (auto& q : e) if (q.second & 1) { const V3 p = M.v[size_t(q.first >> 32)].p; /* Halle und Hoehle ueberlappen im Gang: beide Netze enden dort offen, das andere laeuft weiter */ if (g.id == "tiefe.thronfels" ? p.y < 209.5f : !isle && (g.id == "tiefe.fels" ? p.z > -155 || p.y > 217.5f : p.z > 9 || p.z < -149)) ++rim; else { ++open; at = p; } } CHECK(M.i.size() > 600, "%s ist leer", g.id.c_str()); CHECK(open < 9, "%s: %d offene Kanten, etwa bei (%.1f %.1f %.1f)", g.id.c_str(), open, at.x, at.y, at.z); if (!isle) CHECK(rim > 8, "%s: kein offener Rand am Schlund", g.id.c_str()); }
	CHECK(n == int(isles().size()) + 3, "%d Netze", n);
}

TEST(r_layers, "Welten: Strahlen treffen in jeder Ebene dasselbe wie die langsame Suche") {
	const Collision& C = protoGame().world.col; const std::vector<Tri>& T = C.all(); Rng r(77); int hits = 0; for (int k = 0; k < 54; ++k) { const int w = k % 3; V3 o = w == 0 ? V3{r.range(250, 460), r.range(40, 200), r.range(262, 380)} : w == 1 ? V3{r.range(60, 230), r.range(-20, 120), r.range(-385, -290)} : kChasm + V3{r.range(-3, 3), r.range(-3, 3), r.range(-150, 4)}; const V3 d = norm(V3{r.range(-1, 1), r.range(-1, 1), r.range(-1.4f, .8f)}); const float L = 120; float best = L; if (w == 2 || o.z < 0 || o.z > 250) {}
		for (const Tri& t : T) { if (t.flags & kTriMoving) continue; const V3 e1 = t.b - t.a, e2 = t.c - t.a, p = cross(d, e2); const float det = dot(e1, p); if (std::fabs(det) < 1e-9f) continue; const V3 s = o - t.a; const float u = dot(s, p) / det; if (u < 0 || u > 1) continue; const V3 q = cross(s, e1); const float v = dot(d, q) / det; if (v < 0 || u + v > 1) continue; const float h = dot(e2, q) / det; if (h > 1e-4f && h < best) best = h; }
		const RayHit h = C.ray(o, d, L); const float got = h.hit ? h.t : L; hits += h.hit; if (o.z + d.z * got < 10 || o.z > 250) CHECK(std::fabs(got - best) < .02f, "von (%.1f %.1f %.1f) %.2f statt %.2f", o.x, o.y, o.z, got, best); } CHECK(hits > 25, "nur %d Treffer", hits);
}

TEST(r_rise, "Himmelsstrom: ueber die Trittsteine in den Strahl, hinauf und auf der Quellinsel landen") {
	Game& g = worlds(); Player& P = g.players[0]; tp(g, {158.5f, 32.5f, g.world.terrain.height(158.5f, 32.5f)}, 0); std::vector<V3> way; for (const V3& s : streamStones()) way.push_back(s); Rng r(5); bool glide = false; float t = 0; size_t i = 0; int back = 0;
	for (; t < 90 && !(P.m.grounded() && P.m.p.z > 290); t += 1 / 60.f) { P.in = {}; P.in.jumpHeld = true; const bool wet = P.m.mode == Move::Swim; if (wet) i = way.size(); const V3 aim = i < way.size() ? way[i] : V3{kSkyWell.x, kSkyWell.y, 0}; const V3 d = flat(aim - P.m.p); if (i < way.size() && len(d) < .8f && P.m.grounded()) ++i; // wer ins Wasser faellt, schwimmt zur Mitte und springt dort
		if (P.m.mode == Move::Climb) P.in.stick = {0, 1}; if (P.m.mode == Move::Glide) { if (P.m.p.z > kSkyWell.z + 6 || distXY(P.m.p, kSkyWell) > 12) P.in.wish = yawDir(1.f); P.in.glide = distXY(P.m.p, kSkyWell) > 13; /* ueber der Wiese schliessen */ } else if (P.m.p.z < 90) { P.in.wish = norm(d); P.in.jump = wet ? len(d) < 3 : i > 0 && P.m.grounded(); P.in.glide = i >= way.size() && P.m.mode == Move::Air && P.m.airTime > .25f; } glide |= P.m.mode == Move::Glide; P.m.events.clear(); g.tick(1 / 60.f); for (auto& e : P.m.events) back += e.e == Ev::Respawn; }
	CHECK(glide && P.m.grounded() && P.m.p.z > 298 && isleRim(0, P.m.p.x, P.m.p.y) < 1.05f, "Gleiter %d, nach %.0f s in %s bei (%.1f %.1f %.1f), Stein %zu", glide, t, mode(P.m), P.m.p.x, P.m.p.y, P.m.p.z, i); CHECK(back == 0, "%d mal zurueckgesetzt", back); CHECK(t < 60, "Aufstieg dauert %.0f s", t);
	Game& c = worlds({}); tp(c, {158.5f, 32.5f, c.world.terrain.height(158.5f, 32.5f)}, 0); for (const Updraft& u : c.updrafts) CHECK(u.id != "himmelsstrom" && u.id != "schlundwind", "%s weht ohne Fortschritt", u.id.c_str());
}

TEST(r_temple, "Himmelstempel: Stufen, Umgang, Tor, Halle und offenes Auge der Kuppel stimmen mit dem Bild ueberein") {
	Game& g = worlds(); const V3 T = kSkyTemple; const float f = std::atan2(kLightTree.y + 10 - T.y, kLightTree.x + 6 - T.x); int back = 0; auto at = [&](float r, float a) { return V3{T.x + std::cos(f + a) * r, T.y + std::sin(f + a) * r, 0}; };
	tp(g, onIsle(1, at(16.5f, 0).x, at(16.5f, 0).y)); const size_t n = walk(g, {at(12, 0), at(8.4f, 0), at(4, 0)}, back); const V3 p = g.players[0].m.p; CHECK(n == 3 && std::fabs(p.z - T.z - .9f) < .15f, "Tor: Punkt %zu bei (%.1f %.1f %.1f)", n, p.x, p.y, p.z); std::vector<V3> round; tp(g, at(8.4f, 0) + V3{0, 0, T.z + 1}); for (int i = 1; i <= 16; ++i) round.push_back(at(8.4f, kTau * float(i) / 16)); const size_t u = walk(g, round, back); CHECK(u == round.size(), "Umgang: haengt nach %zu", u);
	for (int i = 0; i < 32; ++i) { const float a = kTau * float(i) / 32; for (float r : {12.f, 13.f}) { const V3 q = at(r, a) + V3{0, 0, T.z + 3}; const RayHit h = g.world.col.ray(q, {0, 0, -1}, 5); const float want = r > 12.65f ? .3f : .6f; CHECK(h.hit && std::fabs(h.p.z - T.z - want) < .03f, "Stufe bei %.0f m, Winkel %.1f: %.2f statt %.2f", r, a, h.hit ? h.p.z - T.z : -9.f, want); } }
	const RayHit eye = g.world.col.ray(T + V3{0, 0, 3}, {0, 0, 1}, 60), dome = g.world.col.ray(at(3.5f, 1) + V3{0, 0, T.z + 3}, {0, 0, 1}, 60); CHECK(!eye.hit, "das Auge ist bei %.1f m verschlossen", eye.t); CHECK(dome.hit && dome.t > 11 && dome.t < 15, "Kuppel bei %.1f m", dome.hit ? dome.t : -1.f); CHECK(back == 0, "zurueckgesetzt");
}

TEST(r_drop, "Himmel: ein Sprung vom Rand der Insel endet lebend im Tal, ohne Ladebild und ohne Zuruecksetzen") {
	for (float a : {2.6f, 4.4f}) { Game& g = worlds(); Player& P = g.players[0]; tp(g, onIsle(0, kSkyWell.x + std::cos(a) * 24, kSkyWell.y + std::sin(a) * 24), a); int back = 0, veil = 0; float t = 0; for (; t < 60 && !(P.m.p.z < 200 && (P.m.grounded() || P.m.mode == Move::Swim)); t += 1 / 60.f) { P.in = {}; P.in.wish = P.m.p.z > 280 ? yawDir(a) : V3{}; P.m.events.clear(); g.tick(1 / 60.f); veil += airAt(P.m.p, g.sunDir(), 12, 0, 0).veil > .5f; for (auto& e : P.m.events) back += e.e == Ev::Respawn; } CHECK(back == 0 && P.m.p.z < 200, "Richtung %.1f: %d mal zurueckgesetzt, bei (%.1f %.1f %.1f) in %s", a, back, P.m.p.x, P.m.p.y, P.m.p.z, mode(P.m)); CHECK(veil > 20, "nicht durch die Wolkendecke gefallen"); }
}

TEST(r_edge, "Himmel und Tiefe: am Rand der Welt dreht der Wind den Gleiter um, wer ins Leere faellt, kehrt zurueck") {
	Game& g = worlds(); Player& P = g.players[0]; tp(g, onIsle(12, 8, 196), 1.5f); P.m.teleport({8, 560, 420}, 1.57f); P.m.v = {0, 12, 0}; P.m.airTime = 1; float far = 0; for (int i = 0; i < 60 * 30; ++i) { P.in = {}; P.in.glide = i == 5; P.in.wish = {0, 1, 0}; g.tick(1 / 60.f); far = std::max(far, len(P.m.p.xy())); if (P.m.p.z < 240) break; } CHECK(far < kSkyR + 45, "bis %.0f m hinausgeflogen", far); CHECK(std::isfinite(P.m.p.x), "verloren");
	tp(g, inDeep(121, 29.5f), 0); run(g, 1.f); P.m.p = {-60, 200, -440}; int back = 0; for (int i = 0; i < 60 * 10 && !back; ++i) { P.m.events.clear(); g.tick(1 / 60.f); for (auto& e : P.m.events) back += e.e == Ev::Respawn; } CHECK(back == 1 && distXY(P.m.p, kLanding) < 4, "aus dem Fels nicht zurueck: (%.0f %.0f %.0f)", P.m.p.x, P.m.p.y, P.m.p.z);
}

TEST(r_gate, "Kristallkammer: die Kristalle sperren den Gang, bis Umbrael offen ist") {
	for (bool open : {false, true}) { Game& g = open ? worlds() : worlds({"himmel.offen"}); tp(g, {128.f, 9.6f, 28.1f}, 1.5f); int back = 0; const size_t n = walk(g, {{127.6f, 13.6f, 0}, {127.2f, 18.f, 0}, {125.4f, 22.6f, 0}}, back); const V3 p = g.players[0].m.p; CHECK(open ? n == 3 : p.y < 15.6f, "offen %d: Punkt %zu bei (%.1f %.1f %.1f)", open, n, p.x, p.y, p.z); }
}

TEST(r_chasm, "Schlund: hineinspringen, vierhundert Meter fallen, landen; mit dem Gleiter wieder hinauf in die Kammer") {
	Game& g = worlds(); Player& P = g.players[0]; tp(g, kChasm + V3{0, -6.6f, .1f}, 1.57f); int back = 0; float t = 0, fast = 0; for (; t < 60 && !(P.m.grounded() && P.m.p.z < -300); t += 1 / 60.f) { P.in = {}; if (P.m.p.z > 20) P.in.wish = {0, 1, 0}; P.m.events.clear(); g.tick(1 / 60.f); fast = std::max(fast, -P.m.v.z); for (auto& e : P.m.events) back += e.e == Ev::Respawn; }
	CHECK(back == 0 && P.m.grounded() && P.m.p.z < -385, "nach %.0f s in %s bei (%.1f %.1f %.1f), %d mal zurueck", t, mode(P.m), P.m.p.x, P.m.p.y, P.m.p.z, back); CHECK(fast > 25 && t < 30, "Fall: %.0f m/s, %.0f s", fast, t); printf("  Fall %.1f s, Spitze %.0f m/s\n", t, fast);
	int b2 = 0; walk(g, {kLanding}, b2); t = 0; bool glide = false; int bumps = 0; Move o = Move::Ground; for (; t < 90 && !(P.m.grounded() && P.m.p.z > 27); t += 1 / 60.f) { P.in = {}; if (P.m.grounded() && P.m.p.z < -300) { P.in.jump = true; } P.in.jumpHeld = true; if (P.m.mode == Move::Air && P.m.airTime > .25f && P.m.p.z < 20) P.in.glide = true; if (P.m.p.z > 31.5f) P.in.wish = {0, -1, 0}; g.tick(1 / 60.f); glide |= P.m.mode == Move::Glide; if (o == Move::Glide && P.m.mode != Move::Glide && P.m.p.z < 27) ++bumps; o = P.m.mode; }
	CHECK(glide && P.m.p.z > 27 && P.m.p.z < 32 && P.m.grounded(), "nach %.0f s in %s bei (%.1f %.1f %.1f)", t, mode(P.m), P.m.p.x, P.m.p.y, P.m.p.z); CHECK(bumps < 3, "%d mal an die Wand gestossen", bumps); printf("  Aufstieg %.1f s\n", t);
}

TEST(r_ways, "Wege: Himmelsgaerten, Wurzelgang und alle Pfade in Umbrael sind zu Fuss begehbar, hin und zurueck") {
	Game& g = worlds(); int back = 0; std::vector<std::pair<std::string, std::vector<V3>>> W; W.push_back({"Garten", {{300, 92, 0}, {318, 91, 0}, {338, 99, 0}, {354, 96, 0}, {366, 88, 0}, {380, 88, 0}, {392, 106, 0}, {397, 122, 0}, {401, 131, 0}}}); { std::vector<V3> r = rootWay(); r.resize(5); W.push_back({"Wurzelgang", r}); } { std::vector<V3> r{{378.5f, 86, kRootHallZ}, rootWay()[5], mix(rootWay()[5], rootWay()[6], .15f)}; W.push_back({"Flankengang", r}); } for (size_t i = 0; i < hollowPaths().size(); ++i) W.push_back({"Tiefe " + std::to_string(i + 1), dense(hollowPaths()[i])});
	for (auto& w : W) for (int k = 0; k < 2; ++k) { std::vector<V3> q = w.second; if (k) std::reverse(q.begin(), q.end()); V3 s = q[0]; s = w.first[0] == 'T' ? inDeep(s.x, s.y) : w.first == "Garten" ? onIsle(1, s.x, s.y) : s + V3{0, 0, .4f}; tp(g, s); run(g, .5f); const size_t n = walk(g, q, back); const V3 p = g.players[0].m.p; CHECK(n == q.size(), "%s %s: haengt nach Punkt %zu von %zu bei (%.1f %.1f %.1f) in %s", w.first.c_str(), k ? "zurueck" : "hin", n, q.size(), p.x, p.y, p.z, mode(g.players[0].m)); } CHECK(back == 0, "%d mal zurueckgesetzt", back);
}

TEST(r_save, "Speichern und Laden in jeder der drei Welten: Ort und Fortschritt bleiben") {
	for (V3 p : {onIsle(1, 366, 88), inDeep(149, 42), kSquare + V3{0, 0, .1f}}) { Game& g = worlds(); tp(g, p, .7f); run(g, .3f); const V3 a = g.players[0].m.p; const std::string s = g.save(); std::string e; Game& h = fresh(); CHECK(h.load(s, &e), "laden: %s", e.c_str()); CHECK(h.players.size() == 1 && dist(h.players[0].m.p, a) < .3f, "(%.1f %.1f %.1f) statt (%.1f %.1f %.1f)", h.players[0].m.p.x, h.players[0].m.p.y, h.players[0].m.p.z, a.x, a.y, a.z); CHECK(h.f.has("himmel.offen") && h.f.has("umbrael.offen"), "Fortschritt fehlt"); run(h, 1.f); CHECK(dist(h.players[0].m.p, a) < .5f && realmAt(h.players[0].m.p) == realmAt(a), "rutscht nach dem Laden weg"); }
}

TEST(r_rules, "Andere Welten: kein Bauen, keine Nachtwesen des Tals, Wasser im Himmel und in der Tiefe") {
	Game& g = worlds(); tp(g, onIsle(1, 318, 91)); std::string why; V3 p = g.players[0].m.p; CHECK(!g.checkFurn("teppich", p, 0, &why) && why.find("Tal") != std::string::npos, "Moebel im Himmel: %s", why.c_str()); std::vector<BuildProblem> pr; g.checkAnnex(0, kSquare, 0, pr, 0); CHECK(!pr.empty() && pr[0].text.find("Tal") != std::string::npos, "Anbau aus dem Himmel");
	g.peaceful = false; g.hour = 23; g.f.set("nacht.frei", 9); for (V3 q : {onIsle(1, 318, 91), inDeep(149, 42)}) { tp(g, q); run(g, 60.f); for (const Mob& b : g.mobs) CHECK(int(b.kind) > int(MobKind::Shade) && b.lvl > 0, "%s aus dem Tal in einer anderen Welt", mobDef(b.kind).name); /* eigene Wesen dieser Welten: nightfolk_tests.cpp */ g.mobs.clear(); } g.peaceful = true;
	const WaterHit a = g.world.waterAt(kSkyLake - V3{0, 0, .5f}), b = g.world.waterAt(kBlackLake - V3{0, 0, .5f}); CHECK(a.in && std::string(a.id) == "himmelssee", "Himmelssee '%s'", a.id); CHECK(b.in && std::string(b.id) == "schwarzersee", "Schwarzer See '%s'", b.id); for (V3 c : {kSkyLake + V3{5.5f, 0, 0} /* in der Mitte steht der Spiegel */, kBlackLake}) { tp(g, c + V3{0, 0, 2}); run(g, 3.f); CHECK(g.players[0].m.mode == Move::Swim, "schwimmt nicht: %s bei %.1f", mode(g.players[0].m), g.players[0].m.p.z); }
}

TEST(r_coop, "Koop: drei Spieler in drei Welten sehen einander am richtigen Ort und treffen sich wieder") {
	Lan L(2); Game& h = L.g(0); L.joinAll(); if (!L.all()) { CHECK(false, "nicht angekommen"); return; } for (const char* k : {"himmel.offen", "umbrael.offen"}) h.f.set(k, 1); h.refresh(); L.step(90); for (int i = 0; i < 3; ++i) CHECK(L.g(i).f.has("himmel.offen") && std::any_of(L.g(i).updrafts.begin(), L.g(i).updrafts.end(), [](const Updraft& u) { return u.id == "himmelsstrom" && u.on; }), "%d kennt den Himmelsstrom nicht", i);
	L.to(1, onIsle(1, 318, 91), 0); L.to(2, inDeep(149, 42), 0); L.step(120); for (int s = 0; s < 3; ++s) for (int w = 0; w < 3; ++w) { const float e = dist(L.mv(s, w).p, L.mv(w, w).p); CHECK(e < .4f, "%d sieht %d um %.2f m versetzt", s, w, e); } CHECK(realmAt(L.mv(0, 1).p) == Realm::Sky && realmAt(L.mv(0, 2).p) == Realm::Deep, "falsche Welt"); L.tap(1, "B"); L.tap(2, "B"); L.step(4); CHECK(!L.s(1).hud.build && !L.s(2).hud.build, "Baumodus geht ausserhalb des Tals auf"); L.tap(0, "B"); L.step(4); CHECK(L.s(0).hud.build, "Baumodus geht im Tal nicht auf"); L.tap(0, "B"); L.to(2, onIsle(1, 320, 93), 0); L.step(120); CHECK(dist(L.mv(1, 2).p, L.mv(2, 2).p) < .4f && dist(L.mv(1, 1).p, L.mv(1, 2).p) < 6, "Treffen im Himmel misslungen");
}
