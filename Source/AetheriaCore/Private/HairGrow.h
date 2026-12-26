// Innenleben des Haars, nur fuer Hair*.cpp: Kopf als Karte, Wachstum einzelner Straehnen, Baender, Rohre, Zoepfe, Ketten.
// Laengen in den Frisuren gelten fuer einen Kopf von 21.5 cm (Scheitel bis Kinn), Head::k rechnet sie um.
#pragma once
#include "Aether/Hair.h"
#include <functional>

namespace aether::hair {

inline V3 polar(float a, float e) { const float q = std::cos(e); return {std::cos(a) * q, std::sin(a) * q, std::sin(e)}; }
inline V3 across(V3 v, V3 n) { return v - n * dot(v, n); }

struct Head { // Abstand der Haut je Richtung: Schaedel aus seiner Mitte, Hals und Rumpf aus der Koerperachse
	static constexpr int NA = 192, NE = 96, TA = 144, TZ = 168;
	const BodyFit& f; V3 c; float k = 1; float earA = 1.7f /* Richtung der Ohren */;
	std::vector<float> skull /* ohne Ohren */, over /* mit flach gedrueckten Ohren */, skin /* wie sie ist */, mask /* Kopfhaut 0..1 je Richtung */, line /* Haaransatz: Hoehenwinkel je Richtung */, trunk; std::vector<int32_t> face; // Dreieck der aeussersten Haut
	float z0 = 0, dz = .006f; V3 ax[4]; // Koerperachse von unten nach oben
	explicit Head(const BodyFit& fit);
	float at(const std::vector<float>& m, V3 d) const;
	V3 point(V3 d, float up = 0) const { return c + d * at(skull, d) + (up != 0 ? normal(d) * up : V3{}); }
	V3 normal(V3 d, bool ears = false) const;
	float edge(V3 d) const;                       // Meter hinter dem Haaransatz, unter 0 im Gesicht
	float clear(V3 p, V3& n, bool ears) const;    // Abstand zur Haut, n zeigt von ihr weg
	V3 axis(float z) const;
	float body(V3 p, V3& n) const;                // Abstand zu Hals und Rumpf
	SkinSpot spot(V3 d) const;                    // aeusserste Haut in dieser Richtung samt Dreieck
	V3 dir(V3 p) const { return norm(p - c); }
	V3 behind(float z, float y, float gap) const; // Punkt hinter Kopf oder Ruecken mit diesem Abstand zur Haut
private:
	void carve(); void hull(); void hairline();
};

struct Root { V3 p, n; SkinSpot s; }; // Wurzel auf der Haut, fuer Bart und Brauen
struct Path { std::vector<V3> p, n; float length() const { float l = 0; for (size_t i = 1; i < p.size(); ++i) l += dist(p[i], p[i - 1]); return l; } V3 end() const { return p.back(); } void at(float u, V3& q, V3& m) const; Path cut(float a, float b) const; void smooth(int times); };
struct Way { float len = .1f, stop = 0 /* > 0: endet so nah am Ziel */; V3 goal; float lift = .008f, rise = .4f, grip = 60 /* folgt der Kaemmrichtung, je m */, fall = 0 /* Schwere, je m */, hug = .3f /* bleibt auf der Hoehe lift */, ends = 1 /* lift an der Spitze */, wave = 0, wlen = .07f, curl = 0, clen = .026f, curl0 = 1 /* Locke am Ansatz gegen die Spitze */, phase = 0, step = .006f, ramp = .030f /* so weit vom Ansatz ist die Hoehe lift erreicht */, cloth = .016f /* Luft fuer Kleidung am Rumpf */; bool ears = true; };
using Flow = std::function<V3(V3 p, V3 n, float s)>;
Path grow(const Head& h, V3 d, const Way& w, const Flow& f, const V3* from = nullptr, const V3* out = nullptr); // from, out: eigene Wurzel mit Hautnormale (Bart, Braue)
Path arc(const std::vector<V3>& pts, const Head* h, int per = 8); // weiche Kurve durch Punkte, Normalen vom Kopf weg
Path sprout(const Head& h, const Root& r, V3 dir, float len, float lift, float fall, int steps, float top = 0); // kurzes Haar im Gesicht: genauer Abstand zur Haut, top > 0: nie hoeher

struct Band { // Form einer Straehne
	float w = .016f, bulge = .2f, root = .42f, tip = .1f, full = .2f, thin = .5f, roll = 0, twist = 0, blend = .62f /* Licht wie die Kopfform */, shade = 1; int seg = 8, cross = 2; uint8_t look = 0; Mat mat = Mat::Hair; int group = 0; float keep = 0 /* ueber 1: in jeder Fernstufe */;
	float depth = 1 /* Rohr: Dicke gegen Breite */, lump = 0 /* Rohr: Knoten */; bool closed = false /* Rohr mit Kappen */;
};
struct Rope { int bone = 6; std::vector<V3> p; float stiff = .4f, air = 1, mass = 1, r = .008f; int group = 1, next = -1, first = -1 /* erster Knochen, von finish gesetzt */; };

struct Coat { // sammelt Straehnen und Ketten einer Figur und macht daraus das Netz
	const Head& h; HairMesh& m; Rng rng; float k;
	struct Item { Path way; Band b; int id = 0, kind = 0 /* 0 Band, 1 Rohr */; float rank = 0; SkinVertex hold; };
	std::vector<Item> item; std::vector<Rope> rope; int count = 0; bool sway = true /* langes Haar geht unter dem Nacken auf Hals und Ruecken ueber */, cap = false /* Kappe dicht ueber der Kopfhaut: zwischen den Straehnen sieht man Haar, nie Haut */; std::function<float(V3)> capKeep /* 0..1 je Stelle der Kopfhaut, leer: ueberall */; V3 capFlow{-.35f, 0, -1};
	SkinVertex hold; // Knochen am Ansatz, voreingestellt der Kopf
	Coat(const Head& head, HairMesh& mesh, uint32_t seed) : h(head), m(mesh), rng(seed), k(head.k) { hold.b[0] = uint8_t(BodyBone::Head); }
	float r(float a, float b) { return rng.range(a, b); }
	float pm(float a) { return rng.range(-a, a); }
	void band(Path w, Band b); void tube(Path w, Band b);
	void lock(const Path& w, Band b, float split = .5f); // Straehne samt schmaler Nachbarn, die zur Spitze auseinanderlaufen
	void fluff(const Path& w, int group, float out);    // einzelnes feines Haar
	void braid(const Path& w, float wide, float pitch, int group, float from = 0, float to = 1, float taper = .72f); // dreistraengig
	void wheat(const Path& w, float wide, float pitch, int group, float taper = .8f); // schmaler Zopf aus Schuppen
	void tie(V3 p, V3 along, float r, float high, int group, bool metal = false);     // Band oder Spange
	void tuft(V3 p, V3 along, V3 out, float len, float wide, int n, int group);
	int chain(const Path& w, float from, float to, int count, int group, float stiff, float air = 1, float mass = 1, int bone = -1 /* unter 0: Knochen von hold */);
	std::vector<V3> scalp(float gap, float margin, uint32_t seed); // Wurzeln, gleichmaessig verstreut
	std::vector<V3> brim(float gap, float a0, float a1, float in, uint32_t seed); // Wurzeln entlang des Haaransatzes
	std::vector<Root> skinRoots(const std::vector<float>& mask, float gap, uint32_t seed, const std::function<float(V3)>& keep = {}) const; // verstreut ueber die Haut, wo die Maske traegt
	void finish();
private:
	void weights(V3 p, const Item& it, SkinVertex& v, int only) const; // only: die Kette dieser Straehne, unter 0 keine
	void emit(const Item& it, SkinLod& L, int level) const; void shell(SkinLod& L) const;
	void blocks();
};

// Bausteine der Dateien
void style(Coat& c, int id, bool helm);
void beard(Coat& c, int id);
void brows(Coat& c, int id);
} // namespace aether::hair
