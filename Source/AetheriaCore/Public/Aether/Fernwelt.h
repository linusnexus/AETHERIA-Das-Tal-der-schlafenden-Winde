// Kristallabgrund, Vergessene Stadt, Spiegelreich und Leere: Lage, Boden und Wege. Gebaut wird erst beim Betreten, siehe FernBau.h
#pragma once
#include "Aether/Fern.h"

namespace aether {
struct World; struct WaterHit;
struct Fernwelt { // was jeder dieser Orte angibt
	const char* id; V3 tor, an; float torYaw, anYaw; V3 rast; // Rueckrahmen, Ankunft, Rastlicht
	const std::vector<V3>& (*weg)(); /* Rundweg, beginnt und endet an der Ankunft */ bool (*grund)(float x, float y, float& z); /* Boden, false: hier ist nichts */ const char* (*ort)(V3 p);
	int teile; void (*teil)(World& o, int k); void (*nav)(World& w); void (*wasser)(V3 p, WaterHit& o); // nullptr: kein Wasser
};
AETHERIACORE_API const Fernwelt* fernwelt(Fern f); // nullptr: noch nicht gebaut (oder das Sturmreich, siehe Sturm.h)

// Benannte Stellen fuer Geschichte und Karte. Alle auf begehbarem Boden
struct FernStelle { const char* id; Fern f; const char *art /* Tor, Rastlicht, Kampfplatz, Wahrzeichen */, *name; V3 p; };
AETHERIACORE_API const std::vector<FernStelle>& fernStellen();

// Kristallabgrund: Kessel mit schwarzem See, Waelder aus Kristall, ein Prisma haengt im einzigen Lichtstrahl
constexpr V3 kKristallMitte{640.f, 60.f, -440.f}, kKristallAn{520.f, 60.f, -440.f}, kKristallTor{513.f, 60.f, -440.f}, kKristallPlatz{738.f, 92.f, -434.f}; constexpr float kKristallR = 176.f, kKristallPlatzR = 34.f, kKristallSee = -446.5f;
constexpr V3 kKristallPrisma{632.f, 22.f, -414.f}, kKristallDruse{596.f, 146.f, -437.f}, kKristallBaum{744.f, -46.f, -438.f}; // Wahrzeichen

// Vergessene Stadt: unter einem Gewoelbe aus Fels, gefegte Strassen, ueberwachsene Haeuser. Im Norden die Hohle Kathedrale (Kampfplatz im Schiff), im Westen der Thronplatz
constexpr V3 kStadtMitte{-360.f, 60.f, -440.f}, kStadtAn{-250.f, 60.f, -440.f}, kStadtTor{-243.f, 60.f, -440.f}, kStadtBrunnen{-346.f, 60.f, -440.f}, kStadtKantor{-350.f, 160.f, -440.f}, kStadtKoenig{-474.f, 60.f, -440.f}; constexpr float kStadtR = 186.f, kStadtKantorR = 31.f, kStadtKoenigR = 34.f;
constexpr V3 kStadtTurm{-345.f, -40.f, -440.f}, kStadtThron{-520.f, 60.f, -437.f}; // Wahrzeichen: Glockenturm ohne Glocke, der leere Thron

// Spiegelreich: das Tal seitenverkehrt, bleich und still. x wird zu 8 - x, die Hoehe um kSpiegelTief tiefer. Haeuser, Baeume und Licht kommen aus dem Tal selbst
constexpr float kSpiegelTief = 1271.9f; constexpr V3 kSpiegelAn{45.f, -4.f, -1253.9f}, kSpiegelTor{50.f, -8.f, -1253.9f}, kSpiegelDoppel{3.f, 11.5f, -1250.4f}, kSpiegelSilber{80.f, 68.f, -1246.9f}; constexpr float kSpiegelDoppelR = 17.f, kSpiegelSilberR = 21.f;
constexpr V3 kSpiegelRing{58.f, 24.f, -1252.4f}, kSpiegelWeiher{-21.f, -16.f, -1249.f}; // Wahrzeichen: Kreis der Standspiegel, stiller Weiher
inline V3 spiegelUm(V3 p) { return p.z < -600.f ? V3{8 - p.x, p.y, p.z + kSpiegelTief} : V3{8 - p.x, p.y, p.z - kSpiegelTief}; } // Tal <-> Spiegel
AETHERIACORE_API void spiegelTal(const World* w); // Vorlage fuer den naechsten Bau auf diesem Faden; ohne Vorlage baut er sich das Tal selbst

// Die Leere: Flicken aus allen Laendern im Nichts, durch gewebte Baender verbunden. Zehn gehoeren zum Rundweg, die uebrigen haengen unerreichbar darum
struct Flicken { V3 c; float R; int land; /* Land, -1: wund, hier riss der Faden */ const char* name; };
AETHERIACORE_API const std::vector<Flicken>& leereFlicken(); constexpr int kLeereRund = 10;
constexpr V3 kLeereAn{0.f, 0.f, -2100.f}, kLeereTor{-6.f, -4.f, -2100.f}, kLeereEclipse{182.f, -40.f, -2086.f}, kLeereRiss{20.f, 152.f, -2100.f}; constexpr float kLeereEclipseR = 34.f, kLeereRissR = 37.f;
constexpr V3 kLeereSchere{106.f, 150.f, -2096.f}, kLeereKnaeuel{78.f, 52.f, -2074.f}, kLeereSchnitt{2.f, 206.f, -2100.f}; // Wahrzeichen: Ylvas Schere, das Knaeuel, der Schnitt
} // namespace aether
