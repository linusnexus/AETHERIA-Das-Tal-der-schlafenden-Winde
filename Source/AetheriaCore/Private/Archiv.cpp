// Tintenarchiv: Regalschluchten, Papierstuerme, ein Meer aus Tinte
// Rohbau: ebener Boden, Rundweg vom Tor zu beiden Kampfplaetzen, Randfels. Alles hier ersetzt, wer die Welt baut; Lage und Plaetze stehen in Aether/Archiv.h
#include "Gelaende.h"
#include "Aether/Outland.h"
#include "Aether/Archiv.h"

namespace aether {
using namespace gel;
void rock(Kit& k, V3 c, V3 r, uint32_t seed, Mat m, bool flatTop);
namespace {
constexpr float kZ = kArchivMitte.z;
const std::vector<V3>& weg() { // beginnt und endet an der Ankunft
	static const std::vector<V3> v = [] { const auto p = [](float x, float y) { return V3{kArchivMitte.x + x, kArchivMitte.y + y, kZ}; }; return std::vector<V3>{kArchivAn, p(-110, 4), p(-70, 2), p(-30, 0), p(0, 0), p(30, 8), p(56, 14), p(84, 6), p(124, 0), p(88, -22), p(48, -44), p(0, -50), p(-52, -44), p(-100, -26), p(-132, -10), kArchivAn}; }(); return v;
}
float hoehe(float x, float y) { const float r = len(V2{x, y} - kArchivMitte.xy()) - (kArchivR - 14); return kZ + (r > 0 ? 1.6f * r + 6.f * smooth(2.f, 9.f, r) : 0.f); }
float wegD(float x, float y) { return zug({x, y}, weg()) - 1.9f; }
bool grund(float x, float y, float& z) { if (len(V2{x, y} - kArchivMitte.xy()) > kArchivR + 18) return false; z = hoehe(x, y); return true; }
const char* ort(V3 p) { return len(p.xy() - kArchivZensor.xy()) < kArchivZensorR ? "Der gestrichene Saal" : len(p.xy() - kArchivTinte.xy()) < kArchivTinteR ? "Am Tintenmeer" : "Regalschlucht"; }
Boden boden() {
	Boden b; b.id = "archiv."; b.land = int(Land::Uhr); b.lo = kArchivMitte.xy() - V2{212, 212}; b.hi = kArchivMitte.xy() + V2{212, 212}; b.zelle = 2.f; b.h = hoehe; b.weg = wegD; b.da = [](float x, float y) { return len(V2{x, y} - kArchivMitte.xy()) < kArchivR + 22; };
	b.ton = [](V3 p, V3) { return mix(hex(0x8a7a5c), hex(0xb8a884), vnoise(p.x * .05f, p.y * .05f, 8801)); }; return b;
}
void teil(World& w, int k) { bodenReihe(w, boden(), k, 4); if (k) return; Kit q(w.geo("archiv.rand"), {}, 8801); for (int i = 0; i < 90; ++i) { const float a = kTau * (float(i) + q.rng.f()) / 90, r = kArchivR - q.rng.range(-2.f, 6.f), g = q.rng.range(2.f, 6.f); const V2 p = kArchivMitte.xy() + V2{std::cos(a), std::sin(a)} * r; rock(q, {p.x, p.y, hoehe(p.x, p.y) + g * .4f}, {g, g * .8f, g * q.rng.range(.8f, 1.8f)}, 8801u + uint32_t(i), Mat::Rock, false); } }
void wege(World& w) { nav(w, "archiv.", weg(), true); }
} // namespace
extern const Fernwelt kWeltArchiv; const Fernwelt kWeltArchiv = {"archiv", kArchivTor, kArchivAn, 0, kPi, kArchivRast, weg, grund, ort, 4, teil, wege, nullptr};

void archivPlaetze(std::vector<FernPlatz>& o) {
	o.push_back({"zensor", "archiv.zensor", kArchivZensor, kArchivZensorR - 4, kPi, {kPi, .3f}}); o.push_back({"tintenmaul", "archiv.tintenmaul", kArchivTinte, kArchivTinteR - 4, kPi, {kPi, kPi + .5f}});
}
void archivStellen(std::vector<FernStelle>& o) { // Tor, zwei Rastlichter, zwei Kampfplaetze; dazu kommen drei Wahrzeichen
	o.insert(o.end(), {{"archiv.tor", Fern::Archiv, "Tor", "Der Rahmen zwischen den Regalen", kArchivTor}, {"archiv.rast", Fern::Archiv, "Rastlicht", "Rastlicht neben dem Tor", kArchivRast}, {"archiv.mitte", Fern::Archiv, "Rastlicht", "Rastlicht am Lesepult", kArchivRast2}, {"archiv.zensor", Fern::Archiv, "Kampfplatz", "Der gestrichene Saal: der Zensor", kArchivZensor}, {"archiv.tintenmaul", Fern::Archiv, "Kampfplatz", "Am Tintenmeer: Mutter Tinte", kArchivTinte}});
}
} // namespace aether
