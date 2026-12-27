// Sichtbare Ruestungen: der Weg von der Tasche zum Koerper, alle Saetze heil, im Rahmen und unterscheidbar
#include "Aether/Armor.h"
#include "Aether/HeroStage.h"
#include "Aether/Items.h"
#include "Aether/Show.h"
#include "lan.h"
#include "spiel.h"
#include "test.h"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <memory>
#include <set>
#include <sstream>
using namespace aether; using namespace aether::layout;
namespace {
bool ready() {
	if (!bodyReady()) { std::vector<uint8_t> b; const std::string p = std::string(kRootDir) + "/Source/AetheriaCore/Data/koerper.bin"; if (FILE* f = fopen(p.c_str(), "rb")) { fseek(f, 0, SEEK_END); b.resize(size_t(std::max(0l, ftell(f)))); fseek(f, 0, SEEK_SET); if (fread(b.data(), 1, b.size(), f) != b.size()) b.clear(); fclose(f); } loadBody(b.data(), b.size()); }
	return bodyReady();
}
const char* const kTeil[4] = {"kopf", "brust", "haende", "beine"};
std::string stueck(const char* satz, int t) { return std::string("satz.") + satz + "." + kTeil[t]; }
struct Bank { // ein laufendes Spiel mit Anzeige. Gefragt wird, was auf der Buehne steht, nicht, was im Speicher steht
	std::unique_ptr<Game> g = std::make_unique<Game>(); std::unique_ptr<Show> s; Options o; CamInput ci; int me = 0;
	Bank() { *g = protoGame(); g->addPlayer("a", "A"); neu(); const V3 p{46, -13, g->world.terrain.height(46, -13) + .02f}; g->players[0].m.teleport(p, 0); g->mod.rpg.grant(*g, 0, 100); g->mod.tasche.grant(*g, 0); }
	void neu() { g->hoursPerSec = 0; g->hour = 10; g->peaceful = true; s = std::make_unique<Show>(); s->init(*g); s->staged = true; }
	void lauf(int n = 4) { for (int i = 0; i < n; ++i) { g->events.clear(); s->tick(*g, me, 1 / 60.f, ci, o); } }
	std::string kleid(int pl = 0) { lauf(pl == me ? 120 : 400); /* gebaut wird ein Schritt je Bild */ std::string id; for (const BodyDraw& b : s->stg.bodies) if (b.key == 0x48000000u + uint32_t(pl) * 4 + 2 && b.mesh >= 0) id = s->stg.skins[size_t(b.mesh)].m->id; return id; }
	int gib(const std::string& def, Rarity r = Rarity::Fine) { Gear q; q.def = def; q.level = 100; q.rar = r; q.plus = 3; return g->mod.tasche.put(*g, 0, q); }
	bool ruf(const std::string& t, int n = 0) { Order q; q.k = Ord::Mod; q.s = "tasche." + t; q.n = n; return g->order(0, q); }
};
}

TEST(ar_weg, "Rüstung: anlegen, wechseln, ablegen, zerlegen und laden zeigt sich am Körper") {
	CHECK(ready(), "Körperdatei fehlt"); Bank b; const std::string kleider = b.kleid(); CHECK(!kleider.empty(), "keine Kleider auf der Bühne"); std::set<std::string> schon{kleider};
	int id[4]; for (int t = 0; t < 4; ++t) { id[t] = b.gib(stueck("nacht", t)); CHECK(id[t], "%s nicht eingesteckt", kTeil[t]); CHECK(b.ruf(std::string("anlegen.") + kTeil[t], id[t]), "%s nicht angelegt", kTeil[t]); CHECK(schon.insert(b.kleid()).second, "%s angelegt, am Körper ändert sich nichts", kTeil[t]); }
	const std::string ganz = b.kleid(); const int edel = b.gib(stueck("nacht", 1), Rarity::Woven); CHECK(b.kleid() == ganz, "ein Stück in der Tasche verändert den Körper"); CHECK(b.ruf("anlegen.brust", edel) && b.kleid() != ganz, "die höhere Seltenheit sieht gleich aus"); CHECK(b.ruf("anlegen.brust", id[1]) && b.kleid() == ganz, "zurück gewechselt, aber nicht wie vorher");
	const std::string stand = b.g->save(); { Bank c; std::string e; CHECK(c.g->load(stand, &e), "laden: %s", e.c_str()); c.neu(); CHECK(c.kleid() == ganz, "nach dem Laden trägt die Figur etwas anderes"); }
	CHECK(!b.ruf("zerlegen", id[0]) && b.kleid() == ganz, "ein getragenes Stück liess sich zerlegen"); CHECK(b.ruf("ablegen.kopf") && b.ruf("zerlegen", id[0]), "abgelegtes Stück nicht zerlegt"); const std::string ohne = b.kleid(); CHECK(ohne != ganz && !ohne.empty(), "der Helm ist zerlegt und sitzt noch auf dem Kopf");
	for (int t = 1; t < 4; ++t) CHECK(b.ruf(std::string("ablegen.") + kTeil[t]), "%s nicht abgelegt", kTeil[t]); CHECK(b.kleid() == kleider, "nach dem Ablegen fehlen die eigenen Kleider");
}
TEST(ar_koop, "Rüstung: Mitspieler sehen sie, der Abgleich der Welt genügt") {
	CHECK(ready(), "Körperdatei fehlt"); Bank b; for (int t = 0; t < 4; ++t) CHECK(b.ruf(std::string("anlegen.") + kTeil[t], b.gib(stueck("sonne", t))), "%s", kTeil[t]); const std::string ganz = b.kleid();
	Bank gast; gast.g->addPlayer("b", "B"); gast.me = 1; gast.g->players[1].m.teleport(gast.g->players[0].m.p + V3{3, 0, .1f}, 0); const std::string vorher = gast.kleid(0); CHECK(!vorher.empty() && vorher != ganz, "der Gast sieht die Rüstung schon vor dem Abgleich"); // so geht der Stand ueber das Netz: ohne Figuren
	CHECK(gast.g->applySnapshot(b.g->snapshot()), "Abgleich gescheitert"); CHECK(gast.kleid(0) == ganz, "der Gast sieht den Gastgeber ohne Rüstung");
}
TEST(ar_netz, "Rüstung: legt ein Gast etwas an, wissen es Gastgeber und der andere Gast") {
	Lan L(2); L.joinAll(); if (!L.all()) { CHECK(false, "nicht angekommen"); return; } const int wer = L.me(1); L.g(0).mod.rpg.grant(L.g(0), wer, 60); L.g(0).mod.tasche.grant(L.g(0), wer); Gear q; q.def = "satz.stunde.kopf"; q.level = 60; q.rar = Rarity::Fabled; const int id = L.g(0).mod.tasche.put(L.g(0), wer, q); L.step(90);
	const uint64_t vorher = gearStamp(L.g(2).mod.tasche.pack(L.g(2), wer)); Order o; o.k = Ord::Mod; o.s = "tasche.anlegen.kopf"; o.n = id; L.s(1).net.order(o); L.step(90); const uint64_t soll = gearStamp(L.g(1).mod.tasche.pack(L.g(1), wer)); CHECK(soll != vorher, "der Gast selbst trägt nichts");
	for (int i : {0, 2}) CHECK(gearStamp(L.g(i).mod.tasche.pack(L.g(i), wer)) == soll, "Rechner %d sieht den Gast anders", i);
}
TEST(ar_alt, "Rüstung: Anfangskleidung und alte Spielstände behalten die Kleider aus dem Baukasten") {
	Game& g = fresh(); g.mod.tasche.grant(g, 0); const HeroLook l = heroOf(g.f, g.players[0].id, 0); const Pack* p = g.mod.tasche.pack(g, 0); CHECK(p && p->at(GearSlot::Chest), "leer angefangen"); auto gleich = [](const std::vector<Wearing>& x, const std::vector<Wearing>& y) { return x.size() == y.size() && std::equal(x.begin(), x.end(), y.begin(), [](const Wearing& i, const Wearing& j) { return i.id == j.id; }); };
	CHECK(gleich(gearOn(p, l.dressed()), l.dressed()), "die Anfangsstücke verdrängen die gewählten Kleider"); CHECK(gleich(gearOn(nullptr, l.dressed()), l.dressed()) && gearStamp(nullptr) == gearStamp(nullptr), "ohne Tasche");
	int n = 0; for (const auto& f : std::filesystem::directory_iterator(std::string(kRootDir) + "/Tests/saves")) { if (f.path().extension() != ".txt") continue; std::ifstream i(f.path()); std::stringstream t; t << i.rdbuf(); auto a = std::make_unique<Game>(); *a = protoGame(); std::string e; CHECK(a->load(t.str(), &e), "%s: %s", f.path().filename().c_str(), e.c_str()); a->tick(1 / 30.f); for (size_t k = 0; k < a->players.size(); ++k) { const HeroLook h = heroOf(a->f, a->players[k].id, int(k)); CHECK(gleich(gearOn(a->mod.tasche.pack(*a, int(k)), h.dressed()), h.dressed()), "%s: Kleider verändert", f.path().filename().c_str()); } ++n; } CHECK(n >= 5, "nur %d alte Stände", n);
}

namespace {
std::vector<Wearing> satz(const char* name, Rarity r, int nur = -1) { Pack p; for (int t = 0; t < 4; ++t) { if (nur >= 0 && t != nur) continue; Gear q; q.id = 100 + t; q.level = 100; q.rar = r; q.def = stueck(name, t); p.all.push_back(q); p.on[size_t(int(GearSlot::Head) + t)] = q.id; } return gearOn(&p, {}); }
bool rot(const Col& c) { return c.r > .30f && c.g < c.r * .32f && c.b < c.r * .30f; } // Zinnober in linearen Werten
}
TEST(ar_alle, "Rüstung: jedes der 96 Stücke ist da, einzeln anziehbar und heil in drei Stufen") {
	CHECK(ready(), "Körperdatei fehlt"); CHECK(armorLooks().size() == setDefs().size() && setDefs().size() == 24, "%zu Aussehen für %zu Sätze", armorLooks().size(), setDefs().size()); const auto fit = bodyFit(heroDefs()[0].look.body);
	for (size_t i = 0; i < armorLooks().size(); ++i) { const std::string def = setDefs()[i].id; CHECK(def == armorLooks()[i].set, "Platz %zu: %s gegen %s", i, def.c_str(), armorLooks()[i].set); for (int t = 0; t < 4; ++t) { const std::string id = stueck(def.c_str(), t); CHECK(armorDef(id) && wearDef(id), "%s fehlt", id.c_str()); const auto m = outfitMesh(satz(def.c_str(), Rarity::Fine, t), fit); CHECK(m && !m->fault(), "%s: %s", id.c_str(), m ? m->fault() : "kein Netz"); if (!m) continue; CHECK(m->lod.size() == 3 && m->triangles(0) > 60 && m->triangles(0) >= m->triangles(1) && m->triangles(1) >= m->triangles(2) && m->triangles(2) > 0, "%s: %zu Stufen, %zu, %zu, %zu Dreiecke", id.c_str(), m->lod.size(), m->triangles(0), m->triangles(1), m->triangles(2)); } }
}
TEST(ar_rahmen, "Rüstung: jeder ganze Satz bleibt mit Haut unter 28000 Dreiecken nah, 13500 mittel, 4000 fern, kein Schritt des Baus hält das Bild lange auf") {
	CHECK(ready(), "Körperdatei fehlt"); double schritt = 0, bau = 0; std::string wer; for (int h = 0; h < 2; ++h) { const BodyLook l = heroDefs()[size_t(h)].look.body; const auto fit = bodyFit(l); for (const ArmorLook& a : armorLooks()) for (Rarity r : {Rarity::Plain, Rarity::Fine, Rarity::Woven}) { OutfitJob j(satz(a.set, r), fit); double ganz = 0; for (;;) { const double t = cpuSeconds(); const bool mehr = j.step(); const double ms = (cpuSeconds() - t) * 1000; ganz += ms; if (ms > schritt) { schritt = ms; wer = a.set; } if (!mehr) break; } bau = std::max(bau, ganz); const auto m = j.done; CHECK(m && !m->fault(), "%s", a.set); if (!m) continue; const auto b = bodyMesh(l, m->hides); const size_t grenze[3] = {28000, 13500, 4000}; for (size_t s = 0; s < 3; ++s) CHECK(b->triangles(int(s)) + m->triangles(int(s)) <= grenze[s], "%s, Seltenheit %d, Figur %d, Stufe %zu: Haut %zu + Rüstung %zu", a.set, int(r), h, s, b->triangles(int(s)), m->triangles(int(s))); CHECK(int(m->bones.size()) <= kSkinBones, "%s: %zu Knochen", a.set, m->bones.size()); } }
	printf("    laengster Schritt %.0f ms (%s), laengster Bau %.0f ms\n", schritt, wer.c_str(), bau); CHECK(schritt < 120 * kSlow, "%.0f ms in einem Schritt (%s)", schritt, wer.c_str());
}
TEST(ar_umriss, "Rüstung: kein Satz ist nur umgefärbt, jeder hat einen eigenen Umriss") { // Schattenriss von vorn und von der Seite in Kaestchen von 3 cm
	CHECK(ready(), "Körperdatei fehlt"); const auto fit = bodyFit(heroDefs()[0].look.body); constexpr int N = 90; std::vector<std::vector<uint8_t>> bild;
	for (const ArmorLook& a : armorLooks()) { std::vector<uint8_t> b(size_t(2 * N * N), 0); const auto m = outfitMesh(satz(a.set, Rarity::Fine), fit); CHECK(m != nullptr, "%s", a.set); if (m) { const SkinLod& L = m->lod[0]; for (size_t t = 0; t + 2 < L.i.size(); t += 3) for (int x = 0; x <= 4; ++x) for (int y = 0; x + y <= 4; ++y) { const V3 p = L.v[L.i[t]].p * (float(x) / 4) + L.v[L.i[t + 1]].p * (float(y) / 4) + L.v[L.i[t + 2]].p * (float(4 - x - y) / 4); const int z = std::clamp(int(p.z / .03f), 0, N - 1); b[size_t(z * N + std::clamp(int(p.y / .03f + N / 2), 0, N - 1))] = 1; b[size_t(N * N + z * N + std::clamp(int(p.x / .03f + N / 2), 0, N - 1))] = 1; } } bild.push_back(std::move(b)); }
	int klein = 1 << 30; std::string paar; for (size_t i = 0; i < bild.size(); ++i) for (size_t j = 0; j < i; ++j) { int d = 0; for (size_t k = 0; k < bild[i].size(); ++k) d += bild[i][k] != bild[j][k]; if (d < klein) { klein = d; paar = std::string(armorLooks()[i].set) + " und " + armorLooks()[j].set; } } printf("    naechste Umrisse: %s, %d Kaestchen verschieden\n", paar.c_str(), klein); CHECK(klein > 60, "%s gleichen sich bis auf %d Kästchen", paar.c_str(), klein);
}
TEST(ar_selten, "Rüstung: höhere Seltenheit trägt mehr, Licht erst ab Kostbar, Zinnober nur als Faden im Urgewebe") {
	CHECK(ready(), "Körperdatei fehlt"); const auto fit = bodyFit(heroDefs()[0].look.body); for (const ArmorLook& a : armorLooks()) { size_t teile[3] = {}; int n = 0; for (Rarity r : {Rarity::Plain, Rarity::Fine, Rarity::Woven}) { WearArgs q = satz(a.set, r)[0].a; const auto m = outfitMesh(satz(a.set, r), fit); if (!m) { CHECK(false, "%s", a.set); continue; } CHECK(q.rarity == uint8_t(r), "%s: Seltenheit %d kommt nicht an", a.set, int(q.rarity)); size_t glut = 0, zinnober = 0; const SkinLod& L = m->lod[0]; for (const SkinPart& p : L.parts) { for (uint32_t i = p.first; i < p.first + p.count; ++i) { const SkinVertex& v = L.v[L.i[i]]; if (p.look % 32 == 10 && p.look >= 64 && v.v > 4) ++glut; zinnober += rot(v.c); } } for (int t = 0; t < 4; ++t) if (const auto e = outfitMesh(satz(a.set, r, t), fit)) teile[n] += e->triangles(0); ++n; if (r == Rarity::Plain) CHECK(glut == 0, "%s leuchtet schon als schlichtes Stück", a.set); if (r == Rarity::Fine) CHECK(glut > 0, "%s: Kostbar ohne Lichteinlage", a.set); if (std::string(a.set) != "urgewebe") CHECK(zinnober == 0, "%s: %zu Ecken in Zinnober", a.set, zinnober); }
		CHECK(teile[1] > teile[0] && teile[2] > teile[0], "%s: %zu, %zu, %zu Dreiecke", a.set, teile[0], teile[1], teile[2]); }
}
