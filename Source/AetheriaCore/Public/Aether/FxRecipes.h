// Rezepte: zwoelf fertige Effekte aus dem Werkzeugkasten, zum Rufen und zum Abschreiben. Anleitung mit Bildern: Docs/Web-Aufbau.md.
// Einmalige ruft man im Augenblick des Treffers, sie staffeln sich selbst. Laufende (breath, stormWall, portal, wave) ruft man jedes Bild und gibt ihnen einen FxFlow mit.
#pragma once
#include "Aether/FxKit.h"

namespace aether {
namespace pal { // Farbsaetze: Hauptfarbe, heller Kern, Gegenfarbe, Tusche. Kein Zinnober, das gehoert Drachen und Schnueren
AETHERIACORE_API Pal glut(); AETHERIACORE_API Pal frost(); AETHERIACORE_API Pal blitz(); AETHERIACORE_API Pal licht(); AETHERIACORE_API Pal tiefe(); AETHERIACORE_API Pal flut(); AETHERIACORE_API Pal dorn(); AETHERIACORE_API Pal wind();
}
struct FxFlow { float acc[8] = {}, age = 0; }; // Zaehler eines laufenden Effekts, einer je Quelle
namespace recipe {
AETHERIACORE_API void impact(FxKit& f, V3 p, V3 dir, const Pal& c = pal::glut(), float size = 1);                        // Wucht: schwerer Schlag in den Boden. size 1: Trefferkreis 2,5 m
AETHERIACORE_API void crescent(FxKit& f, V3 p, V3 dir, const Pal& c = pal::licht(), float size = 1, float tilt = .48f); // Sichel: Schnitt vor der Brust p, die Welle fliegt nach dir weiter
AETHERIACORE_API void lightning(FxKit& f, V3 p, const Pal& c = pal::blitz(), float size = 1);                            // Blitz: schlaegt dreimal nach, kriecht ueber den Boden
AETHERIACORE_API void breath(FxKit& f, V3 mouth, V3 dir, float len, float on /* 0..1 */, float dt, FxFlow& q, const Pal& c = pal::glut()); // Atem: jedes Bild
AETHERIACORE_API void frostField(FxKit& f, V3 p, const Pal& c = pal::frost(), float size = 1);                           // Frostfeld: Eisblumen, dann Zacken von innen nach aussen
AETHERIACORE_API void thorns(FxKit& f, V3 p, V3 dir, float len = 8, const Pal& c = pal::dorn(), float size = 1);         // Dornen: laufen als Reihe durch den Boden
AETHERIACORE_API void stormWall(FxKit& f, V3 p, float r, float h, float on, float dt, FxFlow& q, const Pal& c = pal::wind()); // Sturmwand: jedes Bild
AETHERIACORE_API void wave(FxKit& f, V3 p, V3 dir, float width, float height, float on, float dt, FxFlow& q, const Pal& c = pal::flut()); // Flut: Welle, deren Fuss bei p steht. p jedes Bild weiterschieben
AETHERIACORE_API void pillar(FxKit& f, V3 p, const Pal& c = pal::licht(), float size = 1);                               // Lichtsaeule: Zeichen, Einschlag von oben, steigende Faeden
AETHERIACORE_API void portal(FxKit& f, V3 p, V3 n, float r, float open /* 0..1 */, float dt, FxFlow& q, const Pal& c = pal::tiefe()); // Portal: jedes Bild, n zeigt zum Betrachter
AETHERIACORE_API void breakGuard(FxKit& f, V3 p, V3 dir, const Pal& c = pal::licht(), float size = 1);                   // Haltungsbruch: Schirm zerspringt, Faeden reissen
AETHERIACORE_API void death(FxKit& f, V3 foot, float height, const Pal& c = pal::tiefe());                               // Tod: die Gestalt trennt sich auf, das Licht steigt
}
} // namespace aether
