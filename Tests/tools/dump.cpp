// Schreibt die Kerngeometrie fuer den Vorschau-Renderer (Tools/Preview).
#include "dump.h"
#include <chrono>
using namespace aether;
int main(int argc, char** argv) {
	const std::string out = argc > 1 ? argv[1] : "out/preview"; const auto t0 = std::chrono::steady_clock::now(); World w; w.build();
	printf("Welt gebaut in %.2f s, %zu Kollisionsdreiecke\n", std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(), w.col.count());
	DumpLand l; if (argc > 4) l = {float(atof(argv[2])), float(atof(argv[3])), float(atof(argv[4]))}; // aether_dump out/preview x y r: das Land um (x, y) fein und mit Pflanzen
	Dump d(out + "/world"); dumpWorld(d, w, l); d.finish(); printf("%zu Dreiecke\n", d.tris); return 0;
}
