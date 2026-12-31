// Nachtwesen der Gebiete: wer wo wohnt, wie stark er dort ist, wie er aussieht. Regeln des Kampfs stehen in Combat.cpp (nach MobWay), die Gestalt in NightfolkGeo.cpp.
#include "Aether/Turm.h"
#include "Aether/Riss.h"
#include "Aether/Nightfolk.h"
#include "Aether/Arena.h"
#include "Aether/Aurelion.h"
#include "Aether/Boss.h"
#include "Aether/Outer.h"
#include "Aether/Realm.h"
#include "Aether/Region.h"
#include "Aether/Hamlet.h"

namespace aether {
namespace {
constexpr int kFirst = int(kNightFirst), kNightKinds = int(MobKind::Count) - kFirst;
constexpr float kInner = 300.f; // hier endet das Tal: Abstand 0
}

// Eine Zeile je Art, in der Reihenfolge von MobKind. Stoffe: Rock, Terrain und Stone taugen nicht (der Zeichner liest deren Farbe als Mischung von Fels, Pfad und Schnee oder mauert Fugen). Zinnoberrot und Violett kommen nicht vor: Rot gehoert den Drachen und Schnueren, Violett Nyxar.
const NightLook* nightLook(MobKind k) {
	using P = Plan; using K = NKopf; using B = NBehang; using M = Mat; using Z = NZug;
	static const NightLook d[] = {
		// Plan, Kopf, Haut, Hartes, Farbe, zweite, Glut, Saum, Glieder, Dornen, Laenge, Panzer, Behang, Augen, Dicke, Saat
		{P::Stelzer, K::Schaedel, M::Leather, M::Marble, 0x5c6b66, 0xc9d2c4, 0xb8ffe0, 0x9fd9c8, 3, 6, .20f, 0, B::Fetzen, 2, .78f, 11},    // Nebelgreifer: Weberknecht mit haengendem Schaedel, Greifhaenden, Fetzen
		{P::Schweber, K::Laterne, M::Leather, M::Iron, 0x39443f, 0x2a3434, 0x8ff7d0, 0x7fe0c8, 5, 0, .20f, 0, B::Fetzen, 2, 1.f, 12, Z::Angel},        // Irrschein: Kapuzengestalt, Laterne am krummen Stock
		{P::Laeufer, K::Breitmaul, M::Leather, M::Bark, 0x2f4a44, 0x8fa08a, 0x6fe8ff, 0x66c8d8, 2, 4, .22f, 4, B::Tang, 4, 1.28f, 13, Z::Muschel},          // Tangschlurfer: Schneckenhaus auf dem Buckel, eine Schere, Tang
		{P::Wurm, K::Schaedel, M::Leather, M::Marble, 0x4f7482, 0xd8e6e0, 0xbff4ff, 0x9fe0f0, 9, 6, .26f, 0, B::Tang, 2, 1.f, 14, Z::Flosse},             // Gischtspeier: Aalschaedel, Halskragen, Rueckensegel
		{P::Springer, K::Maske, M::Bark, M::Bark, 0x8a7a3c, 0xd8c670, 0xfff2a0, 0xe8d880, 7, 6, .42f, 0, B::Halme, 2, 1.f, 15, Z::Garbe},              // Halmspringer: aufrechte, geschnuerte Garbe mit Maske
		{P::Schweber, K::Schaedel, M::Leather, M::Iron, 0x5f6a4a, 0xcfd6c0, 0xe8ffb0, 0xcfe890, 4, 0, .30f, 3, B::Fetzen, 2, 1.f, 16, Z::Sicheln},        // Windsichel: Schaedel, um den drei Sicheln kreisen
		{P::Zecke, K::Zange, M::Bark, M::Bark, 0x2e3a24, 0x6a5236, 0xc8f070, 0x9cc860, 4, 26, .26f, 4, B::Ranken, 6, 1.f, 17},           // Hagezecke: Buckel voller Rosendornen, Hagebutten, Beisszangen
		{P::Strauch, K::Bluete, M::Bark, M::Bark, 0x3a4a26, 0x6a4a30, 0xb0f070, 0x9cc860, 3, 14, .20f, 0, B::Ohne, 0, 1.f, 18},               // Rosenstelzer: Rosenstrauch auf Wurzelstelzen, Bluetenmaul, Peitschen
		{P::Laeufer, K::Scherbe, M::Marble, M::Crystal, 0x2a3440, 0xa8e0ee, 0xd8fbff, 0xa0e8f8, 2, 6, .34f, 2, B::Splitter, 2, .70f, 19},      // Scherbenlaeufer: duerr, Klingenhaende
		{P::Schweber, K::Scherbe, M::Marble, M::Crystal, 0x38424e, 0xc0f0f8, 0xe8fcff, 0xb0f0ff, 5, 8, .32f, 3, B::Splitter, 1, 1.f, 20, Z::Stern},      // Splitterlicht: Kristallstern ohne Leib
		{P::Laeufer, K::Schaedel, M::Leather, M::Crystal, 0x6f8aa0, 0xe0f2ff, 0x9fd8ff, 0xa8dcff, 2, 5, .40f, 4, B::Zapfen, 2, 1.32f, 21, Z::Fell},    // Eishuene: Eisplatten, Zapfen
		{P::Springer, K::Breitmaul, M::Leather, M::Crystal, 0x8fa6b8, 0xeaf6ff, 0xb8e8ff, 0xb0e0ff, 6, 4, .36f, 2, B::Zapfen, 2, 1.f, 22, Z::Fell},       // Reifspringer: Eisstacheln
		{P::Kriecher, K::Rachen, M::Leather, M::Bark, 0x3a3230, 0x6e5c4c, 0xffb040, 0xf0a850, 3, 6, .18f, 5, B::Schlacke, 2, 1.2f, 23},         // Schlackenkriecher: Krusten mit Glutnaht
		{P::Wurm, K::Keil, M::Leather, M::Bark, 0x44382f, 0x7a6858, 0xffc050, 0xf0b060, 10, 4, .22f, 6, B::Schlacke, 2, 1.1f, 24},            // Glutspeier: Schlot aus Schlacke
		{P::Laeufer, K::Zifferblatt, M::Brass, M::Iron, 0x9a7a3a, 0x4a443c, 0xffe6a8, 0xf0d090, 2, 3, .62f, 3, B::Raeder, 0, .85f, 25},       // Zeigerschreiter: Zeiger als Haende
		{P::Springer, K::Zifferblatt, M::Brass, M::Iron, 0xb08a40, 0x4a4238, 0xffe6a8, 0xf0d090, 0, 0, .26f, 0, B::Ohne, 0, 1.f, 26, Z::Unruh},       // Unruhspringer: schwingender Reif auf Sprungfedern
		{P::Schweber, K::Maske, M::Leather, M::Marble, 0xc4cad8, 0xf0e0b0, 0xfff0c0, 0xffe8b0, 4, 0, .30f, 0, B::Fetzen, 2, 1.f, 27, Z::Kranz},         // Wolkenzehrer: Maske mit Strahlenkranz
		{P::Laeufer, K::Maske, M::Leather, M::Marble, 0xb4bacb, 0xf4e6b8, 0xfff4d0, 0xffe8b0, 4, 4, .26f, 2, B::Fetzen, 3, .66f, 28},         // Glanzraeuber: vier duerre Arme, bleiche Maske, Umhang
		{P::Pilz, K::Hut, M::Leather, M::Bark, 0x2a3a3a, 0x5a6a50, 0x70ffd0, 0x60e0c0, 3, 0, .20f, 0, B::Sporen, 4, 1.1f, 29},            // Sporenhocker: wandelnder Pilz mit langen Armen
		{P::Wurm, K::Schlund, M::Leather, M::Marble, 0x1e2a30, 0x40505a, 0x60f0e0, 0x60e0c0, 11, 0, .20f, 4, B::Sporen, 6, 1.2f, 30},           // Schlundwurm: Trichter voller Zaehne, Barteln, sechs Augen
		// ---- gerippe
		{P::Kriecher, K::Schaedel, M::Leather, M::Marble, 0x7a4c40, 0xe4d9bc, 0xffc45a, 0xf0c070, 5, 12, .42f, 5, B::Fetzen, 2, 1.f, 31},          // Rippenlaeufer: laeuft auf ausgerissenen Rippen, Schaedel voran
		{P::Wurm, K::Zange, M::Leather, M::Marble, 0x9a5a50, 0xe8d8b4, 0xffb040, 0xf0b860, 12, 0, .20f, 2, B::Tang, 4, 1.35f, 32},                 // Magenegel: fett, nass, Beisszangen, spuckt Saeure
		{P::Schweber, K::Zange, M::Leather, M::Marble, 0x6a5a48, 0xdccfae, 0xffd890, 0xf0d8a0, 6, 6, .30f, 3, B::Fetzen, 4, 1.1f, 33},                // Aasmotte: haengende Beine, Rueckenplatten, Zangen
		// ---- archiv
		{P::Springer, K::Keil, M::Leather, M::Iron, 0xd8ccb0, 0x24222a, 0xfff0c8, 0xf0e4c0, 3, 8, .30f, 2, B::Fetzen, 1, .9f, 34},                 // Letterling: springender Bleibuchstabe im Papierkleid
		{P::Wurm, K::Rachen, M::Leather, M::Bark, 0xc8b890, 0x4a3426, 0xffe0a0, 0xf0d8a0, 13, 0, .20f, 7, B::Fetzen, 2, 1.3f, 35},                 // Buecherwurm: Ringe aus Buchruecken
		{P::Schweber, K::Keil, M::Leather, M::Iron, 0xe4dcc8, 0x2c3a6a, 0xcfe0ff, 0xd0dcf0, 3, 0, .30f, 0, B::Fetzen, 1, .8f, 36},                // Loseblatt: gefaltete Seite mit Schnabel
		// ---- mond
		{P::Kriecher, K::Zange, M::Marble, M::Marble, 0x8c929c, 0xc4cad2, 0xf4f0d8, 0xe0e4f0, 4, 8, .22f, 6, B::Zapfen, 2, 1.25f, 37},              // Kraterkrebs: Panzer aus Kraterrand
		{P::Stelzer, K::Scherbe, M::Marble, M::Crystal, 0x56627a, 0xd4e4f4, 0xf0f8ff, 0xd8e8ff, 2, 4, .34f, 0, B::Splitter, 2, .7f, 38},             // Glasreiher: hohe Glasbeine, Splitter als Federn
		{P::Laeufer, K::Rachen, M::Marble, M::Marble, 0x9ca2ac, 0xb8bec6, 0xf8ecc4, 0xe8e4d0, 2, 4, .24f, 5, B::Ranken, 2, 1.35f, 39},               // Versteinerter: Gaertner aus Stein, Ranken in den Fugen
	};
	static_assert(sizeof(d) / sizeof(d[0]) == size_t(kNightKinds), "eine Zeile je Art");
	return int(k) >= kFirst && k < MobKind::Count ? &d[int(k) - kFirst] : nullptr;
}

int nightRegion(MobKind k) { return k >= kFernFirst && k < MobKind::Count ? int(kRegGerippe) + (int(k) - int(kFernFirst)) / 3 : int(k) >= kFirst && k < MobKind::Count ? 1 + (int(k) - kFirst) / 2 : -1; } // Land::Nebel = 1 .. Land::Uhr = 8, dann kRegElysara, kRegUmbrael
MobKind fernArt(int region, int i) { return region >= int(kRegGerippe) && region <= int(kRegMond) ? MobKind(int(kFernFirst) + (region - int(kRegGerippe)) * 3 + std::clamp(i, 0, 2)) : MobKind::Count; }
MobKind nightOf(int region, int i) { return region >= 1 && region <= int(kRegUmbrael) ? MobKind(kFirst + (region - 1) * 2 + (i & 1)) : MobKind::Count; }
float nightFar(V3 p) {
	const float r = len(p.xy()); const Realm w = realmAt(p); if (w == Realm::Sky) return sat(r / kSkyR); if (w == Realm::Deep) return sat(r / kDeepR);
	const float edge = std::max(kInner + 100, landEdge(std::atan2(p.y, p.x)) - 20); return sat((r - kInner) / (edge - kInner));
}
int nightLevel(MobKind k, V3 p) { const int r = nightRegion(k); if (r < 0) return 0; const RegionDef& R = regions()[size_t(r)]; if (r >= int(kRegGerippe)) return (R.lo + R.hi) / 2; /* hinter den Portalen sagt das Revier die Stufe (Fernland.cpp), das hier ist nur die Mitte */ return R.lo + int(std::floor(float(R.hi - R.lo) * nightFar(p) + .5f)); }
float mobFull(MobKind k, int level) { return mobDef(k).hp * (1 + .012f * float(std::max(0, level))); }
float mobBite(MobKind k, int level) { return mobDef(k).bite * (1 + .006f * float(std::max(0, level))); }
bool nightBarred(V3 p) {
	for (const ArenaDef& a : arenas()) if (std::fabs(p.z - a.z) < 14 && len(p.xy() - a.p) < a.r + 6) return true; if (inThrone(p) || inCrown(p) || fernInnen(fernAt(p)) || turmSite(p.x, p.y, 5) || rissSite(p.x, p.y, 8) || torSite(p.x, p.y, 4)) return true;
	if (realmAt(p) == Realm::Valley) for (const LandSite& s : landSites()) if ((s.kind[0] == 'a' || s.kind[0] == 'd') && std::fabs(p.z - s.z) < 14 && len(p.xy() - s.p) < s.r + 4) return true; // der ganze eingeebnete Platz von Kampfplatz (arena) und Dorf (dorf)
	if (realmAt(p) == Realm::Valley && villagesPlaced()) for (size_t v = 0; v < villages().size(); ++v) if (hamletRand(v, p) < kHamletR + 4) return true; // hohe und tiefe Doerfer auch auf jedem Stockwerk
	return false;
}
} // namespace aether
