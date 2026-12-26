// Hosen, Rock, Schuerze, Schuhe
#include "Pieces.h"

namespace aether { namespace wear {
void hose(WearKit& k, const WearArgs& a) { const Cloth c = tuch(a.cut == 1 ? Fabric::Suede : Fabric::Twill, a.main, .0026f); Trousers t; t.top = kWaistV + .02f; t.len = .97f; t.ease = .010f; t.knee = .013f; t.hem = .012f; t.folds = 1.1f; t.border = {band(.030f, c, kHigh)}; k.trousers(t, c); k.seam(Chart::Trunk, {{0, .36f}, {0, .12f}}, tone(a.main, .6f)); for (int s = 0; s < 2; ++s) k.seam(legOf(s), {{.25f, .04f}, {.25f, .95f}}, tone(a.main, .65f), .0009f); }
void pluderhose(WearKit& k, const WearArgs& a) { const Cloth c = muster(tuch(Fabric::Linen, a.main), a, Motif::Stripes, Yarn::Tone); Trousers t; t.top = kWaistV + .02f; t.len = .74f; t.ease = .012f; t.knee = .012f; t.hem = .004f; t.bag = .048f; t.crotch = .05f; t.folds = 1.4f; t.nv = 17; t.border = {band(.030f, tuch(Fabric::Linen, a.second), kHigh)}; k.trousers(t, c); }
void rock(WearKit& k, const WearArgs& a) {
	const Cloth c = tuch(Fabric::Wool, a.main, .0030f); Cloth bd = muster(tuch(Fabric::Linen, a.second), a, Motif::Swallows, Yarn::Indigo); bd.scale = 1.1f; Skirt r; r.top = kWaistV + .015f; r.len = a.cut == 1 ? .52f : .80f; r.flare = .125f; r.ease = .005f; r.pleats = 17; r.depth = .021f; r.crisp = .45f; r.chains = 14; r.seg = a.cut == 1 ? 3 : 5; r.nv = 11; r.border = {band(.055f, bd, kHigh, .02f)};
	Trousers t; t.len = .80f; t.ease = .006f; t.knee = .007f; t.hem = .005f; t.folds = .7f; t.nu = 12; t.nv = 13; t.border = {saum(-1)}; k.trousers(t, tuch(Fabric::Linen, hex(0xd9cdb0))); // lange Unterhose: unter dem Rock ist nie blosse Luft
	k.skirt(r, c);
	Panel p; p.v0 = kWaistV - .05f; p.v1 = kWaistV + .035f; p.nu = 36; p.nv = 2; p.ease = .0045f; p.hull = .8f; p.armholes = false; p.border = {saum(.01f)}; k.lay(p, c.in(tone(a.main, .85f))); // Bund
}
void schuerze(WearKit& k, const WearArgs& a) {
	const Cloth c = muster(tuch(a.cut == 1 ? Fabric::Leather : Fabric::Linen, a.main), a, Motif::None, Yarn::Lake); const int ring = k.ringOf(1); const WearCharts& C = *k.build().C; const float S = C.size, v0 = C.skirtV(C.trunkZ(kWaistV) - .002f), v1 = C.skirtV(C.waist - .52f * S);
	Panel p; p.at = Chart::Skirt; p.u0 = -.155f; p.u1 = .155f; p.v0 = v0; p.v1 = v1; p.nu = 14; p.nv = 10; p.ease = .0045f; p.hull = .7f; p.blur = .2f; p.hang = 1; p.rig = ring; p.covers = true; p.border = {saum(.014f, uint8_t(kHigh | kSideA | kSideB | kCutA)), randOf(kLow, -1)}; p.fold = [=](float u, float v) { return .006f * S * (fold::ridge(u * 26, .2f) + .4f) * smooth(v0, v1, v) ; }; if (ring < 0) return; k.lay(p, c); k.belt(kWaistV, Strap{.026f, .003f}, c); 
	{ std::vector<Pin> w; for (int s = -1; s <= 1; s += 2) { w = {k.on(Chart::Trunk, .5f, kWaistV, .006f), k.on(Chart::Trunk, .5f + float(s) * .018f, kWaistV - .06f, .010f), k.on(Chart::Trunk, .5f + float(s) * .026f, kWaistV - .14f, .010f)}; k.strap(w, Strap{.018f, .002f, 0, false, false, 6}, c); } }
	k.pocket(Chart::Skirt, .0f, mix(v0, v1, .42f), .15f * S, .11f * S, c.in(tone(a.main, .93f)), false);
}

void stiefel(WearKit& k, const WearArgs& a) { const Cloth c = tuch(Fabric::Leather, a.main, .0030f); for (int s = 0; s < 2; ++s) { Boot b; b.shaft = .60f; b.slouch = .006f; b.cuff = .042f; b.flare = .006f; b.toe = .6f; b.cuffC = tuch(Fabric::Leather, a.second); b.soleC = tuch(Fabric::Leather, hex(0x33261d)); k.boot(s, b, c); if (k.stage < 2) { std::vector<Pin> w; for (int i = 0; i < 14; ++i) w.push_back(k.on(legOf(s), float(i) / 14, .905f, .003f)); emitRibbon(k, w, .017f, .0026f, tuch(Fabric::Leather, a.second), true); k.buckle(k.on(legOf(s), .22f, .905f, .005f), .017f, .021f, a.trim); } } }
void windsohlen(WearKit& k, const WearArgs& a) { // Stiefel des Helden: rote Wicklung am Schaft, helle Stulpe, feine Schwingen aus Messing am Knoechel
	const Cloth c = tuch(Fabric::Leather, a.main, .0030f); for (int s = 0; s < 2; ++s) { Boot b; b.shaft = .66f; b.slouch = .005f; b.cuff = .046f; b.flare = .009f; b.toe = .55f; b.cuffC = tuch(Fabric::Suede, a.second); b.soleC = tuch(Fabric::Leather, hex(0x2f2520)); k.boot(s, b, c);
		if (k.stage < 2) { std::vector<Pin> w; const int turns = 3, per = k.stage ? 6 : 9; for (int i = 0; i <= turns * per; ++i) { const float t = float(i) / float(turns * per); w.push_back(k.on(legOf(s), float(i) / float(per) + .25f, mix(.74f, .885f, t), -.0008f)); } emitRibbon(k, w, .011f, .0022f, tuch(Fabric::Linen, a.trim), false); }
		if (!k.stage) { Kit m = k.at(k.on(legOf(s), .25f, 965e-3f, .000f)); for (int f = 0; f < 3; ++f) { const float z = -.004f + .010f * float(f), l = .040f - .008f * float(f); m.beam(Mat::Brass, {.002f, 0, z}, {.006f, (s ? -1.f : 1.f) * l, z + .012f}, .0022f, .0075f, kMessing, .0008f, {1, 0, 0}); } m.sphere(Mat::Brass, {.002f, 0, .006f}, {.004f, .008f, .008f}, 6, kMessing); } }
}
void wickelschuhe(WearKit& k, const WearArgs& a) { const Cloth c = tuch(Fabric::Suede, a.main, .0028f), w = tuch(Fabric::Linen, a.second); for (int s = 0; s < 2; ++s) {
		Panel p; p.at = legOf(s); p.v0 = .60f; p.v1 = .99f; p.nu = 16; p.nv = 16; p.ease = .0035f; p.hull = .5f; p.fold = [](float, float v) { const float x = (v - .60f) / .055f; return .0042f * (x - std::floor(x)); }; p.border = {saum(.01f, kLow), randOf(kHigh, -1)}; p.shade = 1; p.packs = true; k.lay(p, w); // Wadenwickel
		Boot b; b.shaft = .02f; b.slouch = 0; b.toe = .7f; b.ease = .008f; b.soleC = tuch(Fabric::Leather, hex(0x4a3626)); k.boot(s, b, c); if (k.stage < 2) for (int e = 0; e < 2; ++e) { std::vector<Pin> q; for (int i = 0; i <= 26; ++i) { const float t = float(i) / 26; q.push_back(k.on(legOf(s), (e ? -1.f : 1.f) * t * 1.5f, mix(.97f, .64f, t), .0026f)); } emitRibbon(k, q, .0075f, .0018f, tuch(Fabric::Leather, a.trim), false); } } }
} }
