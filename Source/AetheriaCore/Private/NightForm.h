// Ausgeformte Teile der Gesuchten und Anfuehrer: Schaedel, Kiefer, Masken, Leiber, Glieder, Haende, Kutte. Jedes Teil ist einmal aus einem Abstandsfeld gebildet und bleibt dann liegen, NightfolkGeo setzt es je Bild an seinen Ort.
#pragma once
#include "Aether/Nightfolk.h"
#include <vector>

namespace aether {
enum class Teil : uint8_t { Keil, Maul, Ramme /* Oberkopf der drei Rachen */, KeilKiefer, MaulKiefer, RammeKiefer, Schaedel, SchaedelKiefer, Irma, IrmaKiefer, Kutte, Rumpf, Ober, Unter /* Glied entlang +X, Laenge 1, Halbmesser um .17 */, Hand, Faust /* Laenge 1 vom Gelenk */, Fuss,
	Kriechleib /* Ruecken der Laenge nach aufgerissen */, Springleib /* Sack, von innen druecken Gesichter */, Ring /* Wurmglied */, Stelzleib /* offener Brustkorb */, Wurzelrock, Zeckleib /* geschnuerter Buckel */, Stiel /* mit dem grossen Mund */, Hut, Schlund, Rose, Zangenkopf, Beisser, Maske, Uhr, IrmaGrob, IrmaKieferGrob, OberGrob, UnterGrob, HandGrob /* dasselbe mit weniger Dreiecken, wo viele Glieder oder Gesichter zusammenkommen */, Count };
struct TeilNetz { Mesh haut, glut; }; // Farbe der Ecken: r Anteil der zweiten Farbe, g Helligkeit samt Schatten in Falten, b Glut. glut sind die Gruende der Risse
const TeilNetz& nightTeil(Teil t);
bool vieleGlieder(const NightLook& L); // bekommt die groeberen Arme
bool nightVorbau(const NightLook& L); // baut an den fehlenden Teilen dieser Gestalt ein Haeppchen weiter, true: es fehlt noch etwas. So haengt beim Auftritt kein Bild
// Schattenriss eines Wesens fuer seinen Zettel, aus der wirklichen Gestalt: kRissN Zeilen, 0 Papier, 1 Tinte, 2 was an ihm leuchtet (bleibt hell). flaechen: Vierecke dazu, je vier Punkte, x quer und y nach unten, die laengere Seite misst 1
constexpr int kRissN = 72;
struct Schattenriss { std::vector<uint8_t> bild; std::vector<V2> flaechen; float breit = 1, hoch = 1; };
const Schattenriss* schattenriss(MobKind k, uint8_t mark, bool sofort); // nullptr: die Gestalt entsteht noch, beim naechsten Bild wieder fragen
} // namespace aether
