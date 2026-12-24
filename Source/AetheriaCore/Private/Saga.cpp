// Regeln der zweiten Haelfte. Texte und Schritte stehen als Daten in Private/Saga/.
#include "Aether/Saga.h"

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
} // namespace aether
