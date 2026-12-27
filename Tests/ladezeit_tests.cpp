// Abkuerzungen beim Weltbau (Ladezeit): jede muss dasselbe liefern wie der lange Weg, sonst baut sich im Koop jeder eine andere Welt.
#include "spiel.h"
#include "../Source/AetheriaCore/Private/Naechster.h"
#include "../Source/AetheriaCore/Private/Wegstuecke.h"
#include "../Source/AetheriaCore/Private/Wardens/Gestalt.h"
#include "Aether/Arena.h"
#include "Aether/Fernwelt.h"
#include "Aether/Glints.h"
#include "Aether/Occlude.h"
#include "Aether/Rooms.h"
#include "Aether/Larder.h"
#include "Aether/Region.h"
#include <cstring>
#include <fstream>
#include <set>
#include <sstream>
namespace aether { float rootCaveSpiel(V3 p); const std::vector<Spot>& schedule(const std::string& n, const Facts& f); } // Isles.cpp, Game.cpp
namespace aether { std::unique_ptr<StageActor> wardenActor(); } // Wardens/WardenShow.cpp
namespace {
struct Huetersicht { // nur die Anzeige der Hueter, das Auge wird gesetzt
	Game& g; Show s; Options o; Stage st; std::unique_ptr<StageActor> actor = wardenActor(); size_t meist = 0; int da = 0; explicit Huetersicht(Game& q) : g(q) { s.init(g); }
	void bild(V3 auge) { constexpr float dt = 1 / 30.f; st.begin(dt); FxKit fx(st); fx.g = &g; StageCtx c{g, s, st, fx, o, 0, dt, dt, auge}; for (const GameEvent& e : g.events) actor->event(c, e); actor->tick(c); const Netzstand n = netzstand(); meist = std::max(meist, n.bytes); da = std::max(da, n.da); }
};
const V3 kFern{0, 0, 4000};
}

TEST(ladezeitFest, "Ladezeit: Dach über Lampen und Plätze der Leute gelten auch ohne Pflanzen") {
	Game& g = fresh(); int lampen = 0, plaetze = 0, falsch = 0;
	for (const Light& l : g.world.lights) if (l.nightOnly && l.p.z < 130) { ++lampen; const bool ohne = g.world.shelter(l.p, true) > .75f, mit = g.world.shelter(l.p) > .75f; if (ohne != mit) { ++falsch; std::printf("  Lampe %.1f %.1f %.1f: ohne %d mit %d\n", double(l.p.x), double(l.p.y), double(l.p.z), ohne, mit); } }
	for (const Npc& n : g.npcs) for (const Spot& s : n.day.empty() ? schedule(n.name, g.f) : n.day) if (g.world.nav.find(s.node) >= 0) { ++plaetze; const V3 a = g.npcStand(s, true), b = g.npcStand(s); if (a.x != b.x || a.y != b.y || a.z != b.z) { ++falsch; std::printf("  %s bei %s: ohne %.3f mit %.3f\n", n.name.c_str(), s.node, double(a.z), double(b.z)); } }
	CHECK(lampen > 300); CHECK(plaetze > 300); CHECK(falsch == 0);
}
TEST(ladezeitNaechster, "Ladezeit: nächster Punkt über das Gitter ist der des ganzen Durchgangs") {
	Rng r(91); for (int lauf = 0; lauf < 40; ++lauf) {
		std::vector<V3> p; const int n = lauf < 4 ? lauf : 3 + int(r.f() * 900); const float dick = lauf % 3 == 0 ? 0.f : 1.f; for (int i = 0; i < n; ++i) p.push_back(i && r.f() < .1f ? p[size_t(r.f() * float(i))] : V3{r.range(-2, 5), r.range(-1, 1) * dick, r.range(0, 3)}); // auch doppelte und flache
		const Naechster N(p, [](V3 a) { return a; }); int falsch = 0; for (int k = 0; k < 600; ++k) { const V3 q = n && k % 5 == 0 ? p[size_t(r.f() * float(n))] : V3{r.range(-6, 9), r.range(-5, 5), r.range(-4, 7)}; size_t b = 0; float d = 1e9f; for (size_t i = 0; i < p.size(); ++i) if (const float e = len2(q - p[i]); e < d) { d = e; b = i; } if (N(q) != b) ++falsch; } CHECK(falsch == 0);
	}
}
TEST(ladezeitWege, "Ladezeit: Abstand zu den Wegen stimmt aufs Bit") {
	Rng r(92); std::vector<std::vector<V2>> w; for (int k = 0; k < 9; ++k) { w.emplace_back(); for (int i = 0; i < 2 + k; ++i) w.back().push_back({r.range(-80, 80), r.range(-80, 80)}); } const Wegstuecke W(w); int falsch = 0;
	for (int k = 0; k < 20000; ++k) { const V2 q{r.range(-120, 120), r.range(-120, 120)}; float d = 1e9f; for (const auto& l : w) for (size_t i = 0; i + 1 < l.size(); ++i) { const V2 a = l[i], ab = l[i + 1] - a; d = std::min(d, len(q - (a + ab * sat(dot(q - a, ab) / dot(ab, ab))))); } if (W.dist(q) != d) ++falsch; } CHECK(falsch == 0);
}
TEST(ladezeitHalle, "Ladezeit: wo die Wurzelhalle übersprungen wird, ist sie wirklich weit genug weg") {
	Rng r(93); float eng = 1e9f; for (int k = 0; k < 400000; ++k) eng = std::min(eng, rootCaveSpiel(k % 2 ? V3{r.range(340, 440), r.range(0, 130), r.range(280, 345)} : V3{r.range(250, 520), r.range(-50, 220), r.range(200, 420)})); CHECK(eng > 0);
}
TEST(ladezeitGestalt, "Ladezeit: wer eine Gestalt hat, ist bekannt, ohne sie zu bauen") {
	int da = 0; for (int i = -1; i <= int(wardenDefs().size()); ++i) { const bool hat = hatGestalt(i); CHECK(hat || !wardenLook(i)); da += hat; } /* dass jede genannte Gestalt eine Haut hat, prueft vorrat_koerper */ CHECK(da > 20);
}
TEST(ladezeitHueterHaut, "Ladezeit: die Haut eines Hueters ist bekannt, ohne ihn zu bauen, und nach dem Vorrat steht die ganze Liste") {
	std::vector<std::string> h; for (int i = 0; i < int(wardenDefs().size()); ++i) if (hatGestalt(i)) { h.push_back(wardenSkin(i)); const auto L = wardenLook(i); CHECK(L && L->netz() && L->netz()->skin == h.back(), "%s", wardenDefs()[size_t(i)].id); }
	const size_t n = size_t(larderParts()); for (size_t k = 0; k < h.size(); ++k) CHECK(h[k] == larderSkin(int(n + k)), "Platz %zu", k); CHECK(!larderSkin(int(n + h.size()))[0] && !larderSkin(-1)[0]);
}
TEST(ladezeitHueterNah, "Ladezeit: wer auf einen Hüter zugeht, findet ihn fertig vor, und nie halten sich viele auf einmal") {
	constexpr size_t kGrenze = size_t(72) << 20; /* Ecken und Dreiecke aller Hueter, die zugleich da sind; alle 35 waeren rund 420 MB */ Game& g = fresh(); Huetersicht s(g); int geprueft = 0;
	for (int i = 0; i < int(wardenDefs().size()); ++i) { const ArenaDef* a = arenaOf(wardenDefs()[size_t(i)].id); if (!a || !hatGestalt(i)) continue; ++geprueft; const WardenSpot w = wardenSpot(g, i); V3 her; float frei = -1; /* aus der Richtung, in der man am weitesten von den anderen weg ist: sonst steht man beim Sprung dorthin schon vor dem Nachbarn */ for (int k = 0; k < 24; ++k) { const float q = kTau * float(k) / 24; const V3 r = norm(V3{std::cos(q), std::sin(q), .1f}), o = w.p + r * 230; float d = 1e9f; for (int j = 0; j < int(wardenDefs().size()); ++j) if (const ArenaDef* b = arenaOf(wardenDefs()[size_t(j)].id); b && j != i) d = std::min(d, dist({b->p.x, b->p.y, b->z}, o)); if (d > frei) { frei = d; her = r; } } CHECK(frei > 130); for (int k = 0; k < 4; ++k) s.bild(kFern); /* aus der Ferne auf ihn zu, im Galopp */ const int vorher = netzstand().amStueck; for (float d = 230; d > 8; d -= .35f) s.bild(w.p + her * d); const size_t liegt = s.st.bodies.size(); g.mod.hueter.start(g, i, 1, w.p, w.r); s.bild(w.p + her * 8); CHECK(netzstand().amStueck == vorher, "%s musste am Stueck fertig werden", wardenDefs()[size_t(i)].id); CHECK(liegt > 0 && !s.st.bodies.empty(), "%s ist nicht zu sehen: schlafend %zu, im Auftritt %zu", wardenDefs()[size_t(i)].id, liegt, s.st.bodies.size()); g.mod.hueter.fights.clear(); g.events.clear(); }
	for (int k = 0; k < 200; ++k) s.bild(kFern); const Netzstand n = netzstand(); std::printf("  %d Hueter, hoechstens %d Netze und %.0f MB zugleich, in der Ferne %d\n", geprueft, s.da, double(s.meist) / 1048576, n.da); CHECK(geprueft > 30); CHECK(s.meist > 0 && s.meist < kGrenze, "%zu Byte", s.meist); CHECK(n.da == 0, "%d Netze bleiben liegen", n.da);
}
TEST(ladezeitHueterSprung, "Ladezeit: nach einer Rastreise neben einen Hüter hält im Browser nichts an, er steht ein paar Bilder später da") {
	struct Browser { bool war = Options::browser; Browser() { Options::browser = true; } ~Browser() { Options::browser = war; } } browser; Game& g = fresh(); Huetersicht s(g); int geprueft = 0, meiste = 0;
	for (int r = 0; r < int(rests().size()); ++r) { const V3 da = restStand(r).p + V3{0, 0, 2}; std::set<std::string> soll; for (int i = 0; i < int(wardenDefs().size()); ++i) if (const WardenSpot w = wardenSpot(g, i); w.ok && hatGestalt(i) && arenaOf(wardenDefs()[size_t(i)].id) && dist(w.p, da) < 125) soll.insert(wardenSkin(i)); if (soll.empty()) continue; ++geprueft;
		for (int k = 0; k < 4; ++k) s.bild(kFern); const int vorher = netzstand().amStueck; const auto fehlt = [&] { size_t n = 0; for (const std::string& h : soll) { bool ist = false; for (const auto& b : s.st.skins) ist |= b.m && b.m->skin == h; n += !ist; } return n; };
		int k = 0; for (; k < 6000 && (!k || fehlt()); ++k) s.bild(da); CHECK(!fehlt(), "%s: der Hueter kommt nicht", rests()[size_t(r)].id.c_str()); CHECK(netzstand().amStueck == vorher, "%s: am Stueck gebaut", rests()[size_t(r)].id.c_str()); meiste = std::max(meiste, k); }
	std::printf("  %d Rastlichter mit einem Hueter in Sicht, nach hoechstens %d Bildern steht er da\n", geprueft, meiste); CHECK(geprueft >= 15);
}
TEST(ladezeitHueterPortal, "Ladezeit: hinter dem Schwarzbild eines Portals entsteht der Hüter der anderen Seite, vor der Ankunft") {
	Game& g = fresh(); Huetersicht s(g); int geprueft = 0;
	for (size_t p = 0; p < portals().size(); ++p) { int wer = -1; for (int i = 0; i < int(wardenDefs().size()); ++i) if (const ArenaDef* a = arenaOf(wardenDefs()[size_t(i)].id); a && hatGestalt(i) && dist({a->p.x, a->p.y, a->z}, portals()[p].to) < 130) wer = i; if (wer < 0) continue; ++geprueft;
		g.players[0].reise = int(p); for (int k = 0; k < 40; ++k) s.bild(kFern); const int vorher = netzstand().amStueck; g.players[0].reise = -1; const auto L = wardenLook(wer); CHECK(netzstand().amStueck == vorher, "%s fehlt bei der Ankunft hinter %s", wardenDefs()[size_t(wer)].id, portals()[p].id); }
	std::printf("  %d Portale mit einem Hueter in Sicht\n", geprueft);
}
TEST(ladezeitGepackt, "Ladezeit: die gepackte Welt gibt dasselbe Bild, dieselbe Verdeckung, dieselben Scheiben und denselben Spiegelort") {
	World voll = protoGame().world; for (Geo& g : voll.geos) for (Mesh& m : g.m) for (Vertex& v : m.v) v.c.a = eckeByte(v.c.a) / 255.f; /* so kommt das Licht im Browser an */ World w = voll; w.packen(); size_t vorher = 0, nachher = 0, falsch = 0, leer = 0;
	CHECK(w.geos.size() == voll.geos.size()); for (size_t i = 0; i < voll.geos.size(); ++i) for (size_t k = 0; k < size_t(Mat::Count); ++k) {
		const Mesh &a = voll.geos[i].m[k], &b = w.geos[i].m[k]; const auto* d = w.gepackt(i, k); vorher += a.v.size() * sizeof(Vertex); nachher += b.v.size() * sizeof(Vertex) + (d ? d->size() * sizeof(Ecke28) : 0); CHECK(a.i == b.i); CHECK(!d || b.v.empty()); const size_t n = d ? d->size() : b.v.size(); if (n != a.v.size()) { ++leer; continue; }
		for (size_t j = 0; j < n; ++j) { const Ecke28 x = ecke28(a.v[j]), y = d ? (*d)[j] : ecke28(b.v[j]); falsch += std::memcmp(&x, &y, sizeof x) != 0; } }
	CHECK(!falsch && !leer, "%zu Ecken anders, %zu Netze unvollstaendig", falsch, leer); std::printf("  Ecken der festen Netze %.0f statt %.0f MB\n", double(nachher) / 1048576, double(vorher) / 1048576); CHECK(nachher < vorher * 70 / 100); /* gemessen 68: voll bleiben Leuchten, Kristall, Glas und die Vorlagen des Spiegelreichs, zusammen rund 60 MB */
	Occlude A, B; A.sync(voll); B.sync(w); while (!A.solid()) A.work(voll.terrain, 256); while (!B.solid()) B.work(w.terrain, 256); CHECK(A.walls() == B.walls() && A.walls() > 1000, "%d und %d Flaechen", A.walls(), B.walls()); Rng r(77); size_t punkte = 0; float weit = 0;
	for (int k = 0; k < 400; ++k) { const Place& p = w.places[size_t(r.f() * float(w.places.size() - 1))]; ClusterView v; v.eye = p.p + V3{r.range(-20, 20), r.range(-20, 20), r.range(1.f, 8.f)}; v.turn = qYaw(r.range(0, kTau)); A.build(v); B.build(v); CHECK(A.drawn == B.drawn, "Blick %d", k); for (int y = 0; y < Occlude::H; ++y) for (int x = 0; x < Occlude::W; ++x) if (const float a = A.depth(x, y), b = B.depth(x, y); a != b) { ++punkte; weit = std::max(weit, std::fabs(a - b)); } } CHECK(!punkte, "%zu Bildpunkte der Tiefenkarte anders, bis %.2f m", punkte, double(weit));
	Glints G, H; G.sync(voll); H.sync(w); CHECK(G.all.size() == H.all.size() && G.all.size() > 800); for (size_t i = 0; i < std::min(G.all.size(), H.all.size()); ++i) CHECK(len2(G.all[i].p - H.all[i].p) == 0 && len2(G.all[i].c - H.all[i].c) == 0 && G.all[i].r == H.all[i].r);
	Rooms R, Q; R.sync(voll); Q.sync(w); CHECK(R.pane.size() == Q.pane.size() && R.pane.size() > 100, "%zu und %zu Scheiben", R.pane.size(), Q.pane.size()); for (size_t i = 0; i < std::min(R.pane.size(), Q.pane.size()); ++i) CHECK(len2(R.pane[i].mid - Q.pane[i].mid) == 0 && len2(R.pane[i].out - Q.pane[i].out) == 0);
	World a, b; spiegelTal(&voll); fernWelt(a, Fern::Spiegel); spiegelTal(&w); fernWelt(b, Fern::Spiegel); spiegelTal(nullptr); CHECK(a.geos.size() == b.geos.size() && !a.geos.empty()); for (size_t i = 0; i < std::min(a.geos.size(), b.geos.size()); ++i) for (size_t k = 0; k < size_t(Mat::Count); ++k) { const Mesh &x = a.geos[i].m[k], &y = b.geos[i].m[k]; CHECK(x.i == y.i && x.v.size() == y.v.size() && (x.v.empty() || !std::memcmp(x.v.data(), y.v.data(), x.v.size() * sizeof(Vertex))), "%s", a.geos[i].id.c_str()); }
}
TEST(ladezeitStoffe, "Ladezeit: der Zeichner kennt die Stoffe der festen Welt schon vor ihr") {
	std::ifstream f(AETHER_DOCS "/../Web/bild/welt.js"); std::string t; std::getline(f, t, '\0'); const size_t a = t.find("const VORAUS = ["), b = t.find(']', a); CHECK(a != std::string::npos && b != std::string::npos); if (a == std::string::npos) return;
	std::string z = t.substr(a + 16, b - a - 16); for (char& c : z) if (c == ',') c = ' '; std::istringstream i(z); std::set<int> liste, welt{15, 25, 100}; for (int k; i >> k;) liste.insert(k); // Wasser, Wolkenmeer und Wasserfall haben eigene Netze
	for (const Geo& g : fresh().world.geos) for (size_t m = 0; m < size_t(Mat::Count); ++m) if (!g.m[m].i.empty()) welt.insert(int(m)); for (int m : welt) if (!liste.count(m)) { std::printf("  Stoff %d fehlt in VORAUS\n", m); CHECK(false); } CHECK(liste.size() <= welt.size() + 2);
}
