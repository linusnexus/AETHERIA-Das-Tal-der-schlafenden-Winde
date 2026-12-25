// Raeume und Fenster, aus der Kollision abgelesen: Innenlicht bleibt im Haus, Fenster leuchten nach draussen, jeder Raum hat sein eigenes Streulicht.
#pragma once
#include "Aether/Collision.h"

namespace aether {
struct World;
constexpr float kOpen = 1e4f; // in dieser Richtung steht keine Wand

// Freier Raum um einen Punkt als senkrechtes Prisma: Wand k steht im Abstand side[k] in Richtung yaw + k * 45 Grad, dazu Boden und Decke
struct Prism {
	V3 p; float yaw = 0; float side[8] = {kOpen, kOpen, kOpen, kOpen, kOpen, kOpen, kOpen, kOpen}; float lo = -kOpen, hi = kOpen;
	float beyond(V3 q) const { const V3 d = q - p; const float c = std::cos(yaw), s = std::sin(yaw), x = c * d.x + s * d.y, y = c * d.y - s * d.x, k = .70710678f; return std::max({x - side[0], (x + y) * k - side[1], y - side[2], (y - x) * k - side[3], -x - side[4], -(x + y) * k - side[5], -y - side[6], (x - y) * k - side[7], d.z - hi, lo - d.z}); } // wie weit hinter der naechsten Wand, <= 0: im Raum
	int walls() const { int n = 0; for (float s : side) n += s < kOpen * .5f; return n; }
	bool closed() const { int n = 0; for (int k = 0; k < 8; k += 2) n += side[k] < kOpen * .5f; return n >= 4 && hi < kOpen * .5f && lo > -kOpen * .5f; }
	V3 mid() const { const float c = std::cos(yaw), s = std::sin(yaw), x = (side[0] - side[4]) * .5f, y = (side[2] - side[6]) * .5f; return p + V3{c * x - s * y, s * x + c * y, (lo + hi) * .5f}; }
	V3 half() const { return {(side[0] + side[4]) * .5f, (side[2] + side[6]) * .5f, (hi - lo) * .5f}; }
	Prism from(V3 q) const; // dieselben Waende, von einem anderen Punkt aus gemessen
};
struct Pane { V3 mid, out; float hw = .4f, hh = .5f; int room = -1; }; // Scheibe: Mitte, Richtung nach draussen, halbe Breite und Hoehe

AETHERIACORE_API Prism prismAt(const Collision& c, V3 p, float reach = 14); // Waende um einen Punkt, Tueren und Fenster zaehlen zur Wand, Moebel nicht

struct AETHERIACORE_API Rooms {
	std::vector<Prism> room; std::vector<Pane> pane; std::vector<int> lampRoom; std::vector<Prism> lamp; // je Lampe der Welt: Raum (-1: keiner) und ihre Waende
	void build(const World& w);
	int at(V3 p, float slack = .05f) const; // Raum an einem Ort, -1: im Freien
private:
	int claim(const Collision& c, V3 p); std::vector<std::vector<uint32_t>> grid; void bin();
};
} // namespace aether
