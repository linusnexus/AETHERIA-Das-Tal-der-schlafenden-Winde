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
