// Werkbank der Risse: ein Stueck ist ein Raum im Bau. Boden, Unterseite und Umgebung stehen in RissBau.cpp, die Einrichtung der Raeume in RissStuben.cpp
#pragma once
#include "Aether/Game.h"
#include "Aether/Riss.h"
#include "Gelaende.h"
#include "TurmKit.h"

namespace aether::riss {
using namespace gel; using namespace turmkit;
struct Stueck {
	World& w; const RissPlan& P; int nr; const RissRaum& R; const RissTon& T; Rng r; Kit k, fein; /* fein: nur aus der Naehe */ std::vector<V3> belegt; // x, y, Halbmesser
	Stueck(World& W, const RissPlan& Q, int i) : w(W), P(Q), nr(i), R(Q.raum[size_t(i)]), T(rissTon(Q.ton)), r(R.saat * 13u + 5u), k((netz(W, i, ""), netz(W, i, ".fein"), netz(W, i, "")) /* erst beide anlegen: die Liste kann beim Wachsen umziehen */, {R.p, {}}, R.saat), fein(netz(W, i, ".fein"), {R.p, {}}, R.saat + 1) { k.collide = fein.collide = false; }
	static Geo& netz(World& W, int i, const char* art) { return W.geo("riss.r" + std::to_string(i) + art); }
	float rand(float a) const { return rissRand(R, a); } bool offen(float a, float b = 4.6f) const { const float h = b / R.r; return (nr > 0 && std::fabs(wrapPi(a - R.rein)) < h) || (R.teil != RissTeil::Halle && std::fabs(wrapPi(a - R.raus)) < h); } // hier setzt ein Steg an
	float gasse(V2 p) const { float d = 1e9f; for (int e = 0; e < 2; ++e) if (e ? R.teil != RissTeil::Halle : nr > 0) { const V3 q = yawDir(e ? R.raus : R.rein) * R.r; d = std::min(d, strecke(p, {}, q.xy())); } return d; } // Abstand zum Weg durch den Raum
	bool platz(V3& p, float von, float bis, float gross, float weg = 2.6f) { for (int i = 0; i < 40; ++i) { const float a = r.range(0, kTau), q = r.range(von, bis); const V3 o = pol(q, a); if (q > rand(a) - gross - .6f || gasse(o.xy()) < weg + gross) continue; bool ok = true; for (const V3& b : belegt) ok &= len(b.xy() - o.xy()) > b.z + gross + .8f; if (!ok) continue; belegt.push_back({o.x, o.y, gross}); p = o; return true; } return false; }
	void lampe(V3 p, float weit, float stark, Col c) { w.lights.push_back({R.p + p, c, weit, stark * (P.regel(kRissDunkel) ? .34f : 1.f), false}); }
	void mitKol(const std::function<void()>& f, uint8_t flags = 0) { const bool c = k.collide; const uint8_t o = k.flags; k.collide = true; k.flags = flags; f(); k.collide = c; k.flags = o; }
	void fels(Kit& q, V3 p, V3 s, uint32_t sd, Col c, Mat m = Mat::Plaster) const { Mesh& M = q.g[m]; const size_t n0 = M.v.size(); rock(q, p, s, sd, m); for (size_t i = n0; i < M.v.size(); ++i) { Vertex& v = M.v[i]; const float a = v.c.a, f = (.70f + .30f * sat(v.n.z * .5f + .5f)) * (.84f + .30f * vnoise3(v.p * 1.3f, sd)); v.c = c * f; v.c.a = a; } }
	void grund(Mat m, const std::function<Col(float, float)>& ton, float wellig = .02f);           // ebene Flaeche bis an den Rand, mit Kollision
	void platten(Mat m, Col a, Col b, Col zier, float breit = 1.9f);                                    // Kraenze aus Platten, am Rand gebrochen
	void dielen(Col a, Col b, float yaw, float breit = .26f);                                           // Bretter, die verschieden weit hinausragen
	void unten(Col a, Col b, float tief, bool wurzeln);                                                 // was darunter haengt
	void mauer(float von, float bis, float hoch, Mat m, Col a, Col b, float stein = .9f, float ab = .8f); // Stueck Mauer am Rand, oben gebrochen; laesst die Stege frei
	void faeden(int n, float hoch);                                                                     // straffe Schnuere vom Rand hinauf in den Himmel
	Col hell(float a) const { Col c = T.naht; c.a = a; return c; }
};
void einrichten(Stueck& s); // RissStuben.cpp
// Der Spalt selbst: aufrechtes Mandelauge mit gezacktem Rand in der y-z-Ebene des Bausatzes, unten bei z 0
inline float spaltBreite(float u, float B, float zeit) { return B * std::pow(std::max(0.f, std::sin(kPi * clampf(u, 0, 1))), .72f) * (.84f + .22f * std::sin(u * 23 + zeit * .7f) * std::sin(u * 9.1f - zeit * .43f) + .10f * std::sin(u * 61 + zeit * 1.9f)); }
inline void spalt(Kit& k, float H, float B, float zeit, const RissTon& T, float hell = 1, const V3* auge = nullptr) { // auge: Blickpunkt in der Welt, damit man in die Tiefe sieht
	const float R = .055f * (auge && k.xf.toLocal(*auge).x < 0 ? -1.f : 1.f); const int n = 34; const Col tief = mix(T.zen, T.hor, .35f) * .55f, rand = T.naht * (1.25f * hell), weiss = mix(T.naht, hex(0xffffff), .6f) * (1.35f * hell); for (int i = 0; i < n; ++i) { const float u0 = float(i) / n, u1 = float(i + 1) / n, a0 = spaltBreite(u0, B, zeit), a1 = spaltBreite(u1, B, zeit), c0 = spaltBreite(u0, B, zeit + 9.f), c1 = spaltBreite(u1, B, zeit + 9.f), z0 = H * u0, z1 = H * u1, w0 = .035f + .055f * std::sin(kPi * u0), w1 = .035f + .055f * std::sin(kPi * u1); const float g = .75f + .5f * vnoise(u0 * 7, zeit * .35f, 5u);
		k.quad(Mat::Glow, {0, -c0, z0}, {0, a0, z0}, {0, a1, z1}, {0, -c1, z1}, tief * g, true); k.quad(Mat::Glow, {R, a0 - w0, z0}, {R, a0 + w0, z0}, {R, a1 + w1, z1}, {R, a1 - w1, z1}, i % 5 == 2 ? weiss : rand, true); k.quad(Mat::Glow, {R, -c0 - w0, z0}, {R, -c0 + w0, z0}, {R, -c1 + w1, z1}, {R, -c1 - w1, z1}, i % 7 == 3 ? weiss : rand, true); }
	if (auge) { // Hinter dem Rand geht es weit hinein: Ringe desselben Spalts in wachsender Tiefe, auf die Ebene des Rahmens geworfen und am Rand beschnitten, ganz hinten Licht
		const V3 e = k.xf.toLocal(*auge); const float vorn = e.x < 0 ? -1.f : 1.f, weg = std::max(.35f, std::fabs(e.x)); const int tiefen = 9; for (int l = 1; l <= tiefen; ++l) { const float q = float(l) / tiefen, D = 9.f * std::pow(q, 1.5f) + .12f * std::sin(zeit * .9f + float(l) * 1.7f), t = weg / (weg + D), x = vorn * (.003f + .0045f * float(l)), dreh = .16f * std::sin(zeit * .5f + float(l) * .9f) * q, eng = 1 - .30f * q; const Col ton = (l == tiefen ? mix(T.naht, hex(0xffffff), .55f) * 1.5f : mix(mix(tief, T.zen, .5f) * (.45f + .15f * float(l & 1)), T.naht * .85f, q * q)) * hell;
			V3 alt[2]; for (int i = 0; i <= 22; ++i) { const float u = float(i) / 22, zz = H * (.5f + (u - .5f) * eng), m = dreh * (zz - H * .5f); float z = clampf(e.z + (zz - e.z) * t, .03f, H - .03f); const float ya = e.y + (spaltBreite(u, B, zeit * 1.3f + float(l) * 3.1f) * eng + m - e.y) * t, yb = e.y + (-spaltBreite(u, B, zeit * 1.3f + 9.f + float(l) * 3.1f) * eng + m - e.y) * t, r = spaltBreite(z / H, B, zeit) * .97f, li = -spaltBreite(z / H, B, zeit + 9.f) * .97f; const V3 p[2] = {{x, clampf(yb, li, r), z}, {x, clampf(ya, li, r), z}}; if (i && z > alt[0].z + .001f && (p[1].y - p[0].y > .002f || alt[1].y - alt[0].y > .002f)) k.quad(Mat::Glow, alt[0], alt[1], p[1], p[0], ton * (.82f + .36f * vnoise(u * 6 + float(l) * 2.3f, zeit * .5f, 9u)), true); alt[0] = p[0]; alt[1] = p[1]; } }
	}
	for (int i = 0; i < 16; ++i) { const float u = .12f + .76f * hash2(i, 3, 7), q = (hash2(i, 5, 7) * 2 - 1) * .7f, f = .5f + .5f * std::sin(zeit * (1.2f + hash2(i, 1, 7)) + float(i)), b = spaltBreite(u, B, zeit) * q; const float s = .012f + .022f * hash2(i, 9, 7); k.quad(Mat::Glow, {R * 1.2f, b - s, H * u}, {R * 1.2f, b, H * u - s}, {R * 1.2f, b + s, H * u}, {R * 1.2f, b, H * u + s}, mix(T.zweit, hex(0xffffff), .5f) * (.3f + 1.1f * f), true); } // was drinnen glimmt
}
} // namespace aether::riss
