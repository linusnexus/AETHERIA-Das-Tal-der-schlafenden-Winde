// Der Himmelswal: ein altes, singendes Tier, das zwischen den Inseln Elysaras zieht und bei gutem Wetter unter die Wolken kommt.
// Sein Ruecken traegt: Moos, kleine Baeume, Muscheln und ein Unterstand der Gaertner. Die Bahn haengt nur an der Spielzeit und an zwei Fakten.
// Ruhelage: Ursprung mitten auf dem Ruecken, +X zum Kopf, +Y rechts, +Z hinauf. Regeln in Wal.cpp, Bahn und Form in WalBahn.cpp, Gestalt in WalGeo.cpp.
#pragma once
#include "Aether/Fahrt.h"
#include "Aether/Modul.h"
#include <string>

namespace aether {
struct Kit; struct Geo; struct Tri; struct World; struct Facts; struct Mover;

// ------------------------------------------------------------------ Form (Ruhelage)
constexpr float kWalVorn = 34.f, kWalHinten = -34.f;              // Schnauze, Ende des Rumpfs; dahinter die Fluke
struct WalForm { float b, o, u; };                                // halbe Breite, Hoehe oben und unten
AETHERIACORE_API WalForm walForm(float x);
AETHERIACORE_API V3 walHaut(float x, float w);                    // Punkt der Rumpfhaut, w: 0 oben, +-Pi unten, > 0 rechts
AETHERIACORE_API float walOben(float x, float y);                 // Hoehe der Haut ueber einer Stelle des Rueckens
AETHERIACORE_API V3 walFlosse(int seite, float s, float w);       // s 0 Wurzel .. 1 Spitze, w 0..2 Pi um das Blatt
AETHERIACORE_API V3 walFluke(float s, float w);                   // s -1 .. 1 von Spitze zu Spitze

// ------------------------------------------------------------------ Bahn
AETHERIACORE_API double walRunde();                               // Sekunden je Runde durch den Himmel
AETHERIACORE_API double walAb();                                  // Sekunde der Runde, in der er ins Tal abbiegen kann
AETHERIACORE_API double walTalzeit();                             // so lange dauert der Weg ueber das Tal, vom Abbiegen bis zurueck auf die Runde
AETHERIACORE_API FahrtLage walLage(double zeit, int tal /* Runde + 1, in der er abgebogen ist, 0: nie */, bool hoch /* der Himmel ist noch zu: er bleibt an der Wolkendecke */);
AETHERIACORE_API float walSchlag(double zeit);                    // Takt des Schlags in Umlaeufen, fuer Bild und Klang
constexpr float kWalSchlag = 11.f, kWalAtem = 34.f;               // Sekunden je Schlag und je Atemzug

// ------------------------------------------------------------------ Auf dem Ruecken (Ruhelage)
constexpr V3 kWalHaus{-2.f, 3.1f, .42f};                          // Unterstand der Gaertner: Mitte des Bodens, offen nach links zum Weg
constexpr V3 kWalHausHalb{2.7f, 1.9f, 1.25f};                     // halbe Laenge, halbe Tiefe, halbe Wandhoehe
constexpr V3 kWalBank{-2.6f, 4.42f, .42f}, kWalLampe{-.35f, 4.35f, 1.16f}; // Sitzplatz (Fusspunkt) und Laterne auf dem Tisch daneben
constexpr V3 kWalSteh{-2.f, .2f, .5f};                            // vor dem Eingang: hier ist man immer sicher
constexpr V2 kWalBlasloch{21.f, 0.f}, kWalMuschel{-27.6f, .35f}, kWalMast{12.6f, -2.9f}, kWalTafel{1.6f, .75f}; // Blasloch, grosse Muschel auf dem Schwanzstiel, Mast mit dem Wimpel, Tafel vor dem Unterstand
constexpr float kWalStoss = kWalAtem * .5f, kWalStossLen = 3.2f, kWalVorher = 1.6f; // Sekunden von Stoss zu Stoss, Dauer, Vorwarnung
constexpr int kWalFundTage = 4;                                   // so viele Tage braucht die Perle
AETHERIACORE_API float walStoss(double zeit);                     // Kraft des Stosses 0..1; < 0: in der Vorwarnung, bis -1
struct WalBaum { float x, y, h, dreh; }; AETHERIACORE_API const std::vector<WalBaum>& walBaeume();
AETHERIACORE_API const Fahrt& walGrund();                         // das feste Netz samt Aufbauten, noch ohne Lage

struct AETHERIACORE_API Wal : Modul {
	static constexpr const char* key = "wal";
	Fahrt jetzt;                                                   // Lage in diesem Takt, dieselbe steht in world.col.fahrt
	struct Platz { std::string who; V3 r; float yaw = 0; }; std::vector<Platz> drauf; // wer mitfaehrt, in Ruhelage. Fuer den Spielstand
	void init(Game& g); void tick(Game& g, float dt); void interacts(const Game& g, int pl, const ModAdd& add) const; bool use(Game& g, int pl, const std::string& id, int arg, V3 at, bool& ok);
	void save(ModLines& l, bool withPlayers) const; bool read(const ModLines& l, int ver); void loaded(Game& g, bool withPlayers); void take(Wal&) {} // ein Abbild laesst ihn in Ruhe, seine Lage kommt aus der Uhr
	void stell(Game& g);                                           // Lage aus Uhr und Fakten, ohne jemanden mitzunehmen
	void setz(const Game& g, Mover& m, V3 ruhe, float yaw) const;  // jemanden sicher auf den Ruecken stellen; was nicht passt, kommt vor den Unterstand
	static bool perle(const Game& g, int pl);                      // liegt fuer diese Figur eine Perle in der Muschel
	static int weg(const Facts& f); static bool hoch(const Facts& f);
};
} // namespace aether
