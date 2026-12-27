// Oberteile: Hemd, Kittel, Pullover, Wams, Robe, Fliegermantel
#include "Pieces.h"

namespace aether { namespace wear {
Border saum(float roll, uint8_t tags) { Border b; b.tags = tags; b.roll = roll; return b; }
Border kordel(Col c, float r, uint8_t tags, float roll) { Border b = saum(roll, tags); b.cord = r; b.c = tuch(Fabric::Linen, c); b.c.scale = .7f; return b; }
Border band(float w, const Cloth& c, uint8_t tags, float roll) { Border b = saum(roll, tags); b.band = w; b.c = c; return b; }

void kragen(WearKit& k, float stand, float fall, float spitz, float vorn, const Cloth& c, const Border& b) {
	Drape d; d.nu = 22; d.nv = 5; d.border = {b}; d.border[0].tags = uint8_t(b.tags & ~kLow); d.lining = 1; d.shade = .4f; const float S = k.build().C->size; d.at = [&, S](float u, float v) {
		const float U = mix(vorn, 1 - vorn, u), e = std::pow(std::fabs(u * 2 - 1), 5.f); const float down = fall + spitz * e; const Pin A = k.on(Chart::Neck, U, .0f, .004f + .008f * S * e), T = k.on(Chart::Neck, U, stand * (1 - .25f * e), (.010f + .008f * e) * S), E = k.on(Chart::Trunk, U, down, .0110f * S); const V3 o = norm(flat(T.n)); Pin q = A; const float f = .30f;
		if (v < f) { const float t = v / f; q.p = mix(A.p, T.p, t); q.n = norm(mix(A.n, o, t)); q.k = mixBind(A.k, T.k, t); return q; } const float t = (v - f) / (1 - f); const V3 c1 = T.p + V3{0, 0, .016f * S} + o * (.012f * S), c2 = mix(T.p, E.p, .5f) + o * (.026f * S); const float s = 1 - t; q.p = T.p * (s * s * s) + c1 * (3 * s * s * t) + c2 * (3 * s * t * t) + E.p * (t * t * t); q.n = norm(mix(V3{0, 0, 1} * .3f + o, E.n, t)); q.k = mixBind(T.k, E.k, t); return q; }; k.drape(d, c);
}

void hemd(WearKit& k, const WearArgs& a) {
	const Cloth c = muster(tuch(Fabric::Linen, a.main), a, Motif::None, Yarn::Tone); const float S = k.build().C->size; const uint32_t sd = a.seed;
	Panel p; p.v0 = .30f; p.nu = 34; p.nv = 13; p.ease = .009f * S; p.hang = .45f; p.belt = kWaistV; p.beltW = .06f; p.bag = .008f * S; p.border = {randOf(kLow, -1), randOf(kHigh, .006f)}; p.fold = [=](float u, float v) { return .0045f * S * (fold::pleat(u, 13, sd, .15f) + .3f) * smooth(.78f, .5f, v) + .003f * S * (fold::pull((std::fabs(std::fabs(wrapPi(u * kTau)) - 1.35f)) * .16f, (v - .74f) * .9f, 11, .16f, sd) + .2f); }; k.lay(p, c);
	for (int s = 0; s < 2; ++s) { Sleeve e; e.v1 = .985f; e.ease = .010f; e.elbow = .013f; e.cuff = .006f; e.bag = .011f; e.folds = 1.1f; const Border cuff = band(.038f, c, kHigh); e.border = {cuff}; k.sleeve(s, e, c); if (!k.stage) k.button(k.on(armOf(s), .36f, .945f, .002f), .0048f, a.trim, Mat::Timber); }
	Panel h; h.at = Chart::Neck; h.u0 = .022f; h.u1 = .978f; h.v0 = -.0f; h.v1 = .30f; h.nu = 26; h.nv = 3; h.ease = .006f * S; h.hull = .8f; h.border = {saum(.01f, uint8_t(kHigh | kSideA | kSideB))}; h.off = [S](float, float v) { return .006f * S * smooth(0, .3f, v); }; k.lay(h, c); // Stehbund
	k.ribbon(Chart::Trunk, {{0, .997f}, {0, .50f}}, .030f, c, .0016f); if (k.stage < 2) k.buttons(Chart::Trunk, 0, .955f, .60f, 5, .0050f, a.trim, Mat::Timber);
	k.seam(Chart::Trunk, {{.22f, .985f}, {.235f, .93f}}, tone(a.main, .7f)); k.seam(Chart::Trunk, {{.78f, .985f}, {.765f, .93f}}, tone(a.main, .7f));
}

void kittel(WearKit& k, const WearArgs& a) {
	const Cloth c = tuch(Fabric::Twill, a.main, .0026f); Cloth bd = muster(tuch(Fabric::Linen, a.second), a, Motif::Waves, Yarn::Rust); bd.scale = .8f; const float S = k.build().C->size; const uint32_t sd = a.seed;
	{ Panel u; u.v0 = .80f; u.nu = 26; u.nv = 4; u.ease = .0025f; u.hull = 0; u.armholes = true; u.border = {randOf(kLow, -1), saum(.010f, kHigh)}; u.off = [S](float x, float v) { return -.021f * S * smooth(.88f, 1, v) * smooth(.4f, .95f, std::cos(x * kTau)); }; k.lay(u, tuch(Fabric::Linen, tone(a.second, .92f))); Panel h; h.at = Chart::Neck; h.v0 = 0; h.v1 = .20f; h.nu = 26; h.nv = 2; h.ease = .0025f; h.hull = 0; h.border = {randOf(kLow, -1), saum(.006f, kHigh)}; h.off = [S](float x, float) { return -.005f * S * smooth(.2f, .9f, std::cos(x * kTau)); }; k.lay(h, tuch(Fabric::Linen, tone(a.second, .92f))); for (int s = 0; s < 2; ++s) { Sleeve e; e.v0 = .56f; e.nu = 11; e.nv = 7; e.ease = .0035f; e.elbow = .006f; e.cuff = .003f; e.border = {randOf(kLow, -1), saum(.012f, kHigh)}; k.sleeve(s, e, tuch(Fabric::Linen, tone(a.second, .92f))); } k.build().seat[0] = {}; k.build().seat[1] = {}; } // Leibchen, damit im Schlitz und am Hals kein Loch steht
	Panel p; p.v0 = kWaistV - .07f; p.nu = 34; p.nv = 11; p.ease = .012f * S; p.hang = .7f; p.belt = kWaistV; p.beltW = .05f; p.bag = .013f * S; p.border = {randOf(kLow, -1), band(.026f, bd, kHigh)}; p.cuts.push_back({[](float u, float v) { const float x = std::fabs(wrapPi(u * kTau)) * .11f; return std::max(x - .008f - .012f * smooth(.86f, 1, v), (.84f - v) * .5f); }, kCutA}); p.fold = [=](float u, float v) { return .0058f * S * (fold::pleat(u, 12, sd, .2f) + .35f) * smooth(.86f, .5f, v); }; p.border.push_back(band(.020f, bd, kCutA)); k.lay(p, c);
	for (int s = 0; s < 2; ++s) { Sleeve e; e.v1 = .90f; e.ease = .014f; e.elbow = .016f; e.cuff = .017f; e.flare = .018f; e.folds = 1.15f; e.border = {band(.032f, bd, kHigh)}; k.sleeve(s, e, c); }
	Skirt r; r.len = .40f; r.flare = .085f; r.ease = .004f; r.pleats = 13; r.depth = .013f; r.chains = 14; r.seg = 4; r.nv = 9; r.border = {band(.040f, bd, kHigh)}; k.skirt(r, c);
	k.lace(Chart::Trunk, 0, .85f, .97f, .034f, 3, a.trim); 
}

void pullover(WearKit& k, const WearArgs& a) {
	Cloth c = tuch(Fabric::Knit, a.main, .0042f), rib = c; rib.scale = .8f; rib.c = tone(a.main, .88f); const Cloth y = muster(tuch(Fabric::Knit, a.main, .0042f), a, Motif::Peaks, Yarn::Chalk); const float S = k.build().C->size; const uint32_t sd = a.seed;
	Panel p; p.v0 = .16f; p.v1 = .80f; p.nu = 34; p.nv = 12; p.ease = .013f * S; p.hang = .55f; p.belt = .19f; p.beltW = .05f; p.bag = .012f * S; p.border = {band(.050f, rib, kLow), randOf(kHigh, -1)}; p.fold = [=](float u, float v) { return .0042f * S * (fold::pleat(u, 9, sd, 0) + .3f) * smooth(.75f, .3f, v) + .0055f * S * (fold::crush(u, (v - .33f) * .62f, .09f, sd) + .3f) * smooth(.55f, .35f, v); }; if (k.ringOf(1) >= 0) { p.v0 = kWaistV - .055f; p.belt = kWaistV - .02f; p.off = [S](float, float) { return .005f * S; }; } /* ueber einem Rock endet der Bund kurz unter dem Guertel, tiefer schwingt der Rock */ k.lay(p, c);
	Panel q = p; q.v0 = .785f; q.v1 = 1; q.belt = -1; q.nv = 6; q.fold = nullptr; q.off = [S](float u, float v) { return .009f * S * smooth(.84f, .97f, v) * std::fabs(std::sin(u * kTau)); }; /* Schulter bleibt bis an den Kragen bedeckt */ q.ease = .0010f; q.hull = 0; q.blur = 0; q.border = {randOf(kLow, -1), randOf(kHigh, -1)}; k.lay(q, y); // Passe mit Muster
	for (int s = 0; s < 2; ++s) { Sleeve e; e.v1 = 1.0f; e.ease = .014f; e.elbow = .017f; e.cuff = .009f; e.bag = .014f; e.folds = 1.25f; e.border = {band(.052f, rib, kHigh)}; k.sleeve(s, e, c); }
	Panel h; h.at = Chart::Neck; h.v0 = 0; h.v1 = .62f; h.nu = 26; h.nv = 7; h.ease = .008f * S; h.hull = .8f; h.border = {saum(.02f, kHigh)}; h.off = [S](float u, float v) { const float t = v / .62f; return .013f * S * std::sin(kPi * std::pow(t, .8f)) + .002f * S * std::sin(u * kTau * 3 + 1); }; k.lay(h, rib); // Rollkragen
}

void wams(WearKit& k, const WearArgs& a) {
	Cloth c = tuch(a.cut == 1 ? Fabric::Leather : Fabric::Quilt, a.main, .0045f); const Cloth e = tuch(Fabric::Leather, a.second, .003f); const float S = k.build().C->size;
	Panel p; p.v0 = .13f; p.u0 = .012f; p.u1 = .988f; p.nu = 48; p.nv = 12; p.ease = .010f * S; p.hull = .8f; p.hang = .3f; p.belt = kWaistV; p.beltW = .10f; p.shade = .8f; p.border = {band(.017f, e, uint8_t(kLow | kSideA | kSideB | kCutA)), saum(.008f, kArmhole), saum(.01f, kHigh)}; p.off = [S](float, float v) { return .030f * S * smooth(.36f, .13f, v); }; if (a.cut != 1) p.fold = [S](float u, float) { return .0034f * S * std::pow(std::fabs(std::cos(u * kPi * 24)), .6f); };
	p.cuts.push_back({[](float u, float v) { const float x = std::fabs(wrapPi(u * kTau)) * .14f; return std::min((v - .13f) * .6f + x * 1.2f - .02f + .02f, 1.f) + 1e-3f; }, kCutA}); k.lay(p, c);
	for (int s = 0; s < 2; ++s) { // Schulterfluegel
		Sleeve w; w.v0 = 0; w.v1 = .17f; w.nv = 6; w.nu = 18; w.ease = .012f; w.elbow = .024f; w.cuff = .024f; w.flare = .010f; w.folds = 0; w.border = {band(.014f, e, kHigh)}; k.sleeve(s, w, c); }
	Panel h; h.at = Chart::Neck; h.u0 = .05f; h.u1 = .95f; h.v0 = 0; h.v1 = .34f; h.nu = 24; h.nv = 3; h.ease = .008f * S; h.hull = .9f; h.off = [S](float, float v) { return .012f * S * v / .34f; }; h.border = {band(.012f, e, uint8_t(kHigh | kSideA | kSideB))}; k.lay(h, c);
	k.lace(Chart::Trunk, 0, .47f, .94f, .034f, 6, a.trim, .0021f); if (!k.stage) for (int i = 0; i <= 6; ++i) for (float s : {-1.f, 1.f}) k.rivet(k.on(Chart::Trunk, s * .017f / k.girth(Chart::Trunk, .5f), mix(.47f, .94f, float(i) / 6), .001f), .0034f, kMessing);
}

void robe(WearKit& k, const WearArgs& a) {
	const Cloth c = tuch(Fabric::Wool, a.main, .0032f); const Cloth bd = muster(tuch(Fabric::Silk, a.second, .0025f), a, Motif::Bells, Yarn::Gold); const float S = k.build().C->size; const uint32_t sd = a.seed;
	Panel p; p.v0 = kWaistV; p.nu = 44; p.nv = 13; p.ease = .012f * S; p.hang = .6f; p.belt = kWaistV; p.beltW = .06f; p.bag = .012f * S; p.border = {randOf(kLow, -1), saum(.01f, kHigh), band(.052f, bd, kCutA)}; p.fold = [=](float u, float v) { return .0062f * S * (fold::pleat(u, 12, sd, .15f) + .35f) * smooth(.92f, .5f, v); };
	auto wrap = [](float u, float v) { const float x = wrapPi(u * kTau) * .16f; const float line = mix(.0f, .072f, smooth(kWaistV + .04f, 1.f, v)); return std::fabs(x) - line; }; p.cuts.push_back({wrap, kCutA}); k.lay(p, c); // offen bis zur Taille, Band am Rand
	for (int s = 0; s < 2; ++s) { Sleeve e; e.v1 = 1.02f; e.ease = .014f; e.elbow = .024f; e.cuff = .030f; e.flare = .055f; e.folds = 1.3f; e.lining = 1; e.nv = 18; e.nu = k.stage > 1 ? 18 : 27; e.border = {band(.055f, bd, kHigh, .05f)}; k.sleeve(s, e, c); }
	Skirt r; r.len = 1.02f; r.flare = .13f; r.ease = .004f; r.pleats = 14; r.depth = .024f; r.crisp = .25f; r.chains = 14; r.seg = 5; r.nv = 12; r.border = {band(.060f, bd, kHigh, .03f)}; k.skirt(r, c);
	Panel h; h.at = Chart::Neck; h.u0 = .13f; h.u1 = .87f; h.v0 = 0; h.v1 = .26f; h.nu = 20; h.nv = 3; h.ease = .008f * S; h.hull = .9f; h.off = [S](float, float v) { return .008f * S * v / .26f; }; h.border = {saum(.01f, uint8_t(kHigh | kSideA | kSideB))}; k.lay(h, bd);
	if (k.stage < 2) { std::vector<Pin> way; for (int i = 0; i <= 8; ++i) { const float t = float(i) / 8; way.push_back(k.on(Chart::Trunk, mix(-.30f, .30f, t), .73f - .045f * std::sin(kPi * t), .005f)); } if (a.cut == 1) k.cord(way, .0035f, a.trim); }
}

void fliegerjacke(WearKit& k, const WearArgs& a) { // der Mantel des Helden: blaugruen, rote Paspel, Lederstulpen, Schulterpasse
	const Cloth c = tuch(Fabric::Wool, a.main, .0036f); Cloth dark = c.in(tone(a.main, .74f)); dark.f = Fabric::Twill; const Cloth led = tuch(Fabric::Leather, kLeder, .0032f); Cloth lin = c; lin.inner = tone(a.second, .75f); lin.inner.a = 0; const float S = k.build().C->size; const uint32_t sd = a.seed; const Col red = a.trim;
	Panel p; p.v0 = kWaistV - .012f; p.nu = 36; p.nv = 13; p.ease = .012f * S; p.hull = .6f; p.hang = .35f; p.belt = kWaistV; p.beltW = .07f; p.bag = .010f * S; p.border = {randOf(kLow, -1), saum(.01f, kHigh)}; p.fold = [=](float u, float v) { const float side = std::fabs(wrapPi(u * kTau)); return .0050f * S * (fold::pleat(u, 11, sd, .2f) + .3f) * smooth(.70f, .46f, v) + .0045f * S * (fold::pull((side - 1.32f) * .16f, (v - .735f) * .85f, 10, .17f, sd) + .3f) * smooth(.95f, .8f, v); }; k.lay(p, c);
	{ // Uebertritt vorn mit roter Paspel und Knoepfen
		Panel q; q.u0 = -.045f; q.u1 = .062f; q.v0 = kWaistV - .012f; q.v1 = .995f; q.nu = 3; q.nv = 10; q.ease = .0035f; q.hull = 0; q.blur = 0; q.border = {kordel(red, .0026f, kSideB, .01f), saum(.008f, uint8_t(kSideA | kHigh)), randOf(kLow, -1)}; q.armholes = false; q.covers = true; k.lay(q, c); if (k.stage < 2) k.buttons(Chart::Trunk, .034f, .955f, .53f, 5, .0085f, kMessing); }
	{ // Schulterpasse, hinten mit Spitze
		Panel q; q.v0 = .78f; q.v1 = .998f; q.nu = 36; q.nv = 6; q.ease = .0030f; q.covers = false; /* nur der Leib ist mit dem Aermel vernaeht, er muss darunter ganz bleiben */ q.hull = 0; q.blur = 0; q.cuts.push_back({[](float u, float v) { const float b = .5f + .5f * std::cos((u - .5f) * kTau); return (v - (.905f - .085f * std::pow(b, 5.f))) * .55f; }, kCutA}); q.cuts.push_back({[](float u, float) { return std::fabs(wrapPi(u * kTau)) * .13f - .038f; }, kCutB}); q.border = {kordel(red, .0018f, kCutA, .008f), saum(.008f, uint8_t(kHigh | kCutB)), randOf(kArmhole, -1)}; k.lay(q, dark); }
	for (int s = 0; s < 2; ++s) { Sleeve e; e.v1 = .94f; e.ease = .008f; e.elbow = .012f; e.cuff = .012f; e.folds = 1.2f; e.nu = 15; e.nv = 18; e.border = {saum(.02f, kHigh)}; k.sleeve(s, e, c);
		Panel u; u.at = armOf(s); u.v0 = .77f; u.v1 = .965f; u.nu = 16; u.nv = 3; u.ease = .0030f; u.hull = .8f; u.off = [S](float, float v) { return .010f * S * smooth(.95f, .77f, v); }; u.border = {kordel(red, .0022f, kLow, .016f), saum(.02f, kHigh)}; k.lay(u, led); // Stulpe aus Leder, umgeschlagen
		if (!k.stage) { std::vector<Pin> w; for (int i = 0; i < 9; ++i) w.push_back(k.on(armOf(s), float(i) / 9, .905f, .0016f)); w.push_back(w[0]); k.cord(w, .0021f, red, 3); k.button(k.on(armOf(s), .30f, .85f, .001f), .0062f, kMessing); } }
	Skirt r; r.top = kWaistV; r.len = .50f; r.flare = .085f; r.ease = .003f; r.pleats = 11; r.depth = .017f; r.crisp = .3f; r.gap = .030f; r.gapTop = .003f; r.chains = 13; r.seg = 4; r.nv = 9; r.stiff = .35f; r.lining = 1; r.border = {band(.030f, dark, kHigh, .014f), saum(.014f, uint8_t(kSideA | kSideB))}; r.border[0].cord = .0032f; r.border[0].cordC = red; r.border[1].cord = .0022f; r.border[1].cordC = red; const int ring = k.skirt(r, lin); (void)ring;
	kragen(k, .36f, .925f, -.055f, .035f, c, kordel(red, .0020f, uint8_t(kHigh | kSideA | kSideB), .01f));
	for (float u : {.19f, .81f}) k.pocket(Chart::Skirt, u, k.build().C->skirtV(k.build().C->waist - .13f * S), .125f * S, .13f * S, dark, true, kMessing);
	k.seam(Chart::Trunk, {{.5f, .82f}, {.5f, kWaistV + .02f}}, tone(a.main, .6f)); for (float u : {.255f, .745f}) k.seam(Chart::Trunk, {{u, .70f}, {u, kWaistV + .02f}}, tone(a.main, .6f));
}
} }
