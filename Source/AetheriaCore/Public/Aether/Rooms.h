// Raeume und Fenster, aus der Kollision abgelesen: Innenlicht bleibt im Haus, Fenster leuchten nach draussen, jeder Raum hat sein eigenes Streulicht.
#pragma once
#include "Aether/Nearby.h"

namespace aether {
struct World;
constexpr float kOpen = 1e4f; // in dieser Richtung steht keine Wand

// Freier Raum um einen Punkt als senkrechtes Prisma: Wand k steht im Abstand side[k] in Richtung yaw + k * 45 Grad, dazu Boden, Decke oder zwei Dachschraegen
struct Prism {
	V3 p; float yaw = 0; float side[8] = {kOpen, kOpen, kOpen, kOpen, kOpen, kOpen, kOpen, kOpen}; float lo = -kOpen, hi = kOpen;
	float slope = 0 /* Sinus der Dachneigung, 0: keine. > 0: faellt nach +-Y des Prismas, < 0: nach +-X */, up0 = 0, up1 = 0 /* Abstand der Schraegen */;
	float beyond(V3 q) const { // wie weit hinter der naechsten Wand, <= 0: im Raum. Gleich in lampen.glsl
		const V3 d = q - p; const float c = std::cos(yaw), s = std::sin(yaw), x = c * d.x + s * d.y, y = c * d.y - s * d.x, k = .70710678f; float b = std::max({x - side[0], (x + y) * k - side[1], y - side[2], (y - x) * k - side[3], -x - side[4], -(x + y) * k - side[5], -y - side[6], (x - y) * k - side[7], d.z - hi, lo - d.z});
		if (slope != 0) { const float t = std::fabs(slope), z = d.z * std::sqrt(1 - t * t), w = (slope > 0 ? y : x) * t; b = std::max({b, z + w - up0, z - w - up1}); } return b; }
	int walls() const { int n = 0; for (float s : side) n += s < kOpen * .5f; return n; } bool any() const { return walls() > 0 || hi < kOpen * .5f || lo > -kOpen * .5f || slope != 0; }
	bool closed() const { int n = 0; for (int k = 0; k < 8; k += 2) n += side[k] < kOpen * .5f; return n >= 4 && (hi < kOpen * .5f || slope != 0) && lo > -kOpen * .5f; }
	V3 mid() const { const float c = std::cos(yaw), s = std::sin(yaw), x = (side[0] - side[4]) * .5f, y = (side[2] - side[6]) * .5f; return p + V3{c * x - s * y, s * x + c * y, (lo + std::min(hi, lo + 6)) * .5f}; }
	V3 half() const { return {(side[0] + side[4]) * .5f, (side[2] + side[6]) * .5f, (std::min(hi, lo + 6) - lo) * .5f}; }
	Prism from(V3 q) const; // dieselben Waende, von einem anderen Punkt aus gemessen
};
struct Pane { V3 mid, out; float hw = .4f, hh = .5f; int room = -1; }; // Scheibe: Mitte, Richtung nach draussen, halbe Breite und Hoehe

AETHERIACORE_API Prism prismAt(const Nearby& c, V3 p, float reach = 14, bool rock = true /* auch Fels und Boden sind Wand */, float* fit = nullptr /* Anteil der Treffer auf den gefundenen Waenden */); // Waende um einen Punkt, Tueren und Fenster zaehlen zur Wand, Moebel nicht. Rund 400 Strahlen

struct AETHERIACORE_API Rooms {
	struct Site { V3 p; float radius = 6; Prism wall; int room = -1; uint8_t state = 0; /* 0 unbekannt, 1 gerechnet, 2 die Umgebung hat sich geaendert */ float shown = 1; /* neue Lampen blenden ein */ };
	std::vector<Site> site;                                      // je Lampe der Welt, Reihenfolge von world.lights
	std::vector<Prism> room; std::vector<std::vector<int>> glass; // Raeume und ihre Scheiben
	std::vector<Pane> pane; const TriBins* bins = nullptr;       // Faecher ueber alle Dreiecke; wer sie schon hat, gibt sie hier vor, sonst baut sync eigene
	bool sync(const World& w, const Geo* built = nullptr);       // nach jedem Umbau der Welt; kostet nichts, wenn sich nichts geaendert hat
	int work(const World& w, V3 eye, float reach, int most);     // rechnet hoechstens so viele der naechsten offenen Lampen (je rund 0.5 ms), gibt ihre Zahl zurueck
	int at(V3 p, float slack = .05f) const;                      // Raum an einem Ort, -1: im Freien
	void save(std::vector<uint8_t>& out) const; bool load(const uint8_t* p, size_t n); // fuer gebackene Weltdateien
	const TriBins& near8() const { return own; } void clear() { *this = Rooms{}; }
private:
	size_t tris = ~size_t(0), built0 = ~size_t(0), geoN = ~size_t(0); uint64_t mark = 0; std::vector<Site> old; std::vector<std::vector<uint32_t>> grid; TriBins own; Nearby near;
	void bin(); void panes(const World& w, const Geo* built); void attach(int r); int claim(const Terrain& t, V3 p); void around(const Terrain& t, V3 p, float reach);
};
} // namespace aether
