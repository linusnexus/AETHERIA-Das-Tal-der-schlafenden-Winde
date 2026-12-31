#include "Aether/Region.h"
#include "Regions/Regions.h"
#include "Aether/Fern.h"
#include "Aether/ViewMenu.h"
#include "ViewJson.h"
#include <algorithm>

namespace aether {
namespace {
// Gruppe und Wirkung je Einstellung. Was hier fehlt, erscheint trotzdem, unter «spiel» und ohne Satz.
struct Note { const char* key; const char* group; const char* unit; const char* text; };
const Note kNotes[] = {
	{"guete", "bild", "wahl", "Wie fein das Tal gezeichnet wird. Weniger hilft langsamen Rechnern."}, {"bildrate", "bild", "", "Zeigt in der Ecke, wie viele Bilder je Sekunde ankommen."},
	{"unschaerfe", "bild", "prozent", "Verwischt schnelle Bewegungen wie eine Filmkamera."}, {"licht", "bild", "prozent", "Wie stark Klingen, Kräfte und Lichter strahlen."}, {"dichte", "bild", "prozent", "Wie viele Funken, Blätter und Rauchfahnen fliegen."}, {"farben", "zugang", "wahl", "Wechselt Farben, die sonst schwer zu trennen sind: Seltenheit, Gefahr, Heilung."}, {"sichtfeld", "bild", "grad", "Weiter zeigt mehr Tal, enger holt es näher heran."},
	{"laut", "klang", "prozent", "Alles zusammen."}, {"musik", "klang", "prozent", "Die Lieder des Tals und seiner Hüter."}, {"klang", "klang", "prozent", "Schritte, Klingen, Wind, Wasser und Werkzeug."}, {"stimmen", "klang", "prozent", "Alle, die reden, singen oder brüllen."}, {"oberflaeche", "klang", "prozent", "Das Rascheln und Klicken der Menüs."},
	{"empfindlich", "steuerung", "mal", "Wie schnell sich der Blick mit Maus, Stick und Finger dreht."}, {"yumkehren", "steuerung", "", "Nach oben ziehen blickt nach unten."}, {"sprintumschalten", "steuerung", "", "Einmal drücken genügt, bis du stehen bleibst."},
	{"kamerahilfe", "spiel", "", "Die Kamera schwenkt beim Laufen sanft hinter dich."}, {"zielhilfe", "spiel", "", "Hiebe drehen sich zum nächsten Gegner und holen den letzten Schritt auf."}, {"filme", "spiel", "", "An Schlüsselstellen erzählt die Kamera. Aus: dieselben Szenen als Gespräch."}, {"friedlich", "spiel", "", "Nachts bleibt das Tal leer. Hüter warten weiterhin."},
	{"text", "zugang", "prozent", "Grösse aller Schrift im Spiel und in den Menüs."}, {"reduziert", "zugang", "", "Ohne Schwenks, Wackeln und fliegende Tafeln."}, {"kamerawackeln", "zugang", "prozent", "Wie sehr Einschläge das Bild erschüttern."}, {"untertitel", "zugang", "", "Wichtige Geräusche stehen auch als Text da."},
	{"immer", "spiel", "", "Kraft, Tasche und Kompass bleiben stehen, auch wenn nichts geschieht."}, {"zahlen", "spiel", "", "Jeder Treffer zeigt, was er bewirkt."}, {"ortstafeln", "spiel", "", "Wer irgendwo ankommt, liest den Namen des Ortes."},
};
const Note& note(const char* key) { static const Note none{"", "spiel", "", ""}; for (const Note& n : kNotes) if (std::string(n.key) == key) return n; return none; }

struct KeyGroup { const char* id; const char* name; const char* text; std::vector<const char*> keys; };
const std::vector<KeyGroup>& parts() {
	static const std::vector<KeyGroup> p = {{"bewegen", "Bewegen", "", {"vor", "zurueck", "links", "rechts", "springen", "sprint", "gehen", "gleiter", "loslassen", "tauchen"}}, {"kampf", "Kampf", "", {"hieb", "schwer", "block", "windsprung", "ziel", "fertigkeit1", "fertigkeit2", "lichtwelle", "waffenwechsel", "wurf"}},
		{"welt", "Handeln und Kräfte", "", {"benutzen", "kraft", "kraft.vor", "kraft.zurueck", "kompass", "karte", "tasche", "tagebuch", "pause"}}, {"bau", "Bauen", "Gilt nur im Baumodus, darf also doppelt vorkommen.", {"bauen", "drehen", "undo", "entfernen", "zoom.rein", "zoom.raus"}}}; return p;
}
bool must(Do d) { return d == Do::Pause || d == Do::Use; } // ohne diese beiden kaeme man nicht mehr zurueck
void slot(Json& j, const char* k, const std::string& key) { j.key(k).open('{').put("k", key).put("t", key.empty() ? std::string("–") : Options::keyLabel(key)).close('}'); }
} // namespace

std::string viewOptions(const Options& o) {
	Json j; const Options norm; j.open('{');
	j.key("regler").open('['); for (const auto* L : {&Options::sliders(), &Options::extraSliders()}) for (const Options::Slider& s : *L) { const Note& n = note(s.key); j.open('{').put("id", s.key).put("name", s.name).put("satz", n.text).put("gruppe", n.group).put("mass", *n.unit ? n.unit : "prozent").put("wert", double(o.*s.v), 3).put("von", double(s.lo), 3).put("bis", double(s.hi), 3).put("schritt", double(s.step), 3).put("vorgabe", double(norm.*s.v), 3); if (std::string(n.unit) == "wahl") { j.key("werte").open('['); static const char* const kNames[][4] = {{"Wie im Tal", "Rot und Grün", "Blau und Gelb", "Stark getrennt"}, {"Leicht", "Mittel", "Hoch", "Voll"}}; for (const char* w : kNames[std::string(s.key) == "guete"]) j.text(w); j.close(']'); } j.close('}'); } j.close(']');
	j.key("schalter").open('['); for (const auto* L : {&Options::toggles(), &Options::extraToggles()}) for (const Options::Toggle& t : *L) { const Note& n = note(t.key); j.open('{').put("id", t.key).put("name", t.name).put("satz", n.text).put("gruppe", n.group).put("an", o.*t.v).put("vorgabe", norm.*t.v).close('}'); } j.close(']');
	return j.put("name", o.name).close('}').s;
}

std::string viewKeys(const Options& o) {
	Json j; const Options norm; j.open('{'); std::vector<std::string> used; bool all = true;
	const auto row = [&](const Binding& b) { const Binding& n = norm.keys[size_t(b.id)]; const bool same = b.a == n.a && b.b == n.b && b.pad == n.pad; all = all && same; j.open('{').put("id", b.key).put("name", b.name).put("wann", b.when).put("muss", must(b.id)).put("eigen", !same); slot(j, "a", b.a); slot(j, "b", b.b); slot(j, "pad", b.pad); j.close('}'); used.push_back(b.key); };
	const auto find = [&](const std::string& k) -> const Binding* { for (const Binding& b : o.keys) if (k == b.key) return &b; return nullptr; };
	j.key("gruppen").open('['); for (const KeyGroup& p : parts()) { j.open('{').put("id", p.id).put("name", p.name).put("satz", p.text).key("tasten").open('['); for (const char* k : p.keys) if (const Binding* b = find(k)) row(*b); j.close(']').close('}'); }
	std::vector<const Binding*> rest; for (const Binding& b : o.keys) if (std::find(used.begin(), used.end(), b.key) == used.end()) rest.push_back(&b); // neue Handlungen, die noch niemand eingeordnet hat
	if (!rest.empty()) { j.open('{').put("id", "mehr").put("name", "Weiteres").put("satz", "").key("tasten").open('['); for (const Binding* b : rest) row(*b); j.close(']').close('}'); }
	return j.close(']').put("vorgaben", all).close('}').s;
}

std::string viewPause(const Session& s) {
	const Game& g = s.g; Json j; j.open('{').put("titelbild", s.title); if (s.title || s.local >= int(g.players.size())) return j.close('}').s;
	const Player& P = g.players[size_t(s.local)]; const QuestStep q = questStep(g.f, P.m.p); const Stats* st = g.mod.rpg.stats(g, s.local);
	j.put("ort", placeName(P.m.p)).put("welt", fernAt(P.m.p) != Fern::Kein ? regionBook(regionAt(P.m.p)).def.name : realmName(realmAt(P.m.p))).put("tag", g.day + 1).put("stunde", double(g.hour), 2).put("schritt", q.title).put("rat", q.text).put("gespielt", g.time).put("gesichert", double(s.sinceSave()), 0).put("rolle", s.hud.net.role).put("sichern", s.hud.net.role != 2);
	if (st) { j.put("stufe", st->level).put("erfahrung", st->level >= kMaxLevel ? 1. : double(clampf(st->xp / levelXp(st->level), 0, 1)), 3).put("funken", std::floor(st->funken)).put("punkte", st->open()); }
	return j.close('}').s;
}

std::string viewCoop(const Session& s) {
	Json j; j.open('{').put("titelbild", s.title).put("rolle", s.hud.net.role).put("laeuft", s.hud.net.busy).put("status", s.hud.net.status).put("adresse", s.hud.net.address).put("name", s.o.name).put("plaetze", kNetPlayers).key("spieler").open('[');
	if (!s.title) for (size_t i = 0; i < s.g.players.size(); ++i) { const Player& p = s.g.players[i]; if (p.used && p.ready) j.open('{').put("name", int(i) == s.local ? s.o.name : p.name).put("ich", int(i) == s.local).close('}'); }
	return j.close(']').close('}').s;
}

std::string viewCard(const std::string& text, const std::string& me) {
	Json j; SaveCard c; std::string err; j.open('{'); if (!Game::card(text, me, c, &err)) return j.put("grund", err).close('}').s;
	static const char* blade[] = {"", "Wegklinge", "Geschliffene Wegklinge", "Morgenklinge"};
	return j.key("karte").open('{').put("tag", c.day).put("stunde", double(c.hour), 2).put("ort", c.place).put("welt", realmName(c.realm)).put("schritt", c.step).put("titel", c.title).put("gespielt", c.played).put("stufe", c.level).put("klinge", blade[std::clamp(c.blade, 0, 3)]).put("hueter", c.bosses).put("bauten", c.homes).put("gaeste", c.guests).put("name", c.name).put("ich", c.hasMe).close('}').close('}').s;
}

// Fuer das Verzeichnis der Seiten in HudData.cpp
bool pagePause(Session& s, Json& j) { j.s = viewPause(s); return true; }
bool pageOptions(Session& s, Json& j) { j.s = viewOptions(s.o); return true; }
bool pageKeys(Session& s, Json& j) { j.s = viewKeys(s.o); return true; }
bool pageCoop(Session& s, Json& j) { j.s = viewCoop(s); return true; }
} // namespace aether
