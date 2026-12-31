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
std::unique_ptr<StageActor> heroActor();   // HeroStage.cpp: Helden, Mitspielende, Bewohner im neuen Koerper
std::unique_ptr<StageActor> heroScene();   // HeroScene.cpp: neun Helden auf dem Balkon, solange der Baukasten offen ist
std::unique_ptr<StageActor> walActor();    // WalShow.cpp: der Himmelswal und was auf ihm waechst
std::vector<std::unique_ptr<StageActor>> stageActors() {
	std::vector<std::unique_ptr<StageActor>> a;
	a.push_back(regionActor()); a.push_back(fernActor()); a.push_back(walActor()); a.push_back(wardenActor()); a.push_back(relicActor()); a.push_back(samenActor()); a.push_back(kopfActor()); a.push_back(heroActor()); a.push_back(heroScene());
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
// Ein Bild der Buehne: leeren, Mitspieler zeigen lassen, gestaffelte Effekte weiterfuehren, Stoss an die Kamera geben
void Show::stageTick(const Game& g, int local, float dt, const Options& o) {
	stg.begin(dt); for (const BodyCall& c : handed.body) stg.call(c); for (const PropCall& c : handed.prop) stg.put(c.mesh, c.x, c.f, c.key, c.scale); FxKit kit(stg); kit.g = &g; kit.rng = stg.rng; kit.density = o.density; kit.light = o.light; kit.reduced = o.reduced; kit.sound = [this](const char* id, V3 p, float vol, float pitch) { cue(id, p, vol, pitch); };
	StageCtx c{g, *this, stg, kit, o, local, dt, dt, cam.out.p}; for (auto& a : actors) { for (const GameEvent& e : g.events) a->event(c, e); a->tick(c); }
	filmlicht(g, stg, cam.out, daylight);
	kit.run(dt); stg.rng = kit.rng; if (stg.kick.trauma > 0) cam.bump(stg.kick.trauma * 22.f);
}
} // namespace aether
