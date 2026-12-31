// Schreibt die Kerngeometrie fuer den Vorschau-Renderer (Tools/Preview).
#include "dump.h"
#include <chrono>
using namespace aether;
int main(int argc, char** argv) {
	if (argc > 3 && std::string(argv[2]) == "ort") { const Fern f = Fern(atoi(argv[3])); World t, o; t.terrain.generate(); if (argc > 5) { o.rissSaat = uint32_t(strtoul(argv[4], nullptr, 10)); o.rissStufe = atoi(argv[5]); } else if (argc > 4) o.turm = uint8_t(atoi(argv[4])); fernWelt(o, f, &t.terrain); Dump d(std::string(argv[1]) + "/ort" + argv[3] + (argc > 4 ? std::string("_") + argv[4] : std::string()) + (argc > 5 ? std::string("_") + argv[5] : std::string())); o.terrain = t.terrain; dumpWorld(d, o); d.finish(); printf("Ort %s: %zu Dreiecke\n", argv[3], d.tris); return 0; } // aether_dump out/preview ort 2: nur ein Ort hinter den Portalen, nach ort2.bin. ort 6 43: Turm der Winde, Stockwerk 43, nach ort6_43.bin. ort 10 <saat> <stufe>: ein Riss
	const std::string out = argc > 1 ? argv[1] : "out/preview"; const auto t0 = std::chrono::steady_clock::now(); World w; w.build();
	printf("Welt gebaut in %.2f s, %zu Kollisionsdreiecke\n", std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(), w.col.count());
	DumpLand l; if (argc > 4) l = {float(atof(argv[2])), float(atof(argv[3])), float(atof(argv[4]))}; // aether_dump out/preview x y r: das Land um (x, y) fein und mit Pflanzen
	Dump d(out + "/world"); dumpWorld(d, w, l); d.finish(); printf("%zu Dreiecke\n", d.tris); return 0;
}
