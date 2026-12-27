// Bilder der Landkarte ohne Browser: aether_karte ziel.ppm <blatt 0..2> <stufe> <u> <v> <breite> <hoehe> [bekannt] : Ausschnitt um den Blattpunkt u, v (Meter), auf Leinen gelegt
#include "Aether/MapPaint.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
using namespace aether;
int main(int n, char** a) {
	if (n < 8) return 2; const MapLeaf s = MapLeaf(std::atoi(a[2])); const int z = std::atoi(a[3]), W = std::atoi(a[6]), H = std::atoi(a[7]); const float mpp = 10.f / float(1 << z); const int X0 = int(std::atof(a[4]) / double(mpp)) - W / 2, Y0 = int(std::atof(a[5]) / double(mpp)) - H / 2;
	MapKnown k; if (n > 8) { k.cell.assign(size_t(kMapCells * kMapCells), 0); for (int j = 0; j < kMapCells; ++j) for (int i = 0; i < kMapCells; ++i) { const V2 p = mapXy({(float(i) + .5f) * kMapCell, (float(j) + .5f) * kMapCell}); const float r = len(p); k.cell[size_t(j * kMapCells + i)] = r < 270 ? 2 : r < std::atof(a[8]) ? uint8_t(1 + (fbm(p.x * .004f, p.y * .004f, 2, 5) > -.1f)) : 0; } }
	std::vector<uint8_t> img(size_t(W * H * 3)), t(size_t(kMapPx * kMapPx * 4)); double worst = 0, sum = 0; int cnt = 0; const uint32_t base = s == MapLeaf::Deep ? 0x23223c : s == MapLeaf::Sky ? 0xdfe8ea : 0xeee3cc;
	for (int ty = int(std::floor(float(Y0) / kMapPx)); ty * kMapPx < Y0 + H; ++ty) for (int tx = int(std::floor(float(X0) / kMapPx)); tx * kMapPx < X0 + W; ++tx) {
		const auto c0 = std::chrono::steady_clock::now(); mapTile(s, z, tx, ty, k.cell.empty() ? nullptr : &k, t.data()); const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - c0).count(); if (cnt) worst = std::max(worst, ms); sum += ms; ++cnt; if (cnt == 1) std::printf("erste Kachel %.0f ms\n", ms);
		for (int y = 0; y < kMapPx; ++y) for (int x = 0; x < kMapPx; ++x) { const int X = tx * kMapPx + x - X0, Y = ty * kMapPx + y - Y0; if (X < 0 || Y < 0 || X >= W || Y >= H) continue; const int gx = tx * kMapPx + x, gy = ty * kMapPx + y; const float weave = 1.f + .035f * ((gx / 2 + gy / 2) % 2 ? 1.f : -1.f) + .03f * (hash2(gx / 2, 0, 3) + hash2(0, gy / 2, 4) - 1.f); const uint8_t* q = &t[size_t(y * kMapPx + x) * 4]; const float al = float(q[3]) / 255.f; for (int c = 0; c < 3; ++c) img[size_t(Y * W + X) * 3 + size_t(c)] = uint8_t(clampf(mix(float(base >> (16 - 8 * c) & 255) * weave, float(q[c]), al), 0, 255)); }
	}
	std::printf("%d Kacheln, Mittel %.1f ms, laengste (ohne erste) %.1f ms\n", cnt, sum / cnt, worst); FILE* f = std::fopen(a[1], "wb"); if (!f) return 1; std::fprintf(f, "P6\n%d %d\n255\n", W, H); std::fwrite(img.data(), 1, img.size(), f); std::fclose(f); return 0;
}
