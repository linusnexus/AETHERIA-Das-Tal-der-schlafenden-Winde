// Neue Menschen auf der Buehne: Koerper, Haar und Kleider folgen der Haltung von Figure. Waffen, Segel und Effekte bleiben, wo Figure sie rechnet.
// Rueckfall: fehlen Koerperdatei oder Garderobe (heroReady), zeichnet Figure sich weiter selbst.
#pragma once
#include "Aether/Figure.h"
#include "Aether/Hero.h"
#include <functional>

namespace aether {
AETHERIACORE_API bool heroReady();                                        // Koerper und Garderobe sind da: neue Menschen, sonst die alte Figur
AETHERIACORE_API void heroBare(bool on);                                  // fuer Bilder und Tests: auch ohne Garderobe, im schlichten Unterkleid
constexpr float kOldTall = 1.68f;                                         // Figure mit look.h = 1, Sohle bis Scheitel
AETHERIACORE_API float heroScale(const BodyFit& f);                       // look.h, mit dem Figure ihre Arme und Beine so weit streckt wie dieser Koerper
struct HeroStretch { float arm[2] = {1, 1}; V3 pull[2]; };                // wie weit ein Arm ueber seine Laenge gezogen wurde, um die Waffe zu erreichen, und der Weg zurueck in seine Reichweite
AETHERIACORE_API V3 heroPalm(const BodyFit& f, int side);                 // Handflaeche im Raum der Hand: dort liegt der Griff
// Haltung der alten Figur auf den neuen Koerper: 53 Lagen in der Welt, danach bodyPose rufen
AETHERIACORE_API void heroPose(const Figure& f, const BodyFit& fit, std::vector<Xf>& pose, Face& face, HeroStretch* s = nullptr);

// Breite Schultern und kurze Arme fuehren die Waffe naeher am Leib: rueckt Waffe und Griffe so weit heran, dass kein Arm laenger wird. Ruft Figure selbst auf (leib), die Regeln messen die Reichweite anderswo
AETHERIACORE_API void heroReach(Figure& f, const BodyFit& fit);

// Ruhige Haltung mit Gewicht auf einem Bein: jeder der neun Helden steht anders. Setzt auf bodyStance(Stand) auf, vor bodyPose rufen.
// Haende am Guertel oder an der Huefte liegen auf dem Stoff: der Ort wird je Koerper und Kleid einmal gesucht
struct WearMesh;
AETHERIACORE_API std::shared_ptr<const HairMesh> hairOver(const std::shared_ptr<const HairMesh>& h, const WearMesh* cloth, const BodyFit& f); // Haar und Bart ueber den Kragen gelegt statt darin; ohne Beruehrung kommt h selbst zurueck
struct AETHERIACORE_API HeroCalm {
	int who = 0; bool cape = false /* Umhang: die Hand in der Huefte griffe hindurch, sie haengt */, plain = false; // plain: beide Arme frei vom Bauch, damit man die Kleider sieht (Baukasten)
	void apply(const BodyFit& f, const SkinMesh* skin, const WearMesh* cloth, const Xf& at, float t, std::vector<Xf>& pose, Face& face);
	// Im Spiel: pose (aus heroPose) geht mit w 0..1 in die ruhige Haltung ueber. look: so weit bleibt der Kopf beim alten Blick. floor: Boden unter einem Fuss (Hoehe, Normale)
	void ease(const BodyFit& f, const SkinMesh* skin, const WearMesh* cloth, const Xf& at, float t, float w, float look, float dt, const std::function<bool(V3 p, V3& hit, V3& n)>& floor, std::vector<Xf>& pose, Face& face);
	void free() { land = false; }    // die Figur war fort oder lief
	Stance base() const;             // damit wird bodyStance gerufen
	uint8_t loose() const;           // Arme, die frei haengen: 1 links, 2 rechts, fuer wearClear
private:
	const void* seen = nullptr; int asked = -1; V3 spot[2], out[2]; bool found[2] = {false, false}; float fz[2] = {0, 0}; V3 fn[2] = {{0, 0, 1}, {0, 0, 1}}; bool land = false;
	void seek(const BodyFit& f, const SkinMesh* skin, const WearMesh* cloth);
};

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
