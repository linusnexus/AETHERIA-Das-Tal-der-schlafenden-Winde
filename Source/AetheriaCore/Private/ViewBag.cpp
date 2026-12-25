// Was das laufende Spiel heute hergibt: Klinge, Mantel, Stiefel, Kruege, Kraefte und Vorrat. Stufen, Beute und Werte kommen mit Items.h und Rpg.h dazu, dann fuellen sie dieselben Felder.
#include "Aether/Game.h"
#include "Aether/ViewBag.h"

namespace aether::view {
constexpr float kLifeOf = 30, kHarmOf = 10; // ein Licht und ein Schaden von 1 in gezeigten Zahlen

static std::string num(float v) { char b[24]; std::snprintf(b, sizeof b, v == std::round(v) ? "%.0f" : "%.1f", double(v)); return b; }
static Total totalOf(const Game& g, int pl) { return {g.hasBlade(pl) ? kHarmOf * (1 + .5f * float(g.bladeLevel())) : 0, g.maxLight() * kLifeOf, 0}; }
static void whyOf(const Game& g, int pl, std::vector<Row> (&why)[3]) {
	const int l = g.bladeLevel(); const Total t = totalOf(g, pl); auto part = [&](int i, const char* n, float v, bool on) { if (on) why[i].push_back({n, "+ " + num(v), sat(v / std::max(1.f, i ? t.life : t.harm))}); };
	part(0, "Klinge der Nachtwache", kHarmOf, g.hasBlade(pl)); part(0, "Nachteisen in der Schneide", kHarmOf * .5f, g.hasBlade(pl) && l > 0); part(0, "Morgenklinge", kHarmOf * .5f, g.hasBlade(pl) && l > 1);
	const int friends = int(g.f.has("freund.valdoria")) + int(g.f.has("freund.dreistegen")) + int(g.f.has("freund.seraphina")) + int(g.f.has("freund.nocthollow"));
	part(1, "Deine eigenen Lichter", kLights * kLifeOf, true); part(1, "Dämmerfutter im Mantel", 2 * kLifeOf, g.f.has("a.daemmerfutter")); part(1, "Der geknüpfte Faden", kLifeOf, g.f.has("faden.ende")); part(1, "Sieg über Nyxar", kLifeOf, g.f.has("nyxar.besiegt")); part(1, "Aurelions Dank", kLifeOf, g.f.has("aurelion.befreit")); part(1, "Freunde in zwei Dörfern", kLifeOf, friends >= 2);
}
static Piece piece(uint32_t id, const char* kind, const char* look, const char* name, const char* from, int rare, const Total& t, std::vector<std::string> traits) { Piece p; p.id = id; p.kind = kind; p.look = look; p.name = name; p.from = from; p.rare = uint8_t(rare); p.with[0] = p.with[1] = t; p.traits = std::move(traits); p.locked = true; p.found = id; return p; }

void bagOf(const Game& g, int pl, Bag& b) {
	b = {}; if (pl < 0 || pl >= int(g.players.size())) return; const Facts& f = g.f; const Total t = totalOf(g, pl); b.name = g.players[size_t(pl)].name; b.now[0] = b.now[1] = t; whyOf(g, pl, b.why);
	if (g.hasBlade(pl)) { static const char* look[] = {"sword.nacht.0", "sword.nacht.1", "sword.nacht.2"}; static const char* name[] = {"Klinge der Nachtwache", "Klinge mit Nachteisen", "Morgenklinge"}; const int l = g.bladeLevel(); std::vector<std::string> q{"Voller Glanz wirft eine Lichtwelle."}; if (l) q.push_back("Nachteisen in der Schneide: Jeder Hieb trifft härter."); if (l > 1) q.push_back("Bergschlag und Sturzklinge werfen eigenes Licht."); b.pieces.push_back(piece(1, "sword", look[l], name[l], "Hing an der Wand der Zimmerei.", l, t, q)); b.worn[int(Seat::Arm1)] = 1; }
	const bool lined = f.has("a.daemmerfutter"), soles = f.has("a.windsohlen");
	b.pieces.push_back(piece(2, "brust", lined ? "brust.flieger.1" : "brust.flieger.0", lined ? "Fliegerjacke mit Dämmerfutter" : "Fliegerjacke", "Trägst du, seit du hier bist.", lined ? 1 : 0, t, lined ? std::vector<std::string>{"Du trägst zwei Lichter mehr."} : std::vector<std::string>{})); b.worn[int(Seat::Chest)] = 2;
	b.pieces.push_back(piece(3, "beine", soles ? "beine.flieger.1" : "beine.flieger.0", soles ? "Windsohlen" : "Wanderstiefel", soles ? "Aurel hat Schattenseide eingenäht." : "Eingelaufen, und das bergauf.", soles ? 1 : 0, t, soles ? std::vector<std::string>{"Zwei Windsprünge hintereinander, auch in der Luft."} : std::vector<std::string>{})); b.worn[int(Seat::Legs)] = 3;
	if (const int n = g.jugs(pl); n > 0 || f.has("a.lichtkrug")) b.stock.push_back({"lichtkrug", "Lichtkrug", "Zerspringt in Licht. Das schlägt Nachtwesen zurück und bleibt eine Weile als Zuflucht liegen.", "krug", n, g.bagCap()});
	for (const ItemDef& d : itemDefs()) if (const int n = int(f.get(d.id)); n > 0) { const std::string id = d.id; const bool one = id.rfind("drachen", 0) == 0 || id == "garn.rot" || id == "stoff.rot" || id == "stoffrest" || id == "garten.linse"; b.stock.push_back({id, d.name, d.text, one ? "fund" : "stoff", n, 0}); }
}
void statsOf(const Game& g, int pl, Stats& s) { s = {}; if (pl < 0 || pl >= int(g.players.size())) return; s.name = g.players[size_t(pl)].name; s.now = totalOf(g, pl); whyOf(g, pl, s.why); }

void skillsOf(const Game& g, int pl, Skills& s) { // die Hiebe, die es gibt, und was Aurel in die Klinge legt
	s = {}; Craft c; c.id = "sword"; c.name = "Schwert"; c.text = kindDef("sword")->text; c.open = g.hasBlade(pl); c.why = c.open ? "" : "An der Wand der Zimmerei hängen Klingen der Nachtwache. Nimm dir eine."; s.hand = c.open ? "sword" : "";
	auto hit = [&](Strike k, const char* text, float x, float y, std::vector<int> from, bool active) { const StrikeDef& d = strikeDef(k); Node n; n.id = d.key; n.name = d.name; n.text = text; n.x = x; n.y = y; n.from = std::move(from); n.rank = c.open; n.active = active; n.demo = d.key; if (k == Strike::Wave) n.shine = 1; c.nodes.push_back(n); };
	auto work = [&](const char* id, float x, float y, std::vector<int> from) { const UpgradeDef* u = upgradeDef(id); Node n; n.id = std::string(id).substr(2); n.name = u->name; n.text = u->text; n.x = x; n.y = y; n.from = std::move(from); n.rank = g.f.has(id); n.why = "Aurel baut es dir ein. Die Pläne liegen in der Zimmerei unter Nachtwache."; c.nodes.push_back(n); };
	hit(Strike::Cut1, "Der Anfang jeder Folge.", .5f, 0, {}, false); hit(Strike::Cut2, "Kommt aus der Drehung zurück, bevor es jemand merkt.", .5f, .25f, {0}, false); hit(Strike::Cut3, "Der dritte Hieb der Folge trifft doppelt.", .5f, .5f, {1}, false);
	hit(Strike::Thrust, "Ein Hieb aus dem Windsprung wird zum Stich.", .16f, .25f, {0}, false); hit(Strike::Spin, "Gedrückt halten und loslassen: einmal ringsum.", .84f, .25f, {0}, false); hit(Strike::Plunge, "Aus der Luft senkrecht hinunter.", .16f, .5f, {3}, false); hit(Strike::Wave, "Bei vollem Glanz löst sich das Licht von der Klinge und fliegt weiter.", .84f, .5f, {4}, true);
	work("a.schliff", .5f, .75f, {2}); work("a.windsohlen", .16f, .75f, {5}); work("a.morgenklinge", .5f, 1, {7}); if (c.open) s.slot[0] = strikeDef(Strike::Wave).key; s.crafts.push_back(c);
}
void collectionOf(const Game& g, int pl, Collection& c) {
	c = {}; const int l = g.hasBlade(pl) ? g.bladeLevel() : -1; const bool lined = g.f.has("a.daemmerfutter"), soles = g.f.has("a.windsohlen");
	c.finds = {{"sword.nacht.0", "Klinge der Nachtwache", "sword", "", "An der Wand der Zimmerei von Lärchenfall.", 0, l >= 0}, {"sword.nacht.1", "Klinge mit Nachteisen", "sword", "", "Aurel legt Nachteisen in die Schneide.", 1, l >= 1}, {"sword.nacht.2", "Morgenklinge", "sword", "", "Aurel härtet sie bei Tagesanbruch.", 2, l >= 2},
		{"brust.flieger.0", "Fliegerjacke", "brust", "", "", 0, true}, {"brust.flieger.1", "Fliegerjacke mit Dämmerfutter", "brust", "", "Aurel näht Schattenseide ein.", 1, lined}, {"beine.flieger.0", "Wanderstiefel", "beine", "", "", 0, true}, {"beine.flieger.1", "Windsohlen", "beine", "", "Drei Bahnen Schattenseide und eine Rolle Garn.", 1, soles}};
	if (l >= 0) c.worn[int(Seat::Arm1)] = c.finds[size_t(l)].look; c.worn[int(Seat::Chest)] = lined ? "brust.flieger.1" : "brust.flieger.0"; c.worn[int(Seat::Legs)] = soles ? "beine.flieger.1" : "beine.flieger.0";
}
void quickOf(const Game& g, int pl, std::vector<Quick>& q) {
	q.clear(); if (pl < 0 || pl >= int(g.players.size())) return; Bag b; bagOf(g, pl, b); const CastState& cs = g.players[size_t(pl)].cast;
	if (const Piece* p = b.piece(b.worn[0])) { Quick e; e.group = "waffe"; e.id = "0"; e.look = p->look; e.name = p->name; e.rare = p->rare; e.on = true; q.push_back(e); }
	for (const Stock& s : b.stock) if (s.group == "krug" || s.group == "trank") { Quick e; e.group = s.group; e.id = e.look = s.id; e.name = s.name; e.text = s.text; e.n = s.n; if (!s.n) e.why = "Am Bord vor der Töpferei stehen gefüllte Krüge."; q.push_back(e); }
	for (int i = 0; i < int(Power::Count); ++i) { const PowerDef& d = powerDef(Power(i)); Quick e; e.group = "kraft"; e.id = std::to_string(i); e.look = std::string("kraft.") + d.key; e.name = d.name; e.text = d.hint; e.on = cs.sel == Power(i); if (!g.hasPower(pl, Power(i))) e.why = std::string("Lernst du hier: ") + d.learn + "."; q.push_back(e); }
}
bool bagPage(const Game& g, int pl, const std::string& page, std::string& json) {
	if (page == "tasche") { Bag b; bagOf(g, pl, b); json = bagJson(b); return true; }
	if (page == "werte") { Stats s; statsOf(g, pl, s); json = statsJson(s); return true; }
	if (page == "fertigkeiten") { Skills s; skillsOf(g, pl, s); json = skillsJson(s); return true; }
	if (page == "sammlung") { Collection c; collectionOf(g, pl, c); json = collectionJson(c); return true; }
	if (page == "schnellwahl") { std::vector<Quick> q; quickOf(g, pl, q); json = quickJson(q); return true; }
	return false;
}

} // namespace aether::view
