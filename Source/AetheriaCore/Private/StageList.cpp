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
std::unique_ptr<StageActor> heroScene();   // HeroScene.cpp: sechs Helden auf dem Balkon, solange der Baukasten offen ist
std::unique_ptr<StageActor> walActor();    // WalShow.cpp: der Himmelswal und was auf ihm waechst
std::vector<std::unique_ptr<StageActor>> stageActors() {
	std::vector<std::unique_ptr<StageActor>> a;
	a.push_back(regionActor()); a.push_back(fernActor()); a.push_back(walActor()); a.push_back(wardenActor()); a.push_back(relicActor()); a.push_back(samenActor()); a.push_back(kopfActor()); a.push_back(heroActor()); a.push_back(heroScene());
	return a;
}

// Ein Bild der Buehne: leeren, Mitspieler zeigen lassen, gestaffelte Effekte weiterfuehren, Stoss an die Kamera geben
void Show::stageTick(const Game& g, int local, float dt, const Options& o) {
	stg.begin(dt); for (const BodyCall& c : handed.body) stg.call(c); for (const PropCall& c : handed.prop) stg.put(c.mesh, c.x, c.f, c.key, c.scale); FxKit kit(stg); kit.g = &g; kit.rng = stg.rng; kit.density = o.density; kit.light = o.light; kit.reduced = o.reduced; kit.sound = [this](const char* id, V3 p, float vol, float pitch) { cue(id, p, vol, pitch); };
	StageCtx c{g, *this, stg, kit, o, local, dt, dt, cam.out.p}; for (auto& a : actors) { for (const GameEvent& e : g.events) a->event(c, e); a->tick(c); }
	kit.run(dt); stg.rng = kit.rng; if (stg.kick.trauma > 0) cam.bump(stg.kick.trauma * 22.f);
}
} // namespace aether
