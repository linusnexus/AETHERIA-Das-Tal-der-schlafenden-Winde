#include "Aether/Cluster.h"
#include "test.h"
#include <set>
using namespace aether;

namespace {
ClusterView look(V3 eye, float yaw, float pitch) { ClusterView v; v.eye = eye; v.turn = qYaw(yaw) * qPitch(pitch); v.fov = 82; return v; }
std::vector<Cluster::Ball> scatter(Rng& r, int n, float span, float lo, float hi) { std::vector<Cluster::Ball> out; for (int i = 0; i < n; ++i) out.push_back({{r.range(-span, span), r.range(-span, span), r.range(-6, 14)}, r.range(lo, hi), V3{1, .6f, .3f} * r.range(.4f, 3.f)}); return out; }
std::vector<int> of(const Cluster& C, int c) { std::vector<int> o; const uint32_t q = C.cell[size_t(c) * 2]; for (uint32_t i = 0; i < (q >> 16 & 255); ++i) o.push_back(C.list[(q & 65535) + i] & 511); return o; }
}

TEST(lamp_reach, "Lampenraster: jede Lampe steht in jeder Zelle, die sie erreicht") {
	Rng r{5}; int all = 0; for (int n = 0; n < 24; ++n) {
		const ClusterView v = look({r.range(-20, 20), r.range(-20, 20), 3}, r.range(-3, 3), r.range(-1.2f, 1.2f)); const auto L = scatter(r, 60, 90, 2, 9); Cluster C; C.build(v, L, {}); int hit = 0;
		for (int i = 0; i < 6000; ++i) { const size_t k = size_t(r.f() * 60) % 60; const V3 o = norm(V3{r.range(-1, 1), r.range(-1, 1), r.range(-1, 1)}), p = L[k].p + o * (L[k].r * r.range(0, .999f)); const int c = Cluster::at(v, p); if (c < 0) continue; const uint32_t q = C.cell[size_t(c) * 2]; if (C.cell[size_t(c) * 2 + 1]) continue; bool in = false; for (int id : of(C, c)) in |= id == int(k); if (!in) printf("  Lampe %zu fehlt in Zelle %d (Liste %u)\n", k, c, q >> 16 & 255); CHECK(in); ++hit; }
		all += hit; }
	CHECK(all > 1500, "%d Proben", all);
}

TEST(lamp_tight, "Lampenraster: Zellen sind knapp, nicht das ganze Bild") {
	const ClusterView v = look({0, 0, 0}, 0, 0); std::vector<Cluster::Ball> L{{{30, 0, 0}, 3, {1, 1, 1}}}; Cluster C; C.build(v, L, {}); int n = 0; for (int c = 0; c < Cluster::N; ++c) n += int(C.cell[size_t(c) * 2] >> 16 & 255); CHECK(n >= 4); CHECK(n <= 24);
	L[0].p = {-30, 0, 0}; C.build(v, L, {}); CHECK(C.list.empty()); L[0].p = {.2f, 0, 0}; C.build(v, L, {}); CHECK(C.list.size() > 100); // hinter dem Auge: nichts. Mitten darin: alles davor
}

TEST(lamp_walls, "Lampenraster: Lampen mit Waenden stehen in allen Zellen ihres Zimmers und nicht in denen dahinter") {
	Rng r{31}; int all = 0; size_t with = 0, without = 0; for (int n = 0; n < 24; ++n) {
		const ClusterView v = look({r.range(-20, 20), r.range(-20, 20), 2}, r.range(-3, 3), r.range(-.9f, .9f)); auto L = scatter(r, 40, 45, 7, 10); std::vector<LampTex> T(L.size()); for (size_t i = 0; i < T.size(); ++i) { LampTex& q = T[i]; q.p = L[i].p; for (int k = 0; k < 8; k += 2) q.side[k] = r.range(.4f, 4.f); q.lo = -r.range(.5f, 1.8f); q.hi = r.range(.5f, 1.8f); const float yaw = r.range(-3, 3); q.cs = std::cos(yaw); q.sn = std::sin(yaw); if (i % 3 == 0) q.src = {i % 2 ? .6f : -.6f, r.range(.6f, 1.6f), r.range(.6f, 1.6f)}; }
		Cluster A, B; A.build(v, L, {}); without += A.list.size(); for (size_t i = 0; i < T.size(); ++i) { L[i].wall = T[i].side; L[i].roof = &T[i].src.x; L[i].from = T[i].p; } B.build(v, L, {}); with += B.list.size(); B.build(v, L, std::vector<Cluster::Ball>(L.begin(), L.begin() + 4));
		for (int i = 0; i < 16000; ++i) { const size_t k = size_t(r.f() * 40) % 40; /* jeder Uebersetzer wuerfelt die Blicke in anderer Reihenfolge, die Zahl der Proben schwankt darum */ const V3 q = L[k].p + V3{r.range(-5, 5), r.range(-5, 5), r.range(-2, 2)}; if (Cluster::beyond(L[k], q) > 0 || dist(q, L[k].p) > L[k].r) continue; const int c = Cluster::at(v, q); if (c < 0) continue; const uint32_t h = B.cell[size_t(c) * 2]; if ((h >> 16 & 255) >= 16) continue; bool in = false; for (int id : of(B, c)) in |= id == int(k); CHECK(in); if (k < 4) { bool room = false; for (uint32_t e = 0; e < (h >> 24); ++e) room |= B.list[(h & 65535) + (h >> 16 & 255) + e] == k; CHECK(room); } ++all; } }
	printf("  %d Proben, %zu statt %zu Eintraege\n", all, with, without); CHECK(all > 1500); CHECK(with * 2 < without);
}

TEST(lamp_sixteen, "Lampenraster: hoechstens sechzehn je Zelle, das Uebrige bleibt als Restlicht") {
	Rng r{9}; const ClusterView v = look({-14, 0, 2}, 0, 0); const auto L = scatter(r, 90, 9, 8, 14); Cluster C; C.build(v, L, {}); CHECK(C.most > 30); CHECK(C.cut > 20); int full = 0;
	for (int c = 0; c < Cluster::N; ++c) { const uint32_t q = C.cell[size_t(c) * 2]; CHECK((q >> 16 & 255) <= 16); CHECK((q & 65535) + (q >> 16 & 255) + (q >> 24) <= C.list.size()); full += (q >> 16 & 255) == 16; } CHECK(full > 10);
	double err = 0, sum = 0; for (int i = 0; i < 4000; ++i) { const V3 p{r.range(-8, 8), r.range(-6, 6), r.range(-4, 8)}; const int c = Cluster::at(v, p); if (c < 0) continue; float all = 0, got = fromRgb9e5(C.cell[size_t(c) * 2 + 1]).x; for (const auto& l : L) all += l.c.x * lampFall(dist(p, l.p) / l.r); const uint32_t q = C.cell[size_t(c) * 2]; for (uint32_t k = 0; k < (q >> 16 & 255); ++k) { const uint16_t e = C.list[(q & 65535) + k]; const auto& l = L[e & 511]; got += l.c.x * lampFall(dist(p, l.p) / l.r) * float(e >> 9) / 127.f; } err += std::fabs(all - got); sum += all; }
	printf("  mittlerer Fehler durch das Kuerzen %.1f %%\n", 100 * err / sum); CHECK(err < sum * .12);
}

TEST(lamp_steady, "Lampenraster: beim Gehen springt keine Zelle") { // Summe an festen Orten ueber viele kleine Schritte: kein Schritt aendert sie merklich
	Rng r{21}; const auto L = scatter(r, 70, 12, 6, 11); std::vector<V3> at; for (int i = 0; i < 60; ++i) at.push_back({r.range(2, 12), r.range(-5, 5), r.range(-3, 5)}); std::vector<float> was(at.size(), -1); float worst = 0;
	for (int n = 0; n < 160; ++n) { const ClusterView v = look({-16 + .05f * float(n), 0, 2}, .001f * float(n), 0); Cluster C; C.build(v, L, {}); for (size_t i = 0; i < at.size(); ++i) { const int c = Cluster::at(v, at[i]); if (c < 0) { was[i] = -1; continue; } float s = fromRgb9e5(C.cell[size_t(c) * 2 + 1]).x; const uint32_t q = C.cell[size_t(c) * 2]; for (uint32_t k = 0; k < (q >> 16 & 255); ++k) { const uint16_t e = C.list[(q & 65535) + k]; const auto& l = L[e & 511]; s += l.c.x * lampFall(dist(at[i], l.p) / l.r) * float(e >> 9) / 127.f; } if (was[i] > 0) worst = std::max(worst, std::fabs(s - was[i]) / was[i]); was[i] = s; } }
	printf("  groesster Sprung je Schritt %.1f %%\n", 100 * worst); CHECK(worst < .16f);
}

TEST(lamp_rgb9e5, "Lampenraster: Farbe mit gemeinsamem Exponenten") { for (V3 c : {V3{0, 0, 0}, V3{1, .5f, .25f}, V3{12, .01f, 3}, V3{.002f, .001f, .0005f}, V3{511.9f, 1, 1}}) { const V3 q = fromRgb9e5(rgb9e5(c)); const float m = std::max({c.x, c.y, c.z}); CHECK(std::fabs(q.x - c.x) <= m * .003f && std::fabs(q.y - c.y) <= m * .003f && std::fabs(q.z - c.z) <= m * .003f); } }

TEST(lamp_time, "Lampenraster: 512 Lampen in weniger als einer Millisekunde") {
	Rng r{3}; const auto L = scatter(r, 512, 160, 5, 12); Cluster C; const ClusterView v = look({0, 0, 3}, .4f, -.1f); C.build(v, L, {}); double best = 1e9; for (int i = 0; i < 40; ++i) { const double t0 = cpuSeconds(); C.build(v, L, {}); best = std::min(best, (cpuSeconds() - t0) * 1e3); }
	printf("  %.3f ms, %zu Eintraege, hoechstens %d je Zelle\n", best, C.list.size(), C.most); CHECK(best < 1.5 * kSlow);
}
