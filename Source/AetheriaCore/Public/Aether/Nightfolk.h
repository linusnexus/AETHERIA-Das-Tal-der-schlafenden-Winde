// Nachtwesen der Gebiete: je Gebiet zwei eigene Arten aus einem kleinen Baukasten. Eine Art ist eine Datenzeile (Koerperplan, Teile, Farben), siehe nightLooks in Nightfolk.cpp.
// Staerke: Die Stufe steht ab der Geburt fest und waechst stetig mit dem Abstand von der Mitte der Welt, ueber die Spanne des Gebiets (LandDef.lo/hi). Leben und Biss wachsen mit der Stufe.
#pragma once
#include "Aether/Combat.h"
#include "Aether/Mesh.h"

namespace aether {
// ------------------------------------------------------------------ Baukasten: Gestalt
enum class Plan : uint8_t { Kriecher /* flach, viele Beine */, Laeufer /* aufrecht auf zwei Beinen */, Schweber /* haengt in der Luft */, Springer /* gedrungen, zwei Sprungbeine */, Wurm /* Glieder, ragt aus dem Boden */, Stelzer /* kleiner Leib hoch auf Spinnenbeinen */, Strauch /* Dornbusch auf Wurzelstelzen, peitscht */, Zecke /* geduckter Buckel, acht kurze Beine */, Pilz /* Stiel und Hut, lange Arme */, Count };
enum class NKopf : uint8_t { Rachen /* stumpfe Ramme mit Vorbiss */, Keil /* spitze Schnauze */, Breitmaul /* Kroetenmaul */, Schaedel /* lang, hohle Augen */, Laterne /* Leuchtkern im Rippenkaefig */, Scherbe /* Keil aus Kristall */, Maske /* glatte Platte mit Schlitzen */, Zifferblatt /* Scheibe mit Zeigern */, Hut /* Pilzhut */, Bluete /* Rose mit Zaehnen */, Schlund /* Trichter ohne Gesicht */, Zange /* Beisszangen */, Count };
enum class NBehang : uint8_t { Ohne, Fetzen /* Stoffbahnen */, Tang /* nasse Baender */, Zapfen /* Eis oder Stein, haengt */, Halme /* steife Graeser */, Ranken /* mit Dornen */, Splitter /* schwebende Scherben */, Raeder /* Zahnraeder */, Sporen /* Leuchtknollen */, Schlacke /* Krusten mit Glutnaht */, Count };
enum class NZug : uint8_t { Ohne, Fell /* Laeufer, Springer */, Muschel /* Laeufer: Schneckenhaus und Schere */, Angel /* Schweber: Kapuze, Laterne am krummen Stock */, Sicheln /* Schweber: kreisende Klingen */, Stern /* Schweber: Kristallstern ohne Leib */, Kranz /* Schweber: Strahlenkranz und Wolken */, Garbe /* Springer: aufrechtes Strohbuendel */, Unruh /* Springer: Reif und Sprungfedern */, Flosse /* Wurm: Segel und Halskragen */, Count }; // das eine Merkmal, das den Umriss einer Art praegt
struct NightLook {
	Plan plan; NKopf kopf; Mat haut /* Leib */, hart /* Panzer, Dornen, Krallen */; uint32_t farbe, zweite, glut /* leuchtet */, saum /* Lichtsaum */;
	int glieder;        // Kriecher, Stelzer, Zecke: Beinpaare, Strauch: Stelzen, Laeufer: Arme, Schweber: Fangfaeden, Springer: Stacheln am Ruecken, Wurm: Ringe
	int dornen; float dornLang; int panzer; /* Platten ueber dem Ruecken */ NBehang behang; int augen; float dick; /* 1 ueblich, < 1 hager */ uint32_t saat; NZug zug = NZug::Ohne; int zier = 0; /* NZier, nur bei Gesuchten und Anfuehrern */
};
enum NZier { kNarben = 1 /* gluehende Schmisse quer ueber den Leib */, kKrone = 2 /* Reif aus Klingen um den Kopf */, kKetten = 4 /* gesprengte Ketten */, kStandarte = 8 /* Knochenstange mit Fetzen auf dem Ruecken */, kSpiesse = 16 /* abgebrochene Klingen stecken im Leib */, kFlammen = 32 /* kaltes Feuer auf den Schultern */ };
AETHERIACORE_API const NightLook* nightLook(MobKind k); // nullptr: eine der alten Arten
AETHERIACORE_API const NightLook* mobLook(const Mob& b);  // dazu die Gesuchten mit eigener Zeile (Kopfgeld.cpp)

// ------------------------------------------------------------------ Regeln
AETHERIACORE_API int nightRegion(MobKind k);            // Gebiet der Art (Land oder kRegElysara, kRegUmbrael), -1: alte Art
AETHERIACORE_API MobKind fernArt(int region, int i);     // die drei Arten hinter einem Portal (kRegGerippe, kRegArchiv, kRegMond; i 0 bis 2), sonst MobKind::Count
AETHERIACORE_API MobKind nightOf(int region, int i);    // die beiden Arten eines Gebiets (i 0 oder 1), MobKind::Count: dort wohnen die alten
AETHERIACORE_API float nightFar(V3 p);                  // 0 am Rand des Tals .. 1 am Rand der Welt, stetig; in Elysara und Umbrael vom Lot durch die Mitte bis zu deren Rand
AETHERIACORE_API int nightLevel(MobKind k, V3 p);       // Stufe eines Wesens dieser Art, geboren an p: von lo am inneren bis hi am aeusseren Rand des Gebiets; 0 fuer die alten Arten
AETHERIACORE_API bool nightBarred(V3 p);                // Kampfplatz eines Hueters, Dorf draussen, Nyxars Halle, Sonnenrad: dort erscheint nichts, und was hineinlaeuft, vergeht

// ------------------------------------------------------------------ Gestalt, gerufen von beastGeo
struct NightSkin { Geo& out; Mesh& shell; Col rim; float tear, off, lit; };
void nightGeo(const Mob& b, const NightLook& L, float time, V3 look, const NightSkin& S);
} // namespace aether
