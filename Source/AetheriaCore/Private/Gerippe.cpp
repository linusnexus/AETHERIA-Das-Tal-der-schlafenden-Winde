// Gerippe: im Leib eines toten Himmelswals
// Rohbau: ebener Boden, Rundweg vom Tor zu beiden Kampfplaetzen, Randfels. Alles hier ersetzt, wer die Welt baut; Lage und Plaetze stehen in Aether/Gerippe.h
#include "Gelaende.h"
#include "Aether/Outland.h"
#include "Aether/Gerippe.h"

namespace aether {
using namespace gel;
void rock(Kit& k, V3 c, V3 r, uint32_t seed, Mat m, bool flatTop);
namespace {
constexpr float kZ = kGerippeMitte.z;
const std::vector<V3>& weg() { // beginnt und endet an der Ankunft
	static const std::vector<V3> v = [] { const auto p = [](float x, float y) { return V3{kGerippeMitte.x + x, kGerippeMitte.y + y, kZ}; }; return std::vector<V3>{kGerippeAn, p(-110, 4), p(-70, 2), p(-30, 0), p(0, 0), p(30, 8), p(56, 14), p(84, 6), p(124, 0), p(88, -22), p(48, -44), p(0, -50), p(-52, -44), p(-100, -26), p(-132, -10), kGerippeAn}; }(); return v;
}
float hoehe(float x, float y) { const float r = len(V2{x, y} - kGerippeMitte.xy()) - (kGerippeR - 14); return kZ + (r > 0 ? 1.6f * r + 6.f * smooth(2.f, 9.f, r) : 0.f); }
float wegD(float x, float y) { return zug({x, y}, weg()) - 1.9f; }
bool grund(float x, float y, float& z) { if (len(V2{x, y} - kGerippeMitte.xy()) > kGerippeR + 18) return false; z = hoehe(x, y); return true; }
const char* ort(V3 p) { return len(p.xy() - kGerippeGallrich.xy()) < kGerippeGallrichR ? "Der Magen" : len(p.xy() - kGerippeMeister.xy()) < kGerippeMeisterR ? "Die Werkstatt der Rippen" : "Im Schiff der Rippen"; }
Boden boden() {
	Boden b; b.id = "gerippe."; b.land = int(Land::Gras); b.lo = kGerippeMitte.xy() - V2{212, 212}; b.hi = kGerippeMitte.xy() + V2{212, 212}; b.zelle = 2.f; b.h = hoehe; b.weg = wegD; b.da = [](float x, float y) { return len(V2{x, y} - kGerippeMitte.xy()) < kGerippeR + 22; };
	b.ton = [](V3 p, V3) { return mix(hex(0x5c6a3c), hex(0x8a8258), vnoise(p.x * .05f, p.y * .05f, 8701)); }; return b;
}
void teil(World& w, int k) { bodenReihe(w, boden(), k, 4); if (k) return; Kit q(w.geo("gerippe.rand"), {}, 8701); for (int i = 0; i < 90; ++i) { const float a = kTau * (float(i) + q.rng.f()) / 90, r = kGerippeR - q.rng.range(-2.f, 6.f), g = q.rng.range(2.f, 6.f); const V2 p = kGerippeMitte.xy() + V2{std::cos(a), std::sin(a)} * r; rock(q, {p.x, p.y, hoehe(p.x, p.y) + g * .4f}, {g, g * .8f, g * q.rng.range(.8f, 1.8f)}, 8701u + uint32_t(i), Mat::Rock, false); } }
void wege(World& w) { nav(w, "gerippe.", weg(), true); }
} // namespace
extern const Fernwelt kWeltGerippe; const Fernwelt kWeltGerippe = {"gerippe", kGerippeTor, kGerippeAn, 0, kPi, kGerippeRast, weg, grund, ort, 4, teil, wege, nullptr};

void gerippePlaetze(std::vector<FernPlatz>& o) {
	o.push_back({"gallrich", "gerippe.gallrich", kGerippeGallrich, kGerippeGallrichR - 4, kPi, {kPi, .3f}}); o.push_back({"rippmeister", "gerippe.rippmeister", kGerippeMeister, kGerippeMeisterR - 4, kPi, {kPi, kPi + .5f}});
}
void gerippeStellen(std::vector<FernStelle>& o) { // Tor, zwei Rastlichter, zwei Kampfplaetze; dazu kommen drei Wahrzeichen
	o.insert(o.end(), {{"gerippe.tor", Fern::Gerippe, "Tor", "Der Rahmen im Schlund", kGerippeTor}, {"gerippe.rast", Fern::Gerippe, "Rastlicht", "Rastlicht neben dem Tor", kGerippeRast}, {"gerippe.mitte", Fern::Gerippe, "Rastlicht", "Rastlicht unter dem Herzbogen", kGerippeRast2}, {"gerippe.gallrich", Fern::Gerippe, "Kampfplatz", "Der Magen: Gallrich", kGerippeGallrich}, {"gerippe.rippmeister", Fern::Gerippe, "Kampfplatz", "Die Werkstatt der Rippen: der Rippenmeister", kGerippeMeister}});
}
} // namespace aether
