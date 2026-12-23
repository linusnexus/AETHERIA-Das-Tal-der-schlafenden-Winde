// Erzeugt mit dem Kern einer aelteren Fassung einen weit gespielten Spielstand
#include "Aether/Game.h"
#include "Aether/Layout.h"
#include "Aether/Quest.h"
#include <cstdio>
#include <memory>
using namespace aether; using namespace aether::layout;
int main(int c, char** v) {
	auto g = std::make_unique<Game>(); g->init(false); g->intro = false; const int a = g->addPlayer("7f3a91c2", "Yara"), b = g->addPlayer("b20c55d1", "Noel");
	for (const char* k : {"yuna.getroffen", "schuetz", "webstuhl", "wind", "glocke.1", "glocke.2", "glocke.3", "ilda.da", "klinge"}) g->f.set(k, 1); // was eine Fassung nicht kennt, bleibt ein harmloser Eintrag
	auto rich = [&] { for (const char* k : {"bretter", "garn", "krug", "ziegel", "seil", "segel", "flachs", "lichtsplitter", "nachteisen", "segeltuch", "schattenseide"}) g->f.set(k, 25); }; for (int i = 2; i < c; ++i) { rich(); if (!g->buy(a, v[i])) printf("  %s nicht gekauft\n", v[i]); } // gewuenschte Seite einer Gabelung zuerst
	for (int r = 0; r < 6; ++r) for (const UpgradeDef& u : upgradeDefs()) { rich(); if (!g->f.has(u.id)) g->buy(a, u.id); }
	BuildProblem w; int n = 0; for (V3 p : {kPlot + V3{-3, 3, 0}, V3{-40, 12, 0}, V3{20, -30, 0}}) { g->f.set("bretter", 40); n += g->placeAnnex(a, n % 3, p, 0, &w, n); }
	for (int i = 0; i < 20 * 25; ++i) g->tick(1 / 20.f); std::string e; int m = 0; if (!g->annexes.empty()) { const V3 q = g->annexes[0].p; m += g->placeFurn(a, "bett", q + V3{-1.3f, 1.2f, .1f}, 0, &e); m += g->placeFurn(a, "lampe", q + V3{1.6f, 1.4f, .1f}, 0, &e); }
	g->day = 11; g->hour = 16.4f; for (int i = 0; i < 20 * 20; ++i) g->tick(1 / 20.f); g->players[size_t(a)].m.teleport(kMill + V3{0, 0, .1f}, 1.f); g->players[size_t(b)].m.teleport(kSquare + V3{2, 1, .1f}, -2.f); for (int i = 0; i < 40; ++i) g->tick(1 / 20.f);
	FILE* f = fopen(v[1], "wb"); const std::string s = g->save(); fwrite(s.data(), 1, s.size(), f); fclose(f); printf("%s: %zu Bytes, %d Anbauten, %d Moebel, %zu Fakten\n", v[1], s.size(), n, m, g->f.v.size()); return c < 2; }
