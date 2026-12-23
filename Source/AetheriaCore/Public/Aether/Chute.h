// Talrutsche: Rinne aus glasierten Halbschalen vom Hochplateau zur Toepferei. Oben haengt sie wie eine alte Suone in der Wand, dann laeuft sie auf Holzboecken ueber die Wiese, zweimal um die Wetterlaerche und in den Weiher.
#pragma once
#include "Aether/World.h"

namespace aether {
struct Facts;
constexpr float kChuteR = .66f, kChuteRim = 1.36f;      // Halbmesser der Halbschale innen, Winkel bis zur Lippe
struct AETHERIACORE_API ChutePath {
	float L = 0, ds = .5f; std::vector<V3> p, r; std::vector<float> k; // Sohle, Richtung nach rechts und Kruemmung (rechts +), gleichmaessig in ds Metern
	struct Hit { float s = 0, side = 0, up = 0, d = 1e9f; };             // Lage zur Sohle
	V3 at(float s) const; V3 dir(float s) const; V3 right(float s) const; V3 up(float s) const { const V3 d = dir(s), q = right(s); return norm(V3{0, 0, 1} - d * d.z - q * q.z); } float bend(float s) const;
	V3 seat(float s, float a) const { return at(s) + right(s) * (kChuteR * std::sin(a)) + up(s) * (kChuteR * (1 - std::cos(a))); } // Punkt auf der Glasur unter dem Winkel a
	Hit near(V3 q) const;
};
AETHERIACORE_API const ChutePath& chutePath();
AETHERIACORE_API float chuteDist(float x, float y);     // waagrechter Abstand zur Achse samt Quellfassung, fuer Bewuchs und Bauplaetze
AETHERIACORE_API bool chuteFoot(float x, float y, float m); // Bauplatz: nur dort, wo die Rinne tief liegt oder ein Bock steht
constexpr V3 kSpring{112.2f, -33.2f, 71.5f};            // Quellfassung oben (Mitte, Wasserspiegel)
constexpr V3 kPond{28.6f, -19.4f, 22.35f};              // Weiher bei der Toepferei (Mitte, Wasserspiegel)
constexpr float kPondA = 5.4f, kPondB = 3.7f;           // Halbachsen
constexpr V2 kOldLarch{64.f, -37.f};                    // Wetterlaerche
AETHERIACORE_API float pondRim(float x, float y);       // 1 am Ufer, kleiner im Weiher
AETHERIACORE_API bool chuteLawn(float x, float y, float m); // Wasser, Trittplatten, Quellfassung: hier waechst kein Gras
AETHERIACORE_API V3 chuteTrench(float x, float y);      // Graben am Auslauf: x Sohle, y Abstand
struct Kit; Col glazeAt(float s, float h); void gutter(Kit& k, V3 a, V3 b, float r, bool ridge = false, const Col* c = nullptr); // glasierte Halbschale, offen nach oben oder als Firstziegel nach unten
void buildChute(World& w); void chuteWorks(World& w, const Facts& f, Kit& k); // Weiher und Laerche stehen immer da, die Rinne erst mit der Ausbaustufe
} // namespace aether
