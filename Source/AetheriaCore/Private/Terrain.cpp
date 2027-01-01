#include <thread>
#include "Aether/Terrain.h"
#include "Aether/Outer.h"
#include "Aether/Hollow.h"
#include "Aether/Layout.h"
#include "Aether/Chute.h"
#include "Aether/Arena.h"
#include "Aether/Outland.h"
#include "Land/Land.h"

namespace aether {
using namespace layout;

static Polyline line(const char* id, std::initializer_list<PolyPt> ctrl, int sub = 6) {
	std::vector<PolyPt> c(ctrl); Polyline o; o.id = id;
	for (size_t k = 0; k + 1 < c.size(); ++k) {
		const PolyPt &a = c[k ? k - 1 : 0], &b = c[k], &d = c[k + 1], &e = c[std::min(k + 2, c.size() - 1)];
		for (int j = 0; j < sub; ++j) { const float t = float(j) / float(sub); V3 p = catmull(a.p, b.p, d.p, e.p, t); p.z = mix(b.p.z, d.p.z, t); o.pts.push_back({p, mix(b.w, d.w, t)}); }
	}
	o.pts.push_back(c.back()); return o;
}

PolyHit Terrain::nearest(const Polyline& l, float x, float y) {
	PolyHit r; float s = 0, b2 = 1e30f;
	for (size_t k = 0; k + 1 < l.pts.size(); ++k) {
		const V3 a = l.pts[k].p, b = l.pts[k + 1].p; const V2 ab{b.x - a.x, b.y - a.y}; const float L2 = std::max(1e-6f, dot(ab, ab));
		const float t = sat(((x - a.x) * ab.x + (y - a.y) * ab.y) / L2); const float dx = x - (a.x + ab.x * t), dy = y - (a.y + ab.y * t), d2 = dx * dx + dy * dy;
		if (const float d = d2 < b2 ? std::sqrt(d2) : r.d; d < r.d) { b2 = d2; r.d = d; r.p = mix(a, b, t); r.w = mix(l.pts[k].w, l.pts[k + 1].w, t); r.dir = norm(b - a); r.s = s + t * std::sqrt(L2); }
		s += std::sqrt(L2);
	}
	return r;
}

// Weghoehe: in Spitzkehren liegen zwei Schenkel nah beieinander. Gewichtet gemittelt entsteht eine Kehre statt einer Stufe.
static float trailZ(const Polyline& l, float x, float y) {
	float sw = 0, sz = 0; for (size_t k = 0; k + 1 < l.pts.size(); ++k) { const V3 a = l.pts[k].p, b = l.pts[k + 1].p; const float ux = b.x - a.x, uy = b.y - a.y, t = sat(((x - a.x) * ux + (y - a.y) * uy) / std::max(1e-6f, ux * ux + uy * uy)); const float d2 = sqr(x - a.x - ux * t) + sqr(y - a.y - uy * t); if (d2 > 60.f) continue; const float q = 1.f / (d2 + .25f), w = q * q * q; sw += w; sz += w * mix(a.z, b.z, t); }
	return sw > 0 ? sz / sw : 0;
}

bool Terrain::inVolume(float x, float y) { return x > kVolX0 && x < kVolX1 && y > kVolY0 && y < kVolY1; }

static float peak(float x, float y, V3 p, float slope, float flatR, float rough) {
	const float dx = x - p.x, dy = y - p.y; float d = std::sqrt(dx * dx + dy * dy);
	const float a = std::atan2(dy, dx); d *= 1.f + .16f * std::sin(a * 3 + p.x) + .09f * std::sin(a * 7 + p.y);
	d = std::max(0.f, d - flatR); return p.z - slope * d - rough * d * d * .004f;
}

struct Pad { V3 c; float hx, hy, blend; };
static const Pad kPads[] = {
	{{kMuehlHaus.x, kMuehlHaus.y, kMuehlHaus.z}, 4.7f, 3.4f, 3.f}, {kMill, 6.2f, 5.0f, 4.f}, {kStore, 5.6f, 4.6f, 4.f}, {kCarp, 6.4f, 5.4f, 4.f}, {kHome, 4.8f, 4.4f, 4.f}, {kPlot, 6.f, 6.f, 5.f},
	{kSquare, 8.f, 6.f, 6.f}, {kTestField, 6.f, 6.f, 5.f}, {{kTower.x, kTower.y, kTower.z}, 7.f, 7.f, 4.f},
	{{84.f, 24.f, 28.f}, 2.5f, 2.f, 3.f}, {kSummit, 3.f, 3.f, 3.f}, {kPeakN, 7.5f, 7.5f, 4.f}, {kPeakS, 7.5f, 7.5f, 4.f},
	{{12.6f, -12.6f, kPott.z}, 8.4f, 6.2f, 4.f}, {kClay, 1.5f, 1.1f, 1.8f}, {{kBath.x, kBath.y, kBath.z - .60f}, 5.1f, 4.1f, 3.f}, {kBeet, 3.9f, 2.7f, 3.f}, {{kKeller.x, kKeller.y, kKeller.z}, 2.1f, 3.1f, 1.6f}, {{kKeller.x, 46.7f, kKeller.z}, 1.7f, .9f, 2.2f}, {{kShaftC.x, kShaftC.y, kShaftTop}, 8.8f, 8.8f, 4.f},
};

// Form des Tals ohne Rand, Plaetze, Wege und Wasser. Gilt auch weit draussen: am alten Rand schreibt das neue Land sie weiter
struct Form { float H, mid, fine; };
static Form valleyForm(float x, float y, V2 axis) { // axis: geglaettete Talachse (Lage y, Wasserhoehe)
	const float side = y - axis.x, brd = std::fabs(side);
	const float broad = fbm(x * .012f, y * .012f, 3, 11), mid = fbm(x * .045f, y * .045f, 3, 12), fine = fbm(x * .21f, y * .21f, 2, 13);
	// Talsohle und Haenge
	const float valley = axis.y + 1.4f + .8f * smooth(4, 22, brd);
	const float flatW = side > 0 ? 40.f : 16.f;
	const float t = sat((std::fabs(side) - flatW) / 150.f);
	const float ridged = 1.f - std::fabs(fbm(x * .018f + 7.f, y * .018f, 3, 17)) * 2.6f; // Felsrippen
	float H = valley + 74.f * std::pow(t, 1.35f) * (1.f + .25f * broad) + mid * (1.f + 7.f * t) + fine * (.12f + .5f * t);
	H += 5.f * smooth(18, 60, side) * (1 - t) * .8f;
	H += 15.f * smooth(.15f, .6f, t) * std::max(0.f, ridged) * ridged;
	{ const float st = 9.f, f = H / st - std::floor(H / st); H += st * (smooth(.25f, .75f, f) - f) * .75f * smooth(.12f, .35f, t) * smooth(-.1f, .35f, broad + .3f * mid); }
	// Hochebene hinter der Felswand
	const float cx = 99.f + (15.f * fbm(y * .02f, 3.7f, 2, 21) + 7.f * fbm(y * .075f, 9.1f, 2, 22)) * smooth(9, 32, std::fabs(y)) + .0007f * y * y;
	const float plateau = 70.8f + .05f * (x - 100.f) + 2.4f * mid + .3f * fine + 9.f * broad * smooth(20, 70, std::fabs(y - 15.f));
	const float cliff = smooth(cx - 3.5f, cx + 3.5f, x + 1.3f * fine);
	const float cliffW = 1.f - smooth(85, 135, std::fabs(y));
	const float ramp = smooth(cx - 45.f, cx + 25.f, x);
	H = mix(H, std::max(H, plateau), mix(ramp, cliff, cliffW));
	// Gipfel
	const float r = 1.f + .35f * mid;
	H = std::max(H, peak(x, y, kTower, 1.05f * r, 8.f, .35f) + fine * 1.2f);
	H = std::max(H, peak(x, y, kSummit, 1.0f * r, 3.f, .15f) + fine * 2.f + mid * 2.f);
	H = std::max(H, peak(x, y, kPeakN, .85f * r, 11.f, .1f) + fine * 1.4f);
	H = std::max(H, peak(x, y, kPeakS, .85f * r, 11.f, .1f) + fine * 1.4f);
	return {H, mid, fine};
}
static V2 axisIn(const std::vector<V2>& tab, float x) { const float g = clampf((x + Terrain::kHalf) / 4.f, 0.f, float(tab.size()) - 1.001f); const size_t k = size_t(g); return tab[k] + (tab[k + 1] - tab[k]) * (g - float(k)); }
static float rimR(float ang, float mid) { return kWorldR + 10.f * std::sin(ang * 5 + 1) + 7.f * std::sin(ang * 11) + 6.f * mid; } // alter Inselrand
float Terrain::rim(float ang) { float r = kWorldR; for (int i = 0; i < 3; ++i) r = rimR(ang, fbm(std::cos(ang) * r * .045f, std::sin(ang) * r * .045f, 3, 12)); return r; }

float Terrain::heightFn(float x, float y, Col* m, float* old) const {
	const Form form = valleyForm(x, y, valleyAxis(x)); float H = form.H; const float mid = form.mid, fine = form.fine;
	// Bauplaetze
	float pathMask = 0;
	{ // Untere Muehle: flache Scheibe vor der Ruine, der Hang bleibt als Boeschung stehen
		const float d = len(V2{x - kMuehlX, y - kMuehlY}); if (d < kMuehlR + 14) { H = mix(H, kMuehlZ + .10f * fine, 1.f - smooth(kMuehlR - .5f, kMuehlR + 9.5f, d)); pathMask = std::max(pathMask, (.92f + .3f * fine) * (1.f - smooth(kMuehlR - 6.f, kMuehlR + 1.2f, d + 2.2f * fine))); }
		const float hx = std::fabs(x - kMuehlHaus.x), hy = std::fabs(y - kMuehlHaus.y); if (hx < 7 && hy < 6) pathMask = std::max(pathMask, 1.f - smooth(0, 1.6f, std::max(hx - 4.4f, hy - 3.4f) + .4f * fine)); }
	for (const Pad& p : kPads) {
		const float dx = std::max(0.f, std::fabs(x - p.c.x) - p.hx), dy = std::max(0.f, std::fabs(y - p.c.y) - p.hy);
		const float w = 1.f - smooth(0, p.blend, std::sqrt(dx * dx + dy * dy)); H = mix(H, p.c.z, w);
	}
	// Wege
	const uint32_t near = waysAt(x, y); // was zu weit weg ist, aendert hier nichts
	for (size_t k = 0; k < trails.size(); ++k) {
		if (!(near >> k & 1)) continue; const Polyline& l = trails[k]; const PolyHit q = nearest(l, x, y); const float w = 1.f - smooth(q.w, q.w + 3.2f, q.d); if (w > 0) H = mix(H, trailZ(l, x, y), w);
		pathMask = std::max(pathMask, 1.f - smooth(q.w * .55f, q.w * 1.15f, q.d + .35f * fine));
	}
	{ const float d = len(V2{x - kSquare.x, y - kSquare.y}); pathMask = std::max(pathMask, 1.f - smooth(5.5f, 7.5f, d + fine)); }
	// Bachbetten und Becken
	float wet = 0;
	for (size_t k = 0; k < streams.size(); ++k) {
		if (!(near >> (size_t(kStreamBit) + k) & 1)) continue; const Polyline& l = streams[k]; const PolyHit q = nearest(l, x, y); const float bed = q.p.z - .25f - .75f * sat(1.f - sqr(q.d / (q.w + .01f)));
		const float w = 1.f - smooth(q.w, q.w + 2.4f, q.d); H = mix(H, std::min(H, bed), w); wet = std::max(wet, 1.f - smooth(q.w, q.w + 1.2f, q.d));
	}
	auto basin = [&](V3 c, float R, float depth) {
		const float a = std::atan2(y - c.y, x - c.x), d = len(V2{x - c.x, y - c.y}) / (R * (1 + .08f * std::sin(a * 3 + 1) + .05f * std::sin(a * 5)));
		const float bed = c.z - .3f - depth * (1 - smooth(.15f, 1.f, d)); H = mix(H, std::min(H, bed), 1.f - smooth(1.f, 1.22f, d)); wet = std::max(wet, 1.f - smooth(1.f, 1.12f, d));
	};
	basin(kPool, 9.5f, 4.2f); basin(kLake, kLakeR, 7.f);
	if (x > 15 && x < 62 && y < -8 && y > -32) { // Toepferweiher: unten ein flacher Damm, oben ausgehoben; davor der Graben, in dem die Talrutsche auslaeuft
		const float d = pondRim(x, y); H = mix(H, std::max(H, kPond.z + .16f), 1.f - smooth(1.22f, 1.85f, d)); H = mix(H, std::min(H, kPond.z - .28f - 2.3f * (1 - smooth(.12f, 1.f, d))), 1.f - smooth(1.f, 1.18f, d)); wet = std::max(wet, 1.f - smooth(1.f, 1.12f, d));
		const V3 tr = chuteTrench(x, y); if (tr.y < 5) H = mix(H, std::min(H, tr.x), 1.f - smooth(1.f, 4.4f, tr.y));
	}
	if (near >> kCanalBit & 1) { // Trasse des Holzkanals frei halten
		const PolyHit q = nearest(canalLine, x, y); if (x < 97.f) H = mix(H, std::min(H, q.p.z - .7f), 1.f - smooth(.9f, 3.f, q.d));
	}
	// Unter den Haeusern liegt das Erdreich tiefer als die Dielen, sonst flimmert Wiese durch den Boden
	static const Pad kCellar[] = {{kMill, kMillHX, kMillHY, 0}, {kStore, 4.5f, 3.5f, 0}, {kCarp, 5.f, 4.f, 0}, {kHome, 3.8f, 3.3f, 0}, {kTower, 3.1f, 3.1f, 0}, {kPeakN, 4.3f, 4.3f, 0}, {kPeakS, 4.6f, 4.6f, 0}, {kPott, 5.f, 4.f, 0}, {kKeller, 1.9f, 3.f, 0}};
	for (const Pad& p : kCellar) { const float in = std::min(p.hx - std::fabs(x - p.c.x), p.hy - std::fabs(y - p.c.y)); if (in > -.6f) H = mix(H, std::min(H, p.c.z - .22f), smooth(-.6f, .7f, in)); }
	// Alter Inselrand: frueher Abbruch ins Wolkenmeer (*old), heute geht das Land weiter. Vor +-320 m gilt schon allein outland, sonst risse die Naht
	const float R = rimR(std::atan2(y, x), mid), rr = std::sqrt(x * x + y * y);
	const float off = smooth(R - 6.f, R + 26.f, rr); if (old) *old = mix(H, -75.f, off);
	if (off > 0) H = mix(H, outland(x, y), smooth(R - 6.f, std::min(R + 26.f, 318.f), rr));
	if (m) { m->g = pathMask * (1 - off); m->b = smooth(108, 128, H + 8 * mid); m->r = wet; }
	return H;
}

V2 Terrain::valleyAxis(float x) const {
	return axisIn(axisTab, x);
}

float Terrain::rawHeight(float x, float y) const { return heightFn(x, y, nullptr, nullptr); }
static Polyline millBrook() { return line("muehlbach", {{{94, 0, 22}, 3.f}, {{78, -1, 21.95f}, 3.4f}, {{60, -5, 21.3f}, 2.6f}, {{42, 2, 20.6f}, 2.4f}, {{24, 5, 19.8f}, 2.5f}, {{2, 1, 18.9f}, 2.5f}, {{-25, -6, 17.6f}, 2.8f}, {{-60, -2, 15.6f}, 3.f}, {{-100, -14, 12.f}, 3.4f}, {{-150, -8, 7.f}, 3.8f}, {{-205, -20, .5f}, 4.f}, {{-255, -16, -5.f}, 4.6f}, {{-316, -20, -50.f}, 5.f}}); }
static std::vector<V2> axisOf(const Polyline& brook) { // Talachse: Bachverlauf nach x abgetastet, dann geglaettet
	std::vector<V2> raw; const auto& b = brook.pts;
	for (int k = 0; k <= 160; ++k) {
		const float x = float(k) * 4.f - Terrain::kHalf; V2 r{b.front().p.y, b.front().p.z};
		if (x < b.back().p.x) r = {b.back().p.y, -5.f};
		else for (size_t j = 0; j + 1 < b.size(); ++j) if (x <= b[j].p.x && x > b[j + 1].p.x) { const float t = (b[j].p.x - x) / (b[j].p.x - b[j + 1].p.x); r = {mix(b[j].p.y, b[j + 1].p.y, t), std::max(-6.f, mix(b[j].p.z, b[j + 1].p.z, t))}; }
		raw.push_back(r);
	}
	for (int it = 0; it < 6; ++it) { const std::vector<V2> o = raw; for (size_t k = 1; k + 1 < o.size(); ++k) raw[k] = (o[k - 1] + o[k] * 2.f + o[k + 1]) * .25f; }
	return raw;
}
float Terrain::natural(float x, float y) { static const std::vector<V2> tab = axisOf(millBrook()); return valleyForm(x, y, axisIn(tab, x)).H; }

void Terrain::markStreams() { // grobes Raster: nur in der Naehe eines Bachs muss waterAt den Lauf absuchen (Figuren fragen in jedem Teilschritt)
	wetMap.assign(size_t(kWetN * kWetN), 0); for (const Polyline& l : streams) { float w = 0; for (const PolyPt& p : l.pts) w = std::max(w, p.w); const float R = w + .55f; for (size_t k = 0; k + 1 < l.pts.size(); ++k) { const V3 a = l.pts[k].p, b = l.pts[k + 1].p; auto c = [&](float v) { return std::clamp(int((v + kHalf) / kWetCell), 0, kWetN - 1); }; for (int j = c(std::min(a.y, b.y) - R); j <= c(std::max(a.y, b.y) + R); ++j) for (int i = c(std::min(a.x, b.x) - R); i <= c(std::max(a.x, b.x) + R); ++i) wetMap[size_t(j * kWetN + i)] = 1; } }
}
void Terrain::markWays() { // dasselbe Raster fuer den Weltbau: jeder Punkt des Bodens und jede Pflanze fragt sonst alle Wege ab
	if (trails.size() > size_t(kStreamBit) || streams.size() > size_t(kCanalBit - kStreamBit)) { wayMap.clear(); return; } wayMap.assign(size_t(kWetN * kWetN), 0);
	auto mark = [&](const Polyline& l, int bit) { float w = 0; for (const PolyPt& p : l.pts) w = std::max(w, p.w); const float R = w + kWayReach + .01f; auto c = [&](float v) { return std::clamp(int((v + kHalf) / kWetCell), 0, kWetN - 1); }; for (size_t k = 0; k + 1 < l.pts.size(); ++k) { const V3 a = l.pts[k].p, b = l.pts[k + 1].p; for (int j = c(std::min(a.y, b.y) - R); j <= c(std::max(a.y, b.y) + R); ++j) for (int i = c(std::min(a.x, b.x) - R); i <= c(std::max(a.x, b.x) + R); ++i) wayMap[size_t(j * kWetN + i)] |= 1u << bit; } };
	for (size_t k = 0; k < trails.size(); ++k) mark(trails[k], int(k)); for (size_t k = 0; k < streams.size(); ++k) mark(streams[k], kStreamBit + int(k)); mark(canalLine, kCanalBit);
}
void Terrain::generate() {
	streams = {
		millBrook(),
		line("hochbach", {{{168, 32, 72.4f}, 2.6f}, {{150, 22, 72.f}, 2.4f}, {{128, 6, 71.2f}, 2.2f}, {{112, 1, 70.6f}, 2.4f}, {{99, 0, 70.2f}, 2.6f}}),
		line("ablauf", {{{29.5f, 19.8f, 21.75f}, .9f}, {{26, 15, 21.2f}, .9f}, {{23, 8.5f, 20.f}, 1.1f}, {{20, 5.5f, 19.65f}, 1.3f}}),
	};
	markStreams();
	canalLine = line("kanal", {{{113, 15.6f, 27.95f}, .3f}, {{94, 19.6f, 27.9f}, .3f}, {{86, 20.5f, 27.8f}, .3f}, {{74, 20.2f, 27.58f}, .3f}, {{58, 19.7f, 27.25f}, .3f}, {{44, 19.85f, 26.98f}, .3f}, {{36, 19.85f, 26.8f}, .3f}, {{29.3f, 19.85f, 26.68f}, .3f}}, 4);
	trails = {
		line("dorfstrasse", {{{34.2f, 27, 22.6f}, 1.3f}, {{35.5f, 18.5f, 22.4f}, 1.2f}, {{31, 14, 22.1f}, 1.2f}, {{25, 13, 21.95f}, 1.2f}, {{18, 17, 22.f}, 1.2f}, {{4, 21, 21.9f}, 1.6f}, {{-10, 20, 21.4f}, 1.4f}, {{-26, 20, 20.9f}, 1.3f}, {{-37, 24, 20.6f}, 1.3f}}),
		line("talweg", {{{-26, 20, 20.9f}, 1.2f}, {{-25.8f, 16, 20.5f}, 1.1f}, {{-31, 13.6f, 20.f}, 1.2f}, {{-42, 14.6f, 19.3f}, 1.2f}, {{-55, 15.8f, 18.2f}, 1.2f}, {{-70, 14, 16.4f}, 1.2f}, {{-84, 10.5f, 15.1f}, 1.2f}, {{-94.5f, 9.5f, 14.3f}, 1.2f}}),
		line("lagerweg", {{{4, 24, 21.9f}, 1.2f}, {{3, 32.2f, 22.2f}, 1.3f}}, 3),
		line("hausweg", {{{4, 24, 21.9f}, 1.f}, {{-5, 32, 22.4f}, 1.f}, {{-9, 43, 23.8f}, 1.f}, {{-4, 52.8f, 25.6f}, 1.1f}}),
		line("bauweg", {{{-9, 43, 23.8f}, 1.f}, {{-16, 46, 24.1f}, 1.f}, {{-22, 50, 24.2f}, 1.f}}, 4),
		line("wasserfallweg", {{{35.5f, 18.5f, 22.4f}, 1.2f}, {{46, 19, 23.2f}, 1.1f}, {{60, 23, 25.f}, 1.1f}, {{73, 27, 27.2f}, 1.1f}, {{84, 24, 28.f}, 1.3f}}),
		line("uferweg", {{{46, 19, 23.2f}, .9f}, {{58, 12, 22.7f}, .9f}, {{70, 10, 22.6f}, .9f}, {{76, 9, 22.5f}, .9f}}),
		line("suedweg", {{{4, 21, 21.9f}, 1.3f}, {{2, 11, 20.9f}, 1.2f}, {{1, 5.5f, 20.6f}, 1.2f}, {{0, -4, 20.6f}, 1.2f}, {{8, -26, 23.5f}, 1.2f}, {{38, -46, 31.f}, 1.2f}, {{70, -50, 40.f}, 1.2f}, {{82, -62, 45.f}, 1.2f}, {{66, -78, 51.f}, 1.2f}, {{84, -92, 59.f}, 1.2f}, {{108, -84, 67.f}, 1.2f}, {{124, -66, 71.f}, 1.3f}}),
		line("turmpfad", {{{124, -66, 71.f}, 1.3f}, {{142, -84, 80.f}, 1.2f}, {{168, -86, 90.f}, 1.2f}, {{192, -100, 100.f}, 1.2f}, {{194, -126, 109.f}, 1.2f}, {{178, -148, 117.f}, 1.2f}, {{158, -146, 122.f}, 1.2f}, {{154, -134, 125.6f}, 1.2f}, {{158, -127, 126.f}, 1.3f}}),
		line("nordweg", {{{-26, 20, 20.9f}, 1.2f}, {{-29.5f, 27, 21.f}, 1.1f}, {{-31, 36, 21.7f}, 1.1f}, {{-38, 45, 23.2f}, 1.1f}, {{-48, 54, 25.8f}, 1.1f}, {{-59, 67, 29.3f}, 1.1f}, {{-72, 75, 33.3f}, 1.1f}, {{-85, 79, 37.2f}, 1.2f}, {{-75, 90, 41.f}, 1.1f}, {{-62, 102, 45.4f}, 1.2f}, {{-74, 111, 49.f}, 1.2f}, {{-62, 122, 53.4f}, 1.2f}, {{-76, 133, 58.f}, 1.2f}, {{-67, 144, 62.1f}, 1.2f}, {{-79, 144, 65.f}, 1.1f}, {{-91, 133, 68.8f}, 1.1f}, {{-103, 137, 72.6f}, 1.2f}, {{-93, 148, 76.6f}, 1.2f}, {{-104, 158, 80.5f}, 1.2f}, {{-105, 171, 84.f}, 1.1f}, {{-106, 183, 87.5f}, 1.2f}, {{-93, 178, 91.5f}, 1.1f}, {{-81, 171, 95.4f}, 1.1f}, {{-68, 172, 99.2f}, 1.2f}, {{-62, 181, 102.8f}, 1.2f}, {{-70, 187, 104.f}, 1.3f}}),
		line("suedpfad", {{{27, -39, 28.3f}, 1.2f}, {{16, -50, 32.2f}, 1.2f}, {{4, -54, 35.1f}, 1.1f}, {{0, -64, 38.f}, 1.1f}, {{-9, -75, 41.4f}, 1.2f}, {{3, -78, 45.f}, 1.1f}, {{12, -85, 48.6f}, 1.2f}, {{0, -92, 52.2f}, 1.1f}, {{-9, -102, 55.8f}, 1.1f}, {{-16, -114, 59.6f}, 1.1f}, {{-27, -120, 63.f}, 1.1f}, {{-39, -118, 66.4f}, 1.2f}, {{-35, -130, 69.8f}, 1.2f}, {{-47, -136, 73.f}, 1.1f}, {{-49, -147, 75.6f}, 1.1f}, {{-57, -158, 78.6f}, 1.1f}, {{-56, -171, 81.8f}, 1.1f}, {{-58, -183, 85.2f}, 1.2f}, {{-69, -172, 89.6f}, 1.2f}, {{-81, -169, 93.f}, 1.1f}, {{-94, -174, 96.4f}, 1.2f}, {{-88, -181.5f, 98.f}, 1.3f}}),
		line("toepferweg", {{{2.f, -13.8f, 21.95f}, .9f}, {{4.8f, -13.7f, 21.55f}, .9f}, {{8.7f, -12.f, 21.5f}, .9f}, {{9.f, -8.4f, 21.45f}, .7f}, {{11.f, -5.6f, 20.75f}, .7f}, {{12.8f, -3.4f, 19.95f}, .7f}}),
		line("feldweg", {{{3.9f, 32.f, 22.2f}, .9f}, {{9.2f, 33.6f, 22.4f}, .8f}, {{12.f, 35.8f, 23.f}, .8f}, {{14.3f, 38.6f, 23.35f}, .8f}}),
		line("gartenweg", {{{-6.6f, 47.6f, 24.7f}, .9f}, {{-2.f, 47.3f, 24.95f}, .9f}, {{2.5f, 46.4f, 25.2f}, .9f}, {{5.5f, 46.3f, 25.3f}, .9f}, {{9.4f, 47.2f, 25.5f}, .8f}}),
		line("stollenweg", {{{9.f, -8.4f, 21.45f}, .7f}, {{13.f, -7.9f, 21.45f}, .7f}, {{18.5f, -7.7f, 21.5f}, .7f}, {{28.f, -8.5f, 21.5f}, .8f}, {{42.f, -12.5f, 22.6f}, .9f}, {{58.f, -15.f, 23.1f}, .9f}, {{74.f, -18.5f, 23.6f}, .9f}, {{88.f, -18.6f, 24.f}, .9f}, {{95.f, -17.2f, 23.75f}, 1.f}, {{99.f, -17.f, kAdZ}, 1.1f}}),
		line("schachtweg", {{{137.4f, -17.5f, kShaftTop}, 1.f}, {{141.5f, -18.3f, 72.1f}, .9f}, {{145.4f, -19.6f, 72.95f}, .9f}}, 4),
		line("muehlweg", {{{-101.6f, 3.6f, 13.95f}, .9f}, {{-102.4f, .2f, 13.6f}, .9f}, {{-105.2f, -3.f, 13.1f}, .95f}, {{-111.f, -3.6f, 12.55f}, 1.f}, {{-117.5f, -.4f, 11.95f}, 1.f}, {{-124.5f, 6.2f, 11.3f}, 1.f}, {{-130.5f, 13.4f, 10.3f}, 1.f}, {{-136.4f, 18.6f, 9.05f}, 1.1f}}),
		line("muehlgasse", {{{-156.2f, -.4f, 8.95f}, 1.f}, {{-159.6f, -2.8f, 7.7f}, .95f}, {{-163.4f, -3.9f, 6.65f}, .9f}, {{-167.2f, -4.f, 6.35f}, .9f}}, 4),
		line("seeweg", {{{124, -66, 71.f}, 1.2f}, {{136, -40, 72.f}, 1.1f}, {{150, -10, 73.4f}, 1.1f}, {{168, 8, 74.f}, 1.1f}}),
	};
	axisTab = axisOf(streams[0]); markWays();
	const size_t W = N + 1; h.resize(W * W); nrm.resize(W * W); mask.resize(W * W); std::vector<float> was(W * W); // was: Hoehe mit dem alten Abbruch
	auto rows = [&](int y0, int y1) { for (int y = y0; y < y1; ++y) for (int x = 0; x <= N; ++x) { Col m{0, 0, 0, 1}; const size_t k = size_t(y) * W + size_t(x); h[k] = heightFn(float(x) * kCell - kHalf, float(y) * kCell - kHalf, &m, &was[k]); mask[k] = m; } };
#if defined(__EMSCRIPTEN__) && !defined(__EMSCRIPTEN_PTHREADS__)
	rows(0, N + 1);
#else
	{ const int n = std::clamp(int(std::thread::hardware_concurrency()), 1, 8); std::vector<std::thread> t; for (int i = 1; i < n; ++i) t.emplace_back(rows, (N + 1) * i / n, (N + 1) * (i + 1) / n); rows(0, (N + 1) / n); for (std::thread& q : t) q.join(); } // jede Zeile ist unabhaengig, das Ergebnis immer gleich
#endif
	for (int k = 1; k < N; k += 2) for (int e : {0, N}) { h[size_t(e) * W + size_t(k)] = (at(k - 1, e) + at(k + 1, e)) * .5f; h[size_t(k) * W + size_t(e)] = (at(e, k - 1) + at(e, k + 1)) * .5f; } // aussen schliesst das Netz mit doppelter Zelle an: keine Ritzen
	auto face = [&](const std::vector<float>& f, int x, int y, V3& nn, Col& m) { // Normale und fertige Maske einer Ecke
		auto H = [&](int i, int j) { return f[size_t(std::clamp(j, 0, N)) * W + size_t(std::clamp(i, 0, N))]; }; const float c = H(x, y);
		nn = norm({H(x - 1, y) - H(x + 1, y), H(x, y - 1) - H(x, y + 1), 2 * kCell});
		float occ = 0; for (int r = 1; r <= 4; r *= 2) occ += std::max(0.f, (H(x - r, y) + H(x + r, y) + H(x, y - r) + H(x, y + r)) * .25f - c) / float(r);
		const float wet = m.r; m.a = clampf(1.f - occ * .28f, .45f, 1.f); m.r = std::max(1.f - smooth(.64f, .80f, nn.z), wet * .8f); m.g *= 1.f - wet;
	};
	rimCells.clear();
	for (int y = 0; y <= N; ++y) for (int x = 0; x <= N; ++x) {
		const size_t k = size_t(y) * W + size_t(x); const float r = std::sqrt(sqr(float(x) * kCell - kHalf) + sqr(float(y) * kCell - kHalf));
		if (r > 248 && r < 288) { RimCell q{uint32_t(k), was[k], {}, mask[k]}; face(was, x, y, q.n, q.m); rimCells.push_back(q); }
		face(h, x, y, nrm[k], mask[k]);
	}
}
Terrain Terrain::rimmed() const { Terrain t = *this; for (const RimCell& c : rimCells) { t.h[c.k] = c.h; t.nrm[c.k] = c.n; t.mask[c.k] = c.m; } t.rimCells.clear(); return t; }

float Terrain::height(float x, float y) const {
	if (outerAt(x, y)) return landGround(x, y);
	const float gx = clampf((x + kHalf) / kCell, 0, float(N) - .001f), gy = clampf((y + kHalf) / kCell, 0, float(N) - .001f);
	const int ix = int(gx), iy = int(gy); const float u = gx - float(ix), v = gy - float(iy);
	const float a = at(ix, iy), b = at(ix + 1, iy), c = at(ix + 1, iy + 1), d = at(ix, iy + 1);
	return u > v ? a + (b - a) * u + (c - b) * v : a + (c - d) * u + (d - a) * v;
}
V3 Terrain::normal(float x, float y) const {
	if (outerAt(x, y)) return landNormal(x, y);
	const float gx = clampf((x + kHalf) / kCell, 0, float(N) - .001f), gy = clampf((y + kHalf) / kCell, 0, float(N) - .001f);
	const int ix = int(gx), iy = int(gy); const float u = gx - float(ix), v = gy - float(iy); const size_t W = N + 1; const size_t k = size_t(iy) * W + size_t(ix);
	return norm(mix(mix(nrm[k], nrm[k + 1], u), mix(nrm[k + W], nrm[k + W + 1], u), v));
}

bool Terrain::cellVisible(int cx, int cy) const {
	const float x = (float(cx) + .5f) * kCell - kHalf, y = (float(cy) + .5f) * kCell - kHalf;
	return !(x > kVolX0 + kCell && x < kVolX1 - kCell && y > kVolY0 + kCell && y < kVolY1 - kCell);
}

void Terrain::chunk(int cx, int cy, int size, Mesh& o) const {
	// Wo schon das naechste Land beginnt, traegt auch das Tal dessen Boden (land::skin), und die neuen Wege laufen im alten Tal weiter: sonst brechen Boden und Weg bei 320 m an einer geraden Linie ab.
	// Beide Fassungen gleichen sich, wo der Anteil des Tals 1 ist, genau dort wechseln die Zellen
	const size_t W = N + 1; const uint32_t w = uint32_t(size) + 1; const uint32_t erste = uint32_t(o.v.size()); std::vector<uint8_t> da(size_t(w) * w, 0); bool rand = false;
	for (int y = 0; y <= size; ++y) for (int x = 0; x <= size; ++x) {
		const int ix = cx * size + x, iy = cy * size + y; const size_t k = size_t(iy) * W + size_t(ix); const V3 p{float(ix) * kCell - kHalf, float(iy) * kCell - kHalf, h[k]}; Col c = mask[k];
		if (sqr(p.x) + sqr(p.y) > sqr(150.f)) { c.g = std::max(c.g, (1.f - smooth(-.6f, .6f, land::wayEdge(p.x, p.y))) * (1.f - c.r)); float m[kLands]; landMix(p.x, p.y, m); if (m[0] < .999f) { da[size_t(y) * w + size_t(x)] = 1; rand = true; } }
		o.add({p, nrm[k], p.x, p.y, c});
	}
	std::vector<uint32_t> neu(rand ? size_t(w) * w : 0, ~0u); auto ecke = [&](uint32_t i, bool drueben) { if (!drueben) return i; uint32_t& n = neu[i]; if (n == ~0u) { Vertex v = o.v[size_t(erste) + i]; if (const float q = 1.f - smooth(0.f, 12.f, kHalf - std::max(std::fabs(v.p.x), std::fabs(v.p.y))); q > 0) v.n = norm(mix(v.n, land::netzNormale(v.p.x, v.p.y), q)); /* am Rand kennt das Tal nur eine Seite, die Farbe haengt aber am Gefaelle: dort gilt die Neigung des Landes */ land::skin(v); n = uint32_t(o.v.size()) - erste; o.v.push_back(v); } return n; };
	for (int y = 0; y < size; ++y) for (int x = 0; x < size; ++x) {
		if (!cellVisible(cx * size + x, cy * size + y)) continue;
		const uint32_t s = uint32_t(y) * w + uint32_t(x); const bool l = rand && (da[s] || da[s + 1] || da[s + w] || da[s + w + 1]); const uint32_t a = erste + ecke(s, l), b = erste + ecke(s + 1, l), c = erste + ecke(s + w + 1, l), d = erste + ecke(s + w, l); o.tri(a, b, c); o.tri(a, c, d);
	}
}

static float smin(float a, float b, float k) { const float q = std::max(k - std::fabs(a - b), 0.f) / k; return std::min(a, b) - q * q * k * .25f; }

float Terrain::density(V3 p) const {
	const float H = height(p.x, p.y); const V3 n = normal(p.x, p.y);
	float d = (p.z - H) * std::max(.12f, n.z);
	const float edge = std::min(std::min(p.x - kVolX0, kVolX1 - p.x), std::min(p.y - kVolY0, kVolY1 - p.y)); const float in = smooth(1.5f, 7.f, edge);
	if (in <= 0) return p.z - H;
	d = mix(p.z - H, d, in);
	// Gebankter Fels mit Griffen und Simsen
	const float steep = 1.f - smooth(.35f, .75f, n.z);
	const float strata = std::sin(p.z * 1.05f + 2.2f * vnoise(p.x * .08f, p.y * .08f, 31)) * .5f + .5f;
	d += in * steep * (2.6f * (vnoise3({p.x * .09f, p.y * .13f, p.z * .05f}, 40) - .5f) * smooth(6.f, 13.f, std::fabs(p.y - 2.f)) + 1.1f * (vnoise3({p.x * .22f, p.y * .22f, p.z * .3f}, 41) - .5f) * 2.f + .8f * strata * strata);
	// Ueberhang, von dem das Wasser frei faellt
	const float face = 99.6f - 5.4f * smooth(52, 66, p.z); const float gate = 1.f - smooth(7.f, 13.f, std::fabs(p.y));
	const float lip = std::max(std::max(face - p.x, p.z - (70.2f - .9f * (1.f - smooth(1.6f, 3.f, std::fabs(p.y))) + 1.1f * smooth(2.2f, 5.f, std::fabs(p.y)))), 21.f - p.z);
	const float wallN = .7f * (vnoise3(p * .35f, 43) - .5f);
	d = mix(d, std::max(d, face - p.x + wallN), gate * in * smooth(20.f, 23.f, p.z) * (1.f - smooth(66, 69, p.z)));
	d = mix(d, smin(d, lip + wallN * .6f, 1.2f), gate * in * smooth(50, 56, p.z));
	// Sims hinter dem Wasserfall
	{ const V3 q{std::fabs(p.x - 98.6f) - 3.1f, std::fabs(p.y - 2.f) - 6.5f, std::fabs(p.z - 26.f) - 2.f}; const float b = len(vmax(q, {})) + std::min(std::max(q.x, std::max(q.y, q.z)), 0.f); d = smin(d, b + .25f * wallN * smooth(27.7f, 27.f, p.z), .4f); }
	// Hohlraeume: Eingang, Halle, Wassertunnel; Boden jeweils eben
	const float nz = .9f * (vnoise3(p * .42f, 47) - .5f);
	auto capsule = [&](V3 a, V3 b, float r) { const V3 ab = b - a; const float t = sat(dot(p - a, ab) / dot(ab, ab)); return len(p - (a + ab * t)) - r; };
	const V3 e{(p.x - 121.f) / 11.f, (p.y - 5.f) / 10.f, (p.z - 30.f) / 7.6f};
	float cave = (len(e) - 1.f) * 7.6f + nz;
	cave = smin(cave, capsule({96.f, 1.f, 29.7f}, {114.f, 3.f, 29.8f}, 2.5f) + nz * .7f, 1.5f);
	float tun = capsule({95.f, 18.5f, 29.3f}, {114.f, 14.5f, 29.4f}, 1.95f) + nz * .35f;
	cave = std::max(smin(cave, tun, .8f), 28.f - p.z);
	d = std::max(d, -cave);
	if (p.x > 105.f && p.y > 6.f) d = std::max(d, hollowField(p)); // Kristallkammer und Schlund
	// Kanal im Boden: Quellteich in der Halle, Rinne durch den Tunnel
	const float ch = std::max(capsule({94.f, 19.6f, 27.95f}, {113.f, 15.6f, 28.05f}, .62f), p.z - 28.3f);
	const V3 pe{(p.x - 121.5f) / 5.2f, (p.y - 10.5f) / 3.6f, (p.z - 28.f) / 2.6f}; const float pond = (len(pe) - 1.f) * 2.6f;
	const float link = capsule({112.f, 15.8f, 28.05f}, {118.f, 12.5f, 28.05f}, .62f);
	d = std::max(d, -std::min(ch, std::min(pond, link)));
	// Saeumerstollen: Gang, Seilkammer mit Kluft, Gang zur Wetterschleuse, Treppenschacht
	if (p.y < -5.f && p.x > 94.f) {
		const float nw = .8f * (vnoise3(p * .55f, 49) - .5f); const V3 eh{(p.x - kAdHall.x) / 9.5f, (p.y - kAdHall.y) / 8.6f, (p.z - 27.2f) / 8.f};
		float a = capsule({95.f, -17.f, 24.95f}, {106.f, -17.3f, 25.f}, 1.7f) + nw * .3f; a = std::min(a, capsule({101.4f, -17.1f, 25.1f}, {103.4f, -17.1f, 25.1f}, 2.05f) + nw * .3f); a = smin(a, (len(eh) - 1.f) * 8.f + nw, 1.2f); a = std::min(a, capsule({118.f, -17.5f, 24.9f}, {125.f, -17.5f, 24.9f}, 1.6f) + nw * .12f);
		const float shaft = distXY(p, kShaftC) - kShaftR + nw * .25f; a = std::max(std::min(a, shaft), kAdZ - p.z);
		const V3 q{std::fabs(p.x - (kRiftW + kRiftE) * .5f) - (kRiftE - kRiftW) * .5f, std::fabs(p.y - kAdHall.y) - 7.4f, std::fabs(p.z - 20.f) - 4.4f}; const float rift = len(vmax(q, {})) + std::min(std::max(q.x, std::max(q.y, q.z)), 0.f) + nw * .5f * smooth(kAdZ - .4f, kAdZ - 2.f, p.z);
		if (p.x < 108.f) d = std::min(d, p.z - kAdZ + 3.f * smooth(2.6f, 5.f, std::fabs(p.y + 17.f)) + 3.f * smooth(99.6f, 98.2f, p.x)); // Felsfuss unter dem Gang schliessen, sonst reisst das Felsrauschen dort einen Spalt auf
		d = std::max(d, -std::min(a, rift));
	}
	return d;
}

void Terrain::volume(Geo& out) const {
	const float c = kCell * .5f; const int nx = int(std::lround((kVolX1 - kVolX0) / c)), ny = int(std::lround((kVolY1 - kVolY0) / c));
	const float z0 = 12.f, z1 = 92.f; const int nz = int(std::lround((z1 - z0) / c));
	const size_t sx = size_t(nx) + 1, sy = size_t(ny) + 1, sz = size_t(nz) + 1;
	std::vector<float> D(sx * sy * sz); auto id = [&](int x, int y, int z) { return (size_t(z) * sy + size_t(y)) * sx + size_t(x); };
	auto P = [&](float x, float y, float z) { return V3{kVolX0 + x * c, kVolY0 + y * c, z0 + z * c}; };
	for (int z = 0; z <= nz; ++z) for (int y = 0; y <= ny; ++y) for (int x = 0; x <= nx; ++x) {
		const V3 p = P(float(x), float(y), float(z)); const float H = height(p.x, p.y);
		D[id(x, y, z)] = (p.z > H + 14.f && p.z > 72.f) ? 5.f : density(p);
	}
	// Surface Nets
	Mesh& M = out[Mat::Rock]; std::vector<int32_t> vi(sx * sy * sz, -1);
	for (int z = 0; z < nz; ++z) for (int y = 0; y < ny; ++y) for (int x = 0; x < nx; ++x) {
		float v[8]; int mk = 0; for (int k = 0; k < 8; ++k) { v[k] = D[id(x + (k & 1), y + ((k >> 1) & 1), z + (k >> 2))]; if (v[k] < 0) mk |= 1 << k; }
		if (mk == 0 || mk == 255) continue;
		V3 s; int n = 0; static const int E[12][2] = {{0, 1}, {2, 3}, {4, 5}, {6, 7}, {0, 2}, {1, 3}, {4, 6}, {5, 7}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};
		for (const auto& e : E) { const float a = v[e[0]], b = v[e[1]]; if ((a < 0) == (b < 0)) continue; const float t = a / (a - b); auto q = [](int k) { return V3{float(k & 1), float((k >> 1) & 1), float(k >> 2)}; }; s += mix(q(e[0]), q(e[1]), t); ++n; }
		s *= 1.f / float(n); const V3 p = P(float(x) + s.x, float(y) + s.y, float(z) + s.z);
		vi[id(x, y, z)] = int32_t(M.add({p, {}, p.x, p.y, {}}));
	}
	auto Q = [&](int32_t a, int32_t b, int32_t d, int32_t e, bool flip) { if (a < 0 || b < 0 || d < 0 || e < 0) return; if (flip) M.quad(uint32_t(e), uint32_t(d), uint32_t(b), uint32_t(a)); else M.quad(uint32_t(a), uint32_t(b), uint32_t(d), uint32_t(e)); };
	for (int z = 1; z < nz; ++z) for (int y = 1; y < ny; ++y) for (int x = 1; x < nx; ++x) {
		const bool s = D[id(x, y, z)] < 0;
		if (s != (D[id(x + 1, y, z)] < 0)) Q(vi[id(x, y - 1, z - 1)], vi[id(x, y, z - 1)], vi[id(x, y, z)], vi[id(x, y - 1, z)], !s);
		if (s != (D[id(x, y + 1, z)] < 0)) Q(vi[id(x - 1, y, z - 1)], vi[id(x - 1, y, z)], vi[id(x, y, z)], vi[id(x, y, z - 1)], !s);
		if (s != (D[id(x, y, z + 1)] < 0)) Q(vi[id(x - 1, y - 1, z)], vi[id(x, y - 1, z)], vi[id(x, y, z)], vi[id(x - 1, y, z)], !s);
	}
	M.smoothNormals(false);
	const size_t W = N + 1; (void)W;
	for (Vertex& q : M.v) {
		// Masken wie beim Gelaende, Verdeckung aus dem Volumen
		const float slope = q.n.z; Col m; m.r = 1.f - smooth(.64f, .80f, slope); m.g = 0; m.b = 0; const float inCave = smooth(101.f, 105.f, q.p.x) * smooth(3.f, 6.f, height(q.p.x, q.p.y) - q.p.z); // in der Grotte liegt Fels frei, Moos nur in Flecken
		m.r = mix(m.r, std::max(m.r, smooth(.62f, .40f, vnoise(q.p.x * .55f, q.p.y * .55f, 77))), inCave);
		const float H = height(q.p.x, q.p.y); const bool adit = q.p.y < -7.f && q.p.x > 99.6f && q.p.z < H - 1.2f, inside = adit || (q.p.z < H - 2.5f && density(q.p + V3{0, 0, 7.f}) < 0);
		if (inside || (q.p.y > 16.5f && q.p.x > 108.f && q.p.z < 41.f && H - q.p.z > 8.f)) m.r = 1.f; // auch in der hohen Kristallkammer waechst nichts
		float occ = 0; for (int k = 1; k <= 4; ++k) { const float r = float(k) * .9f; occ += std::max(0.f, r - std::max(0.f, density(q.p + q.n * r))) / r; }
		m.a = clampf(1.f - occ * .2f, .22f, 1.f); if (inside) m.a = std::min(m.a, .55f);
		const uint32_t nah = waysAt(q.p.x, q.p.y); for (size_t w = 0; w < trails.size(); ++w) { if (!(nah >> w & 1)) continue; const Polyline& l = trails[w]; const PolyHit t = nearest(l, q.p.x, q.p.y); if (std::fabs(q.p.z - t.p.z) < 1.5f) m.g = std::max(m.g, 1.f - smooth(t.w * .55f, t.w * 1.15f, t.d)); }
		if (adit) { const bool sh = distXY(q.p, kShaftC) < kShaftR + 1.f; m.a *= sh ? mix(.72f, 1.f, smooth(30.f, 70.f, q.p.z)) : .74f; if (q.n.z > .8f && std::fabs(q.p.z - kAdZ) < .4f && !sh) { m.g = .85f * smooth(1.7f, .7f, std::fabs(q.p.y + 17.3f)); m.r *= 1 - m.g; } } // ausgetretene Spur auf nacktem Fels
		q.c = m;
	}
	for (size_t k = 0; k + 2 < M.i.size(); k += 3) out.col.push_back({M.v[M.i[k]].p, M.v[M.i[k + 1]].p, M.v[M.i[k + 2]].p, uint8_t(Mat::Rock), 0});
}

} // namespace aether
