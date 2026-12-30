// Land um das Tal fuer Web/bild/land.js: Kacheln, Pflanzensorten und Standorte auf Abruf. Einbinden in Web/spiel.cpp nach geo().
// Alles geht wie die Welt durch Module.mesh und upload(); Standorte durch Module.standorte(sorte, Float32Array mit 12 Werten je Pflanze)
#pragma once
#include "Aether/Flora.h"
#include "Aether/Hamlet.h"
#include "Aether/Outland.h"
#include <cstdlib>
#include <string>

EM_JS(void, standorte, (const char* id, const void* p, int n), { Module.standorte(UTF8ToString(id), HEAPF32.slice(p >>> 2, (p >>> 2) + n * 12)); });
inline std::string landSorteName(int k, int v) { return std::string(plantKinds()[size_t(k)].id) + "#" + std::to_string(v); }
extern "C" {
EMSCRIPTEN_KEEPALIVE void landKachel(int ix, int iy, int lod) { Geo a; a.id = "land." + std::to_string(ix) + "." + std::to_string(iy); landTile(ix, iy, lod, a); geo(a); }
EMSCRIPTEN_KEEPALIVE int landArten() { return int(plantKinds().size()); }
EMSCRIPTEN_KEEPALIVE int landGestalten(int k) { return plantKinds()[size_t(k)].variants; }
EMSCRIPTEN_KEEPALIVE int landGebiet(int k) { return int(plantKinds()[size_t(k)].land); }
EMSCRIPTEN_KEEPALIVE void landSorte(int k, int v) { Geo a; growPlant(k, v, 0, a); a.id = landSorteName(k, v); geo(a); }
// Eine Sorte nach ihrer Kennung «<art>#<gestalt>», wie landOrte sie nennt: der Zeichner holt sie erst, wenn eine Kachel sie braucht. stufe 0 nah, 1 mittel. -> 1 gefunden, 0 unbekannt
EMSCRIPTEN_KEEPALIVE int landSorteVon(const char* id, int stufe) {
	const std::string s(id); const size_t h = s.rfind('#'); if (h == std::string::npos || h + 1 >= s.size()) return 0;
	const int k = plantKind(s.substr(0, h)), v = atoi(s.c_str() + h + 1); if (k < 0 || v < 0 || v >= plantKinds()[size_t(k)].variants) return 0;
	Geo a; growPlant(k, v, stufe > 0 ? 1 : 0, a); a.id = s; geo(a); return 1;
}
// Masse einer Art ohne ihr Netz: 0 Halbmesser, 1 Hoehe, 2 Schicht (PlantLayer), 3 Sichtweite, 4 Zahl der Gestalten; -1 unbekannt
EMSCRIPTEN_KEEPALIVE float landArtMass(const char* art, int feld) {
	const int k = plantKind(art); if (k < 0) return -1; const PlantKind& q = plantKinds()[size_t(k)];
	return feld == 0 ? q.r : feld == 1 ? q.h : feld == 2 ? float(int(q.layer)) : feld == 3 ? q.far : float(q.variants);
}
static void landOrte(const std::vector<Plant>& all) {
	std::map<std::pair<int, int>, std::vector<float>> by;
	for (const Plant& q : all) { const Xf x = plantXf(q); auto& d = by[{q.kind, q.variant}]; d.insert(d.end(), {x.p.x, x.p.y, x.p.z, q.scale, x.q.x, x.q.y, x.q.z, x.q.w, q.tint.r, q.tint.g, q.tint.b, 1.f}); }
	for (const auto& [k, d] : by) standorte(landSorteName(k.first, k.second).c_str(), d.data(), int(d.size() / 12));
}
EMSCRIPTEN_KEEPALIVE void landPflanzen(int ix, int iy) { std::vector<Plant> all; plantTile(ix, iy, all, all); landOrte(all); }
EMSCRIPTEN_KEEPALIVE void landRasen(int cx, int cy) { std::vector<Plant> all; turfTile(cx, cy, all); landOrte(all); }
EMSCRIPTEN_KEEPALIVE int landDoerfer() { return int(hamlets().size()); }
EMSCRIPTEN_KEEPALIVE float landDorfOrt(int h, int achse) { const V3 p = hamletPlan(size_t(h)).at.p; return achse ? p.y : p.x; }
EMSCRIPTEN_KEEPALIVE void landDorf(int h) { for (int l : {1, 3, 4}) for (size_t v = 0; v < villages().size(); ++v) if (hamletOf(v) == h) for (const Geo& a : hamletNets(g.world, [&](V3) { return l; }, int(v))) geo(a); } // Huellen, Stuben und Kleines aus der Naehe, siehe Web/bild/dorf.js
}
