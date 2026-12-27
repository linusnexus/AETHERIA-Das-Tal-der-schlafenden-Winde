// Kartenzeichner: kleines eigenes WebAssembly fuer den Kartenarbeiter (Web/ui/kartenarbeiter.js). Zeichnet Kacheln, kennt weder Spielstand noch Welt.
#include "Aether/MapPaint.h"
#include <emscripten/emscripten.h>
using namespace aether;
static uint8_t gBild[kMapPx * kMapPx * 4]; static uint8_t gKennt[kMapCells * kMapCells]; static std::vector<float> gHoehen;
extern "C" {
EMSCRIPTEN_KEEPALIVE uint8_t* karteBild() { return gBild; }
EMSCRIPTEN_KEEPALIVE uint8_t* karteKennt() { return gKennt; }                                     // 64 x 64: 0 Tuch, 1 vorgezeichnet, 2 gestickt
EMSCRIPTEN_KEEPALIVE float* karteHoehen(int n) { gHoehen.assign(size_t(n), 0.f); return gHoehen.data(); }
EMSCRIPTEN_KEEPALIVE void kartePlan(int blatt, float x, float y, float zelle, int nx, int ny, float see) { mapPlan(MapLeaf(blatt), {x, y}, zelle, nx, ny, see, gHoehen); }
EMSCRIPTEN_KEEPALIVE void karteKachel(int blatt, int stufe, int x, int y, int alles) { if (blatt < 0 || blatt >= int(MapLeaf::Count)) return; MapKnown k; if (!alles) k.cell.assign(gKennt, gKennt + sizeof gKennt); mapTile(MapLeaf(blatt), stufe, x, y, alles ? nullptr : &k, gBild); }
}
