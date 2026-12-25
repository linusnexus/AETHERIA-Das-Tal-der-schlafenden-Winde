// Lampenraster: ordnet Lampen und Raeume in 16 x 9 x 24 Zellen des Blickfelds (Tiefe logarithmisch). Der Zeichner liest je Bildpunkt nur, was in seiner Zelle steht.
// Aufbau der Listen und der Formeln im Bild: Web/bild/glsl/lampen.glsl
#pragma once
#include "Aether/Math.h"
#include <vector>

namespace aether {
struct ClusterView { // +X vorn, +Y rechts, +Z oben
	V3 eye; Quat turn; float fov = 60 /* waagrecht, Grad */, aspect = 16.f / 9.f;
	V3 fw() const { return rot(turn, {1, 0, 0}); } V3 rt() const { return rot(turn, {0, 1, 0}); } V3 up() const { return rot(turn, {0, 0, 1}); } float tx() const { return std::tan(rad(fov) * .5f); } float ty() const { return tx() / aspect; }
};

enum class LampKind : uint8_t { Ball, Cone /* d Achse, a Kosinus am Rand, b Kosinus des vollen Lichts, rest Anteil ausserhalb */, Pane /* Scheibe: p Mitte, d nach draussen, a und b halbe Breite und Hoehe, src Quelle im Raum, rest Anteil des weichen Scheins. Mit Waenden: Tageslicht nach innen, d zeigt ins Zimmer, die Quelle ist der Himmel davor */ };
struct LampTex { // eine Zeile der Lampentextur: 8 Texel RGBA32F
	V3 p; float radius = 6; V3 c /* Farbe mal Staerke */; float kind = 0 /* LampKind, + 4: hat Waende */;
	V3 d{0, 0, -1}; float a = 0; V3 src /* mit Waenden: Dachschraege wie Prism (slope, up0, up1) */; float b = 0;
	float side[8] = {1e4f, 1e4f, 1e4f, 1e4f, 1e4f, 1e4f, 1e4f, 1e4f}; float cs = 1, sn = 0, lo = -1e4f, hi = 1e4f; // Waende wie Prism: side[k] in Richtung k * 45 Grad
	float rest = 0, body = .08f /* Halbmesser des Leuchtkoerpers */, halo = 1 /* Lichthof im Dunst */, bars = 7; // Abfall: 7 wie lampFall, mehr ist enger. Scheibe: Felder waagrecht + 8 * senkrecht
};
struct RoomTex { // zwei Zeilen ab Zeile Cluster::Lamps, Waende an derselben Stelle wie bei den Lampen
	V3 p; float soft = 1 /* Anteil, 0 weit weg */; float l0[12] = {}; float side[8] = {}; float cs = 1, sn = 0, lo = -1e4f, hi = 1e4f; float l1[4] = {}; float l2[8] = {}; float slope[4] = {}; float pad[20] = {};
	float* light(int k) { return k < 3 ? l0 + 4 * k : k == 3 ? l1 : l2 + 4 * (k - 4); } // Streulicht +X -X +Y -Y +Z -Z, vierter Wert: mittlere Verdeckung
};
static_assert(sizeof(LampTex) == 128 && sizeof(RoomTex) == 256);

AETHERIACORE_API uint32_t rgb9e5(V3 c); AETHERIACORE_API V3 fromRgb9e5(uint32_t v); // gemeinsamer Exponent, wie die Grafikkarte
inline float lampFall(float r, float tight = 7) { if (r >= 1) return 0; const float w = 1 - r * r; return w * w / (1 + tight * r * r); } // Abfall ueber den Anteil am Halbmesser, gleich in lampen.glsl

struct AETHERIACORE_API Cluster {
	static constexpr int X = 16, Y = 9, Z = 24, N = X * Y * Z, Max = 16 /* Lampen je Zelle */, RoomMax = 4, Lamps = 512, Rooms = 64; static constexpr float Near = 1.5f, Far = 800; // Fach 0 reicht bis Near, dahinter waechst die Tiefe je Fach um denselben Faktor
	struct Ball { V3 p; float r = 1; V3 c; const float *wall = nullptr /* side[8], cs, sn, lo, hi einer Lampe oder eines Raums */, *roof = nullptr; V3 from{}; /* Ursprung der Waende */ }; // Huelle; c Helligkeit fuer die Auswahl. Zellen hinter den Waenden bleiben leer
	std::vector<uint32_t> cell;  // je Zelle zwei Zahlen: Anfang | Lampen << 16 | Raeume << 24, dann Restlicht als RGB9E5. Zelle x + 16 (y + 9 z), y von unten
	std::vector<uint16_t> list;  // Lampe | Gewicht << 9 (0..127), danach die Raeume der Zelle
	int most = 0, cut = 0;       // groesste Zahl je Zelle vor dem Kuerzen, gekuerzte Zellen
	void build(const ClusterView& v, const std::vector<Ball>& lamps /* Wichtigstes zuerst */, const std::vector<Ball>& rooms);
	static float edge(int k) { return k <= 0 ? 0 : k > Z ? 1e9f : Near * std::pow(Far / Near, float(k - 1) / float(Z - 1)); } // vordere Grenze eines Fachs
	static int slice(float depth) { return depth < Near ? 0 : std::min(Z - 1, 1 + int(std::log(depth / Near) * (float(Z - 1) / std::log(Far / Near)))); }
	static int at(const ClusterView& v, V3 p); // Zelle eines Orts, -1: nicht im Blick
	static float beyond(const Ball& b, V3 p) { const V3 d = p - b.from; const float *s = b.wall, x = s[8] * d.x + s[9] * d.y, y = s[8] * d.y - s[9] * d.x, k = .70710678f; float w = std::max({x - s[0], (x + y) * k - s[1], y - s[2], (y - x) * k - s[3], -x - s[4], -(x + y) * k - s[5], -y - s[6], (x - y) * k - s[7], d.z - s[11], s[10] - d.z}); if (b.roof[0] != 0) { const float t = std::fabs(b.roof[0]), z = d.z * std::sqrt(1 - t * t), q = (b.roof[0] > 0 ? y : x) * t; w = std::max({w, z + q - b.roof[1], z - q - b.roof[2]}); } return w; } // wie Prism::beyond
private:
	static constexpr int Cap = 64; std::vector<uint16_t> slot, count; std::vector<uint8_t> rslot, rcount;
	template <class F> static void cover(const ClusterView& v, V3 fw, V3 rt, V3 up, const Ball& b, F&& f);
};
} // namespace aether
