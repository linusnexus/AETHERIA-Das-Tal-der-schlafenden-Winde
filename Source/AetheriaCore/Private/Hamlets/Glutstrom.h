// Der Glutstrom von Glutzahn: heiss, kalt oder wieder heiss, dazu der Nadelhalter an seinem Ufer.
// Heiss ist er von Anfang an. Schweigt der Hammer im Krater (boss.vharok.siege), erstarrt er, bis das Dorf ihn wieder anheizt (gabe.orks = 1).
// orks.nadel: 1 die Himmelsnadel haengt kalt im Halter ueber dem Strom, 2 sie glueht, 0 der Halter ist leer
#pragma once
#include "OrkTeile.h"

namespace aether {
struct World; struct Facts; struct HamletKlang;
bool stromKalt(const Facts& f); int stromZustand(const Facts& f); // eine Zahl fuer structKey: aendert sie sich, wird neu gebaut
void orkWorks(World& w, const Facts& f, Kit& k);                  // Kruste ueber dem kalten Strom, gedaempfte Lichter, Nadel. Nach hamletLights rufen
bool orkFunke(const Facts& f, V3 cam, float u, float v, V3& p);   // Stelle, an der gerade ein Funke aufsteigt: heisser Strom, Mundloch, Dorffeuer, Esse; false: keiner in der Naehe
float orkKlang(const Facts& f, const char* site, const HamletKlang& q); // Faktor auf einen Dauerklang des Dorfs
namespace ork {
const V2 kSchlot{-22.f, -30.f}, kBuehne{15.2f, -31.2f}; constexpr float kSchlotDeg = -10; constexpr float kStromBreit = 1.7f; const V3 kTeich{21.2f, -52.0f, 0};
const Xf& nadelhalter(); const std::vector<V3>& strom(); std::vector<V3> stromlinie(const std::vector<V3>& pts); // Verlauf in Schritten von 80 cm
V3 schlotwand(float u, float v); void schlotrisse(Kit& k, bool kalt); void halter(Kit& k); void nadelGeo(Kit& k, bool heiss); void kruste(Kit& k); // Rahmen des Schlots; Rahmen des Halters, +x zeigt ueber den Strom
}
} // namespace aether
