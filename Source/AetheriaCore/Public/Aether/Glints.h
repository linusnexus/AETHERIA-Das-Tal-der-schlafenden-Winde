// Leuchtendes ohne eigene Lampe: Pilze, Kristalle, Runen, Blueten. Aus den gezeichneten Netzen zu kleinen Lichtern zusammengefasst, damit es den Boden daneben faerbt.
#pragma once
#include "Aether/Math.h"
#include <map>
#include <string>
#include <vector>

namespace aether {
struct World; struct Geo;
struct Glint { V3 p; float r = 2; V3 c; float day = 1 /* Anteil am Tag */; V3 n{0, 0, 1}; float flat = 0 /* 1: eine ebene Flaeche, leuchtet nur nach vorn (n) und nicht auf den eigenen Grund */; int geo = -1; /* Netz der Welt, -1: Pflanze oder Bau der Spieler */ };
struct AETHERIACORE_API Glints {
	std::vector<Glint> all; std::vector<float> on; // je Netz der Welt, 0..1: Unsichtbares leuchtet nicht. Wird aussen nachgefuehrt
	bool sync(const World& w, const Geo* built = nullptr); // nach einem Umbau der Welt, sonst kostenlos; unveraenderte Netze werden nicht noch einmal gelesen
	template <class F> void near(V3 eye, float reach, F&& f) const { const int R = int(reach / Cell) + 1, cx = int(std::floor(eye.x / Cell)), cy = int(std::floor(eye.y / Cell)); for (int y = cy - R; y <= cy + R; ++y) for (int x = cx - R; x <= cx + R; ++x) { const size_t h = key(x, y); if (h + 1 < first.size()) for (uint32_t i = first[h]; i < first[h + 1]; ++i) if (at[i] == std::pair<int, int>{x, y} && len2(all[i].p - eye) < reach * reach) f(all[i]); } }
private:
	static constexpr float Cell = 16; static size_t key(int x, int y) { return (uint32_t(x) * 73856093u ^ uint32_t(y) * 19349663u) & 1023u; }
	struct Part { uint64_t sum = 0; std::vector<Glint> g; }; std::map<std::string, Part> part; std::vector<uint32_t> first; std::vector<std::pair<int, int>> at; uint64_t was = 0;
};
} // namespace aether
