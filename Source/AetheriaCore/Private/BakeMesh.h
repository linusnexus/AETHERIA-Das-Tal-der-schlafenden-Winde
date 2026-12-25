// Netze in Bereiche packen und wieder auspacken (Abschnitte BER, ORT, UV, NORM, FARB, IND, siehe Bake.h)
#pragma once
#include "Aether/Bake.h"

namespace aether {
constexpr size_t kRangeMost = 65000; // Ecken je Bereich: 16 Bit, die letzten bleiben fuer Zeichen in der Kodierung frei

struct BakeChunk { Mesh m; uint8_t mat = 0, flags = 0; BakeShow show = BakeShow::Always; uint16_t room = 0; float far = 0, step = 0; /* Raster, 0: das feinste, das passt */ uint32_t tag = 0; };

struct BakePack {
	std::vector<BakeRange> ber; std::vector<uint16_t> ort, uv, ind; std::vector<int8_t> norm; std::vector<uint8_t> farb; std::vector<uint32_t> starts;
	void add(const BakeChunk& c);        // rastert, verschmilzt gleiche Ecken, ordnet fuer den Eckenspeicher der Karte; teilt, was zu gross ist
	void append(const BakePack& o);
	void write(BakeWriter& w) const;
	bool empty() const { return ber.empty(); }
	size_t corners() const { return ort.size() / 3; }
	size_t triangles() const { return ind.size() / 3; }
};
bool bakeOpen(const std::vector<BakeData>& f, std::vector<BakeChunk>& out); // jeder Bereich ein Stueck
void bakeSplit(const Mesh& m, size_t most, float wide, std::vector<Mesh>& out); // in raeumlich zusammenhaengende Stuecke mit hoechstens most Dreiecken; ab 500 Dreiecken auch nicht breiter als wide
std::vector<uint32_t> bakeOrder(const std::vector<uint32_t>& idx, size_t nv, int cache = 18); // Dreiecke so ordnen, dass wenige Ecken doppelt gerechnet werden (Tipsify)

void bakeMeshes(BakeWriter& w, const std::vector<const Mesh*>& m, const std::vector<uint32_t>& tag); // bewegliche Teile der Regeldatei: tag = Nummer << 8 | Stoff
bool openMeshes(const std::vector<BakeData>& f, std::vector<Mesh>& m, std::vector<uint32_t>& tag);
} // namespace aether
