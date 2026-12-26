// Neue Menschen auf der Buehne: Koerper, Haar und Kleider folgen der Haltung von Figure. Waffen, Segel und Effekte bleiben, wo Figure sie rechnet.
// Rueckfall: fehlen Koerperdatei oder Garderobe (heroReady), zeichnet Figure sich weiter selbst.
#pragma once
#include "Aether/Figure.h"
#include "Aether/Hero.h"

namespace aether {
AETHERIACORE_API bool heroReady();                                        // Koerper und Garderobe sind da: neue Menschen, sonst die alte Figur
AETHERIACORE_API void heroBare(bool on);                                  // fuer Bilder und Tests: auch ohne Garderobe, im schlichten Unterkleid
constexpr float kOldTall = 1.68f;                                         // Figure mit look.h = 1, Sohle bis Scheitel
AETHERIACORE_API float heroScale(const BodyFit& f);                       // look.h, mit dem Figure ihre Arme und Beine so weit streckt wie dieser Koerper
struct HeroStretch { float arm[2] = {1, 1}; };                            // wie weit ein Arm ueber seine Laenge gezogen wurde, um die Waffe zu erreichen
AETHERIACORE_API V3 heroPalm(const BodyFit& f, int side);                 // Handflaeche im Raum der Hand: dort liegt der Griff
// Haltung der alten Figur auf den neuen Koerper: 53 Lagen in der Welt, danach bodyPose rufen
AETHERIACORE_API void heroPose(const Figure& f, const BodyFit& fit, std::vector<Xf>& pose, Face& face, HeroStretch* s = nullptr);

// Alles, was eine Figur zum Zeichnen braucht. Gebaut wird schrittweise: jeder Aufruf von build() tut hoechstens eine schwere Arbeit
struct AETHERIACORE_API HeroBody {
	HeroLook look; std::vector<Wearing> wear; uint64_t made = 0, want = 0; bool ready = false;
	std::shared_ptr<const BodyFit> fit; std::shared_ptr<const SkinMesh> skin; std::shared_ptr<const HairMesh> hair; std::shared_ptr<const WearMesh> cloth;
	void set(const HeroLook& l, const std::vector<Wearing>& w, uint64_t stamp); // merkt sich das Aussehen; bis es gebaut ist, bleibt das vorige sichtbar
	bool build();                                                          // ein Schritt, true: es wurde gearbeitet
	void now() { while (build()) {} }
	// body: Lagen aus heroPose oder bodyStance. key: Kennung auf der Buehne (belegt key bis key + 2)
	void draw(struct Stage& st, std::vector<Xf>& body, const Face& face, const HairAir& air, float floor, float dt, float far, uint32_t key, const BodyFx& state = {});
	bool close = false; // steht immer nah: grobe Kleiderstufen sparen
	void rest() { hairSim.reset(); wearSim.reset(); }
private:
	struct Next { HeroLook look; std::vector<Wearing> wear; uint64_t stamp = 0; int step = -1; std::shared_ptr<const BodyFit> fit; std::shared_ptr<const SkinMesh> skin; std::shared_ptr<const HairMesh> hair; std::shared_ptr<const WearMesh> cloth; std::shared_ptr<OutfitJob> sew; } next;
	HairSim hairSim; WearSim wearSim; std::vector<Xf> hairAt, wearAt; int lazy = 0;
};
} // namespace aether
