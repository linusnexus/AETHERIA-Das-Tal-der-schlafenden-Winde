// Regeln der zweiten Haelfte. Texte und Schritte stehen als Daten in Private/Saga/.
#include "Saga/Daten.h"
#include "Filme/Regie.h"
#include "Aether/Arena.h"
#include "Aether/Game.h"
#include "Aether/Layout.h"
#include "Aether/Region.h"

namespace aether {
// ------------------------------------------------------------------ Bedingungen
bool sagaHolds(const Facts& f, const char* when) {
	const std::string s = when ? when : ""; size_t i = 0; while (i < s.size()) {
		size_t e = s.find(',', i); if (e == std::string::npos) e = s.size(); std::string t = s.substr(i, e - i); i = e + 1; const bool no = !t.empty() && t[0] == '!'; if (no) t.erase(0, 1); if (t.empty()) continue; bool ok;
		if (const size_t q = t.find('='); q != std::string::npos) ok = int(f.get(t.substr(0, q))) == std::atoi(t.c_str() + q + 1);
		else if (t.size() > 11 && t.rfind("boss.", 0) == 0 && t.compare(t.size() - 6, 6, ".siege") == 0) ok = wardenBeaten(f, t.substr(5, t.size() - 11)); else ok = f.has(t);
		if (ok == no) return false; }
	return true;
}
static std::string wardenIn(const char* done) { const std::string s = done; const size_t a = s.find("boss."), b = s.find(".siege"); return a == std::string::npos || b == std::string::npos ? "" : s.substr(a + 5, b - a - 5); }
std::string wardenShort(int i) { const std::string n = wardenDefs()[size_t(i)].name; return n.substr(0, n.find(", ")); }

// ------------------------------------------------------------------ Daten der Akte, einmal zusammengetragen
const SagaPages& sagaPages() { static const SagaPages p = [] { SagaPages q; sagaAkt0(q); sagaAkt1(q); sagaAkt2(q); sagaAkt3(q); sagaAkt4(q); sagaAkt5(q); sagaNeuland(q); return q; }(); return p; }
const std::vector<SagaStep>& sagaSteps() { return sagaPages().steps; }
const std::vector<SagaScene>& sagaScenes() { return sagaPages().scenes; }
const std::vector<SagaWord>& sagaWords() { return sagaPages().words; }
static int sceneNo(const std::string& id) { const auto& S = sagaScenes(); for (size_t i = 0; i < S.size(); ++i) if (id == S[i].id) return int(i); return -1; }
const SagaScene* sagaScene(const std::string& id) { const int i = sceneNo(id); return i < 0 ? nullptr : &sagaScenes()[size_t(i)]; }
static int sceneNow(const Facts& f) { const int i = sagaAt(f); if (i < 0) return -1; const SagaStep& s = sagaSteps()[size_t(i)]; return sagaBarred(s) || std::string(s.done).rfind("szene.", 0) != 0 ? -1 : sceneNo(s.done + 6); }
const SagaScene* sagaNow(const Facts& f) { const int i = sceneNow(f); return i < 0 ? nullptr : &sagaScenes()[size_t(i)]; }

// ------------------------------------------------------------------ Schritte und Akte
bool sagaDone(const Facts& f, const SagaStep& s) { return sagaHolds(f, s.done); }
int sagaAtOf(const std::vector<SagaStep>& S, const Facts& f, bool* nach) { // eingefuegte Schritte, hinter denen schon eine alte Szene erzaehlt ist, kommen erst dran, wenn sonst nichts mehr offen ist
	if (nach) *nach = false; if (!f.has("faden.ende")) return -1; int weit = -1, spaet = -1; for (size_t i = 0; i < S.size(); ++i) if (!S[i].neu && std::string(S[i].done).rfind("szene.", 0) == 0 && sagaDone(f, S[i])) weit = int(i);
	for (size_t i = 0; i < S.size(); ++i) if (!sagaDone(f, S[i])) { if (!S[i].neu || int(i) > weit) return int(i); if (spaet < 0) spaet = int(i); }
	if (nach) *nach = spaet >= 0; return spaet;
}
int sagaAt(const Facts& f) { return sagaAtOf(sagaSteps(), f); }
static bool allThere = false; void sagaProbe(bool on) { allThere = on; }
bool sagaPortal(const std::string& id) { if (allThere) return true; for (size_t i = 0; i < portals().size(); ++i) if (id == portals()[i].id) return portalBuilt(int(i)); return false; }
bool sagaBarred(const SagaStep& s) {
	if (allThere) return false; if (const SagaPlace* p = sagaPlace(s.place); p && *p->portal && !sagaPortal(p->portal)) return true;
	const std::string w = wardenIn(s.done); return !w.empty() && !wardenBuilt(wardenIndex(w));
}
int sagaAct(const Facts& f) { if (!f.has("faden.ende")) return 0; bool nach = false; const int i = sagaAtOf(sagaSteps(), f, &nach); return i < 0 || nach ? kActs + 1 : sagaSteps()[size_t(i)].akt; }
const char* sagaActName(int a) { static const char* const n[] = {"Der Faden", "Der Riss im Tuch", "Die losen Flicken", "Oben und unten", "Hinter dem Spiegel", "Die Finsternis", "Genäht"}; return n[std::clamp(a, 0, kActs + 1)]; }
static int nextWarden(const Facts& f) { int b = -1; const auto& D = wardenDefs(); for (size_t i = 0; i < D.size(); ++i) if (wardenBuilt(int(i)) && !wardenBeaten(f, D[i].id) && !wardenWhy(f, int(i)) && (b < 0 || D[i].level < D[size_t(b)].level)) b = int(i); return b; }
QuestStep sagaStep(const Facts& f, bool plan) {
	const int i = sagaAt(f); if (i < 0) return {"", "", "", {}}; const SagaStep& s = sagaSteps()[size_t(i)]; const SagaPlace* p = sagaPlace(s.place); static thread_local std::string t; auto at = [](const SagaPlace* q) { return q ? q->p : layout::kSquare; }; auto to = [](QuestStep z, const SagaPlace* q) { if (q && *q->portal) { z.there = q->there; z.far = true; } return z; };
	auto next = [&](int w) { const SagaPlace* q = sagaPlace(wardenDefs()[size_t(w)].id); t += wardenShort(w) + (q ? std::string(", ") + q->name : "") + ", Stufe " + std::to_string(wardenDefs()[size_t(w)].level) + "."; return q; };
	if (!plan && sagaBarred(s)) { // der Ort fehlt noch: sagen, was kommt, und was es bis dahin zu tun gibt
		t = std::string("Als Nächstes: «") + s.goal + "». "; for (const PortalDef& q : portals()) if (p && std::string(p->portal) == q.id) { std::string w = q.place; w[0] = char(std::tolower(uint8_t(w[0]))); t += "Der Steinrahmen " + w + " steht schon, aber er zeigt noch nichts als die andere Seite. "; }
		const int w = nextWarden(f); if (w < 0) { t += "Im Tal wacht gerade niemand mehr, der Ruhe braucht. Setz dich zu jemandem."; return {"saga.pause", "Zwischen zwei Seiten", t.c_str(), at(sagaPlace("rahmen"))}; }
		t += "Bis dahin wacht noch: "; const SagaPlace* q = next(w); return to({"saga.pause", "Zwischen zwei Seiten", t.c_str(), at(q)}, q); }
	const std::string w = wardenIn(s.done); if (w.empty()) return to({s.id, s.goal, s.hint, at(p)}, p);
	const int k = wardenIndex(w); if (const char* why = plan ? nullptr : wardenWhy(f, k)) if (const int n = nextWarden(f); n >= 0) { t = std::string(why) + " Es fehlt noch: "; const SagaPlace* q = next(n); return to({s.id, s.goal, t.c_str(), at(q)}, q); } // nur bei denen moeglich, die auf alle anderen warten
	t = std::string(s.hint) + " Stufe " + std::to_string(wardenDefs()[size_t(k)].level) + "."; return to({s.id, s.goal, t.c_str(), at(p)}, p);
}

// ------------------------------------------------------------------ Hueterbuch und Worte der Hueter
const WardenTale& wardenTale(int i) {
	static const std::vector<const WardenTale*> o = [] { std::vector<const WardenTale*> v(wardenDefs().size(), nullptr); for (const WardenTale& t : wardenTales()) if (const int k = wardenIndex(t.id); k >= 0) v[size_t(k)] = &t; return v; }(); static const WardenTale none{"", {}, {}, "", "", "", ""};
	return i >= 0 && i < int(o.size()) && o[size_t(i)] ? *o[size_t(i)] : none;
}
std::vector<DialogLine> wardenSpeech(const Facts& f, int i, bool leave) { std::vector<DialogLine> d; for (const SagaLine& l : leave ? wardenTale(i).leave : wardenTale(i).enter) if (sagaHolds(f, l.when)) d.push_back({l.who, l.text}); return d; }
int wardenKnown(const Facts& f, int i) {
	const std::string id = wardenDefs()[size_t(i)].id; if (wardenBeaten(f, id)) return 3; if (f.has("boss." + id + ".gesehen") || (id == "nyxar" && f.has("nyxar.stufe")) || (id == "aurelion" && f.has("aurelion.stufe"))) return 2;
	return f.has("geruecht." + id) || (wardenBuilt(i) && !wardenWhy(f, i)) ? 1 : 0;
}
std::vector<BookPage> wardenBook(const Facts& f) {
	const auto& D = wardenDefs(); std::vector<int> o; for (size_t i = 0; i < D.size(); ++i) o.push_back(int(i)); std::stable_sort(o.begin(), o.end(), [&](int a, int b) { return D[size_t(a)].level < D[size_t(b)].level; }); std::vector<BookPage> B;
	for (int i : o) { const WardenDef& w = D[size_t(i)]; const WardenTale& t = wardenTale(i); BookPage p; p.no = int(B.size()) + 1; p.id = w.id; p.known = wardenKnown(f, i); p.level = w.level; p.built = wardenBuilt(i); const char* y = wardenWhy(f, i); p.open = p.built && !y; if (y) p.why = y; else if (!p.built) p.why = "Der Weg zu ihm liegt noch im Dunkeln.";
		if (p.known == 3) p.wins = int(std::max({f.get("boss." + p.id + ".siege"), f.get(p.id + ".siege"), 1.f})); /* nyxar.siege, aurelion.siege */
		if (p.known >= 1) { p.name = wardenShort(i); p.place = w.place; if (const int r = regionNo(w.region); r >= 0) p.land = regions()[size_t(r)].name; p.text.push_back(t.rumor); } if (p.known >= 2) { const std::string n = w.name; if (const size_t c = n.find(", "); c != std::string::npos) p.title = n.substr(c + 2); p.text.push_back(t.seen); p.weak = t.weak; } if (p.known >= 3) p.text.push_back(t.won); B.push_back(std::move(p)); }
	return B;
}

// ------------------------------------------------------------------ Im Vorbeigehen: was die Leute zu erzaehlen haben
bool sagaTalk(Facts& f, const std::string& npc, std::vector<DialogLine>& d) {
	const int now = std::min(sagaAct(f), kActs); if (now < 1) return false; const auto& W = sagaWords(); auto key = [&](size_t i) { return std::string("gesagt.s.") + W[i].who + "." + W[i].when; };
	std::vector<size_t> open; int best = -1; for (size_t i = 0; i < W.size(); ++i) if (npc == W[i].who && W[i].akt <= now && sagaHolds(f, W[i].when) && !f.has(key(i))) { open.push_back(i); best = std::max(best, W[i].akt); }
	std::string when; for (size_t i : open) { if (W[i].akt < best) { if (W[i].akt) f.set(key(i), 1); } /* Aelteres faellt weg, sobald es Neueres gibt; Akt 0 wartet, bis nichts anderes ansteht */ else if (when.empty()) when = W[i].when; } if (when.empty()) return false;
	for (size_t i : open) if (W[i].akt == best && when == W[i].when) { d.push_back({npc, W[i].text}); f.set(key(i), 1); } // mehrere Saetze zur selben Sache gehoeren zusammen
	for (const WardenDef& w : wardenDefs()) if (when.find("!boss." + std::string(w.id) + ".siege") != std::string::npos) f.set("geruecht." + std::string(w.id), 1); return true;
}
void sagaGive(Facts& f, const char* gift) { const std::string s = gift ? gift : ""; size_t i = 0; while (i < s.size()) { const size_t c = s.find(':', i), e = std::min(s.find(',', i), s.size()); if (c == std::string::npos || c > e) break; f.add(s.substr(i, c - i), float(std::atoi(s.c_str() + c + 1))); i = e + 1; } }
// Was ein Ort hergibt: Der Sockel dort ist danach leer (Darstellung in den Doerfern und Welten)
static const char* const kGaben[][2] = {{"1.gerippe", "gabe.gerippe"}, {"1.hallgrund", "gabe.zwerge"}, {"2.glutzahn", "gabe.orks"}, {"4.mond", "gabe.mond"}, {"4.hochlaub", "gabe.elfen"}};
void sagaClose(Facts& f, const SagaScene& s, int k) { for (const auto& q : kGaben) if (std::string(s.id) == q[0]) f.set(q[1], 1); if (*s.ask) f.set(std::string("wahl.") + s.ask, float(k + 1)); sagaGive(f, s.gift); f.set(std::string("szene.") + s.id, 1); }
SagaSky sagaSky(const Facts& f) {
	SagaSky s; const int a = sagaAct(f); if (a < 1) return s; if (f.has("szene.5.naht")) { if (f.has("knopf.auf")) { s.hole = .22f; return s; } s.seam = int(f.get("wahl.naht")) == 2 ? 2 : 1; return s; }
	static const float hole[] = {0, .10f, .22f, .38f, .60f, 1.f, 1.f}; const bool sun = wardenBeaten(f, "eclipse"); s.hole = !f.has("szene.1.loch") ? .06f : wardenBeaten(f, "riss") ? .15f : hole[std::clamp(a, 0, 6)]; s.dusk = f.has("szene.4.teller") && !sun ? 1.f : 0.f; return s;
}
float Game::sagaDusk(V3 cam) const { return cam.z < -100 ? 0.f : sagaSky(f).dusk; } // unter der Erde sieht man keinen Himmel

// ------------------------------------------------------------------ Ort einer Szene
V3 sagaSpot(const Game& g, const SagaPlace& p) { const V3 m = *p.portal ? p.there : p.p; const int n = g.world.nav.nearest(m); if (n < 0) return m; const V3 q = g.world.nav.n[size_t(n)].p; return dist(q, m) < 14 ? q : m; }
static V3 standFrei(const Game& g, const SagaPlace& p, const SagaCast& c, const std::vector<V3>& da) { // auf dem Boden, in Sicht der Mitte, nie im Brunnen, auf dem Zaun, in der Wand oder auf jemandes Fuessen
	const auto& W = g.world.col; const V3 m = sagaSpot(g, p); const auto floor = [&](V3 q) { const RayHit b = W.ray(q + V3{0, 0, 1.3f}, {0, 0, -1}, 3); if (b.hit) q.z = q.z + 1.3f - b.t; return q; };
	const auto free = [&](V3 q) { for (V3 o : da) if (distXY(o, q) < .8f) return false; const V3 a = m + V3{0, 0, .4f}, d = q + V3{0, 0, .4f} - a; const float l = std::max(.01f, len(d)); if (std::fabs(q.z - m.z) > .3f + .3f * l || W.ray(a, d * (1 / l), l).hit || W.ray(a + V3{0, 0, .7f}, d * (1 / l), l + .3f).hit) return false; for (int i = 0; i < 6; ++i) if (std::fabs(floor(q + yawDir(float(i) * kTau / 6) * .3f).z - q.z) > .32f) return false; int offen = 0; for (int i = 0; i < 12; ++i) offen += !W.ray(q + V3{0, 0, .4f}, yawDir(kTau * float(i) / 12), 2.5f).hit; return offen >= 3; }; // rundum fester Boden, und nicht zwischen Theke und Wand eingeklemmt
	V3 first{}; for (int k = 0; k < 5; ++k) for (int i = 0; i < 9; ++i) { static const float far[] = {1, .8f, 1.2f, .6f, 1.4f}; const V3 q = floor(m + rot(qYaw(p.yaw + float((i + 1) / 2) * (i % 2 ? .3f : -.3f)), V3{c.at.x, c.at.y, 0}) * far[k]); if (!k && !i) first = q; if (free(q)) return q; }
	const V3 o = rot(qYaw(p.yaw), V3{c.at.x, c.at.y, 0}); const float l = std::max(.01f, len(o)); const V3 u = o * (1 / l); const RayHit h = W.ray(m + V3{0, 0, .9f}, u, l + .45f); return h.hit ? floor(m + u * std::max(.3f, h.t - .45f)) : first; // nirgends frei: vor die erste Wand
}
V3 sagaStand(const Game& g, const SagaPlace& p, const SagaCast& c) { // wer in der Szene vor c genannt ist, steht schon da
	std::vector<V3> da; for (const SagaScene& s : sagaScenes()) { const SagaCast* a = s.cast.data(); if (s.cast.empty() || std::less<const SagaCast*>()(&c, a) || !std::less<const SagaCast*>()(&c, a + s.cast.size())) continue; for (const SagaCast* o = a; o != &c; ++o) if (sagaHolds(g.f, o->when)) da.push_back(standFrei(g, p, *o, da)); break; }
	return standFrei(g, p, c, da);
}

// ------------------------------------------------------------------ Lauf
bool SagaRun::holds(const std::string& n) const { return std::find(cast.begin(), cast.end(), n) != cast.end(); }
void SagaRun::interacts(const Game& g, int, const ModAdd& add) const {
	if (const char* l = nullptr; sagaAfter(g.f, g.day, g.hour, &l)) add("saga.danach", l, sagaSpot(g, *sagaPlace("rahmen")) + V3{0, 0, 1.1f}, 2.6f, false, 1.4f, nullptr);
	const int i = sceneNow(g.f); if (i < 0) return; const SagaScene& s = sagaScenes()[size_t(i)]; const SagaPlace* p = sagaPlace(s.place); if (p) add("saga.szene", heard == i ? "Antworten" : "Dazutreten und zuhören", sagaSpot(g, *p) + V3{0, 0, 1.1f}, 2.6f, false, 1.4f, nullptr);
}
static void finish(Game& g, const SagaScene& s, int k, V3 at, int pl, bool gezeigt) { // gezeigt: die Worte sind schon im Film gefallen
	bool still = gezeigt; if (*s.ask) g.f.set(std::string("wahl.") + s.ask, float(k + 1)); if (!still && *s.ask && g.mod.film.will) still = g.mod.film.start(g, std::string("szene.") + s.id + ":" + std::to_string(k), pl);
	auto say = [&](const std::vector<SagaLine>& L) { if (!still) for (const SagaLine& l : L) if (sagaHolds(g.f, l.when)) g.emit(EvKind::Dialog, -1, at, l.who, l.text); }; if (*s.ask) say(s.answers[size_t(k)].echo);
	say(s.after); for (const SagaCast& c : s.cast) if (const int n = g.npcIndex(c.who); n >= 0 && g.mod.saga.holds(c.who)) g.npcs[size_t(n)].talk = std::max(g.npcs[size_t(n)].talk, 14.f); sagaClose(g.f, s, k); if (std::string(s.id) == "5.naht") g.emit(EvKind::Pattern, -1, at, "saga.abspann"); // geht auf, sobald alles gesagt ist
}
bool SagaRun::use(Game& g, int pl, const std::string& id, int, V3 at, bool& ok) {
	if (id == "saga.danach") { ok = false; if (!g.authority || !sagaAfter(g.f, g.day, g.hour)) return true; const int w = int(g.f.get("wahl.naht")), n = int(g.f.get("danach.mal")); for (const SagaLine& l : sagaAfterLines(w, n)) g.emit(EvKind::Dialog, -1, at, l.who, l.text); g.f.set("danach.mal", float(n + 1)); g.f.set("danach.tag", float(int(g.day) + 1)); if (w == 2) { g.f.set("knopf.auf", 1); knopf = 0; } ok = true; return true; }
	if (id != "saga.szene") return false; ok = false; const int i = sceneNow(g.f); if (!g.authority || i < 0) return true; const SagaScene& s = sagaScenes()[size_t(i)]; if (g.mod.film.an) return true; ok = true; if (heard != i && g.mod.film.will && g.mod.film.start(g, std::string("szene.") + s.id, pl)) return true;
	if (heard != i) { for (const SagaLine& l : s.lines) if (sagaHolds(g.f, l.when)) g.emit(EvKind::Dialog, -1, at, l.who, l.text); for (const SagaCast& c : s.cast) if (const int n = g.npcIndex(c.who); n >= 0 && holds(c.who)) g.npcs[size_t(n)].talk = 30; }
	if (*s.ask) { heard = i; g.emit(EvKind::Pattern, pl, at, std::string("saga.") + s.id); } else finish(g, s, 0, at, pl, false); return true;
}
void SagaRun::gesehen(Game& g, const std::string& id, int pl) {
	const int i = sceneNow(g.f); if (id.find(':') != std::string::npos || i < 0 || id != sagaScenes()[size_t(i)].id) return; const SagaScene& s = sagaScenes()[size_t(i)]; const SagaPlace* p = sagaPlace(s.place); const V3 at = p ? sagaSpot(g, *p) : V3{};
	if (*s.ask) { heard = i; g.emit(EvKind::Pattern, pl, at, std::string("saga.") + s.id); } else finish(g, s, 0, at, pl, true);
}
bool SagaRun::order(Game& g, int pl, const std::string& what, int n, V3, float) {
	if (what != "antwort" || !g.authority || n < 0 || pl < 0 || pl >= int(g.players.size())) return false; const int i = sceneNow(g.f); if (i < 0 || n / 4 != i || heard != i) return false; const SagaScene& s = sagaScenes()[size_t(i)]; const SagaPlace* p = sagaPlace(s.place);
	if (n % 4 >= int(s.answers.size()) || !p) return false; const V3 at = sagaSpot(g, *p); if (dist(g.players[size_t(pl)].m.p, at) > 16) return false; finish(g, s, n % 4, at, pl, false); heard = -1; return true;
}
const DialogLine* SagaRun::line(const Game& g, int pl) const {
	if (part == 0 || who < 0 || wardenTurm(who)) return nullptr; const ArenaDef* a = arenaOf(wardenDefs()[size_t(who)].id); if (!a || dist(g.players[size_t(pl)].m.p, {a->p.x, a->p.y, a->z}) > a->r + 30) return nullptr;
	float u = t; for (const DialogLine& l : speech) { const float d = 1.6f + float(l.text.size()) * .045f; if (u < 0) return nullptr; if (u < d) return &l; u -= d + .35f; } return nullptr;
}
void SagaRun::stage(Game& g, float dt) { // Auftritt und Abschied: liest den laufenden Kampf, damit Gaeste dasselbe hoeren
	const auto& F = g.mod.hueter.fights; const WardenFight* w = F.empty() ? nullptr : &F.front(); t += dt; const bool on = g.f.has("faden.ende");
	if (w && !wardenTurm(w->who) && w->st != WSt::Down && w->st != WSt::Sleep && (part != 1 || who != w->who)) { who = w->who; part = 1; t = -.8f; fresh = !wardenBeaten(g.f, wardenDefs()[size_t(who)].id); speech = fresh && on ? wardenSpeech(g.f, who) : std::vector<DialogLine>{}; if (g.authority) g.f.set(std::string("boss.") + wardenDefs()[size_t(who)].id + ".gesehen", 1); }
	if (part == 1 && !speech.empty() && g.mod.film.an && g.mod.film.def.id.rfind("auftritt.", 0) == 0) speech.clear(); // die Saetze fallen schon im Film
	if (w && w->st == WSt::Down && part == 1) { part = 2; t = -2.2f; speech = fresh && on ? wardenSpeech(g.f, who, true) : std::vector<DialogLine>{}; } else if (!w && (part == 1 || (part == 2 && t > 40))) { part = 0; who = -1; speech.clear(); }
}
// Vier Szenen der Hauptgeschichte schenken jeder Figur eine einmalige Waffe (namedAt, «szene.<Kennung>»). Der Fakt haengt an der Figur: wer spaeter dazukommt oder einen alten Spielstand laedt, bekommt sie nachgereicht.
// Schalter, mit denen Filme die Welt bewegen: Sobald keiner mehr laeuft und die Szene vorbei ist, steht alles wieder wie gewohnt
static void ruhen(Game& g) {
	if (g.mod.film.an) return; static const char* const t[][2] = {{"berg.zu", ""}, {"archiv.bogen", "szene.2.archiv"}, {"orks.nadel", "szene.2.glutzahn"}, {"mond.linie", "szene.4.mond"}, {"hochlaub.licht", "szene.4.hochlaub"}}; for (const auto& q : t) if (g.f.has(q[0]) && (!*q[1] || g.f.has(q[1]))) g.f.set(q[0], 0);
	if (!g.f.has("gabe.archiv") && g.f.has("szene.2.archiv") && wardenBeaten(g.f, "tintenmaul")) g.f.set("gabe.archiv", 1); // beide Haelften des Musters
}
// Filme, die von selbst kommen, sobald etwas geschehen ist und jemand dort steht
static void vonSelbst(Game& g) {
	if (g.mod.film.an || !g.mod.hueter.fights.empty()) return; if (g.f.has("faden.ende")) for (int i = 0; i < int(g.players.size()); ++i) { const Player& P = g.players[size_t(i)]; if (!P.used || P.m.mode != Move::Ground) continue; const std::string o = filmAnkunftHier(g, P.m.p); if (o.empty()) continue; if (g.mod.film.will && g.mod.film.start(g, "ankunft." + o, i)) return; const FilmDef d = filmAnkunft(g, o); g.f.set("film.ankunft." + o, 1); for (const FilmShot& s : d.shots) for (const FilmWort& w : s.worte) g.emit(EvKind::Dialog, -1, P.m.p, w.who, w.text); return; } static const char* const t[][2] = {{"gerippe.frei", "boss.rippmeister.siege"}};
	for (const auto& q : t) { const std::string k = std::string("film.") + q[0]; if (!g.f.has(q[1]) || g.f.has(k)) continue; const FilmDef d = filmOf(g, q[0]); if (!d.gibt()) continue;
		for (int i = 0; i < int(g.players.size()); ++i) { const Player& P = g.players[size_t(i)]; if (!P.used || P.m.mode != Move::Ground || dist(P.m.p, d.mitte) > kFilmNah * .8f) continue; if (g.mod.film.will) { g.mod.film.start(g, q[0], i); return; } g.f.set(k, 1); for (const FilmShot& s : d.shots) for (const FilmWort& w : s.worte) g.emit(EvKind::Dialog, -1, P.m.p, w.who, w.text); return; } }
}
static void lohn(Game& g) {
	static const struct { const char* szene; int level; } T[] = {{"1.scherbe", 44}, {"2.nacht", 62}, {"3.faden", 76}, {"5.naht", 90}}; if (g.mod.film.an || !g.mod.hueter.fights.empty()) return;
	for (const auto& e : T) { const std::string s = std::string("szene.") + e.szene; if (!g.f.has(s)) continue; const char* def = namedAt(s); const RelicDef* d = def ? relicOf(def) : nullptr; if (!d) continue;
		for (int i = 0; i < int(g.players.size()); ++i) { const Player& P = g.players[size_t(i)]; const std::string k = "p." + P.id + "." + def; if (!P.used || g.f.has(k)) continue; g.f.set(k, 1); g.mod.tasche.gift(g, def, e.level, P.m.p, i); if (!g.mod.tasche.drops.empty() && g.mod.tasche.drops.back().gear.def == def) g.mod.tasche.drops.back().gear.keep = true; /* gesperrt: weder verkaufen noch zerlegen */ g.emit(EvKind::Step, i, P.m.p, d->name, "Diese Waffe gibt es nur einmal. Sie liegt neben dir."); return; } } // eine nach der anderen
}
void SagaRun::tick(Game& g, float dt) {
	stage(g, dt); late2 += dt; if (late2 > .5f) { late2 = 0; mirrorTick(g); } if (!g.authority) return; slow += dt; if (slow < .25f) return; slow = 0;
	if (g.f.has("knopf.auf") && (knopf += .25f) > 50) { g.f.set("knopf.auf", 0); g.emit(EvKind::Toast, -1, sagaPlace("rahmen")->p, "Der Knopf ist wieder zu. Morgen um dieselbe Zeit."); }
	if (g.mod.hueter.fights.empty() && !g.mod.film.an) for (const Player& P : g.players) if (P.used) if (const int m = sagaMoment(g.f, P.m.p); m >= 0) { const SagaMoment& M = sagaMoments()[size_t(m)]; g.f.set(std::string("moment.") + M.id, 1); if (!*M.at && g.mod.film.will && g.mod.film.start(g, std::string("ankunft.") + M.portal, int(&P - g.players.data()))) break; for (const SagaLine& l : M.lines) if (sagaHolds(g.f, l.when)) g.emit(EvKind::Dialog, -1, P.m.p, l.who, l.text); break; }
	lohn(g); ruhen(g); vonSelbst(g);
	const int now = sagaAt(g.f); if (last == -2) last = now;
	if (g.f.has("faden.ende")) { // ein Schritt ist zu Ende: sagen, was davon zu sehen ist; ein neuer Akt beginnt
		const auto& S = sagaSteps(); if (now != last) { if (last >= 0 && sagaDone(g.f, S[size_t(last)])) g.emit(EvKind::Step, -1, g.players.empty() ? V3{} : g.players[0].m.p, S[size_t(last)].goal, S[size_t(last)].trace); last = now; }
		if (const int a = sagaAct(g.f); int(g.f.get("saga.akt")) != a && a <= kActs) { g.f.set("saga.akt", float(a)); static const char* const num[] = {"", "I", "II", "III", "IV", "V"}; g.emit(EvKind::Step, -1, g.players.empty() ? V3{} : g.players[0].m.p, std::string("Akt ") + num[a], sagaActName(a)); }
		if (const float b = float(sagaBuilt(g.f)); g.f.get("bau.saga") != b) g.f.set("bau.saga", b); }
	// Leute fuer die Szene: sie stehen da, bevor man hinsieht, und gehen erst, wenn niemand mehr in der Naehe ist
	const int i = sceneNow(g.f); if (heard >= 0 && heard != i) heard = -1; const SagaScene* s = i < 0 ? nullptr : &sagaScenes()[size_t(i)]; const SagaPlace* p = s ? sagaPlace(s->place) : nullptr; const V3 m = p ? sagaSpot(g, *p) : V3{};
	auto near = [&](V3 q) { float d = 1e9f; for (const Player& P : g.players) if (P.used) d = std::min(d, dist(P.m.p, q)); return d; }; const float dm = p ? near(m) : 1e9f; late = dm < 14 ? late + .25f : 0; if (heard >= 0 && dm > 40) heard = -1; std::vector<std::string> stay;
	if (p && dm < 70) for (const SagaCast& c : s->cast) { const int n = g.npcIndex(c.who); if (n < 0 || !sagaHolds(g.f, c.when)) continue; Npc& N = g.npcs[size_t(n)]; const V3 q = sagaStand(g, *p, c); if (!holds(c.who) && dist(N.m.p, q) > .5f && dm < 14 && late < 2) continue; // kurz warten, falls die Person selbst noch kommt
		if (g.mod.film.spielt(c.who) || (holds(c.who) && g.mod.film.ging(c.who) && g.mod.film.def.id == std::string("szene.") + s->id)) { stay.push_back(c.who); continue; } // der Film stellt sie selbst
		if (!holds(c.who) || dist(N.seat, q) > .1f) { N.m.teleport(q + V3{0, 0, .02f}, wrapPi(p->yaw + c.yaw)); N.seat = N.enter = q; N.yaw = wrapPi(p->yaw + c.yaw); N.act = Act::Talk; N.spot = -1; N.arrived = N.hasSeat = N.seated = true; N.leaving = false; N.w.start({}); N.in = {}; } if (heard == i) N.talk = std::max(N.talk, 1.5f); /* zugewandt, bis man geantwortet hat, auch wenn jemand langsam liest */ stay.push_back(c.who); }
	for (const std::string& c : cast) if (std::find(stay.begin(), stay.end(), c) == stay.end()) { const int n = g.npcIndex(c); if (n < 0) continue; if (near(g.npcs[size_t(n)].m.p) < 26) stay.push_back(c); else g.npcPlace(g.npcs[size_t(n)]); } cast = std::move(stay);
}
} // namespace aether
