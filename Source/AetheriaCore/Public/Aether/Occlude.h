// Verdeckung: kleine Tiefenkarte aus groben Koerpern (Gelaende des Tals und des Landes darum, Felswand, Berge, grosse Waende und Daecher). Was sicher dahinter liegt, muss niemand zeichnen.
// Alles ist zur sicheren Seite gerundet: das Gelaende liegt ueberall unter dem wirklichen, Waende gelten nur von vorn, Oeffnungen sind immer offen. Im Zweifel: sichtbar.
#pragma once
#include "Aether/Cluster.h"

namespace aether {
struct World; struct Geo; struct Terrain;

struct AETHERIACORE_API Occlude {
	static constexpr int W = 256, H = 144, TW = W / 8, TH = H / 8; static constexpr float Near = .25f;
	bool sync(const World& w, const Geo* built = nullptr);    // nach jedem Umbau der Welt, sonst kostenlos: grobes Gelaende und die grossen Flaechen
	void work(const Terrain& t, int most);                     // Felswand mit Hoehlen: so viele Bloecke zu 5 m pruefen (je rund 0.1 ms), bis solid() fertig ist. Vorher fehlt nur Verdeckung
	std::vector<uint8_t> off;                                  // je Netz der Welt: 1, solange es nicht gezeichnet wird (Show::geoVisible). Es verdeckt dann auch nichts
	void build(const ClusterView& v);                          // in jedem Bild, unter 1 ms
	bool seen(V3 lo, V3 hi) const;                             // Kasten in der Welt; false: ausserhalb des Blicks oder sicher verdeckt
	bool seen(V3 mid, float r) const { return seen(mid - V3{r, r, r}, mid + V3{r, r, r}); }
	int seen(const float* boxes /* je lo, hi: sechs Zahlen */, int n, uint8_t* out) const; // viele auf einmal (Kacheln, Haeuser, Baumgruppen), gibt die Zahl der sichtbaren zurueck
	void land(V3 auge, int most);                              // Land um das Tal: so viele Felder zu 20 m nachrechnen (je rund 64 Ecken), das naechste zuerst. Vorher fehlt nur Verdeckung
	bool landDa() const { return landN >= LN * LN; }
	bool solid() const { return next >= Blocks; } int walls() const { return int(tri.size()); } int drawn = 0; // Flaechen des letzten Bildes
	float depth(int x, int y) const { const float w = inv[size_t(y * W + x)]; return w > 0 ? 1 / w : 1e9f; } // Abstand entlang der Blickachse, y von unten; fuer Bilder und Tests
private:
	struct Face { V3 a, b, c, n; float area; uint32_t geo = ~0u; }; struct Bin { V3 lo, hi; uint32_t first = 0, n = 0; float most = 0; }; struct P { float x, y, z; };
	static constexpr int Levels = 3, BX = 12, BY = 14, BZ = 12, Blocks = BX * BY * BZ; std::vector<float> low[Levels]; // Gelaende: Ecken alle 8, 16, 32 m, je die kleinste Hoehe ringsum; NAN: Loch
	static constexpr int LN = 128; std::vector<float> feld, lowL[2]; std::vector<uint32_t> folge; int landN = 0; V3 landAuge; // Felder zu 20 m: kleinste Hoehe darin, -4000 noch nicht gerechnet oder offen; lowL: Ecken zu 20 und 40 m
	std::vector<Face> face, rock; std::vector<Bin> bin; std::vector<Face> tri; std::vector<uint8_t> block; int next = Blocks; size_t geoN = ~size_t(0), builtN = ~size_t(0), tris = ~size_t(0);
	std::vector<float> inv; float tile[size_t(TW * TH)] = {}; V3 eye, fw, rt, up; std::vector<P> pts; std::vector<std::pair<float, uint32_t>> pick;
	void weites(); void ground(const Terrain& t); void bins(); void rocks(); P at(V3 p) const { const V3 d = p - eye; return {dot(d, rt), dot(d, up), dot(d, fw)}; } void draw(P a, P b, P c); void fill(P a, P b, P c);
};
} // namespace aether
