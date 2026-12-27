// Grundschnitte der Ruestungen
#include "Cut.h"
#include <algorithm>

namespace aether { namespace schnitt {
using namespace wear;
Bind schulterBind(float arm) { return mixBind(solid(int(BodyBone::ClavicleL)), solid(int(BodyBone::UpperArmL)), arm); }
Orte orte(const Schmied& g) { Orte o; o.S = g.S; o.sl = g.ort(BodyBone::UpperArmL); o.nk = g.ort(BodyBone::Neck); o.br = g.ort(BodyBone::Spine3); o.hu = g.ort(BodyBone::Pelvis); o.k = g.ort(BodyBone::Head); o.rueck = g.w.on(Chart::Trunk, .5f, kPitV).p.x; o.vorn = g.w.on(Chart::Trunk, 0, kPitV).p.x; return o; }
Helm::Helm(const Schmied& g) : S(g.S) { const Pin a = g.w.skinPin(Chart::Head, 0, 0), b = g.w.skinPin(Chart::Head, .5f, .12f), d = g.w.skinPin(Chart::Head, .25f, 0); c = {(a.p.x + b.p.x) * .5f, 0, g.w.fit->brow.z + .010f * S}; rf = a.p.x - c.x; rb = c.x - b.p.x; rs = std::fabs(d.p.y); H = g.w.fit->crown.z - c.z; D = c.z - g.w.fit->chin.z + .012f * S; }
V3 Helm::at(float u, float t, float air, float hoch) const {
	const float w = u * kTau, co = std::cos(w), si = std::sin(w); float q = 1, z = c.z; if (t >= 0) { const float e = t * kPi * .5f; q = std::pow(std::max(0.f, std::cos(e)), .82f); z += std::sin(e) * (H + air) * hoch; } else { z += t * D; q = 1 - .05f * t * t; }
	const float rx = co > 0 ? rf + air : rb + air - (t < 0 ? .030f * S * smooth(0, 1, -t) : 0); return {c.x + co * rx * q, si * (rs + air) * q, z};
}

// ------------------------------------------------------------------ Beine
void hose(Schmied& g, const Cloth& c, float weit) { Trousers t; t.len = .92f; t.ease = weit; t.knee = weit + .002f; t.hem = .006f; t.border = {saum(.010f)}; t.nu = 16; t.nv = 15; g.w.trousers(t, c); }
void stiefel(Schmied& g, const Cloth& c, float schaft, float stulpe, const Ware* bl) {
	Boot b; b.shaft = schaft; b.ease = .008f; b.toe = .45f; b.cuff = stulpe; b.nu = 14; b.soleC = tuch(Fabric::Leather, hex(0x2c2119)); b.cuffC = tuch(c.f, tone(c.c, 1.25f)); const uint8_t was = g.w.look; if (bl) { g.w.look = bl->look(); b.soleC = bl->cloth(); b.soleC.c = tone(bl->c, .4f); } for (int s = 0; s < 2; ++s) g.w.boot(s, b, bl ? bl->cloth(.004f) : c); g.w.look = was;
}
void beinschiene(Schmied& g, const Stil& s, float v0, float breit, float kiel) {
	const float S = g.S; g.beide([&](int e) { Panel p; p.at = legOf(e); p.u0 = -breit; p.u1 = breit; p.v0 = v0; p.v1 = .93f; p.nu = 12; p.nv = 7; p.ease = .006f * S; p.hull = .9f; p.off = [=](float u, float v) { const float x = wrapPi(u * kTau) / kTau; return S * (kiel * std::exp(-sqr(x / .045f)) + .006f * smooth(v0 + .07f, v0, v)); }; p.border = {saum(.008f)}; return p; }, s.m, .011f * S, s.z);
	if (g.ab(3)) for (int e = 0; e < 2; ++e) g.leiste(legOf(e), {{0, v0 + .06f}, {0, .86f}}, .0045f * S, g.einlage(s.licht), 4); // Lichtnaht erst ab Kostbar
	if (g.ab(1) && !g.lod) for (int e = 0; e < 2; ++e) for (float v : {v0 + .08f, .80f}) { std::vector<Pin> w; for (int i = 0; i <= 6; ++i) w.push_back(g.w.on(legOf(e), mix(breit, 1 - breit, float(i) / 6), v, .003f)); g.w.strap(w, Strap{.018f * S, .0028f, 0, true, false, 8}, s.leder); }
}
void knie(Schmied& g, const Stil& s, float gross, bool fluegel) {
	const float S = g.S * gross; const Pin p = g.w.on(Chart::LegL, .02f, .50f, .002f); g.zwei = true; g.an(p); g.k = mixBind(solid(int(BodyBone::ThighL)), solid(int(BodyBone::CalfL)), .5f); Blech b; b.rand = .0032f * S; b.randW = s.z; b.farbe = {};
	g.blech(8, 5, [=](float u, float t) { const float x = (u - .5f) * 2, y = (t - .5f) * 2; return V3{(.034f * (1 - x * x) * (1 - .55f * y * y) - .030f * x * x - .010f * y * y + .010f * std::exp(-sqr(x / .22f))) * S, x * .056f * (1 - .22f * y * y) * S, y * .058f * (1 - .25f * x * x) * S}; }, {1, 0, 0}, s.m, b);
	if (fluegel && g.lod < 2) g.klinge({{.004f * S, .052f * S, -.028f * S}, {-.012f * S, .076f * S, .004f * S}, {-.034f * S, .070f * S, .052f * S}}, {.4f, 1, 0}, blatt(.024f * S, .35f), .004f * S, s.n, false, 4);
	if (g.ab(2)) g.stein({p.p + p.n * (.036f * S), p.n, p.up, g.k}, .010f * S, g.ab(3) ? g.einlage(s.licht) : s.z); g.zwei = false;
}
void schenkel(Schmied& g, const Stil& s) { const float S = g.S; for (int i = g.ab(2) && g.lod < 2 ? 1 : 0; i >= 0; --i) g.beide([&](int e) { Panel p; p.at = legOf(e); p.u0 = -.13f; p.u1 = .52f; p.v0 = .10f + .16f * float(i); p.v1 = i ? .42f : g.ab(2) ? .29f : .40f; p.nu = 12; p.nv = 4; p.ease = .008f * S; p.hull = .9f; p.border = {saum(.008f)}; return p; }, i ? s.n : s.m, .010f * S, s.z); }
void beine(Schmied& g, const Stil& s) {
	hose(g, s.hose, s.schwer == 0 ? .014f : .009f); if (s.schwer == 2) stiefel(g, s.schuh, .42f, 0, &s.m); else stiefel(g, s.schuh, s.schwer ? .62f : .50f, s.schwer ? .04f : .02f);
	if (s.schwer == 2) schenkel(g, s); if (s.schwer >= 1 || g.ab(2)) beinschiene(g, s, s.schwer == 2 ? .56f : .60f, s.schwer == 2 ? .32f : .22f); if (s.schwer == 2 || g.ab(1)) knie(g, s, s.schwer == 2 ? 1.f : .85f, s.schwer == 2);
}
// ------------------------------------------------------------------ Haende
void handschuh(Schmied& g, const Cloth& c) { for (int s = 0; s < 2; ++s) g.w.glove(s, .93f, .0035f, c); }
void armschiene(Schmied& g, const Stil& s, float v0, float weit) {
	const float S = g.S; g.beide([&](int e) { Panel p; p.at = armOf(e); p.u0 = -.25f; p.u1 = .75f; p.v0 = v0; p.v1 = .97f; p.nu = 14; p.nv = 6; p.ease = .005f * S; p.hull = .85f; p.off = [=](float u, float v) { const float a = wrapPi((u - .25f) * kTau); return S * (weit * smooth(v0 + .16f, v0, v) * (.55f + .45f * std::cos(a)) + .004f * smooth(.88f, .97f, v)); }; p.border = {saum(.008f)}; return p; }, s.m, .011f * S, s.z);
	if (g.ab(2) && g.lod < 2) g.beide([&](int e) { Panel p; p.at = armOf(e); p.u0 = .02f; p.u1 = .48f; p.v0 = v0 + .06f; p.v1 = .90f; p.nu = 7; p.nv = 5; p.ease = .004f * S; p.hull = .8f; p.off = [=](float u, float) { return S * .008f * std::exp(-sqr((u - .25f) / .05f)); }; p.cuts.push_back({[=](float u, float v) { return (.20f - std::fabs(u - .25f) - .10f * std::fabs(v - .78f) / .15f) * .24f * S; }, kCutA}); p.border = {saum(.007f)}; return p; }, s.n, .008f * S, s.z);
	if (g.ab(3)) for (int e = 0; e < 2; ++e) g.stein(g.w.on(armOf(e), .25f, .80f, .002f), .0105f * S, g.einlage(s.licht), {.8f, 1.5f});
	if (!g.lod && s.schwer < 2) for (int e = 0; e < 2; ++e) for (float v : {.70f, .88f}) { std::vector<Pin> w; for (int i = 0; i < 9; ++i) w.push_back(g.w.on(armOf(e), float(i) / 9, v, .002f)); g.w.strap(w, Strap{.013f * S, .0024f, 0, true, true, 12}, s.leder); }
}
void ruecken(Schmied& g, const Stil& s) { // Platte auf dem Handruecken, Knoechel
	const float S = g.S; const Xf h = g.w.fit->bone(BodyBone::HandL); g.zwei = true; g.an(solid(int(BodyBone::HandL))); g.xf = h; const V3 kn = h.toLocal(g.ort(BodyBone::MiddleL1)); const float L = -kn.z; Blech b; b.rand = .0022f * S; b.randW = s.z; const float y0 = -.024f * S; // Handruecken links: -Y
	if (g.lod < 2) g.blech(5, 4, [=](float u, float t) { const float x = (u - .5f) * 2; return V3{kn.x * t + x * mix(.026f, .040f, t) * S, y0 - (.010f * (1 - x * x) - .006f * t) * S, -L * mix(.02f, 1.02f, t)}; }, {0, -1, 0}, s.m, b);
	if (!g.lod) for (BodyBone f : {BodyBone::IndexL1, BodyBone::MiddleL1, BodyBone::RingL1, BodyBone::PinkyL1}) { const Xf q = g.w.fit->bone(f); g.k = solid(int(f)); g.xf = q; const float l = std::max(.02f, dist(g.w.fit->end[size_t(f)], q.p)); g.blech(3, 2, [=](float u, float t) { const float x = (u - .5f) * 2; return V3{x * .0105f * S, -(.0135f - .005f * x * x) * S, .004f * S - l * .95f * t}; }, {0, -1, 0}, s.n); }
	if (g.ab(4)) { g.xf = {}; g.k = solid(int(BodyBone::HandL)); g.stein({h.at({kn.x * .5f, y0 - .010f * S, -L * .5f}), rot(h.q, {0, -1, 0}), rot(h.q, {0, 0, 1}), g.k}, .009f * S, g.einlage(s.licht)); } g.zwei = false;
}
void haende(Schmied& g, const Stil& s) { handschuh(g, s.leder); armschiene(g, s, s.schwer == 0 ? .68f : .58f, s.schwer == 2 ? .016f : .010f); if (s.schwer || g.ab(2)) ruecken(g, s); }

// ------------------------------------------------------------------ Rumpf
void unterkleid(Schmied& g, const Cloth& c, const Cloth& leib, float weit) {
	Panel p; p.v0 = .16f; p.v1 = .985f; p.nu = 30; p.nv = 11; p.ease = .005f * g.S; p.hull = .6f; p.belt = kWaistV; p.border = {randOf(kLow, -1), saum(.010f, kHigh)}; g.w.lay(p, leib); for (int s = 0; s < 2; ++s) { Sleeve e; e.v1 = .985f; e.ease = weit; e.elbow = weit + .003f; e.cuff = .005f; e.nu = 12; e.nv = 13; e.border = {saum(.010f, kHigh)}; g.w.sleeve(s, e, c); }
}
void kuerass(Schmied& g, const Stil& s, float kiel, float v0) {
	const float S = g.S; const bool pl = s.schwer == 2; for (int h = 1; h >= 0; --h) { Panel p; p.u0 = h ? .265f : -.235f; p.u1 = h ? .735f : .235f; p.v0 = v0; p.v1 = h ? .95f : .925f; p.nu = 18; p.nv = 9; p.ease = (pl ? .013f : .009f) * S; p.hull = pl ? 1.f : .9f; p.blur = .8f; const float um = h ? .5f : 0.f; p.off = [=](float u, float v) { const float x = wrapPi((u - um) * kTau) / kTau; return S * (kiel * std::exp(-sqr(x / .035f)) * smooth(.95f, .80f, v) * smooth(v0, v0 + .12f, v) + (h ? 0 : (pl ? .012f : .005f) * std::exp(-sqr((std::fabs(x) - .10f) / .07f)) * bump(v, .50f, .74f, .92f)) + .006f * smooth(v0 + .06f, v0, v)); }; p.border = {saum(.008f)}; g.platte(p, s.m, .012f * S, s.z); }
	for (int e = 0; e < 2; ++e) { const float o = e ? 1.f : -1.f; if (g.lod < 2) { std::vector<Pin> w; for (int i = 0; i <= 5; ++i) { const float t = float(i) / 5; w.push_back(g.w.on(Chart::Trunk, o * mix(.10f, .40f, t), mix(.90f, .915f, t) + .020f * std::sin(t * kPi), .005f)); } g.w.strap(w, Strap{.030f * S, .0035f, 0, true, false, 7}, s.leder); if (!g.lod) for (int i : {0, 5}) g.niet(g.w.on(Chart::Trunk, o * mix(.10f, .40f, float(i) / 5), i ? .915f : .90f, .008f), .007f * S, s.z); } // Schulterriemen
		if (!g.lod) for (float v : {.50f, .60f}) g.w.strap({g.w.on(Chart::Trunk, o * .20f, v, .003f), g.w.on(Chart::Trunk, o * .25f, v, .004f), g.w.on(Chart::Trunk, o * .30f, v, .003f)}, Strap{.020f * S, .003f, 0, true, false, 5}, s.leder); }
	if (g.ab(2)) { for (float o : {-1.f, 1.f}) g.leiste(Chart::Trunk, {{o * .20f, .80f}, {o * .13f, .68f}, {o * .05f, .60f}, {o * .012f, .46f}}, .0034f * S, s.z, 8); } if (g.ab(4)) for (float o : {-1.f, 1.f}) g.leiste(Chart::Trunk, {{o * .16f, .86f}, {o * .10f, .74f}, {o * .02f, .66f}}, .0030f * S, s.z, 7); // Zierleisten
}
void lamellen(Schmied& g, const Stil& s, int n) { const float S = g.S; if (g.lod > 1) n = 1; for (int i = n - 1; i >= 0; --i) { Panel p; p.u0 = .5f; p.u1 = 1.5f; p.v0 = .335f - .055f * float(i); p.v1 = p.v0 + .085f; p.nu = 26; p.nv = 2; p.ease = .006f * S; p.hull = 1; p.blur = .8f; p.off = [=](float, float v) { return S * .008f * smooth(p.v1, p.v0, v); }; p.border = {saum(.007f)}; g.platte(p, i % 2 ? s.n : s.m, .008f * S, s.z); } }
void gurt(Schmied& g, const Stil& s, float v, float breit, bool schnalle) { g.w.belt(v, Strap{breit * g.S, .005f, 0, true, true, 26}, s.leder); if (schnalle) { const Pin p = g.w.on(Chart::Trunk, 0, v, .006f); g.an(p); g.reif({p.p, drehung(p.n, p.up)}, .024f * g.S, .0042f * g.S, s.z, 10, 0, kTau, 1, 4); g.xf = {}; g.stein(p, .011f * g.S, g.ab(3) ? g.einlage(s.licht) : s.z); } }
void schulter(Schmied& g, const Stil& s, V3 q, int n, float kiel) {
	const float S = g.S; if (g.lod > 1) n = std::min(n, 1); for (int i = n - 1; i >= 0; --i) g.beide([&](int e) { Panel p; p.at = armOf(e); p.u0 = -.14f; p.u1 = .64f; p.v0 = .12f + .085f * float(i); p.v1 = p.v0 + .13f; p.nu = 12; p.nv = 2; p.ease = (.010f + .002f * float(n - i)) * S; p.hull = 1; p.off = [=](float u, float v) { return S * .010f * smooth(p.v0, p.v1, v) * (.6f + .4f * std::cos((u - .25f) * kTau)); }; p.border = {saum(.008f)}; return p; }, i % 2 ? s.n : s.m, .010f * S, s.z);
	g.zwei = true; g.an(schulterBind(.5f)); const V3 c = g.ort(BodyBone::UpperArmL) + V3{-.002f, .006f, .004f} * S; const Quat Q = drehung({0, -.60f, .80f}); Blech b; b.ring = true; b.rand = .0042f * S; b.randW = s.z; b.seiten = 8; b.schmutz = .12f;
	g.blech(18, 6, [=](float u, float t) { const float f = u * kTau, th = t * (1.32f - .62f * std::max(0.f, std::sin(f)) + .10f * std::max(0.f, -std::sin(f))); const float k = 1 + kiel * std::exp(-sqr(std::cos(f) / .22f)) * std::sin(th); return c + rot(Q, V3{std::sin(th) * std::cos(f) * q.x, std::sin(th) * std::sin(f) * q.y, std::cos(th) * q.z} * (S * k)); }, {}, s.m, b);
	if (g.ab(2)) { g.an(schulterBind(.5f)); g.stein({c + rot(Q, {0, 0, q.z * S}), rot(Q, {0, 0, 1}), {1, 0, 0}, g.k}, .013f * S, g.ab(3) ? g.einlage(s.licht) : s.z); } g.zwei = false;
}
void lappen(Schmied& g, const Stil& s, const std::vector<float>& us, float halb, float lang, const Ware& m) {
	const float S = g.S, W = g.w.build().C->waist; for (float c : us) { Panel p; p.at = Chart::Skirt; p.u0 = c - halb; p.u1 = c + halb; p.v0 = .035f; p.v1 = p.v0 + lang * S / W; p.nu = 6; p.nv = 5; p.ease = .008f * S; p.hull = 1; p.hang = 1; const float v1 = p.v1; p.cuts.push_back({[=](float u, float v) { const float x = (u - c) / halb; return (v1 - v) * W - lang * S * .20f * x * x + .0005f; }, kCutA}); p.border = {saum(.008f)}; p.off = [=](float u, float) { return S * .006f * std::exp(-sqr((u - c) / (halb * .3f))); }; g.platte(p, m, .011f * S, s.z); if (!g.lod) g.niet(g.w.on(Chart::Skirt, c, p.v0 + .015f, .003f), .007f * S, s.z); }
}
int schoss(Schmied& g, const Cloth& c, float lang, float weit, float spalt, int falten, const Border* rand) { Skirt k; k.top = .41f; k.len = lang; k.flare = weit; k.ease = .005f; k.pleats = falten; k.depth = .013f; k.gap = spalt; k.gapTop = spalt * .15f; k.chains = 10; k.seg = lang > .5f ? 4 : 3; k.nv = 9; k.stiff = .35f; k.lining = 1; k.border = {rand ? *rand : saum(.012f)}; return g.w.skirt(k, c); }
void halskragen(Schmied& g, const Ware& m, const Ware& z, float hoch, float weit, float offen, float zack) {
	const float S = g.S; g.an(BodyBone::Spine3); g.flow = [&g](V3 p) { return g.w.weigh(p); }; Blech b; b.ring = offen <= 0; b.rand = .0042f * S; b.randW = z; std::vector<V3> fu, ra; const int N = 24; const float a0 = offen * .5f, a1 = 1 - offen * .5f; for (int i = 0; i <= N; ++i) { const float u = mix(a0, a1, float(i) / N); const Pin p = g.w.on(Chart::Trunk, u, .94f, .015f * S); fu.push_back(p.p); ra.push_back(norm(flat(p.p - V3{g.ort(BodyBone::Neck).x, 0, 0}))); }
	g.blech(24, 4, [=](float s, float t) { const float x = s * N; const int i = std::min(int(x), N - 1); const float f = x - float(i); const V3 p = mix(fu[size_t(i)], fu[size_t(i + 1)], f), r = norm(mix(ra[size_t(i)], ra[size_t(i + 1)], f)); const float u = mix(a0, a1, s), hin = .62f + .38f * (.5f - .5f * std::cos(u * kTau)), h = hoch * S * hin * (1 + zack * std::fabs(std::sin(s * kPi * 6))); return p + V3{0, 0, h * t} + r * (S * weit * t * t + S * .004f); }, {}, m, b); g.flow = {};
}
void brosche(Schmied& g, const Stil& s, float v, float rad) { const Pin p = g.w.on(Chart::Trunk, 0, v, .004f); g.an(p); g.xf = {}; g.reif({p.p, drehung(p.n, p.up)}, rad * 1.35f * g.S, rad * .22f * g.S, s.z, 12); g.stein(p, rad * g.S, g.ab(2) ? g.einlage(s.licht) : s.n, {1, 1}, 8); }
void robe(Schmied& g, const Cloth& c, float lang, const Cloth& bd) {
	const float S = g.S; Panel p; p.v0 = kWaistV - .012f; p.v1 = .985f; p.nu = 32; p.nv = 11; p.ease = .010f * S; p.hull = .7f; p.belt = kWaistV; p.bag = .007f * S; p.border = {randOf(kLow, -1), saum(.01f, kHigh)}; p.fold = [=](float u, float v) { return .004f * S * (fold::pleat(u, 11, g.a.seed, .2f) + .3f) * smooth(.75f, .46f, v); }; g.w.lay(p, c);
	for (int e = 0; e < 2 && g.lod < 2; ++e) { const float o = e ? 1.f : -1.f; g.w.ribbon(Chart::Trunk, {{o * .115f, .965f}, {o * .085f, .86f}, {o * .02f, .66f}, {-o * .03f, .50f}, {-o * .05f, .43f}}, .040f * S, bd, .003f); }
	for (int e = 0; e < 2; ++e) { Sleeve w; w.v1 = .94f; w.ease = .012f; w.elbow = .020f; w.cuff = .030f; w.flare = .035f; w.lining = 1; w.nu = 13; w.nv = 13; w.border = {band(.030f, bd, kHigh, .010f)}; g.w.sleeve(e, w, c); }
	const Border r = band(.040f, bd, kHigh, .014f); if (lang > 0) schoss(g, c, lang, .11f, .020f, 15, &r);
}

// ------------------------------------------------------------------ Kopf
static void nackenweich(Schmied& g, const Helm& h) { const Bind hd = solid(int(BodyBone::Head)), nk = solid(int(BodyBone::Neck)); const float z1 = h.c.z - h.D * .30f, z0 = h.c.z - h.D * 1.05f, x = h.c.x; g.flow = [=](V3 p) { return mixBind(hd, nk, .75f * smooth(z1, z0, p.z) * smooth(.02f, -.05f, p.x - x)); }; } // der Nackenrand geht mit dem Hals
void sturmhaube(Schmied& g, const Ware& m, float air, float gesicht) { const Helm h(g); g.an(BodyBone::Head); nackenweich(g, h); Blech b; b.schmutz = 0; g.blech(18, 4, [=](float s, float t) { const float u = mix(gesicht, 1 - gesicht, s), hin = .5f - .5f * std::cos(u * kTau); return h.at(u, mix(-.98f + .40f * hin * hin, .06f, t), air * h.S); }, {}, m, b); g.flow = {}; }
void haube(Schmied& g, const Ware& m, const Ware& z, float air, float t0, float hoch, const Fn1& grat) { const Helm h(g); g.an(BodyBone::Head); Blech b; b.ring = true; b.seiten = 4; b.rand = .0042f * h.S; b.randW = z; b.schmutz = .10f; g.blech(22, 8, [=](float s, float t) { const float q = mix(t0, 1.f, t); const float e = grat ? grat(s) * std::cos(std::max(0.f, q) * kPi * .5f) : 0; return h.at(s, q, (air + e) * h.S, hoch); }, {}, m, b); }
void nacken(Schmied& g, const Ware& m, const Ware& z, float air, float t0, float offen) { const Helm h(g); g.an(BodyBone::Head); nackenweich(g, h); Blech b; b.rand = .0036f * h.S; b.randW = z; g.blech(16, 4, [=](float s, float t) { const float u = mix(offen, 1 - offen, s), hinten = std::fabs(u - .5f) * 2; return h.at(u, mix(t0 * (1 - .28f * (1 - hinten)), .02f, t), (air + .016f * (1 - t) * (1 - hinten)) * h.S); }, {}, m, b); g.flow = {}; }
void visier(Schmied& g, const Ware& m, const Ware& z, float air, float t0, float t1, float breit, float schnabel) { const Helm h(g); g.an(BodyBone::Head); Blech b; b.rand = .0034f * h.S; b.randW = z; g.blech(12, 5, [=](float s, float t) { const float u = (s - .5f) * 2 * breit, x = std::fabs(s - .5f) * 2; const float q = mix(t0, t1, t); return h.at(u, q, (air + schnabel * std::pow(1 - x, 1.6f) * (.35f + .65f * std::sin(t * kPi * .85f + .25f))) * h.S); }, {1, 0, 0}, m, b); }
void kapuze(Schmied& g, const Cloth& c, const Border& rand, float air, float spitze, bool goller) { // von vorn nach hinten in Bogen ueber den Kopf
	const Helm h(g); const float S = h.S; g.an(BodyBone::Head); const Bind bk = solid(int(BodyBone::Head)), bs = solid(int(BodyBone::Spine3)); const float zu = h.c.z - h.D * .55f; g.flow = [=](V3 p) { return mixBind(bs, bk, smooth(zu - .09f * S, zu, p.z)); };
	auto f = [=](float s, float t) { const float w = mix(-2.05f, 2.05f, s), e = t * 1.45f, R = std::pow(std::cos(e), .7f), co = std::cos(w), si = std::sin(w), a = air * S; const float hz = co > 0 ? h.H + a * 1.1f : h.D * 1.75f; const float sp = std::pow(t, 2.f) * spitze * S * smooth(-.2f, .6f, co); return V3{h.c.x + (h.rf + a) * .80f - std::sin(e) * ((h.rf + a) * .80f + h.rb + a) - sp * .85f, si * (h.rs + a) * (R + .25f * (1 - R) * float(co < 0)) * (co < 0 ? 1.f - .12f * co : 1.f), h.c.z + co * hz * (co > 0 ? R : 1.f) + sp * .75f}; };
	Blech b; b.schmutz = .10f; b.seiten = 4; b.rand = .0055f * S; Cloth rc = rand.band > 0 ? rand.c : c; b.randW = ware(rc); g.blech(20, 9, f, {}, ware(c), b); g.flow = {}; if (!goller) return;
	Panel p; p.v0 = .80f; p.v1 = .995f; p.nu = 34; p.nv = 6; p.ease = .018f * S; p.hull = .85f; p.armholes = false; p.covers = false; p.fold = [=](float u, float v) { return .006f * S * (fold::pleat(u, 11, 7, .2f) + .3f) * smooth(1, .85f, v); }; p.off = [=](float, float v) { return S * .012f * smooth(.93f, .995f, v); }; p.border = {rand}; g.w.lay(p, c);
}
} } // namespace aether
