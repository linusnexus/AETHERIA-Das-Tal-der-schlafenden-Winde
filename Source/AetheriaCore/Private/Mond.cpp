// Mondgarten: Silberduenen, Glasblumen, versteinerte Gaerten
// Rohbau: ebener Boden, Rundweg vom Tor zu beiden Kampfplaetzen, Randfels. Alles hier ersetzt, wer die Welt baut; Lage und Plaetze stehen in Aether/Mond.h
#include "Gelaende.h"
#include "Aether/Outland.h"
#include "Aether/Mond.h"

namespace aether {
using namespace gel;
void rock(Kit& k, V3 c, V3 r, uint32_t seed, Mat m, bool flatTop);
namespace {
constexpr float kZ = kMondMitte.z;
const std::vector<V3>& weg() { // beginnt und endet an der Ankunft
	static const std::vector<V3> v = [] { const auto p = [](float x, float y) { return V3{kMondMitte.x + x, kMondMitte.y + y, kZ}; }; return std::vector<V3>{kMondAn, p(-110, 4), p(-70, 2), p(-30, 0), p(0, 0), p(30, 8), p(56, 14), p(84, 6), p(124, 0), p(88, -22), p(48, -44), p(0, -50), p(-52, -44), p(-100, -26), p(-132, -10), kMondAn}; }(); return v;
}
float hoehe(float x, float y) { const float r = len(V2{x, y} - kMondMitte.xy()) - (kMondR - 14); return kZ + (r > 0 ? 1.6f * r + 6.f * smooth(2.f, 9.f, r) : 0.f); }
float wegD(float x, float y) { return zug({x, y}, weg()) - 1.9f; }
bool grund(float x, float y, float& z) { if (len(V2{x, y} - kMondMitte.xy()) > kMondR + 18) return false; z = hoehe(x, y); return true; }
const char* ort(V3 p) { return len(p.xy() - kMondSelenar.xy()) < kMondSelenarR ? "Der Steingarten" : len(p.xy() - kMondHunger.xy()) < kMondHungerR ? "Der grosse Krater" : "Silberdünen"; }
Boden boden() {
	Boden b; b.id = "mond."; b.land = int(Land::Frost); b.lo = kMondMitte.xy() - V2{212, 212}; b.hi = kMondMitte.xy() + V2{212, 212}; b.zelle = 2.f; b.h = hoehe; b.weg = wegD; b.da = [](float x, float y) { return len(V2{x, y} - kMondMitte.xy()) < kMondR + 22; };
	b.ton = [](V3 p, V3) { return mix(hex(0x8f98a4), hex(0xc4ccd4), vnoise(p.x * .05f, p.y * .05f, 8901)); }; return b;
}
void teil(World& w, int k) { bodenReihe(w, boden(), k, 4); if (k) return; Kit q(w.geo("mond.rand"), {}, 8901); for (int i = 0; i < 90; ++i) { const float a = kTau * (float(i) + q.rng.f()) / 90, r = kMondR - q.rng.range(-2.f, 6.f), g = q.rng.range(2.f, 6.f); const V2 p = kMondMitte.xy() + V2{std::cos(a), std::sin(a)} * r; rock(q, {p.x, p.y, hoehe(p.x, p.y) + g * .4f}, {g, g * .8f, g * q.rng.range(.8f, 1.8f)}, 8901u + uint32_t(i), Mat::Rock, false); } }
void wege(World& w) { nav(w, "mond.", weg(), true); }
} // namespace
extern const Fernwelt kWeltMond; const Fernwelt kWeltMond = {"mond", kMondTor, kMondAn, 0, kPi, kMondRast, weg, grund, ort, 4, teil, wege, nullptr};

void mondPlaetze(std::vector<FernPlatz>& o) {
	o.push_back({"selenar", "mond.selenar", kMondSelenar, kMondSelenarR - 4, kPi, {kPi, .3f}}); o.push_back({"hungermond", "mond.hungermond", kMondHunger, kMondHungerR - 4, kPi, {kPi, kPi + .5f}});
}
void mondStellen(std::vector<FernStelle>& o) { // Tor, zwei Rastlichter, zwei Kampfplaetze; dazu kommen drei Wahrzeichen
	o.insert(o.end(), {{"mond.tor", Fern::Mond, "Tor", "Der Rahmen in der Düne", kMondTor}, {"mond.rast", Fern::Mond, "Rastlicht", "Rastlicht neben dem Tor", kMondRast}, {"mond.mitte", Fern::Mond, "Rastlicht", "Rastlicht am Kraterrand", kMondRast2}, {"mond.selenar", Fern::Mond, "Kampfplatz", "Der Steingarten: Selenar", kMondSelenar}, {"mond.hungermond", Fern::Mond, "Kampfplatz", "Der grosse Krater: der Hungermond", kMondHunger}});
}
} // namespace aether
