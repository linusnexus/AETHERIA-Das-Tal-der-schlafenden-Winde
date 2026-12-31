// Seiten «gespraech», «tagebuch» und «hueterbuch». Nur Anzeige, die Regeln stehen in Saga.h, Errand.h, Quest.h und Items.h.
// Auftraege der Seiten: «saga.antwort n» (Szene * 4 + Antwort). Bitte anheften, Kraft waehlen und Ausbau kaufen gehen in der Netzform einer Order, sie steht je Zeile unter «tun»
#include "Aether/Turm.h"
#include "Aether/Wal.h"
#include "Aether/Errand.h"
#include "Aether/Folk.h"
#include "Aether/Layout.h"
#include "Aether/Samen.h"
#include "Aether/Session.h"
#include "ViewJson.h"

namespace aether {
std::string gearSign(const Gear& q); // HudData.cpp
static std::string deed(Ord k, int i, const std::string& s = {}) { return packOrder({k, s, i, {}, 0}); }

// ------------------------------------------------------------------ Frage am Ende einer Szene
bool viewTalk(Session& s, Json& j) {
	const Game& g = s.g; const SagaScene* q = s.hud.asking(g, s.local) ? sagaNow(g.f) : nullptr; if (!q) return false; // beantwortet, oder man ist gegangen
	const int no = int(q - sagaScenes().data()); int n = 0; j.open('{').put("wer", q->cast.empty() ? "" : q->cast[0].who).put("frage", q->question);
	j.list("antworten", q->answers, [&](const SagaAnswer& a) { j.open('{').put("nr", no * 4 + n++).put("t", a.text).close('}'); }); j.close('}'); return true;
}

// ------------------------------------------------------------------ Abspann: was aus den eigenen Antworten wurde, und was offen bleibt
bool viewEnd(Session& s, Json& j) {
	const std::vector<SagaCredit> C = sagaCredits(s.g.f); if (C.empty()) return false; auto zeile = [&](const SagaCredit& c) { j.open('{').put("a", c.art).put("t", c.text).close('}'); };
	j.open('{').put("gespielt", s.g.time).list("band", C, zeile); j.list("offen", sagaRest(s.g.f), zeile); j.close('}'); return true;
}

// ------------------------------------------------------------------ Tagebuch
static void acts(const Game& g, Json& j) { // erzaehlt ist, was getan ist; vom Kommenden steht nur da, dass es kommt
	const int now = sagaAct(g.f), at = sagaAt(g.f); const bool half = now >= 1;
	j.key("akte").open('['); { j.open('{').put("nr", 0).put("n", half ? sagaActName(0) : "Das Tal der schlafenden Winde").put("jetzt", !half); int n = 0; for (const auto& m : milestones()) n += g.f.has(m.first); j.put("da", n); j.key("schritte").open('['); if (const QuestStep z = questStep(g.f); !half && *z.title) j.open('{').put("t", z.title).put("jetzt", true).put("s", z.text).close('}'); for (const auto& m : milestones()) if (g.f.has(m.first)) j.open('{').put("t", m.second).put("zu", true).close('}'); j.close(']').close('}'); }
	for (int a = 1; half && a <= kActs; ++a) {
		int n = 0, all = 0; for (const SagaStep& q : sagaSteps()) if (q.akt == a) { ++all; n += sagaDone(g.f, q); } j.open('{').put("nr", a).put("jetzt", a == now).put("da", n); if (a <= now || n) j.put("n", sagaActName(a)).put("von", all); else j.put("fern", true);
		j.key("schritte").open('['); for (size_t i = 0; i < sagaSteps().size(); ++i) { const SagaStep& q = sagaSteps()[i]; if (q.akt != a) continue; const bool done = sagaDone(g.f, q), cur = int(i) == at; if (!done && !cur) continue; j.open('{').put("t", q.goal); if (cur) j.put("jetzt", true).put("s", questStep(g.f).text); else j.put("zu", true).put("s", q.trace);
			if (const std::string id = q.done; done && id.rfind("szene.", 0) == 0) if (const SagaScene* z = sagaScene(id.substr(6)); z && *z->ask) if (const int k = int(g.f.get(std::string("wahl.") + z->ask)); k >= 1 && k <= int(z->answers.size())) j.put("frage", z->question).put("wer", z->cast.empty() ? "" : z->cast[0].who).put("antwort", z->answers[size_t(k) - 1].text); // was man gesagt hat, bleibt stehen
			j.close('}'); } j.close(']').close('}'); }
	j.close(']'); if (g.f.has("szene.5.naht")) { j.put("abspann", true); j.list("danach", sagaRest(g.f), [&](const SagaCredit& c) { j.open('{').put("t", c.art).put("s", c.text).close('}'); }); }
}
static void asks(const Game& g, int pl, Json& j) {
	const auto& E = errands(); const int pin = int(g.f.get("bitte.folgen")) - 1; j.key("bitten").open('{').put("fertig", errandsDone(g.f)).put("von", int(E.size())); j.key("liste").open('[');
	for (int pass = 0; pass < 2; ++pass) for (size_t i = 0; i < E.size(); ++i) { const int st = errandState(g.f, int(i)); const bool fin = st == kErrandDone; if (st <= 0 || fin != (pass == 1)) continue; const Errand& e = E[i]; j.open('{').put("id", e.id).put("t", e.title).put("wer", e.who).put("ort", villages()[size_t(folkDefs()[size_t(folkIndex(e.who))].village)].name).put("s", errandTodo(g.f, int(i))); if (fin) j.put("zu", true); else j.put("tun", deed(Ord::Follow, int(i)));
		if (int(i) == pin && !fin) { j.put("fest", true); if (const V3 q = g.errandGoal(pl); q.z > -900) { const V3 p = g.players[size_t(pl)].m.p; const Realm r = realmAt(q); j.put("weit", r != realmAt(p) ? std::string(r == Realm::Sky ? "in Elysara" : r == Realm::Deep ? "in Umbrael" : "im Tal") : "noch " + std::to_string(int(dist(q, p) + .5f)) + " m"); } } j.close('}'); }
	j.close(']').close('}');
}
static void works(const Hud& h, const Game& g, int pl, Json& j) {
	const bool near = h.atPlans || dist(g.players[size_t(pl)].m.p, layout::kCarp + V3{2.6f, .4f, 0}) < 4.5f; j.key("ausbau").open('{').put("nah", near); j.key("zweige").open('[');
	for (const BranchDef& b : upgradeBranches()) { j.open('{').put("id", b.id).put("n", b.name).put("t", b.text).put("da", branchBuilt(g.f, b.id)).put("von", branchTotal(b.id)); std::vector<std::pair<std::string, int>> deep; const UpgradeDef* last = nullptr; j.key("teile").open('[');
		for (const UpgradeDef& d : upgradeDefs()) { if (std::string(d.branch) != b.id) continue; int depth = 0; for (const auto& q : deep) if (*d.needs && q.first == d.needs) depth = q.second + 1; deep.push_back({d.id, depth}); std::string why; const bool has = g.f.has(d.id), can = upgradeCan(g.f, d, &why), barred = !has && upgradeBarred(g.f, d);
			j.open('{').put("id", d.id).put("n", d.name).put("t", d.text); if (depth) j.put("tief", depth); if (has) j.put("hat", true); else { j.put("preis", costText(d.cost)); if (barred) j.put("vorbei", true); if (!can) j.put("nein", why); else if (!near) j.put("nein", "Geh dafür zu den Ausbauplänen in der Zimmerei.").put("kann", true); else j.put("tun", deed(Ord::Buy, 0, d.id)); }
			if (last && *last->excl && std::string(last->excl).find(d.id) != std::string::npos && !has && !g.f.has(last->id) && !barred) j.put("oder", true); last = &d; j.close('}'); } // Gabelung: nur eines von beiden
		j.close(']').close('}'); }
	j.close(']').close('}');
}
// Der Sonnengreif steht vorn im Naturbuch, sobald man ihn oder seine Feder gesehen hat: vier Knoten bis zur Freundschaft
static void greifSeite(const Game& g, Json& j) {
	const int s = g.mod.greif.stufe(g), hat = std::min(4, s); static const char* text[] = {"Er fliegt auf, sobald jemand in die Nähe des Horsts kommt. In seinem Gefieder fehlt eine Feder, und der Wind steht nach Norden, zum Abendgarten hinüber.", "Du trägst seine Feder. Sie gehört zurück in den Horst auf der Dämmerinsel.", "Die Feder liegt wieder im Horst. Geh langsam auf ihn zu, und bleib stehen, wenn er den Kopf hebt und lauscht.", "Er lässt sich berühren. Steig auf und halte dich beim ersten Ritt oben: Kippt er nach rechts, lenke nach links.", "Er kommt, wenn du rufst, überall unter freiem Himmel. Fliegen kostet seinen Atem, Traben und Gleiten geben ihn zurück. In Häuser, Höhlen und Kampfplätze folgt er dir nicht."};
	j.key("greif").open('{').put("n", "Sonnengreif").put("lebt", s >= 4 ? "Bei dir, wenn du ihn rufst" : "Auf der Dämmerinsel in Elysara").put("t", text[hat]).put("stufe", hat); j.key("weg").open('['); for (const char* w : {"Feder gefunden", "Zurückgebracht", "Berührt", "Geritten"}) j.text(w); j.close(']').close('}');
}
// Danach der Himmelswal, sobald er sich gezeigt hat: gesehen, betreten, auf ihm gerastet, seine Perle gefunden
static void walSeite(const Game& g, int pl, Json& j) {
	const bool hat[4] = {true, g.f.has("wal.betreten"), g.f.has("wal.gerastet"), g.f.has("p." + g.players[size_t(pl)].id + ".wal.perle")}; const bool tal = Wal::weg(g.f) > 0 && realmAt(g.mod.wal.jetzt.jetzt.x.p) == Realm::Valley;
	j.key("wal").open('{').put("n", "Himmelswal").put("lebt", tal ? "Zieht gerade über das Tal" : "Zieht zwischen den Inseln Elysaras").put("t", !hat[1] ? "Er zieht immer dieselbe Bahn und weicht niemandem aus. Wer von oben kommt, mit dem Segel oder dem Sonnengreif, kann auf seinem Rücken landen." : !hat[2] ? "Er lässt sich betreten und merkt es kaum. Im Unterstand der Gärtner stehen eine Bank und eine Laterne, dort kannst du rasten, während er weiterzieht." : !hat[3] ? "Vorn am Blasloch holt er hörbar Luft, bevor er sie ausstösst. Das wirft ein Segel hoch hinauf. Hinten, kurz vor der Fluke, sitzt eine grosse Muschel." : "Bei klarem Wetter taucht er unter die Wolken und zieht einmal über das Tal. In seiner Muschel wächst alle paar Tage eine neue Perle."); j.key("weg").open('['); static const char* w[] = {"Gesehen", "Betreten", "Gerastet", "Perle gefunden"}; for (int i = 0; i < 4; ++i) j.text(w[i]); j.close(']'); j.key("hat").open('['); for (bool h : hat) j.text(h ? "1" : ""); j.close(']').close('}');
}
// Sterngaerten: ein Ziel mit Hinweisen statt Pfeil. Jede gelesene Tafel und jedes gefundene Beet ist ein Zettel; was noch niemand kennt, steht nicht in den Daten
static void sternSeite(const Game& g, Json& j) {
	const Facts& f = g.f; const auto hat = [&](const char* k, int i) { return f.has(std::string("samen.") + k + std::to_string(i)); }; int auf = 0, trag = 0, erde = 0, tafeln = 0; bool da = false; for (int i = 0; i < kSterne; ++i) { auf += hat("", i); trag += samenDabei(f, i); erde += beetSamen(f, i) >= 0; tafeln += hat("tafel.", i); da |= hat("", i) || hat("tafel.", i) || beetSamen(f, i) >= 0; } if (!da) return; const int offen = sternBlumen(f); static const char* const zahl[] = {"kein", "einen", "zwei", "drei", "vier", "fünf", "sechs", "sieben"};
	std::string s; if (offen == kSterne) s = "Alle sieben Sternblumen stehen offen. Nachts leuchten die Wiesen mit, und der Wind trägt weiter."; else { if (auf < kSterne) s = "Auf den Inseln von Elysara summen noch Samen. Geh dem Ton nach, neben jedem steht eine Tafel. "; if (trag) s += std::string("Du trägst ") + zahl[trag] + " Samen bei dir. Jedes der alten Beete im Tal nimmt jeden von ihnen. "; if (erde > offen) s += "Sing ihnen drei Nächte vor, im Takt der hellen Welle."; }
	while (!s.empty() && s.back() == ' ') s.pop_back(); j.key("sterne").open('{').put("t", "Die Gärten der Sterne").put("s", s).put("da", offen).put("von", kSterne).put("samen", auf).put("tafeln", tafeln); j.key("liste").open('[');
	for (int b = 0; b < kSterne; ++b) { const int q = beetSamen(f, b); const bool fund = hat("fund.", b) || q >= 0; if (!fund && !hat("tafel.", b)) continue; const float w = beetWuchs(f, b); const char* why = q >= 0 && w < 3 ? g.mod.samen.stumm(g, b) : nullptr; j.open('{').put("nr", b).put("n", q >= 0 && w >= 3 ? std::string("«") + sternDef(q).name + "» " + sternDef(b).ort : fund ? std::string("Beet ") + sternDef(b).ort : "Ein Beet, das du noch suchst"); if (hat("tafel.", b)) j.put("h", sternDef(b).tafel);
		j.put("st", q < 0 ? fund ? 1 : 0 : w >= 3 ? 5 : 2 + int(w)).put("w", q < 0 ? fund ? "Leer, die Erde ist weich" : "Noch nicht gefunden" : w >= 3 ? "Steht offen" : why ? w < 1 ? "Der Samen schläft" : w < 2 ? "Ein Keim" : "Eine Knospe" : w < 1 ? "Der Samen wartet auf dein Lied" : w < 2 ? "Der Keim wartet auf dein Lied" : "Die Knospe wartet auf dein Lied"); j.close('}'); } j.close(']').close('}');
}
static void blumenSeite(const Game& g, Json& j) { // Naturbuch: Sternblumen, die schon einmal offen standen
	if (!sternBlumen(g.f)) return; j.key("blumen").open('['); for (int i = 0; i < kSterne; ++i) if (const int b = samenBeet(g.f, i); b >= 0 && beetWuchs(g.f, b) >= 3) { char c[8]; std::snprintf(c, sizeof c, "#%06x", unsigned(sternDef(i).blatt)); j.open('{').put("id", i).put("n", sternDef(i).name).put("lebt", std::string("Sternblume, ") + sternDef(b).ort).put("t", sternDef(i).text).put("f", c).close('}'); } j.close(']');
}
void kopfBuch(const Game& g, int pl, Json& j); /* ViewBrett.cpp */ void fischBuch(const Game& g, int pl, Json& j); // ViewAngeln.cpp
static void turmSeite(const Game& g, int pl, Json& j) { // Turm der Winde: Bestwert, Titel und was an jedem Zehner wartet. Erst da, wenn man ihn gesehen hat
	const int best = g.mod.turm.best(g, pl); if (!best && !g.f.has("ort.turm")) return; const std::string& id = g.players[size_t(pl)].id; j.key("turm").open('{').put("best", best).put("von", kTurmStock).put("titel", turmTitel(g.f, id)).put("s", best >= kTurmStock ? "Du warst ganz oben. Der Wind kennt jetzt deinen Namen, und die Stockwerke lassen dich trotzdem nicht einfach durch." : "Hundert Stockwerke. An jedem zehnten wacht jemand, und wer an ihm vorbeikommt, trägt etwas davon, das es nur hier gibt."); j.key("liste").open('[');
	for (int z = 1; z <= kTurmZehner; ++z) { const TurmLohn& L = turmLohn(z); const bool da = turmHat(g.f, id, z), nah = !da && best >= (z - 1) * 10; const WardenDef& W = turmWaechter()[size_t(z - 1)]; j.open('{').put("nr", z * 10).put("w", da ? W.name : nah ? "Hier wacht jemand, Stufe " + std::to_string(W.level) : std::string("Noch zu weit oben")).put("t", da || nah ? std::string(L.name) + (da ? ". " + std::string(L.text) : "") : turmStimmung(turmStock(z * 10).stimmung)); if (da) j.put("da", true); if (nah) j.put("nah", true); j.close('}'); } j.close(']').close('}');
}
bool viewWeiter(Session& s, Json& j); // ViewWeiter.cpp
bool viewJournal(Session& s, Json& j) {
	const Game& g = s.g; const int pl = s.local; if (pl < 0 || pl >= int(g.players.size())) return false; const Player& P = g.players[size_t(pl)]; const QuestStep q = questStep(g.f, P.m.p);
	j.open('{'); j.key("ziel").open('{').put("t", q.title).put("s", q.text); if (*q.title) j.put("m", std::round(double(len(q.target - P.m.p)))); j.close('}'); acts(g, j); asks(g, pl, j); sternSeite(g, j); turmSeite(g, pl, j); kopfBuch(g, pl, j); fischBuch(g, pl, j);
	j.key("vorrat").open('{').put("da", storeUsed(g.f)).put("von", storeCap(g.f)); j.key("liste").open('['); for (const ItemDef& d : itemDefs()) { const int c = int(g.f.get(d.id)); if (c <= 0 || (c > 1 && std::string(d.id) == "garten.linse" /* sitzt im Tempel */)) continue; j.open('{').put("id", d.id).put("n", d.name).put("t", d.text).put("c", c).close('}'); } j.close(']').close('}');
	works(s.hud, g, pl, j); if (!s.title) { j.key("weiter"); viewWeiter(s, j); }
	j.key("kraefte").open('['); for (int i = 0; i < int(Power::Count); ++i) { const PowerDef& d = powerDef(Power(i)); const bool has = g.hasPower(pl, Power(i)); j.open('{').put("id", d.key).put("n", d.name).put("t", has ? d.hint : d.learn); if (has) j.put("tun", deed(Ord::Select, i)); if (has && P.cast.sel == Power(i)) j.put("an", true); j.close('}'); } j.close(']');
	int seen = 0, all = 0; for (int i = 0; i < int(Kin::Count); ++i) { const int k = g.beastKnown(Kin(i)); seen += k > 0; all += std::max(0, k - 1); } j.key("natur").open('{').put("da", seen).put("beob", all).put("von", int(Kin::Count) * 3); if (g.f.has("greif.gesehen") || g.f.has("greif.feder")) greifSeite(g, j); if (g.f.has("wal.gesehen")) walSeite(g, pl, j); blumenSeite(g, j); j.key("liste").open('[');
	for (int i = 0; i < int(Kin::Count); ++i) { const KinDef& d = kinDef(Kin(i)); const bool k = g.beastKnown(Kin(i)) > 0; j.open('{').put("id", d.key).put("lebt", kinHabit(Kin(i))).put("t", k ? d.note : kinTrace(Kin(i))); if (k) { j.put("n", d.name); j.key("seh").open('['); for (int w = 0; w < 3; ++w) { const bool has = g.f.has(std::string("tier.") + d.key + "." + std::to_string(w)); j.text(has ? moodName(d.watch[w]) : ""); } j.close(']'); } j.close('}'); }
	j.close(']').close('}').close('}'); return true;
}

// ------------------------------------------------------------------ Hueterbuch: immer 43 Seiten nach Stufe. Man liest nur, was man weiss
bool viewBook(Session& s, Json& j) {
	const Game& g = s.g; const int pl = s.local; const std::vector<BookPage> B = wardenBook(g.f); const Pack* p = pl >= 0 && pl < int(g.players.size()) ? g.mod.tasche.pack(g, pl) : nullptr; int won = 0, seen = 0; for (const BookPage& b : B) { won += b.known == 3; seen += b.known >= 1; }
	j.open('{').put("ruhen", won).put("gehoert", seen).put("von", int(B.size())); j.list("liste", B, [&](const BookPage& b) {
		j.open('{').put("nr", b.no).put("id", b.id).put("st", b.level).put("k", b.known); if (b.known) j.put("n", b.name).put("ort", b.place).put("land", b.land); if (!b.title.empty()) j.put("t", b.title); if (!b.text.empty()) j.list("text", b.text, [&](const std::string& t) { j.text(t); }); if (!b.weak.empty()) j.put("hin", b.weak);
		if (b.known < 3) { if (b.open) j.put("offen", true); else if (!b.why.empty()) j.put("nein", b.why); } else { j.put("mal", b.wins); // Was er hinterlaesst: seine Waffe, bei manchen dazu ein Satz
			j.key("fund").open('['); for (const RelicDef& r : relicDefs()) if (b.id == r.boss) { bool has = false; if (p) for (const Gear& q : p->all) has |= relicOf(q.def) == &r; Gear q; q.def = "eigen." + b.id; j.open('{').put("n", r.name).put("z", gearSign(q)).put("art", armName(r.arm)).put("hat", has); if (r.sig) j.put("sig", r.sig).put("sigt", r.text); j.close('}'); }
			for (const SetDef& d : setDefs()) if (b.id == d.from) { int n = 0; if (p) for (const char* t : {"kopf", "brust", "haende", "beine"}) for (const Gear& q : p->all) if (q.def == std::string("satz.") + d.id + "." + t) { ++n; break; } j.open('{').put("n", d.name).put("z", "brust").put("art", "Rüstung, " + std::to_string(n) + " von 4 Teilen").put("hat", n > 0).close('}'); } j.close(']'); }
		j.close('}'); }); j.close('}'); return true;
}
} // namespace aether
