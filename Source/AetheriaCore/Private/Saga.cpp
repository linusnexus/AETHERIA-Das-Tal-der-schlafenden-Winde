// Regeln der zweiten Haelfte. Texte und Schritte stehen als Daten in Private/Saga/.
#include "Saga/Daten.h"

namespace aether {
// ------------------------------------------------------------------ Verzeichnis
const std::vector<WardenInfo>& wardenInfos() {
	static const std::vector<WardenInfo> w = {
		{"mahlgast", "Mahlgast", "der vergessene Mühlstein", "Mahlgast", "tal", "Nordwestpass", 5, 0, false},
		{"saeumer", "Der letzte Säumer", "", "der letzte Säumer", "nebel", "alte Wechselstation", 9, 0, false},
		{"eldorn", "Eldorn", "der Waldträger", "Eldorn", "nebel", "wandernde Lichtung", 11, 0, false},
		{"velune", "Velune", "die Nachtschwärmerin", "Velune", "nebel", "erloschener Leuchtturm", 13, 0, true},
		{"heimweh", "Heimweh", "das wandernde Haus", "Heimweh", "nebel", "Moor hinter Heimholz", 14, 0, false},
		{"ormund", "Ormund", "der Glöckner der Ebbe", "Ormund", "kueste", "Glockenbank", 16, 0, false},
		{"glimmrachen", "Glimmrachen", "", "Glimmrachen", "kueste", "Nebelbucht", 18, 0, true},
		{"thalassa", "Thalassa", "die Herrin der Ebbe", "Thalassa", "kueste", "Gezeitentempel", 20, 0, false},
		{"halmar", "Halmar", "das Windross", "Halmar", "gras", "offene Steppe", 19, 0, false},
		{"hortulan", "Graf Hortulan", "", "Graf Hortulan", "gras", "Kornkammer", 21, 0, false},
		{"strohkoenig", "Der Strohkönig", "", "der Strohkönig", "gras", "Galgenhügel ohne Galgen", 24, 0, false},
		{"unk", "Muhme Unk", "", "Muhme Unk", "dorn", "Laternenteich", 25, 0, false},
		{"hecke", "Der Heckenschneider", "", "der Heckenschneider", "dorn", "verwachsener Garten", 27, 0, false},
		{"ysra", "Ysra", "die Mutter der Dornen", "Ysra", "dorn", "Rosenkessel", 29, 0, false},
		{"nyxar", "Nyxar", "Herrscher der Schatten", "Nyxar", "umbrael", "Thronhalle von Umbrael", 31, 0, false},
		{"aurelion", "Aurelion", "Wächter Elysaras", "Aurelion", "elysara", "Sonnenrad über Elysara", 34, 0, false},
		{"trommler", "Donnerbauch", "", "Donnerbauch", "glas", "Trommelpass", 36, 1, false},
		{"siebenschnur", "Siebenschnur", "", "Siebenschnur", "glas", "über dem Grat", 38, 1, false},
		{"skerrin", "Skerrin", "der Scherbenvogel", "Skerrin", "glas", "Gipfelnest", 40, 1, false},
		{"reif", "Rauh und Reif", "", "das Wolfspaar", "frost", "gefrorener See", 42, 1, false},
		{"frostine", "Frostine", "die letzte Tänzerin", "Frostine", "frost", "Eistheater", 44, 1, false},
		{"firnvater", "Firnvater", "", "der Firnvater", "frost", "Gletscherkessel", 47, 1, false},
		{"schlacke", "Morr", "der Schlackenwurm", "Morr", "asche", "Glutsee", 49, 2, false},
		{"aschenbraut", "Die Aschenbraut", "", "die Aschenbraut", "asche", "verbrannte Kapelle", 52, 2, false},
		{"vharok", "Vharok", "die Esse", "Vharok", "asche", "Krater", 55, 2, false},
		{"zeigerstich", "Zeigerstich", "", "Zeigerstich", "uhr", "Sonnenuhr", 57, 2, false},
		{"sandmann", "Der Sandmann", "", "der Sandmann", "uhr", "Oase bei Nacht", 59, 2, true},
		{"orun", "Orun", "Hüter der letzten Stunde", "Orun", "uhr", "Stundentempel", 62, 2, false},
		{"kaelis", "Kaelis", "die Sturmreiterin", "Kaelis", "sturmreich", "Sturmreich", 64, 3, false},
		{"kantor", "Der Kantor", "", "der Kantor", "stadt", "Hohle Kathedrale", 66, 3, false},
		{"astrolab", "Astrolab", "", "Astrolab", "sturmreich", "Rand des Himmels", 68, 3, false},
		{"prismahydra", "Prismahydra", "", "die Prismahydra", "kristall", "Kristallabgrund", 70, 3, false},
		{"koenig", "Der kopflose König", "", "der kopflose König", "stadt", "Thronplatz der Vergessenen Stadt", 74, 3, false},
		{"silber", "Meister Silber", "", "Meister Silber", "spiegel", "Werkstatt im Spiegelreich", 77, 4, false},
		{"doppel", "Der Doppelgänger", "", "dein Doppelgänger", "spiegel", "gespiegelter Dorfplatz", 80, 4, false},
		{"eclipse", "Eclipse", "", "Eclipse", "leere", "über dem Riss", 92, 5, false},
		{"riss", "Der Riss", "", "der Riss", "leere", "wo der Faden riss", 100, 5, false}};
	return w;
}
int wardenIndex(const std::string& id) { const auto& w = wardenInfos(); for (size_t i = 0; i < w.size(); ++i) if (id == w[i].id) return int(i); return -1; }
std::string wardenName(int i) { if (i < 0 || i >= kWardens) return ""; const WardenInfo& w = wardenInfos()[size_t(i)]; return *w.title ? std::string(w.name) + ", " + w.title : w.name; }
bool wardenWon(const Facts& f, const std::string& id) { return f.has("boss." + id + ".besiegt") || (id == "nyxar" && f.has("nyxar.besiegt")) || (id == "aurelion" && f.has("aurelion.befreit")); }
int wardensWon(const Facts& f, const std::string& land) { int n = 0; for (const WardenInfo& w : wardenInfos()) n += (land.empty() || land == w.land) && wardenWon(f, w.id); return n; }

// ------------------------------------------------------------------ Freischaltung nach Plan (Docs/Ausbau.md Abschnitt 4)
// Entweder ein Fakt oben im Tal (gate) mit eigenem Satz, oder andere Hueter (after): dann nennt der Satz genau die, die noch fehlen. "2nebel": zwei Siege in diesem Gebiet.
struct Gate { const char *id, *gate, *why, *head; std::vector<const char*> after; };
static const std::vector<Gate>& gates() {
	static const std::vector<Gate> g = {
		{"mahlgast", "glocke.1", "Der Mühlstein am Nordwestpass rührt sich erst, wenn im Tal wieder eine Glocke läutet.", "", {}},
		{"saeumer", "", "", "Die Laterne an der Wechselstation brennt noch nicht", {"mahlgast"}},
		{"eldorn", "", "", "In den Nebelwald führt nur der Nordwestpass", {"mahlgast"}},
		{"velune", "", "", "Im Leuchtturm wartet noch niemand auf Licht", {"eldorn"}},
		{"heimweh", "", "", "Das Haus im Moor traut sich noch nicht heraus", {"2nebel"}},
		{"ormund", "glocke.1", "Ormund antwortet nur auf Glocken, und im Tal läutet noch keine.", "", {}},
		{"glimmrachen", "", "", "Solange es auf der Glockenbank läutet, bleibt die Nebelbucht dunkel", {"ormund"}},
		{"thalassa", "", "", "Die Herrin der Ebbe lässt sich nicht drängen", {"ormund", "heimweh"}},
		{"halmar", "glocke.2", "Das Windross läuft nur mit dem Nordwind, und die Glocke der Nordkanzel schweigt noch.", "", {}},
		{"hortulan", "glocke.2", "Graf Hortulan schläft, bis ihn die Glocke der Nordkanzel zum Frühstück ruft.", "", {}},
		{"strohkoenig", "", "", "Der Strohkönig steigt noch nicht von seinem Pfahl", {"halmar", "hortulan"}},
		{"unk", "glocke.3", "Der Felsweg zum Laternenteich geht erst auf, wenn die Glocke der Südkanzel läutet.", "", {}},
		{"hecke", "glocke.3", "Die Hecke am Felsweg weicht erst, wenn die Glocke der Südkanzel läutet.", "", {}},
		{"ysra", "", "", "Die Rose im Kessel ist noch zu", {"thalassa", "strohkoenig", "1dorn"}},
		{"nyxar", "umbrael.offen|umbrael.betreten", "Zum Thron von Umbrael kommt nur, wer in der Grotte das Lied der Kristalle nachspielt.", "", {}},
		{"aurelion", "garten.blueht", "Aurelion wacht erst auf, wenn der Lichtbaum in Elysara wieder blüht.", "", {}},
		{"trommler", "faden.ende", "Der Trommelpass liegt hinter den Wolken, bis der alte Faden im Tal sein Ende gefunden hat.", "", {}},
		{"siebenschnur", "faden.ende", "Über dem Glasgrat fliegt noch nichts, bis der alte Faden im Tal sein Ende gefunden hat.", "", {}},
		{"skerrin", "", "", "Das Nest auf dem Gipfel ist leer", {"trommler", "siebenschnur"}},
		{"reif", "faden.ende", "Der Felsweg nach Norden ist zugeschneit, bis der alte Faden im Tal sein Ende gefunden hat.", "", {}},
		{"frostine", "faden.ende", "Im Eistheater bleibt der Vorhang zu, bis der alte Faden im Tal sein Ende gefunden hat.", "", {}},
		{"firnvater", "", "", "Im Gletscherkessel rührt sich nichts", {"frostine", "reif"}},
		{"schlacke", "", "", "Die Aschelande liegen noch hinter den Wolken", {"skerrin", "firnvater"}},
		{"aschenbraut", "", "", "Zur verbrannten Kapelle führt noch kein Weg", {"skerrin", "firnvater"}},
		{"vharok", "", "", "Die Esse im Krater glüht nur im Schlaf", {"schlacke", "aschenbraut"}},
		{"zeigerstich", "", "", "In der Wüste der Uhren steht noch alles still", {"skerrin", "firnvater"}},
		{"sandmann", "", "", "In der Oase ist es noch nicht Abend", {"skerrin", "firnvater"}},
		{"orun", "", "", "Der Stundentempel hat noch zu", {"zeigerstich", "sandmann"}},
		{"kaelis", "", "", "Ins Sturmreich führt noch kein Wind", {"vharok", "orun"}},
		{"kantor", "", "", "Die Hohle Kathedrale ist noch still", {"vharok", "orun"}},
		{"astrolab", "", "", "Am Rand des Himmels dreht sich noch nichts", {"kaelis"}},
		{"prismahydra", "", "", "Der Kristallabgrund gibt noch keinen Ton", {"kantor"}},
		{"koenig", "", "", "Auf dem Thronplatz verbeugt sich noch niemand", {"kaelis", "kantor"}},
		{"silber", "", "", "Im Bergsee spiegelt sich vorerst nur der Himmel", {"kaelis", "koenig"}},
		{"doppel", "", "", "Im gespiegelten Dorf steht noch niemand", {"silber"}},
		{"eclipse", "", "", "Die Leere lässt noch niemanden herein", {"doppel"}},
		{"riss", "", "", "Zum Nähen fehlen noch Hände", {"*"}}};
	return g;
}
static bool anyFact(const Facts& f, const std::string& list) { size_t i = 0; while (i <= list.size()) { size_t e = list.find('|', i); if (e == std::string::npos) e = list.size(); if (f.has(list.substr(i, e - i))) return true; i = e + 1; } return false; }
static const char* landCall(const std::string& l) { return l == "nebel" ? "im Nebelwald" : l == "dorn" ? "im Dornenwald" : ""; }
static void missing(const Facts& f, const Gate& g, std::vector<std::string>& out) {
	for (const char* a : g.after) {
		if (*a == '*') { for (const WardenInfo& w : wardenInfos()) if (std::string(w.id) != g.id && !wardenWon(f, w.id)) out.push_back(w.call); continue; }
		if (*a >= '1' && *a <= '9') { const int n = *a - '0' - wardensWon(f, a + 1); if (n > 0) out.push_back(std::string(n > 1 ? "zwei Hüter " : *a > '1' ? "noch ein Hüter " : "ein Hüter ") + landCall(a + 1)); continue; }
		if (!wardenWon(f, a)) out.push_back(wardenInfos()[size_t(wardenIndex(a))].call); }
}
const char* wardenWhy(const Facts& f, const std::string& id) {
	const int i = wardenIndex(id); if (i < 0) return "Von diesem Hüter hat noch niemand gehört."; if (wardenWon(f, id)) return nullptr; // wer schon besiegt ist, bleibt offen
	const Gate& g = gates()[size_t(i)]; if (*g.gate) return anyFact(f, g.gate) ? nullptr : g.why;
	std::vector<std::string> m; missing(f, g, m); if (m.empty()) return nullptr; const size_t show = m.size() > 4 ? 3 : m.size(); const bool many = m.size() > 1 || m[0].rfind("zwei", 0) == 0;
	static thread_local std::string buf[kWardens]; std::string& s = buf[i]; s = std::string(g.head) + ": Erst " + (many ? "müssen " : "muss "); for (size_t k = 0; k < show; ++k) s += (k ? k + 1 == m.size() ? " und " : ", " : "") + m[k];
	if (show < m.size()) s += " und " + std::to_string(m.size() - show) + " weitere"; s += " Ruhe finden."; return s.c_str();
}
bool wardenOpen(const Facts& f, const std::string& id) { return wardenIndex(id) >= 0 && !wardenWhy(f, id); }

// ------------------------------------------------------------------ Akte
int sagaAct(const Facts& f) {
	if (!f.has("faden.ende")) return 0; auto won = [&](const char* a, const char* b) { return wardenWon(f, a) && wardenWon(f, b); };
	return !won("skerrin", "firnvater") ? 1 : !won("vharok", "orun") ? 2 : !won("koenig", "kaelis") ? 3 : !wardenWon(f, "doppel") ? 4 : !wardenWon(f, "riss") ? 5 : 6;
}
const char* sagaActName(int a) { static const char* const n[7] = {"Der Faden", "Der Riss im Tuch", "Die losen Flicken", "Oben und unten", "Hinter dem Spiegel", "Die Finsternis", "Genäht"}; return n[std::clamp(a, 0, 6)]; }

// ------------------------------------------------------------------ Bedingungen
bool sagaHolds(const Facts& f, const char* when) {
	const std::string s = when ? when : ""; size_t i = 0; while (i < s.size()) {
		size_t e = s.find(',', i); if (e == std::string::npos) e = s.size(); std::string t = s.substr(i, e - i); i = e + 1; const bool no = !t.empty() && t[0] == '!'; if (no) t.erase(0, 1); if (t.empty()) continue; bool ok;
		if (const size_t q = t.find('='); q != std::string::npos) ok = int(f.get(t.substr(0, q))) == std::atoi(t.c_str() + q + 1);
		else if (t == "alle") ok = wardensWon(f) >= kWardens - (wardenWon(f, "riss") ? 0 : 1); // alle ausser dem Riss
		else if (t.size() > 13 && t.rfind("boss.", 0) == 0 && t.compare(t.size() - 8, 8, ".besiegt") == 0) ok = wardenWon(f, t.substr(5, t.size() - 13)); else ok = f.has(t);
		if (ok == no) return false; }
	return true;
}

// ------------------------------------------------------------------ Daten der Akte, einmal zusammengetragen
const SagaPages& sagaPages() { static const SagaPages p = [] { SagaPages q; sagaAkt0(q); sagaAkt1(q); sagaAkt2(q); sagaAkt3(q); sagaAkt4(q); sagaAkt5(q); return q; }(); return p; }
const std::vector<SagaStep>& sagaSteps() { return sagaPages().steps; }
const std::vector<SagaScene>& sagaScenes() { return sagaPages().scenes; }
const std::vector<SagaWord>& sagaWords() { return sagaPages().words; }
static int sceneNo(const std::string& id) { const auto& S = sagaScenes(); for (size_t i = 0; i < S.size(); ++i) if (id == S[i].id) return int(i); return -1; }
const SagaScene* sagaScene(const std::string& id) { const int i = sceneNo(id); return i < 0 ? nullptr : &sagaScenes()[size_t(i)]; }

// ------------------------------------------------------------------ Schritte
bool sagaDone(const Facts& f, const SagaStep& s) { return sagaHolds(f, s.done); }
int sagaAt(const Facts& f) { if (!f.has("faden.ende")) return -1; const auto& S = sagaSteps(); for (size_t i = 0; i < S.size(); ++i) if (!sagaDone(f, S[i])) return int(i); return -1; }
QuestStep sagaStep(const Facts& f) {
	const int i = sagaAt(f); if (i < 0) return {"", "", "", {}}; const SagaStep& s = sagaSteps()[size_t(i)]; const SagaPlace* p = sagaPlace(s.place); const char* text = s.hint;
	if (!sagaHolds(f, s.needs)) { // wartet noch: nur bei «Alle Haende» moeglich, weil dort auch die Hueter der ersten Haelfte zaehlen
		static thread_local std::string t; int left = 0; const WardenInfo* next = nullptr; for (const WardenInfo& w : wardenInfos()) if (std::string(w.id) != "riss" && !wardenWon(f, w.id)) { ++left; if (!next || (wardenOpen(f, w.id) && !wardenOpen(f, next->id))) next = &w; }
		if (next) { t = left == 1 ? "Zum Halten fehlt noch eine Hand: " : "Zum Halten fehlen noch " + std::to_string(left) + " Hände. Als Nächstes: "; t += next->call + std::string(", ") + next->place + ", Stufe " + std::to_string(next->level) + "."; if (const char* why = wardenWhy(f, next->id)) t += std::string(" ") + why; text = t.c_str(); if (const SagaPlace* q = sagaPlace(next->id)) p = q; } }
	return {s.id, s.goal, text, p ? p->p : V3{4.f, 21.f, 21.9f}};
}

// ------------------------------------------------------------------ Hueterbuch und Worte der Hueter
const WardenTale& wardenTale(int i) { return wardenTales()[size_t(std::clamp(i, 0, kWardens - 1))]; }
std::vector<DialogLine> wardenSpeech(const Facts& f, const std::string& id, bool leave) { std::vector<DialogLine> d; const int i = wardenIndex(id); if (i < 0) return d; for (const SagaLine& l : leave ? wardenTale(i).leave : wardenTale(i).enter) if (sagaHolds(f, l.when)) d.push_back({l.who, l.text}); return d; }
int wardenKnown(const Facts& f, const std::string& id) {
	if (wardenWon(f, id)) return 3; if (f.has("boss." + id + ".gesehen") || (id == "nyxar" && f.has("nyxar.stufe")) || (id == "aurelion" && f.has("aurelion.stufe"))) return 2; const int i = wardenIndex(id);
	return i >= 0 && (f.has("geruecht." + id) || (wardenOpen(f, id) && (wardenInfos()[size_t(i)].akt == 0 || f.has("faden.ende")))) ? 1 : 0;
}
std::vector<BookPage> wardenBook(const Facts& f) {
	std::vector<BookPage> b; const auto& W = wardenInfos(); for (size_t i = 0; i < W.size(); ++i) {
		const WardenInfo& w = W[i]; const WardenTale& t = wardenTale(int(i)); BookPage p; p.no = int(i) + 1; p.id = w.id; p.known = wardenKnown(f, w.id); p.level = w.level; p.akt = w.akt; p.night = w.night; p.open = wardenOpen(f, w.id); if (const char* y = wardenWhy(f, w.id)) p.why = y;
		p.wins = int(std::max({f.get("boss." + p.id + ".siege"), p.id == "nyxar" ? f.get("nyxar.siege") : 0.f, p.id == "aurelion" ? f.get("aurelion.siege") : 0.f, p.known == 3 ? 1.f : 0.f}));
		if (p.known >= 1) { p.name = p.known >= 2 ? wardenName(int(i)) : w.name; p.place = w.place; p.text.push_back(t.rumor); } if (p.known >= 2) { p.text.push_back(t.seen); p.weak = t.weak; } if (p.known >= 3) p.text.push_back(t.won); b.push_back(std::move(p)); }
	return b;
}

// ------------------------------------------------------------------ Im Vorbeigehen: was die Leute zu erzaehlen haben
int sagaFolkIndex(const std::string& n) { const auto& F = sagaFolk(); for (size_t i = 0; i < F.size(); ++i) if (n == F[i].name) return int(i); return -1; }
bool sagaTalk(Facts& f, const std::string& npc, std::vector<DialogLine>& d) {
	const auto& W = sagaWords(); int pick = -1, best = -1; std::vector<int> open; const int now = sagaAt(f) >= 0 ? sagaSteps()[size_t(sagaAt(f))].akt : f.has("faden.ende") ? kActs : 0;
	for (size_t i = 0; i < W.size(); ++i) if (npc == W[i].who && sagaHolds(f, W[i].when) && !f.has(std::string("gesagt.s.") + W[i].who + "." + W[i].when)) { open.push_back(int(i)); if (W[i].akt <= now) best = std::max(best, W[i].akt); }
	for (int i : open) if (W[size_t(i)].akt == best) { pick = i; break; } if (pick < 0) return false; // Aelteres aus frueheren Akten faellt weg, sobald es Neueres gibt
	auto said = [&](int i) { f.set(std::string("gesagt.s.") + W[size_t(i)].who + "." + W[size_t(i)].when, 1); }; for (int i : open) if (W[size_t(i)].akt < best) said(i);
	const std::string when = W[size_t(pick)].when; for (int i : open) if (W[size_t(i)].when == when) { d.push_back({npc, W[size_t(i)].text}); said(i); } // mehrere Saetze zur selben Sache gehoeren zusammen
	for (const WardenInfo& w : wardenInfos()) if (when.find("!boss." + std::string(w.id) + ".besiegt") != std::string::npos) f.set("geruecht." + std::string(w.id), 1); return true;
}
void sagaGive(Facts& f, const char* gift) { const std::string s = gift ? gift : ""; size_t i = 0; while (i < s.size()) { const size_t c = s.find(':', i), e = std::min(s.find(',', i), s.size()); if (c == std::string::npos || c > e) break; f.add(s.substr(i, c - i), float(std::atoi(s.c_str() + c + 1))); i = e + 1; } }
SagaSky sagaSky(const Facts& f) {
	SagaSky s; if (!f.has("faden.ende")) return s; const int a = sagaAct(f); if (wardenWon(f, "riss")) { s.seam = int(f.get("wahl.naht")) == 2 ? 2 : 1; return s; }
	s.hole = !f.has("szene.1.loch") ? .06f : a == 1 ? .10f : a == 2 ? .22f : a == 3 ? .38f : a == 4 ? .60f : 1.f; const bool still = f.has("szene.4.teller") && !wardenWon(f, "eclipse"); s.dusk = still ? 1.f : a >= 5 && f.has("szene.4.teller") ? .45f : 0.f; return s;
}
} // namespace aether
