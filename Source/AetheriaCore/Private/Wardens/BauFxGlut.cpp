// Baukasten, Effekte, Stamm Glut: Morr (schlacke) wirft zaehe Lava und taucht im Boden, Vharok schmiedet: Hammermale, Funkengarben, gluehendes Eisen. Zeichnungen: Web/bild/fx/bauglut.glsl
#include "BauFx.h"

namespace aether::bau {
namespace {
enum { zMal = zEigen, zEisen, zBuckel };
bool esse(const Ton& T) { return T.w.art > .5f; }
Col schlacke() { return hex(0x2c221e); }
Burst tropfen(const Ton& T, float v0, float v1, float cone, float size = .11f) { Burst b = T.funken(v0, v1, cone, size, 1.1f); b.look = Mote::Ember; b.size *= .75f; b.c0 = hex(0xffa63c); b.c1 = hex(0x7a2406); b.glow = 3; b.grav = 13; b.stretch = .05f; b.drag = .3f; b.spin = 0; return b; } // schwere Lavatropfen
Burst funkengarbe(float v0, float v1, float cone, float size = .045f) { Burst b; b.look = Mote::Streak; b.c0 = hex(0xfff0c0); b.c1 = hex(0xff7a18); b.c1.a = 0; b.glow = 5; b.size = size; b.life = .75f; b.v0 = v0; b.v1 = v1; b.cone = cone; b.drag = 1.1f; b.grav = 9; b.stretch = .07f; return b; } // Schmiedefunken: duenn, schnell, viele
Burst glimmer(const Ton& T, float r) { Burst b = T.funken(.4f, 1.8f, .6f, .05f, 2.4f); b.grav = -1.1f; b.curl = .5f; b.radius = r; b.stretch = 0; return b; } // steigt lange auf

void ausbruch(const Ton& T, V3 p, float g, float life) {
	FxKit& f = T.f; p = f.onGround(p, .02f); T.karte(zAusbruch, p, 1.15f * g, 1.5f, .95f * life, 2.2f); if (T.darf()) T.fleck(zNarbe, p, 1.05f * g, 4.5f * life, 2);
	Burst b = tropfen(T, 4 * std::sqrt(g), 10 * std::sqrt(g), .35f); b.floor = p.z; f.burst(p + kUp * .3f, kUp, int(10 * g), b); f.debris(p + kUp * .3f, kUp, int(3 + 3 * g), 8 * std::sqrt(g), .17f * g, schlacke(), FxKit::Cinder, T.hot, 2.4f); f.burst(p, kUp, int(5 * g), glimmer(T, .5f * g)); T.rauch(p + kUp * (.8f * g), int(2 * g), .3f * g, 2.4f, .45f * g, 1.6f, .38f); if (esse(T)) f.burst(p + kUp * .2f, kUp, int(16 * g), funkengarbe(5, 14, .5f)); f.blink(p + kUp, T.hot, 7 * g, 1.7f, .55f);
}
void einschlag(const Ton& T, V3 p, float g) {
	FxKit& f = T.f; p = f.onGround(p, .02f); T.wucht(p, g); T.fleck(zNarbe, p, 3.0f * g, 7, 2.2f); T.karte(zAusbruch, p, 1.9f * g, 1.25f, 1.05f, 2.2f); const Wer W = T.q;
	f.plates(p, int(10 * g), 2.f * g, 5.4f, T.grund, FxKit::Cinder, T.hot, 1.6f); f.debris(p + kUp * .3f, kUp, int(15 * g), 9.5f, .20f * std::sqrt(g), schlacke(), FxKit::Cinder, T.hot, 2.6f); Burst b = tropfen(T, 5, 12, .9f, .14f); b.floor = p.z; f.burst(p + kUp * .3f, kUp, int(26 * g), b); f.burst(p, kUp, int(12 * g), glimmer(T, 1.6f * g));
	for (int i = 0; i < 4; ++i) { const V3 q = p + yawDir(kTau * (float(i) + f.rng.f()) / 4) * (g * f.rng.range(3.0f, 4.4f)); f.after(f.rng.range(.10f, .28f), [=](FxKit& F) { ausbruch(Ton(F, W), q, .5f, .8f); }); } // was hochflog, schlaegt daneben auf
	f.after(.12f, [=](FxKit& F) { const Ton U(F, W); U.rauch(p + kUp * .5f, int(5 * g), g, 3, .8f, 2.2f, .42f); });
}
void saum(const Ton& T, V3 p, V3 hin, float g) { FxKit& f = T.f; Burst b = tropfen(T, 4, 11, .35f); b.floor = p.z; f.burst(p + kUp * .8f, norm(hin + kUp * .5f), int(6 * g), b); f.debris(p + kUp * .5f, norm(hin + kUp), 2, 8, .15f, schlacke(), FxKit::Cinder, T.hot, 2.4f); if (T.darf()) T.fleck(zNarbe, p, f.rng.range(.6f, 1.1f), 4.5f, 2); if (esse(T)) f.burst(p + kUp, norm(hin + kUp * .3f), 14, funkengarbe(8, 18, .3f)); f.dust(p, .7f, 2, T.grund); }
void geschoss(const Ton& T, V3 p, V3 v, float r, float k, int nr) { FxKit& f = T.f; const float q = esse(T) ? .72f : 1.f; Shape& s = T.halt(Form::Card, zGeschoss, p - norm(v) * (.9f * r * q), r * q, .3f, k, 2.3f); s.d = v; s.arg[0] = 1.8f; s.kind |= uint32_t(nr * 53 & 255) << 24; f.lamp(p, T.hot, 5, 1.8f * k, 2); if (f.rng.f() < .25f) { Burst b = tropfen(T, .3f, 1.6f, kPi, .08f); f.burst(p, kUp, 1, b); } }
void sturz(const Ton& T, V3 g, float an, float r, int nr) {
	FxKit& f = T.f; T.halt(Form::Decal, zVorzeichen, g, r * 1.02f, .5f, .8f, 1.7f).arg[0] = an; const float u = smooth(.30f, 1, an); if (u <= 0) return; const V3 von = g + V3{5, -4, 20}, p = mix(von, g, u * u), v = norm(g - von);
	if (esse(T)) { Shape& s = T.halt(Form::Beam, zEisen, p - v * 1.5f, .42f, .3f, 1, 2.4f); s.d = p + v * 1.4f; s.arg[1] = .95f; f.burst(p, v * -1.f, 1, funkengarbe(1, 5, .6f)); } // Rohlinge: gluehende Barren
	else { Shape& s = T.halt(Form::Card, zGeschoss, p - v * 1.6f, 1.55f, .3f, 1, 2.4f); s.d = v; s.arg[0] = 1.9f; s.kind |= uint32_t(nr * 53 & 255) << 24; T.klumpen(p, .55f, yawDir(u * 9 + float(nr)) + kUp * .3f, schlacke(), FxKit::Cinder, T.hot, 3, nr); if (f.rng.f() < .4f) T.rauch(p - v * 1.5f, 1, .2f, .4f, .6f, 1.1f, .35f); }
	f.lamp(p, T.hot, 9, 2.6f, 2); f.lamp(g + kUp, T.hot, 4 + 3 * an, 1.6f * an, 2);
}
void welle(const Ton& T, V3 g, float r, float k, float* acc, float dt) {
	FxKit& f = T.f; Shape& q = T.halt(Form::Wall, zWelle, g, r, .3f, k, 2.1f); q.w = 1.55f; q.arg[0] = 1.06f; const int n = std::clamp(int(r * 1.5f), 10, 30); for (int i = 0; i < n; ++i) { const float w = kTau * (float(i) + .4f * std::sin(float(i) * 7.3f)) / float(n); const V3 e = yawDir(w), p = f.onGround(g + e * (r + .25f)); T.klumpen(p + kUp * (.35f + .28f * std::sin(r * 2.2f + float(i) * 2.4f)), .30f + .12f * std::sin(float(i) * 3.1f), yawDir(float(i) + r) + kUp * std::sin(r + float(i)), schlacke(), FxKit::Cinder, T.hot, 2.6f, i); } // Schollen reiten auf der Brandung
	if (f.every(acc[0], 26, dt)) { const V3 p = f.onGround(g + yawDir(f.rng.f() * kTau) * r, .1f); Burst b = tropfen(T, 2, 6, .5f); b.floor = p.z; f.burst(p + kUp, kUp, 4, b); if (f.rng.f() < .5f && T.darf()) T.fleck(zNarbe, p, f.rng.range(.7f, 1.3f), 4.5f, 1.8f); }
}
void strahl(const Ton& T, V3 a, V3 b, float d, float k, float* acc, float dt) {
	FxKit& f = T.f; Shape& q = T.halt(Form::Beam, zStrahl, a, d, .3f, k, 2.5f); q.d = b; const V3 v = norm(b - a); T.halt(Form::Card, zHauch, a, 1.6f * d, .3f, k, 2); if (f.every(acc[0], 16, dt)) { T.karte(zAusbruch, f.onGround(b), 1.2f * d, 1.3f, .6f, 2.2f); f.debris(b, norm(v * -.4f + kUp), 3, 9, .18f, schlacke(), FxKit::Cinder, T.hot, 2.6f); Burst t = tropfen(T, 4, 12, .8f); f.burst(b + kUp * .2f, kUp, 8, t); if (f.rng.f() < .4f) f.ring(b, kUp, .4f, 3.2f * d, .2f, .3f, T.hell(), 1.6f, Paint::Shockwave); f.kick(.05f); }
	if (f.rng.f() < dt * 50) f.burst(mix(a, b, f.rng.f()), {0, 0, -1}, 2, tropfen(T, .2f, 1.5f, .6f)); // er tropft auf seiner ganzen Laenge
}
void ladung(Lage& L, V3 griff, V3 spitze, int nr) {
	const Ton& T = L.T; FxKit& f = T.f; f.lamp(spitze, T.hot, 7 * T.g, 2.6f * L.k, 2); if (esse(T)) { if (nr < 2) { Shape& s = T.halt(Form::Beam, zEisen, mix(griff, spitze, .45f), .55f * T.g, .3f, sat(L.k * 1.4f), 2.4f); s.d = spitze + norm(spitze - griff) * (.4f * T.g); s.arg[1] = L.k; } if (f.every(L.acc[nr], 20 * L.k, L.c.dt)) f.burst(spitze, kUp, 3, funkengarbe(1, 6, kPi)); return; }
	if (f.every(L.acc[nr], 8 + 30 * L.k, L.c.dt)) f.burst(mix(griff, spitze, f.rng.range(.5f, 1.f)), {0, 0, -1}, 1, tropfen(T, .1f, .8f, .5f, .12f)); T.halt(Form::Card, zHauch, spitze, 1.3f * T.g, .4f, .8f * L.k, 2);
}
// Vharok schmiedet im Kampf: ab dem zweiten Abschnitt stehen gluehende Dornen aus beiden Bahnen des Hammers, im dritten waechst ein Beilblatt aus heissem Eisen daran. Feste Koerper am Waffenknochen, da 0..1 wie weit sie herausgetrieben sind
void schmiede(const Ton& T, const WardenFight& w, float hitze, float eins, float zwei) {
	V3 g, l, q, z; if (!waffenlage(T.f.st, 0, g, l, q, z)) return; const float u = w.kit().h / 10; const V3 kopf = g + l * (3.9f * u); const Col eisen = hex(0x4c4541); const float gl = 1.2f + 3 * hitze;
	if (eins > .02f) { for (int s = -1; s <= 1; s += 2) for (int i = 0; i < 5; ++i) { const float b = kTau * float(i) / 5 + (s > 0 ? .3f : 0.f); const V3 r = l * std::cos(b) + q * std::sin(b), fuss = kopf + z * (float(s) * 1.45f * u) + r * (.45f * u); T.dorn(fuss, fuss + norm(z * float(s) + r * .75f) * ((1.35f + .4f * float(i & 1)) * u * eins), .24f * u, 1, eisen, FxKit::Cinder, T.hot, gl, i); } T.dorn(kopf + l * (.6f * u), kopf + l * ((.8f + 2.3f * eins) * u), .34f * u, 1, eisen, FxKit::Cinder, T.hot, gl, 2); }
	if (zwei > .02f) for (int i = 0; i < 9; ++i) { const float b = (float(i) / 8 - .5f) * 2.5f; const V3 r = norm(q * std::cos(b) + l * std::sin(b)); const V3 fuss = kopf + r * (.25f * u); T.dorn(fuss, fuss + r * ((3.3f - .75f * std::fabs(b)) * u * zwei), .46f * u, 1, eisen, FxKit::Cinder, T.hot, gl * 1.15f, i); }
	T.f.lamp(kopf, T.hot, 7 + 5 * hitze, 1.2f + 2 * hitze, 3);
}
void aura(const Ton& T, const WardenFight& w, V3 kern, float mass, float zorn, float wach, float* acc, float dt) {
	FxKit& f = T.f; const WKit& K = w.kit(); f.lamp(kern, T.hot, (7 + 3 * zorn) * mass, (.8f + .8f * zorn) * wach, 2); f.lamp(f.onGround(w.p, .6f), T.hot, (4 + 3 * zorn) * mass, .8f * wach, 1); if (f.every(acc[0], (5 + 14 * zorn) * wach, dt)) f.burst(w.at({f.rng.range(-.8f, .8f) * K.r, f.rng.range(-.8f, .8f) * K.r, K.h * f.rng.range(.1f, .8f)}), kUp, 1, glimmer(T, .4f)); if (f.every(acc[5], (2 + 5 * zorn) * wach, dt)) f.burst(w.at({f.rng.range(-1.f, 1.f) * K.r, f.rng.range(-1.f, 1.f) * K.r, K.h * f.rng.range(.3f, .6f)}), {0, 0, -1}, 1, tropfen(T, 0, .5f, .4f, .10f));
	if (esse(T) && w.phase > 1 && w.st != WSt::Shift && w.st != WSt::Down) schmiede(T, w, .55f + .25f * std::sin(f.st.now() * 2.2f) + .5f * zorn, 1, w.phase > 2 ? 1.f : 0.f);
}
void zug(Lage& L) {
	const Ton& T = L.T; FxKit& f = T.f; const WardenFight& w = L.w; const float H = w.kit().h;
	if (L.art == Art::Sprung && !esse(T)) { // Morr taucht: der Leib sinkt in den Boden, darunter schwimmt ein Buckel zum Ziel, dann bricht er aus
		const WMove* m = w.move(); const float hoch = std::max(1.f, m->leap), auf = sat(w.air / (hoch * .45f)), t = L.ph < 1 ? smooth(.0f, .9f, auf) : auf; versenke(L.c.st, w.air + t * H * .95f); const V3 g = f.onGround(w.p, .05f);
		if (t > .05f) { const V3 v = norm(flat(w.v), yawDir(w.yaw)); Shape& s = T.halt(Form::Decal, zBuckel, g, 3.0f * T.g, .5f, sat(t * 2), 2); s.u = v; f.lamp(g + kUp * .7f, T.hot, 9, 2.8f * t, 3); if (f.every(L.acc[6], 34, L.c.dt)) { const V3 p = f.onGround(w.p + quer(v) * f.rng.range(-1.6f, 1.6f) - v * f.rng.range(0.f, 1.5f), .05f); f.plates(p, 2, .8f, 2.6f, T.grund, FxKit::Cinder, T.hot, 1.5f); f.burst(p, kUp, 3, tropfen(T, 2, 6, .4f)); f.dust(p, .8f, 2, T.grund); f.kick(.03f); } if (f.every(L.acc[7], 7, L.c.dt)) T.fleck(zNarbe, g, 1.9f * T.g, 5, 2); }
		else if (L.ph > .3f && L.ph < 1 && f.every(L.acc[6], 24, L.c.dt)) { const V3 p = f.onGround(w.p + yawDir(f.rng.f() * kTau) * f.rng.range(1.f, w.kit().r + 1.5f)); f.plates(p, 1, .7f, 2.2f, T.grund, FxKit::Cinder, T.hot, 1.4f); f.burst(p, kUp, 3, tropfen(T, 1.5f, 5, .4f)); } }
	if (L.art == Art::Zoegern && L.ph < 1) { if (f.every(L.acc[6], 40 * L.k, L.c.dt)) { const V3 p = f.onGround(w.p + yawDir(w.yaw + f.rng.range(-1.2f, 1.2f)) * f.rng.range(3.f, 9.f), .1f); Burst b = glimmer(T, .3f); b.life = .6f; f.pull(kernOrt(w), 7 * T.g, 2, .6f, b); (void)p; } }
}
bool treffer(const Ton& T, const WardenFight& w, Art art, const WHit& h, V3 p, V3 d, int nr, int j) {
	FxKit& f = T.f; (void)nr; if (!esse(T)) return false; const Wer W = T.q;
	if (art == Art::Hammer || art == Art::Stampf) { // Amboss: kein Krater, ein gluehender Abdruck, flache Funkengarben, ein Ton
		const V3 m = f.onGround(art == Art::Stampf ? w.p : p, .03f); const float g = 1.3f * T.g; T.wucht(m, g); T.fleck(zMal, m, art == Art::Stampf ? h.r1 : h.r1 * 1.15f, 7, 2.4f); for (int i = 0; i < 3; ++i) f.ringBurst(m + kUp * (.25f + .3f * float(i)), kUp, .6f, 46, funkengarbe(9, 21 - 3 * float(i), .16f)); f.burst(m + kUp * .3f, kUp, 40, funkengarbe(6, 16, .7f)); f.plates(m, 9, 2.4f, 4.6f, T.grund, FxKit::Rock, T.hot, 1); f.debris(m + kUp * .4f, kUp, 14, 10, .13f, hex(0x55504e), FxKit::Iron, T.hot, 1.6f);
		for (int i = 0; i < 3; ++i) f.after(.07f * float(i), [=](FxKit& F) { const Ton U(F, W); F.ring(m + kUp * (.3f + .5f * float(i)), kUp, .6f, (5.5f - float(i)) * g, .10f, .5f, U.hell(), 1.8f, Paint::RingInk); }); f.kick(art == Art::Stampf ? .65f : .8f, {}, 3); f.stop(.06f); f.flash(T.hot, .12f); T.ton("hueter.einschlag", m, 1, .9f); T.ton("hueter.prallt", m, .8f, .7f); if (art == Art::Stampf) for (int i = 0; i < 8; ++i) { const V3 q = m + yawDir(kTau * float(i) / 8) * (h.r1 * .85f); f.after(.05f, [=](FxKit& F) { ausbruch(Ton(F, W), q, .5f, .7f); }); } return true; }
	if (art == Art::Regen) { const V3 m = f.onGround(p, .02f); T.wucht(m, .7f); T.fleck(zMal, m, h.r1 * .95f, 6, 2.2f); f.spikes(m, norm(kUp + d * .25f), 1, 2.1f, 0, 2.6f, hex(0x4a4440), FxKit::Cinder, T.hot, 3.2f); f.ringBurst(m + kUp * .3f, kUp, .4f, 34, funkengarbe(6, 15, .25f)); f.debris(m + kUp * .3f, kUp, 6, 8, .12f, hex(0x55504e), FxKit::Iron, T.hot, 1.6f); f.kick(.22f); T.ton("hueter.prallt", m, .7f, 1.2f + .05f * float(j % 3)); return true; }
	return false;
}
void wandel(const Ton& T, const WardenFight& w, V3 kern, float t, float* acc, float dt) { // die neue Haut platzt auf, Lava laeuft
	FxKit& f = T.f; if (esse(T)) { // drei Schlaege auf den eigenen Hammer, nach jedem ist mehr herausgetrieben
		const bool drei = w.phase > 2; float da = 0; for (float s : {.14f, .27f, .40f}) da += smooth(s, s + .03f, t) / 3; schmiede(T, w, 1.6f * (1 - smooth(.62f, 1, t)) + .4f, drei ? 1.f : da, drei ? da : 0.f); V3 g, l, q, z; if (waffenlage(f.st, 0, g, l, q, z)) { const V3 kopf = g + l * (.39f * w.kit().h); Shape& st = T.halt(Form::Beam, zEisen, g, .8f * T.g, .3f, 1 - smooth(.6f, .9f, t), 2.4f); st.d = kopf; st.arg[1] = sat(t * 4);
			for (float s : {.14f, .27f, .40f}) if (t >= s && t - dt / std::max(.1f, w.kit().shift) < s) { for (int i = 0; i < 3; ++i) f.burst(kopf, yawDir(kTau * float(i) / 3) + kUp * .4f, 34, funkengarbe(6, 19, .7f)); f.ring(kopf, norm(z), .4f, 5.5f * T.g, .12f, .4f, T.hell(), 2, Paint::RingInk); f.flare(kopf, 2.4f * T.g, .14f, T.hell(), 3.6f); f.debris(kopf, kUp, 8, 8, .14f, hex(0x55504e), FxKit::Iron, T.hot, 2); f.blink(kopf, T.hot, 20, 5, .4f); f.kick(.45f, {}, 2); f.stop(.05f); T.ton("hueter.prallt", kopf, 1, .8f + s); } } return; }
	if (t < .5f) { T.halt(Form::Decal, zVorzeichen, f.onGround(w.p, .06f), 8 * T.g, .5f, .9f, 2).arg[0] = t * 2; if (f.every(acc[6], 60 * t, dt)) f.burst(w.at({f.rng.range(-1.f, 1.f) * w.kit().r, f.rng.range(-1.f, 1.f) * w.kit().r, w.kit().h * f.rng.range(.3f, .9f)}), {0, 0, -1}, 2, tropfen(T, .2f, 2, .8f, .14f)); f.lamp(kern, T.hot, 14, 5 * t, 3); }
}
}
const Machart& machartGlut() { static const Machart m{ausbruch, einschlag, saum, geschoss, sturz, welle, strahl, ladung, nullptr, aura, zug, treffer, wandel}; return m; }
} // namespace aether::bau
