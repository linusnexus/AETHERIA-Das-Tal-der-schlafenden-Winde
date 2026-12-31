// Leben in den Doerfern hinter den Wolken und in der Tiefe: Boden, Gassen und kleine Bauhilfen, die LebenFern.cpp (Seraphina) und LebenTief.cpp (Nocthollow) teilen.
#pragma once
#include "Leben.h"
#include "Aether/Folk.h"
#include "Aether/Kopfgeld.h"
#include "Aether/Layout.h"

namespace aether { void blumen(Kit& k, V3 p, float hx, float hy, float h, int n, uint32_t seed, V3 vorn); void crystals(Kit& k, V3 p, V3 up, float size, int n, Col c); }
namespace aether::leben {
void ranke(Kit& k, float hy, float h, Col bluete, uint32_t art); void bank(Kit& k, float hy, Col holz, Col kissen); // LebenWand.cpp
void stelle(Kit& k, const Teil& t, const Stil& S, V3 p, float grad);
namespace weit {
using namespace carve;
constexpr V3 kUp{0, 0, 1};
inline Col licht(uint32_t c, float a) { Col f = hex(c); f.a = a; return f; }                // a: Leuchtkraft bei Crystal
inline Col steif(uint32_t c) { return licht(c, 0); }                                        // Tuch, das nicht im Wind geht
struct Grund { // Dorfplatz: c Mitte, Winkel in Grad wie in villages()
	const World& w; Realm r; V2 c; int brett; float mz = 0;
	Grund(const World& W, size_t v) : w(W), r(villages()[v].realm), c(villages()[v].c), brett(int(v) + 1) { mz = z(c); }
	float z(V2 p) const; // in der Tiefe die Hoehe des gezeichneten Felsnetzes: es liegt bis zu einem Dezimeter neben der Formel, Platten verschwaenden sonst darunter
	static V2 pol(float grad, float R) { const V3 d = yawDir(rad(grad)); return V2{d.x, d.y} * R; }
	V3 auf(V2 q) const { const V2 p = c + q; return {p.x, p.y, z(p)}; }
	V3 auf(float grad, float R) const { return auf(pol(grad, R)); }
	V3 nrm(V2 q) const { const float e = .3f; return norm(V3{z(c + q - V2{e, 0}) - z(c + q + V2{e, 0}), z(c + q - V2{0, e}) - z(c + q + V2{0, e}), 2 * e}); }
	bool gasse(V2 q, float m) const; // laeuft hier ein Weg der Leute durch, oder steht man hier vor dem Kopfgeldbrett?
	float frei(float grad, float R, float m) const; // naechster Winkel ohne Gasse
};
void kachel(Kit& k, const Grund& G, Mat m, V2 q, float yaw, float hx, float hy, Col f); // Platte buendig im Hang, jede Ecke 1 bis 3 cm ueber dem Boden
void fuellung(Kit& k, const Grund& G, Mat m, int n, const std::function<Col(int)>& f, Col lo, Col hi); // Kleinpflaster in den Luecken der grossen Platten, auslaufende Platten am Rand, Halme in den Fugen
void rand(Kit& k, const Grund& G, Mat m, float R, int n, float hoch, Col f, Col lo, Col hi); // Randsteine, an den Gassen buendig
void reif(Kit& k, Mat m, V3 c, Quat q, float R, float r, int seg, int rs, Col f);        // geschlossener Reif
void leine(Kit& k, V3 a, V3 b, float s, float abst, const std::vector<Col>& glas, Col seil, Col wimpel, float gross = 1); // Seil mit Glaslichtern, wimpel.a < 0: keine
struct Haus { const char* id; int gebiet; std::vector<Ding> dinge; };
void stubenfuellen(World& w, const std::vector<Haus>& H, const std::string& id, const Xf& X);
} // namespace weit
} // namespace aether::leben
