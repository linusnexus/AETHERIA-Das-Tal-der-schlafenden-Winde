// Alle sichtbaren Systeme, die auf der Buehne spielen. Eine Zeile je System; Reihenfolge = Reihenfolge im Bild.
#include "Aether/FxKit.h"
#include "Aether/Show.h"

namespace aether {
std::unique_ptr<StageActor> wardenActor(); // Wardens/WardenShow.cpp
std::unique_ptr<StageActor> regionActor(); // RegionStage.cpp, setzt auch den Himmel
std::unique_ptr<StageActor> relicActor();  // RelicShow.cpp: Spur, Treffer und Signatur der Boss-Waffen
std::unique_ptr<StageActor> fernActor();   // FernBuehne.cpp: Portallicht und das Wetter an den Orten dahinter
std::unique_ptr<StageActor> samenActor();  // SamenBuehne.cpp: Sternsamen, Sternblumen, ihr Licht und ihr Lied
std::unique_ptr<StageActor> kopfActor();    // KopfgeldBuehne.cpp: Gesuchte, Faehrten, kaltes Feuer, Dorfbretter
std::unique_ptr<StageActor> schatzActor();  // SchatzBuehne.cpp: Kartenrollen, Graben, Truhen, ihre Waechter
std::unique_ptr<StageActor> heroActor();   // HeroStage.cpp: Helden, Mitspielende, Bewohner im neuen Koerper
std::unique_ptr<StageActor> heroScene();   // HeroScene.cpp: neun Helden auf dem Balkon, solange der Baukasten offen ist
std::unique_ptr<StageActor> walActor();    // WalShow.cpp: der Himmelswal und was auf ihm waechst
std::unique_ptr<StageActor> herdActor();   // Hamlets/Laternenleute.cpp: Feuer in den Haeusern von Hochlaub
std::unique_ptr<StageActor> zugActor();    // Hamlets/Laternenleute.cpp: der Zug der Laternen in Hochlaub
std::unique_ptr<StageActor> angelActor();  // AngelnBuehne.cpp: Wasser um Schwimmer und Fisch, Dampf am Topf
std::vector<std::unique_ptr<StageActor>> stageActors() {
	std::vector<std::unique_ptr<StageActor>> a;
	a.push_back(regionActor()); a.push_back(fernActor()); a.push_back(walActor()); a.push_back(wardenActor()); a.push_back(relicActor()); a.push_back(samenActor()); a.push_back(kopfActor()); a.push_back(heroActor()); a.push_back(heroScene()); a.push_back(zugActor()); a.push_back(herdActor()); a.push_back(angelActor()); a.push_back(schatzActor());
	return a;
}

// Filmlicht: Hauptlicht schraeg neben der Kamera, kuehle Kante von hinten. Bei Tag nur ein Hauch, in der Nacht traegt es das Gesicht
static void filmlicht(const Game& g, Stage& st, const CamState& c, float hell) {
	const FilmRun& F = g.mod.film; if (!F.sicht || F.shot < 0 || F.shot >= int(F.def.shots.size())) return; const FilmShot& s = F.def.shots[size_t(F.shot)]; const float k = mix(1.f, .22f, sat(hell) * (1 - .92f * g.eclipse(c.p))); /* unter der Finsternis ist auch der Mittag Nacht */ const V3 re = rot(c.q, {0, -1, 0}), oben{0, 0, 1}; const auto quer = [](V3 d) { return V3{-d.y, d.x, 0}; };
	const auto licht = [&](V3 p, float r, V3 farbe, float stark, float vor) { GlowLight l; l.p = p; l.radius = r; l.c = farbe; l.power = stark; l.prio = vor; st.lights.push_back(l); };
	const auto da = [&](V3 p) { float h = 0; for (const auto* L : {&g.world.lights, &g.fern.licht[size_t(fernAt(p))]}) for (const Light& l : *L) if (const float d = dist(p, l.p); d < l.radius) h += l.power * sqr(1 - d / l.radius); return h; }; // was die Lampen am Ort schon geben
	const auto an = [&](const std::string& who, float stark) { const V3 a = filmKopf(g, who, F.held); stark /= 1 + 2.5f * da(a); const V3 v = norm(flat(c.p - a), {1, 0, 0}), q = dot(re, quer(v)) > 0 ? quer(v) : quer(v) * -1.f; licht(a + v * 1.25f + q * .85f + oben * .55f, 3.4f, {1.f, .89f, .77f}, 1.35f * k * stark, 6); licht(a - v * .75f - q * .55f + oben * .60f, 2.2f, {.62f, .78f, 1.f}, 1.1f * k * stark, 5); };
	if (!s.a.empty()) { an(s.a, 1); if (!s.b.empty() && (s.art == Shot::Paar || s.art == Shot::Schulter)) an(s.b, .55f); } else if (dist(c.p, F.def.mitte) < 14) for (const FilmRolle& r : F.def.rollen) an(r.who, .6f);
}
// Hochlaub im Dunkeln: zwei Handlaternen am Boden, die eigene und eine der Elfen. Sie geben der Szene ihren warmen Kreis, bis oben alle Lichter angehen
static void handlaternen(const Game& g, Stage& st) {
	const FilmRun& F = g.mod.film; if (!F.sicht || F.def.id.rfind("szene.4.hochlaub", 0) != 0 || int(g.f.get("hochlaub.licht")) == 2) return;
	static const std::shared_ptr<const PropMesh> M = [] { auto m = std::make_shared<PropMesh>(); m->id = "film.laterne"; Geo q; Kit k(q, {}, 7); k.collide = false; const Col eisen = hex(0x4a4238), glut = hex(0xffb45c) * 1.25f;
		k.lathe(Mat::Iron, {}, {{0, 0}, {.115f, 0}, {.115f, .025f}, {.085f, .04f}}, 10, eisen); k.lathe(Mat::Glow, {0, 0, .05f}, {{0, 0}, {.045f, .03f}, {.055f, .09f}, {.02f, .17f}, {0, .20f}}, 8, glut); for (int i = 0; i < 6; ++i) { const float a = kTau * float(i) / 6; const V3 d{std::cos(a) * .088f, std::sin(a) * .088f, 0}; k.tube(Mat::Iron, d + V3{0, 0, .03f}, d + V3{0, 0, .28f}, .007f, .007f, 5, eisen); }
		k.lathe(Mat::Iron, {0, 0, .275f}, {{.105f, 0}, {.09f, .03f}, {.035f, .09f}, {.02f, .115f}, {0, .12f}}, 10, eisen); std::vector<V3> b; for (int i = 0; i <= 10; ++i) { const float a = kPi * float(i) / 10; b.push_back({std::cos(a) * .085f, 0, .33f + std::sin(a) * .13f}); } k.path(Mat::Iron, b, .007f, 5, eisen); m->lod.push_back(std::move(q)); m->upTo.push_back(1e9f); m->bound(); return m; }();
	const bool aus = F.def.id == "szene.4.hochlaub:1"; /* die eigene Laterne ist in dieser Antwort geloescht */ const float t = float(std::fmod(g.time, 628.318530718)); uint32_t n = 0;
	for (const FilmRolle& r : F.def.rollen) { const bool held = r.who == "held"; if ((!held && r.who != "Olmar") || (held && aus)) continue; const V3 zu = norm(flat(F.def.mitte - r.p), {1, 0, 0}), q = r.p + V3{-zu.y, zu.x, 0} * (held ? .55f : -.6f) + zu * .35f; ++n;
		st.put(M, {q, qYaw(float(n) * .9f)}, {}, 0xF11A0u + n); GlowLight l; l.p = q + V3{0, 0, .42f}; l.radius = 8.5f; l.c = {1.f, .70f, .42f}; l.power = (held ? .55f : .45f) * (1 + .05f * std::sin(t * 7.3f + float(n) * 2) + .03f * std::sin(t * 13.1f)); l.prio = 7; st.lights.push_back(l); }
}
// Ein Bild der Buehne: leeren, Mitspieler zeigen lassen, gestaffelte Effekte weiterfuehren, Stoss an die Kamera geben
void Show::stageTick(const Game& g, int local, float dt, const Options& o) {
	stg.begin(dt); for (const BodyCall& c : handed.body) stg.call(c); for (const PropCall& c : handed.prop) stg.put(c.mesh, c.x, c.f, c.key, c.scale); FxKit kit(stg); kit.g = &g; kit.rng = stg.rng; kit.density = o.density; kit.light = o.light; kit.reduced = o.reduced; kit.sound = [this](const char* id, V3 p, float vol, float pitch) { cue(id, p, vol, pitch); };
	StageCtx c{g, *this, stg, kit, o, local, dt, dt, cam.out.p}; for (auto& a : actors) { for (const GameEvent& e : g.events) a->event(c, e); a->tick(c); }
	filmlicht(g, stg, cam.out, daylight);
	handlaternen(g, stg);
	kit.run(dt); stg.rng = kit.rng; if (stg.kick.trauma > 0) cam.bump(stg.kick.trauma * 22.f);
}
} // namespace aether
