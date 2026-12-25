// Seite fuer Laden, Werkbank und Rasthaus: oeffnet sich am Tisch, zeigt gueltige Daten und nur Auftraege, die der Kern auch annimmt.
// Mit HANDEL_AUS=<datei> schreibt der erste Test Beispiele fuer Web/ui/probe.html?seite=laden&seiten=<datei>
#include "Aether/HudData.h"
#include "desk.h"
#include <cstdlib>
#include <fstream>
namespace {
struct Laden : Desk {
	Laden(int level, double funken) { play(layout::kSquare, 0, 11); f().set("nacht.hinweis", 1); g().peaceful = true; g().mobs.clear(); g().mobT = 1e6f; g().mod.rpg.grant(g(), 0, level); g().mod.tasche.grant(g(), 0); g().mod.rpg.credit(g(), 0, funken); S->command("aussen", "spiel handel"); step(4); }
	Pack& pack() { return g().mod.tasche.grant(g(), 0); }
	void gear(const char* def, int level, Rarity r, int plus = 0, Elem e = Elem::None) { Gear q; q.def = def; q.level = level; q.rar = r; q.plus = plus; q.elem = e; for (int i = 0; i < int(r); ++i) q.perks.push_back({Boon((i * 3 + level) % kBoons), .55f + .09f * float(i)}); g().mod.tasche.put(g(), 0, q); }
	std::string page(const char* id) { const int i = tradePost(id); CHECK(i >= 0, "%s fehlt", id); if (i < 0) return ""; m().p = tradePosts()[size_t(i)].p + V3{0, 0, -1}; m().v = {}; bool ok = false; const std::string use = std::string("handel.") + id; g().mod.handel.use(g(), 0, use, 0, m().p, ok); GameEvent e; e.kind = EvKind::Pattern; e.player = 0; e.a = use; hud().event(g(), e, 0); CHECK(hud().page == Page::Trade && hud().post == id, "%s oeffnet sich nicht", id); return uiSeite(*S, "laden"); }
	bool ask(const std::string& t) { const size_t n = hud().orders.size(); if (!uiAuftrag(*S, t) || hud().orders.size() != n + 1) return false; const Order o = hud().orders.back(); hud().orders.pop_back(); return g().order(0, o); }
};
bool gut(const std::string& t) { int tief = 0; bool in = false; for (size_t i = 0; i < t.size(); ++i) { const char c = t[i]; if (in) { if (c == '\\') ++i; else if (c == '"') in = false; continue; } if (c == '"') in = true; else if (c == '{' || c == '[') ++tief; else if (c == '}' || c == ']') --tief; if (tief < 0) return false; if (c == ',' && i + 1 < t.size() && (t[i + 1] == ',' || t[i + 1] == '}' || t[i + 1] == ']')) return false; } return tief == 0 && !in && t.size() > 2 && t[0] == '{'; }
bool hat(const std::string& t, const char* s) { return t.find(s) != std::string::npos; }
}
TEST(handel_seite, "Handelsseite: Laden, Werkbank und Rasthaus oeffnen sich mit vollstaendigen Daten") {
	Laden d(12, 2600); for (int L : {1, 12}) d.pack().mats[matFor(L)] = 7; d.gear("arm.hammer", 9, Rarity::Fine, 3, Elem::Ember); d.gear("satz.loden.kopf", 11, Rarity::Rare); d.gear("arm.bow", 14, Rarity::Fabled, 5); d.gear("talisman.funken", 12, Rarity::Woven); d.gear("arm.sword", 19, Rarity::Solid); d.gear("satz.loden.brust", 10, Rarity::Solid, 1); d.f().set("seil", 9); d.f().set("vorrat", 3);
	std::ofstream aus; if (const char* n = std::getenv("HANDEL_AUS")) aus.open(n); bool erst = true; for (const TradePost& t : tradePosts()) { const std::string p = d.page(t.id.c_str()); CHECK(gut(p), "%s: kein gueltiges JSON", t.id.c_str()); CHECK(hat(p, t.kind == Trade::Shop ? "\"ware\":[{" : t.kind == Trade::Smith ? "\"haerten\":{" : "\"bett\":{"), "%s: leer", t.id.c_str()); CHECK(!hat(p, "\"n\":\"?\"") && !hat(p, "\"n\":\"\""), "%s: namenlos", t.id.c_str()); if (aus) aus << (erst ? "{" : ",") << '"' << t.id << "\":" << p; erst = false; d.hud().close(); CHECK(d.hud().page == Page::None, "geht nicht zu"); }
	if (aus) aus << "}"; d.hud().post = "laden.nirgendwo"; CHECK(uiSeite(*d.S, "laden") == "null", "erfundene Stelle");
}
TEST(handel_auftrag, "Handelsseite: was sie anbietet, geht, und was sie sperrt, geht nicht") {
	Laden d(12, 5e6); d.pack().mats[matFor(12)] = 300; d.gear("arm.hammer", 9, Rarity::Fine); const int id = d.pack().all.back().id; std::string p = d.page("laden.heimholz"); CHECK(!hat(p, "Dafür fehlen dir Funken"), "zu arm"); CHECK(d.ask("handel.kauf 0") && !d.ask("handel.kauf 0"), "Kauf"); p = uiSeite(*d.S, "laden"); CHECK(hat(p, "\"nr\":0,\"rest\":0") && hat(p, "ausverkauft"), "Regal bleibt voll"); CHECK(d.ask("handel.verkauf " + std::to_string(d.pack().all.back().id)) && hat(uiSeite(*d.S, "laden"), "\"zurueck\":[{\"nr\":0"), "Verkauf"); CHECK(d.ask("handel.zurueck 0"), "zurueck"); d.hud().close();
	d.page("schmied.heimholz"); const std::string n = " " + std::to_string(id); CHECK(d.ask("tasche.verstaerken" + n) && d.ask("handel.aufwerten" + n) && d.ask("handel.stimmen.0" + n) && d.ask("handel.fassen.frost" + n), "Werkbank"); p = uiSeite(*d.S, "laden"); CHECK(hat(p, "\"plus\":1") && hat(p, "\"el\":\"frost\""), "Arbeit unsichtbar"); d.hud().close();
	d.page("rast.heimholz"); CHECK(d.ask("handel.essen 1") && hat(uiSeite(*d.S, "laden"), "\"min\":20"), "Mahlzeit"); CHECK(!d.S->paused(), "der Handel haelt die Welt an");
	for (const char* t : {"handel.kauf", "handel.kauf -1", "handel.kauf 1x", "kauf 1", ".kauf 1", "handel.kauf 99999999", "handel.ka/uf 1", "handel.kauf 1 2", " 1"}) CHECK(uiAuftrag(*d.S, t) == 0, "nimmt «%s» an", t);
	const double cash = d.g().mod.rpg.stats(d.g(), 0)->funken; CHECK(d.g().mod.rpg.pay(d.g(), 0, cash), "leeren"); d.hud().close(); p = d.page("laden.heimholz"); CHECK(hat(p, "Dafür fehlen dir Funken") && !d.ask("handel.kauf 1"), "ohne Funken gekauft");
}
