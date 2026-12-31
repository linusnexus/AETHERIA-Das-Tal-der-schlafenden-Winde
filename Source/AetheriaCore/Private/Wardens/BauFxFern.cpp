// Baukasten, Effekte: Zugaben der Hueter hinter den Portalen. Kaelis ruft echte Blitze aus dem Himmel und laesst Glas im Boden stehen, Astrolab fuehrt Planeten auf Bahnen und zieht Sternbilder zwischen seine Einschlaege
#include "BauFx.h"
#include <map>

namespace aether::bau {
void prismaDauer(const Ton&, const WardenFight&, StageCtx&, V3, float, float); void prismaZug(Lage&); void prismaTrifft(const Ton&, const WardenFight&, Art, const WHit&, V3, V3, int, int); // BauFxPrisma.cpp
void hofDauer(const Ton&, const WardenFight&, StageCtx&, V3, float, float); void hofZug(Lage&); void hofTrifft(const Ton&, const WardenFight&, Art, const WHit&, V3, V3, int, int); // BauFxHof.cpp
void orgelDauer(const Ton&, const WardenFight&, StageCtx&, V3, float, float); void orgelZug(Lage&); void orgelTrifft(const Ton&, const WardenFight&, Art, const WHit&, V3, V3, int, int); // BauFxOrgel.cpp
void silberDauer(const Ton&, const WardenFight&, StageCtx&, V3, float, float); void silberZug(Lage&); void silberTrifft(const Ton&, const WardenFight&, Art, const WHit&, V3, V3, int, int); // BauFxSpiegel.cpp
void mondDauer(const Ton&, const WardenFight&, StageCtx&, V3, float, float); void mondZug(Lage&); void mondTrifft(const Ton&, const WardenFight&, Art, const WHit&, V3, V3, int, int); // BauFxMond.cpp
namespace {
enum class Wer2 : uint8_t { Keiner, Kaelis, Astrolab };
Wer2 wer2(const Ton& T) { const std::string id = T.w.id; return id == "kaelis" ? Wer2::Kaelis : id == "astrolab" ? Wer2::Astrolab : Wer2::Keiner; }
const Col kKupfer = hex(0xb06a3c), kGlas = hex(0x9fc4e8), kNacht = hex(0x26335a), kMessing = hex(0xb8944c);

// ------------------------------------------------------------------ Kaelis
void himmelsblitz(FxKit& f, V3 p, Col c, float g) { // aus dreissig Metern, dreifach, mit Glas, das der Einschlag stehen laesst
	p = f.onGround(p, .05f); const V3 von = p + V3{f.rng.range(-7.f, 7.f), f.rng.range(-7.f, 7.f), 34}; f.bolt(von, p, .95f * g, .34f, c, 6, .06f); f.after(.07f, [=](FxKit& k) { k.bolt(von + V3{2, -1, 0}, p, .55f * g, .20f, hex(0xffffff), 3, .08f); }); f.flare(p + kUp * .6f, 3.2f * g, .16f, hex(0xffffff), 4.4f); f.blink(p + kUp * 3, c, 24 * g, 5, .28f);
	for (int i = 0; i < 5; ++i) { const V3 e = f.onGround(p + yawDir(kTau * (float(i) + f.rng.f() * .6f) / 5) * (g * f.rng.range(2.4f, 4.2f)), .12f); f.bolt(p + kUp * .2f, e, .20f * g, .30f, c, 1, .16f); } f.spikes(p, kUp, 5, 1.9f * g, .9f * g, 4.2f, kGlas, FxKit::Crystal, c, 1.4f); f.decal(p, 2.6f * g, 9, hex(0x14161c), c, Paint::Scorch, f.rng.f() * 6, 2.2f); f.cracks(p, 2.2f * g, 5, c); f.push(p, 9, 1.2f);
}
void netz(FxKit& f, V3 m, float r, Col c, int n) { for (int i = 0; i < n; ++i) { V3 a = m + kUp * .25f; const float w = kTau * (float(i) + f.rng.f() * .5f) / float(n); for (int k = 1; k <= 3; ++k) { const V3 b = f.onGround(m + yawDir(w + f.rng.range(-.25f, .25f)) * (r * float(k) / 3), .18f); f.after(.05f * float(k - 1), [=](FxKit& F) { F.bolt(a, b, .32f, .26f, c, 1, .14f); F.burst(b, kUp, 4, [&] { Burst q; q.look = Mote::Streak; q.c0 = hex(0xffffff); q.c1 = c; q.glow = 5; q.size = .04f; q.life = .5f; q.v0 = 3; q.v1 = 9; q.cone = .9f; q.grav = 9; q.stretch = .05f; return q; }()); }); a = b; } } }

// ------------------------------------------------------------------ Astrolab: sieben Planeten, jeder auf eigener Bahn. Die Bahn haengt nur an der Uhr, darum stehen sie bei allen Spielern gleich
struct Planet { float R, g, tempo, kipp, dreh; Col c; bool ring; };
const Planet kPlaneten[] = {{6.2f, .55f, .90f, .30f, .4f, hex(0x7a6248), false}, {7.6f, .80f, -.62f, -.22f, 1.7f, hex(0xb4b8c0), false}, {9.0f, 1.05f, .47f, .14f, 3.1f, hex(0x4c5a72), false}, {10.6f, .70f, .36f, -.34f, 4.4f, hex(0x6a5444), false}, {12.4f, 1.55f, -.27f, .10f, 5.2f, hex(0x94805a), true}, {14.4f, 1.20f, .21f, .24f, 2.2f, hex(0x5c6c6c), true}, {16.4f, .60f, .17f, -.16f, .9f, hex(0x3c4460), false}};
V3 bahn(const Planet& p, V3 m, double t, float eng) { const float a = p.dreh + float(std::fmod(t * double(p.tempo), double(kTau))); return m + rot(qYaw(p.dreh) * qPitch(p.kipp), yawDir(a)) * (p.R * eng); }
void linie(FxKit& f, V3 a, V3 b, Col c, float w, float life, float glow) { Shape& s = f.beam(a, b, w, life, c, glow, Paint::BeamHot); s.arg[0] = .06f; }
void stern(FxKit& f, V3 p, float g, float life, Col c) { f.shape(Form::Card, int(Paint::Star), 0, p, .4f * g, 2.6f * g, life, c, {c.r, c.g, c.b, 0}, 3.4f).spin = .8f; }
void sternbild(FxKit& f, V3 m, float r, int n, Col c, uint32_t saat) { // Punkte streuen, zum naechsten verbinden, am Boden stehen lassen
	Rng z(saat); std::vector<V3> p; for (int i = 0; i < n; ++i) p.push_back(f.onGround(m + yawDir(2.399f * float(i) + z.range(-.4f, .4f)) * (r * std::sqrt((float(i) + .6f) / float(n))), .35f)); for (int i = 0; i < n; ++i) { const V3 a = p[size_t(i)]; const float w = .045f * float(i); f.after(w, [=](FxKit& F) { stern(F, a, 1.3f, 1.4f, c); F.burst(a, kUp, 8, [&] { Burst q; q.look = Mote::Star; q.c0 = hex(0xffffff); q.c1 = c; q.glow = 3; q.size = .09f; q.life = 1.2f; q.v0 = 1; q.v1 = 4; q.cone = .8f; q.spin = 3; return q; }()); }); if (i) { size_t j = 0; for (size_t k = 1; k < size_t(i); ++k) if (dist(p[k], a) < dist(p[j], a)) j = k; const V3 b = p[j]; f.after(w + .06f, [=](FxKit& F) { linie(F, a, b, c, .16f, 1.5f, 2.6f); }); } }
}
} // namespace

void fernDauer(const Ton& T, const WardenFight& w, StageCtx& c, V3 kern, float zorn, float wach) {
	prismaDauer(T, w, c, kern, zorn, wach); hofDauer(T, w, c, kern, zorn, wach); orgelDauer(T, w, c, kern, zorn, wach); silberDauer(T, w, c, kern, zorn, wach); mondDauer(T, w, c, kern, zorn, wach);
	FxKit& f = T.f; static std::map<int, std::array<float, 6>> zaehler; auto& acc = zaehler[w.who]; const float dt = c.dt, u = w.kit().h / 10.f; const Wer2 q = wer2(T); if (q == Wer2::Keiner) return;
	if (q == Wer2::Kaelis) { // Wolke, aus der sie waechst: dunkle Ballen am Bauch, nach hinten weggezogen, Blitze hinunter in den Boden
		const V3 d = yawDir(w.yaw); if (f.every(acc[0], 11 * wach, dt)) { const V3 p = w.p + kUp * (w.air + 3.0f * u) - d * f.rng.range(-1.5f, 7.f) + quer(d) * f.rng.range(-2.2f, 2.2f); f.smoke(p, 1, .9f * u, -.4f, 1.0f * u, 1.5f, {.10f, .13f, .18f, .20f}); }
		if (f.every(acc[1], (.7f + 2.2f * zorn) * wach, dt)) { const V3 o = w.p + kUp * (w.air + 2.6f * u) - d * f.rng.range(-1.f, 5.f), z = f.onGround(o + V3{f.rng.range(-4.f, 4.f), f.rng.range(-4.f, 4.f), 0}, .05f); f.bolt(o, z, .26f, .18f, T.hot, 2, .13f); f.blink(z + kUp, T.hot, 9, 2.2f, .16f); f.burst(z, kUp, 6, T.funken(2, 7, .8f)); f.decal(z, .8f, 5, hex(0x14161c), T.h(0), Paint::Scorch, f.rng.f() * 6, 1); }
		for (int i = 0; i < 3; ++i) { const float a = float(std::fmod(c.g.time * 1.3, double(kTau))) + kTau * float(i) / 3; const V3 p = kern + yawDir(a) * (4.4f * u) + kUp * (.8f * std::sin(a * 2 + float(i))); f.hold(Form::Card, int(Paint::Glow), 0, p, .75f * u, .4f, T.h(.8f * wach), 2.2f); f.hold(Form::Card, int(Paint::Glow), 0, p, .22f * u, .4f, {1, 1, 1, wach}, 4); f.lamp(p, T.hot, 6, 1.1f * wach, 1); if (f.every(acc[2 + i], 5 * wach, dt)) f.bolt(p, p + ball(f.rng) * (1.5f * u), .10f, .10f, T.hot, 1, .2f); } // Kugelblitze
		return; }
	const V3 m = w.p + kUp * (w.kit().h * .46f + w.air); const WMove* mv = w.move(); const Art art = mv ? artOf(mv->key) : Art::Count; const float ph = w.phaseT(); const float eng = art == Art::Griff && ph < 1 ? mix(1.f, .45f, smooth(0, 1, ph)) : art == Art::Wirbel ? .85f + .15f * std::cos(ph * 6) : 1.f; const V3 blick = norm(c.eye - m);
	for (int i = 0; i < 7; ++i) { const Planet& P = kPlaneten[i]; const float an = smooth(float(i) / 9, float(i) / 9 + .2f, wach); if (an <= 0) continue; const V3 p = bahn(P, m, c.g.time, eng); const float g = P.g * an; T.klumpen(p, g * 1.25f, V3{std::sin(P.dreh), .3f, 1}, P.c, FxKit::Rock, T.hot, .12f + .5f * zorn, i * 5); f.hold(Form::Card, int(Paint::Glow), 0, p - blick * (g * .4f), 2.6f * g, .5f, {P.c.r, P.c.g, P.c.b, .30f}, 1.0f); if (i % 2 == 0) f.lamp(p, P.c, 6 + 3 * g, .9f * an, 1);
		if (P.ring) { Shape& r = f.hold(Form::Plane, int(Paint::RingInk), 0, p, 2.3f * g, .45f, {kMessing.r, kMessing.g, kMessing.b, .9f}, 1.4f); r.d = norm(V3{.35f, .25f, 1}); } std::vector<V3> v; for (int k = 0; k <= 12; ++k) v.push_back(bahn(P, m, c.g.time - double(12 - k) * .07 / double(std::fabs(P.tempo)) * .9, eng)); f.band(v, .10f + .05f * g, {T.hot.r, T.hot.g, T.hot.b, .55f * an}, {T.hot.r, T.hot.g, T.hot.b, 0}, 1.5f); }
	if (f.every(acc[0], (9 + 14 * zorn) * wach, dt)) { Burst b = T.funken(.1f, .6f, kPi, .07f, 2.6f); b.look = Mote::Star; b.c0 = hex(0xffffff); b.c1 = T.h(0); b.grav = -.12f; b.spin = 1.5f; f.burst(m + ball(f.rng) * 11.f, kUp, 1, b); }
}
void fernZug(Lage& L) {
	prismaZug(L); hofZug(L); orgelZug(L); silberZug(L); mondZug(L);
	const Ton& T = L.T; FxKit& f = T.f; const Wer2 q = wer2(T); if (q == Wer2::Keiner) return; const WardenFight& w = L.w; static std::map<int, std::array<float, 3>> zaehler; auto& acc = zaehler[w.who]; const V3 d = yawDir(w.yaw);
	if (q == Wer2::Kaelis) { if (L.ph < 1 && (L.art == Art::Hammer || L.art == Art::Ruf || L.art == Art::Zoegern || L.art == Art::Strahl) && f.every(acc[0], 9 * L.k, L.c.dt)) { const V3 z = kernOrt(w) + d * 2.f; f.bolt(z + V3{f.rng.range(-9.f, 9.f), f.rng.range(-9.f, 9.f), 26}, z, .45f, .16f, T.hot, 3, .08f); f.blink(z, T.hot, 16, 3, .15f); f.kick(.05f); } // der Himmel laedt sie auf
		if (L.art == Art::Ansturm && L.ph > 1 && L.ph < 2.1f && f.every(acc[1], 13, L.c.dt)) { const V3 p = w.p - d * 2.f; himmelsblitz(f, p + quer(d) * f.rng.range(-3.f, 3.f), T.hot, .55f); } return; }
	if (L.ph < 1 && (L.art == Art::Griff || L.art == Art::Ruf || L.art == Art::Mauer)) { const V3 m = w.p + kUp * (w.kit().h * .46f); for (int i = 0; i < 7; ++i) linie(f, bahn(kPlaneten[i], m, L.jetzt, 1), bahn(kPlaneten[(i + 3) % 7], m, L.jetzt, 1), T.h(.7f * L.k), .10f, .05f, 2); f.lamp(m, T.hot, 22, 2.5f * L.k, 3); }
	if (L.ph < 1 && L.art == Art::Regen && w.zones.size() > 1) for (size_t i = 0; i + 1 < w.zones.size(); ++i) linie(f, w.zones[i].p + kUp * .4f, w.zones[i + 1].p + kUp * .4f, T.h(.8f), .09f, .05f, 2.2f); // die Einschlaege sind ein Sternbild, bevor sie fallen
}
void fernTrifft(const Ton& T, const WardenFight& w, Art art, const WHit& h, V3 p, V3 d, int treffer, int j) {
	prismaTrifft(T, w, art, h, p, d, treffer, j); hofTrifft(T, w, art, h, p, d, treffer, j); orgelTrifft(T, w, art, h, p, d, treffer, j); silberTrifft(T, w, art, h, p, d, treffer, j); mondTrifft(T, w, art, h, p, d, treffer, j);
	FxKit& f = T.f; const Wer2 q = wer2(T); if (q == Wer2::Keiner || h.form == WArea::Shot) return; const Col c = T.hot;
	if (q == Wer2::Kaelis) { switch (art) {
		case Art::Hammer: himmelsblitz(f, p, c, 1.6f); netz(f, p, h.r1 * 1.1f, c, 9); for (int i = 0; i < 6; ++i) { const V3 z = p + yawDir(kTau * float(i) / 6) * (h.r1 * .8f); f.after(.12f + .05f * float(i), [=](FxKit& F) { himmelsblitz(F, z, c, .7f); }); } break;
		case Art::Sprung: himmelsblitz(f, p, c, 1.8f); netz(f, p, h.r1 * 1.2f, c, 11); f.warp(p + kUp, 1, 14, .5f, 1.2f); break;
		case Art::Stampf: himmelsblitz(f, w.p, c, 1.3f); netz(f, w.p, h.r1 * 1.1f, c, 10); for (int i = 0; i < 7; ++i) { const V3 z = w.p + yawDir(kTau * float(i) / 7) * h.r1; f.after(.05f + .03f * float(i), [=](FxKit& F) { himmelsblitz(F, z, c, .55f); }); } break;
		case Art::Regen: himmelsblitz(f, p, c, 1.05f); break;
		case Art::Zoegern: himmelsblitz(f, w.p + d * (h.r1 * .7f), c, 1.2f); netz(f, w.p + d * 3.f, h.r1, c, 7); break;
		case Art::Welle: if (j == 0) for (int i = 0; i < 8; ++i) { const V3 z = w.p + yawDir(kTau * float(i) / 8 + float(treffer)) * 7.f; f.after(.03f * float(i), [=](FxKit& F) { himmelsblitz(F, z, c, .6f); }); } break;
		case Art::Ruf: if (j == 0) { netz(f, w.p, 16, c, 14); for (int r = 0; r < 3; ++r) for (int i = 0; i < 7; ++i) { const V3 z = w.p + yawDir(kTau * (float(i) + .5f * float(r & 1)) / 7) * (7.f + 7.f * float(r)); f.after(.16f * float(r) + .03f * float(i), [=](FxKit& F) { himmelsblitz(F, z, c, .85f); }); } } break;
		case Art::Stich: { const V3 z = w.p + d * h.len; f.bolt(w.p + kUp * 2.4f, z + kUp * .8f, .7f, .28f, c, 5, .05f); netz(f, z, 4, c, 5); break; }
		case Art::Schwung: case Art::Gegen: for (int i = 0; i < 4; ++i) { const float a = (float(i) - 1.5f) * .55f; const V3 e = rot(qYaw(a), d); f.bolt(w.p + e * 3.f + kUp * 2.2f, f.onGround(w.p + e * h.r1, .3f), .28f, .22f, c, 2, .12f); } break;
		default: break; } return; }
	auto krater = [&](V3 z, float g, Col farbe) { z = f.onGround(z, .06f); f.spikes(z, kUp, 7, 2.2f * g, 1.6f * g, 3.6f, kNacht, FxKit::Crystal, c, 1.1f); f.decal(z, 3.2f * g, 8, kNacht, c, Paint::Runes, f.rng.f() * 6, 1.8f); f.debris(z + kUp, kUp, int(14 * g), 11, .28f * g, farbe, FxKit::Rock, c, 1); f.ring(z + kUp * .2f, kUp, .6f, 7 * g, .6f, .5f, c, 2, Paint::RingInk); stern(f, z + kUp * 1.5f, 2.4f * g, .4f, hex(0xffffff)); };
	switch (art) {
	case Art::Hammer: krater(p, 1.5f, kPlaneten[4].c); sternbild(f, p, h.r1 * 1.1f, 9, c, uint32_t(treffer) * 7 + 3); break;
	case Art::Sprung: case Art::Zoegern: krater(art == Art::Zoegern ? w.p + d * (h.r1 * .7f) : p, 1.3f, kPlaneten[2].c); break;
	case Art::Stampf: sternbild(f, w.p, h.r1, 13, c, 17); for (int i = 0; i < 5; ++i) krater(w.p + yawDir(kTau * float(i) / 5) * (h.r1 * .7f), .6f, kKupfer); break;
	case Art::Regen: { const Planet& P = kPlaneten[size_t(j) % 7]; krater(p, .85f, P.c); const V3 von = p + V3{6, -4, 24}; std::vector<V3> v; for (int i = 0; i <= 8; ++i) v.push_back(mix(von, p, float(i) / 8)); f.trail([&] { std::vector<StripV> s; const V3 y = norm(cross(p - von, {1, 1, .2f})); for (size_t i = 0; i < v.size(); ++i) { const float t = float(i) / 8; s.push_back({v[i] - y * (.9f * t), t, v[i] + y * (.9f * t), 0xffffffffu}); } return s; }(), c, 2.4f, Paint::Slash); break; }
	case Art::Ruf: if (j == 0) { sternbild(f, w.p, h.r1 * .95f, 26, c, 91u + uint32_t(treffer)); for (int i = 0; i < 7; ++i) { const V3 z = w.p + yawDir(kTau * float(i) / 7) * 12.f; const Col farbe = kPlaneten[i].c; f.after(.10f * float(i), [=](FxKit& F) { F.spikes(F.onGround(z), kUp, 8, 3, 1.8f, 3.5f, kNacht, FxKit::Crystal, c, 1.3f); F.debris(z + kUp, kUp, 12, 10, .3f, farbe, FxKit::Rock, c, 1); stern(F, z + kUp * 2, 3, .5f, hex(0xffffff)); F.blink(z + kUp * 2, c, 14, 4, .3f); }); } } break;
	case Art::Mauer: sternbild(f, p, h.r1, 22, c, 55); break;
	case Art::Welle: for (int i = 0; i < 10; ++i) { const V3 z = w.p + yawDir(kTau * float(i) / 10) * 5.f; stern(f, z + kUp * 1.4f, 1.6f, .5f, c); } f.ring(w.p + kUp * 3, norm(kUp + yawDir(float(treffer)) * .5f), 2, 17, .9f, .9f, c, 1.8f, Paint::RingInk); break;
	case Art::Wirbel: for (int i = 0; i < 3; ++i) f.ring(w.p + kUp * (2.f + 2.2f * float(i)), norm(kUp + yawDir(float(i + j) * 2.1f) * .55f), 3, h.r1 * 1.05f, .5f, .45f, i == 1 ? kMessing : c, 3.2f, Paint::RingInk);
		for (int i = 0; i < 9; ++i) { const V3 r = yawDir(kTau * float(i) / 9 + float(j) * .35f), a = w.p + r * 3.f + kUp * 2.4f, e = f.onGround(w.p + r * h.r1, .4f); linie(f, a, e, c, .26f, .32f, 4); stern(f, e, 1.7f, .5f, c); f.spikes(e, norm(kUp + r * .5f), 2, 1.5f, .5f, 1.6f, kMessing, FxKit::Iron, c, .8f); } // jeder Umlauf wirft neun Zeiger nach aussen, wo sie treffen, stehen Messingspitzen
		sternbild(f, w.p, h.r1 * .95f, 10, c, uint32_t(j) * 13 + 5); f.warp(w.p + kUp * 2, 2, h.r1, .45f, 1.1f); f.blink(w.p + kUp * 4, c, 26, 4, .25f); f.kick(.22f); break;
	case Art::Stich: { const V3 a = w.p + kUp * 2, z = w.p + d * h.len + kUp; for (int i = 0; i < 4; ++i) { const V3 m = mix(a, z, float(i + 1) / 4); stern(f, m, 1.8f, .5f, hex(0xffffff)); f.ring(m, d, .4f, 2.8f, .3f, .4f, kMessing, 2, Paint::RingInk); } linie(f, a, z, c, .5f, .5f, 3); break; }
	case Art::Schwung: case Art::Gegen: sternbild(f, w.p + d * (h.r1 * .55f), h.r1 * .5f, 8, c, uint32_t(j) + 31); break;
	default: break; }
}
} // namespace aether::bau
