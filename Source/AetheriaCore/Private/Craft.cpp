// Toepferei, Garten, Erdkeller und Fest: Regeln. Die Orte dazu stehen in Pottery.cpp.
#include "Hamlets/Glutstrom.h"
#include "Aether/Craft.h"
#include "Aether/Adit.h"
#include "Aether/Game.h"
#include "Aether/Layout.h"
#include "Aether/Weave.h"

namespace aether {
using namespace layout;

static int n(const Facts& f, const char* k) { return int(f.get(k) + 1e-3f); }
int loftUsed(const Facts& f) { return n(f, "nass.krug") + n(f, "nass.ziegel") + n(f, "trocken.krug") + n(f, "trocken.ziegel"); }
int tileYield(const Facts& f) { return f.has("a.rinnen") ? 3 : 2; }
int kilnLoad(const Facts& f) { return n(f, "ofen.krug") + n(f, "ofen.ziegel"); }
bool cellarCold(const Facts& f) { return f.has("a.kuehlrinne") || f.has("keller.kalt"); }
bool kilnHot(const Facts& f) { return f.has("ofen"); }
static int dry(const Facts& f) { return n(f, "trocken.krug") + n(f, "trocken.ziegel"); }
static void toLoft(Facts& f, const char* k, int m) { const float w = f.get("nass.krug") + f.get("nass.ziegel"); f.set("trocknung", f.get("trocknung") * w / (w + float(m))); f.add(k, float(m)); } // frische Ware bremst die ganze Lage

static const char* no(const Facts&) { return nullptr; }
#define FX []([[maybe_unused]] const Facts& f) -> bool
#define WHY []([[maybe_unused]] const Facts& f) -> const char*
#define DO [](Facts & f, [[maybe_unused]] int arg)
const std::vector<QuestAct>& craftActs() {
	static const std::vector<QuestAct> a = {
		{"ton.graben", FX { return f.get("ton.vorrat") >= 1 && n(f, "ton") + 2 <= kClayCap; }, WHY { return f.get("ton.vorrat") < 1 ? "Die Grube ist leer gestochen. Das Ufer sackt nach, bei Nässe schneller." : "Der Lehmtrog in der Töpferei ist voll."; }, DO { f.add("ton.vorrat", -1); f.add("ton", 2); }},
		{"krug.drehen", FX { return n(f, "ton") >= 1 && loftUsed(f) < kLoftCap; }, WHY { return n(f, "ton") < 1 ? "Im Trog fehlt Lehm. Unten am Bach ist die Grube." : "Das Trockengestell ist voll. Zuerst brennen."; }, DO { f.add("ton", -1); toLoft(f, "nass.krug", 1); }},
		{"ziegel.formen", FX { return n(f, "ton") >= 1 && loftUsed(f) + tileYield(f) <= kLoftCap; }, WHY { return n(f, "ton") < 1 ? "Im Trog fehlt Lehm. Unten am Bach ist die Grube." : "Das Trockengestell ist voll. Zuerst brennen."; }, DO { f.add("ton", -1); toLoft(f, "nass.ziegel", tileYield(f)); }},
		{"ofen.beladen", FX { return !kilnHot(f) && !f.has("ofen.gebrannt") && dry(f) > 0 && kilnLoad(f) < kKilnCap; },
			WHY { return kilnHot(f) || f.has("ofen.gebrannt") ? nullptr : kilnLoad(f) >= kKilnCap ? "Der Ofen ist voll. Jetzt fehlt nur das Feuer." : loftUsed(f) ? "Die Ware unter dem Dach ist noch feucht. Nass gebrannt zerspringt sie." : kilnLoad(f) ? nullptr : "Auf dem Trockengestell liegt nichts, das man brennen könnte."; },
			DO { for (const char* k : {"krug", "ziegel"}) { const std::string t = std::string("trocken.") + k; const int m = std::min(n(f, t.c_str()), kKilnCap - kilnLoad(f)); f.add(t, -float(m)); f.add(std::string("ofen.") + k, float(m)); } }},
		{"ofen.holz", FX { return !f.has("ofen.holz") && !kilnHot(f) && !f.has("ofen.gebrannt") && f.get("bretter") >= 1; }, WHY { return f.has("ofen.holz") || kilnHot(f) || f.has("ofen.gebrannt") ? nullptr : "Zum Heizen fehlt ein Brett. Aurel legt welche auf die Werkbank."; }, DO { f.add("bretter", -1); f.set("ofen.holz", 1); }},
		{"ofen.zuenden", FX { return !kilnHot(f) && !f.has("ofen.gebrannt") && kilnLoad(f) > 0 && f.has("ofen.holz"); }, WHY { return kilnHot(f) ? "Der Ofen ist schon heiss." : f.has("ofen.gebrannt") ? "Zuerst die fertige Ware ausräumen." : kilnLoad(f) < 1 ? "Der Ofen ist leer. Zuerst trockene Ware einsetzen." : "Im Schürloch liegt kein Holz."; }, DO { f.set("ofen", .001f); f.set("ofen.holz", 0); f.add("ofen.lief", 1); }},
		{"ofen.raeumen", FX { return f.has("ofen.gebrannt") && ((f.has("ofen.krug") && n(f, "krug") < kJugCap) || (f.has("ofen.ziegel") && n(f, "ziegel") < kTileCap)); }, WHY { return kilnHot(f) ? f.get("ofen") < 1 ? "Drinnen steht Feuer. Die Tür bleibt zu." : "Die Kammer kühlt aus. Zu früh geöffnet reisst die Ware." : f.has("ofen.gebrannt") ? "Die Regale der Töpferei sind voll. Überzähliges lässt sich am Regal zu Schamotte stossen." : nullptr; },
			DO { for (const char* k : {"krug", "ziegel"}) { const std::string t = std::string("ofen.") + k; const int m = std::min(n(f, t.c_str()), (k[0] == 'k' ? kJugCap : kTileCap) - n(f, k)); f.add(t, -float(m)); f.add(k, float(m)); } if (kilnLoad(f) == 0) f.set("ofen.gebrannt", 0); f.set("ofen.geleert", 1); }},
		{"schamotte", FX { return n(f, "ziegel") >= kTileCap || n(f, "krug") >= kJugCap; }, no, DO { if (n(f, "ziegel") >= kTileCap) f.add("ziegel", -4); else f.add("krug", -2); if (n(f, "ton") < kClayCap) f.add("ton", 1); }}, // gemahlene Scherben magern den Lehm: ohne diesen Weg blockiert ein volles Regal den Ofen fuer immer
		{"garten.ernten", FX { return f.get("garten") >= 1 && n(f, "gemuese") + 3 <= kCropCap; }, WHY { return f.get("garten") < 1 ? "Noch zu klein. Regen hilft, eine Handvoll Bachwasser auch." : "Im Erdkeller ist kein Platz für weitere Körbe. Zuerst einlegen."; }, DO { f.set("garten", .04f); f.add("gemuese", 3); }},
		{"vorrat.anlegen", FX { return n(f, "gemuese") >= 2 && n(f, "krug") >= 1 && cellarCold(f) && n(f, "vorrat") < kJarCap; }, WHY { return n(f, "vorrat") >= kJarCap ? "Die Borde sind voll. Zeit für ein Fest." : n(f, "gemuese") < 2 ? "Es braucht zwei Körbe Gemüse aus dem Garten." : n(f, "krug") < 1 ? "Es fehlt ein gebrannter Krug aus der Töpferei." : "Hier unten ist es nur kühl. Eis im Trog würde das Gewölbe kalt halten."; }, DO { f.add("gemuese", -2); f.add("krug", -1); f.add("vorrat", 1); f.set("vorrat.erster", 1); }},
		{"tafel.decken", FX { return f.has("a.tafel") && !f.has("fest") && n(f, "vorrat") >= kFeastJars; }, WHY { return !f.has("a.tafel") || f.has("fest") ? nullptr : "Für ein Fest braucht es drei Töpfe Vorrat aus dem Erdkeller."; }, DO { f.add("vorrat", -float(kFeastJars)); f.set("fest", 1); f.add("fest.zahl", 1); }},
		{"laube.rufen", FX { return f.has("a.bank") && !f.has("laube"); }, no, DO { f.set("laube", 1); }},
	};
	return a;
}
#undef FX
#undef WHY
#undef DO

QuestStep craftStep(const Facts& f) {
	const V3 mouth = kKilnMouth, door = kKiln + V3{0, -2.6f, 1.f}, loft = kPott + V3{1.6f, 2.f, kPottF1 + .8f};
	if (!f.has("ofen.lief")) {
		const char* t = "Der kalte Ofen"; if (kilnLoad(f)) return {"ofen", t, f.has("ofen.holz") ? "Die Ware steht, das Holz liegt. Glutfalter am Schürloch wecken das Feuer." : "Jetzt braucht der Ofen Holz. Leg ein Brett ins Schürloch.", mouth};
		if (dry(f)) return {"ofen", t, "Die Ware ist trocken. Trag sie in den Flaschenofen.", door}; if (loftUsed(f)) return {"ofen", t, "Unter dem Dach der Töpferei trocknet die Ware. Ein Windstoss dort oben hilft.", loft};
		return n(f, "ton") ? QuestStep{"ofen", t, "Der Trog ist gefüllt. Dreh einen Krug an der Scheibe am Nordfenster.", kThrow + V3{0, 0, .8f}} : QuestStep{"ofen", t, "Am Südufer steht ein Flaschenofen, der seit zwanzig Jahren kalt ist. Der Lehm dafür liegt unten am Bach.", kClay};
	}
	if (!f.has("ofen.geleert")) return f.has("ofen.gebrannt") ? QuestStep{"brand", "Noch warm", "Die Setztür steht offen. Räum den Ofen aus.", door} : QuestStep{"brand", "Rauch über dem Tal", "Der Brand dauert ein paar Stunden. Man sieht den Rauch bis auf den Südweg.", mouth};
	if (!f.has("vorrat.erster")) { const char* t = "Etwas für später"; if (n(f, "gemuese") < 2) return {"vorrat", t, f.get("garten") >= 1 ? "Der Garten am Hang ist reif." : "Der Garten am Hang wächst noch. Wasser hilft ihm.", kBeet}; if (!cellarCold(f)) return {"vorrat", t, "Im Erdkeller steht ein Steintrog voll Quellwasser. Gefroren hält er das Gewölbe zwei Tage kalt.", kTrough}; return n(f, "krug") ? QuestStep{"vorrat", t, "Leg im Erdkeller Gemüse in einen Krug ein.", kKeller + V3{0, 0, 1}} : QuestStep{"vorrat", t, "Zum Einlegen fehlt ein Krug. Der Ofen wartet.", door}; }
	if (!f.has("fest.zahl")) { const char* t = "Eine Tafel für alle"; const V3 plan = kCarp + V3{2.6f, .4f, .9f}; if (!f.has("a.bank")) return {"fest", t, "Am Platz fehlen Tisch und Bänke. Aurels Pläne liegen in der Zimmerei.", plan}; if (!f.has("a.tafel")) return {"fest", t, "Ein Tisch reicht nicht für alle. In Aurels Plänen steht die lange Tafel.", plan}; return n(f, "vorrat") < kFeastJars ? QuestStep{"fest", t, "Drei Töpfe Vorrat machen ein Fest. Leg im Erdkeller mehr ein.", kKeller + V3{0, 0, 1}} : QuestStep{"fest", t, "Deck am Abend die Tafel auf dem Dorfplatz.", kSquare}; }
	if (!(f.has("stollen.auf") && f.has("stollen.bruecke") && f.has("stollen.schieber") && f.has("krone.betreten"))) return aditStep(f);
	return {"frei", "Das Tal gehört dir", "Baue aus, erkunde, läute, flieg.", kSquare};
}

// ------------------------------------------------------------------ Was sichtbar ist, bestimmt, wann neu gebaut wird
static void feed(uint64_t& h, const std::string& s, int v) { for (char c : s) h = (h ^ uint8_t(c)) * 1099511628211ull; h = (h ^ uint64_t(uint32_t(v))) * 1099511628211ull; }
uint64_t structKey(const Facts& f) { uint64_t h = 14695981039346656037ull; for (const auto& kv : f.v) if (kv.second > 0 && (kv.first.rfind("a.", 0) == 0 || kv.first.rfind("licht.f", 0) == 0 || kv.first.rfind("bau.", 0) == 0 /* Module */ || kv.first == "laube" || kv.first == "stollen.bruecke" || kv.first == "stollen.laternen" || kv.first == "stollen.auf" || kv.first == "stollen.schieber" || kv.first == "krone.korb" || kv.first == "himmel.offen" || kv.first == "umbrael.offen" || kv.first == "himmel.betreten" || kv.first == "glocke.5" || kv.first == "garten.blueht" || kv.first == "faden.ende" || kv.first == "garten.linse" || kv.first.rfind("kristall.wach.", 0) == 0 || (kv.first.rfind("bitte.", 0) == 0 && kv.first != "bitte.folgen" && kv.first.find(".rat") == std::string::npos))) feed(h, kv.first, kv.first == "garten.linse" || kv.first.rfind("bitte.", 0) == 0 || kv.first.rfind("bau.", 0) == 0 ? int(kv.second) : 1); if (const int z = stromZustand(f)) feed(h, "glutstrom", z); return h; }
uint64_t stockKey(const Facts& f) {
	uint64_t h = 14695981039346656037ull; for (const char* k : {"flachs", "garn", "segeltuch", "seil", "segel.erstes", "ton", "nass.krug", "nass.ziegel", "trocken.krug", "trocken.ziegel", "ofen.krug", "ofen.ziegel", "ofen.holz", "ofen.gebrannt", "krug", "ziegel", "gemuese", "vorrat", "fest", "lichtkrug"}) if (const int v = n(f, k)) feed(h, k, v);
	feed(h, "garten", int(sat(f.get("garten")) * 8)); feed(h, "feld", int(sat(f.get("feld")) * 8)); feed(h, "briefe", std::min(8, n(f, "paket.zahl"))); feed(h, "eis", f.has("keller.kalt")); if (f.has("a.muster")) for (int i = 0; i < kBanners; ++i) feed(h, "fahne." + std::to_string(i), 1 + bannerPattern(f, i)); feed(h, "kalt", cellarCold(f)); feed(h, "heiss", kilnHot(f)); feed(h, "trocknung", int(f.get("trocknung") * 4)); return h;
}

// ------------------------------------------------------------------ Lauf der Stunden
bool Game::npcHere(const Npc& q) const { return q.folk() >= 0 || q.mirror() ? !q.day.empty() || mod.saga.holds(q.name) || mod.film.spielt(q.name) : q.name == "Nilo" && niloAway(f) ? q.m.p.z < -900 : q.name != "Ilda" || f.has("ilda.da"); }
const char* Game::feastWhy() const {
	if (const QuestAct* a = questAct("tafel.decken"); !a->can(f)) return a->why(f) ? a->why(f) : ""; if (hour < 17 || hour > 20.5f) return "Gefeiert wird am Abend, wenn alle Feierabend haben."; if (rain > .4f && !f.has("laube")) return "Bei Regen isst hier niemand draussen. Unter dem Platz liegen alte Wurzeln. Ein Dach aus Ranken wäre schön."; return nullptr;
}
void Game::startFeast(int pl) {
	if (!act(pl, "tafel.decken")) return; const bool first = f.get("fest.zahl") < 2; f.set("fest.tag", day + 1); emit(EvKind::Sound, -1, kSquare + V3{0, 0, 1}, "geschirr"); emit(EvKind::Effect, -1, kSquare + V3{0, -.2f, 1.f}, "fest"); emit(EvKind::Step, -1, kSquare, first ? "Das erste Fest seit zwanzig Jahren" : "Ein Fest in Lärchenfall", "Wer tagsüber zusammen arbeitet, sitzt am Abend zusammen.");
}
// Wer neben wem sitzt: Lehrling bei der Meisterin, Gartenleute beieinander, der Rest nach alter Gewohnheit. Platz gerade = Suedbank, ungerade = gegenueber.
Spot Game::feastSpot(const Npc& q) const {
	const bool l = f.has("a.lehrling"), g = f.has("a.garten"); std::vector<std::string> o = l ? std::vector<std::string>{"Yuna", "Fenja", "Nilo", "Mira", "Aurel", "Ilda"} : g ? std::vector<std::string>{"Yuna", "Fenja", "Nilo", "Mira", "Aurel", "Ilda"} : std::vector<std::string>{"Yuna", "Mira", "Nilo", "Fenja", "Aurel", "Ilda"};
	int k = 0; for (size_t i = 0; i < o.size(); ++i) if (o[i] == q.name) k = int(i); static const float x[3] = {-.5f, .55f, 1.95f}; const bool s = k % 2 == 0; return {hour, "platz", Act::Dine, kSquare + V3{x[k / 2], -.2f + (s ? -.98f : .98f), .45f}, s ? kPi * .5f : -kPi * .5f};
}
bool Game::kilnOccupied() const { auto in = [](V3 p) { const V3 q = p - kKiln; return q.z > -1 && q.z < 3 && (len(flat(q)) < 1.75f || (std::fabs(q.x) < .85f && q.y < -1.f && q.y > -2.6f)); }; for (const Player& p : players) if (p.used && in(p.m.p)) return true; for (const Npc& q : npcs) if (npcHere(q) && in(q.m.p)) return true; return false; }
bool Game::lightKiln(int pl) {
	const QuestAct* a = questAct("ofen.zuenden"); if (!a->can(f)) { if (pl >= 0) emit(EvKind::Toast, pl, kKilnMouth, a->why(f)); return false; } if (kilnOccupied()) { if (pl >= 0) emit(EvKind::Toast, pl, kKilnMouth, "Da steht noch jemand in der Kammer."); return false; }
	a->apply(f, 0); boxesDirty = true; const bool first = f.get("ofen.lief") < 2; if (first) f.set("ofen.tag", day * 24 + hour + 1); emit(EvKind::Effect, -1, kKilnMouth, "zuenden"); emit(EvKind::Sound, -1, kKilnMouth, "ofen.an"); if (first) emit(EvKind::Step, -1, kKilnMouth, "Der Ofen brennt", "Ein paar Stunden Feuer, dann muss er auskühlen. Ein Windstoss ins Schürloch macht ihn heisser."); else if (pl >= 0) emit(EvKind::Toast, pl, kKilnMouth, "Das Feuer zieht an."); return true;
}
void Game::ildaArrives() {
	f.set("ilda.da", 1); const int i = npcIndex("Ilda"), nd = world.nav.find("weg.suedweg.30"); if (i < 0 || nd < 0) return; Npc& q = npcs[size_t(i)]; const V3 p = world.nav.n[size_t(nd)].p; q.m.teleport(p + V3{0, 0, .05f}, 2.4f); q.spot = -1; q.homeNode = nd; q.act = Act::Walk; q.arrived = q.hasSeat = q.seated = q.leaving = false; q.w.start({}); emit(EvKind::Step, -1, kKilnMouth, "Jemand kommt den Südweg herunter", "Sie hat den Rauch gesehen.");
}
// Fortlaufend: alles, was von selbst weitergeht. dh in Spielstunden, hoechstens eine Viertelstunde je Aufruf.
void Game::tickCraft(float dh, bool skip) {
	const float nass = std::max(rain, wet > .6f ? .5f : 0.f); f.set("ton.vorrat", std::min(float(kPitMax), f.get("ton.vorrat") + dh / kPitHours * (1 + nass)));
	if (f.has("nass.krug") || f.has("nass.ziegel")) { const float t = f.get("trocknung") + dh / kDryHours * (f.has("a.kacheln") ? (kilnHot(f) ? 3.f : 2.f) : (rain > .3f ? .6f : 1.f) * (kilnHot(f) ? 2.f : 1.f)); f.set("trocknung", t); if (t >= 1) dryLoft(); } else f.set("trocknung", 0);
	if (kilnHot(f)) { const float o = f.get("ofen"), t = o + dh / (o < 1 ? kFireHours : kCoolHours); f.set("ofen", t); if (o < 1 && t >= 1) { f.set("ofen", 1.0001f); emit(EvKind::Sound, -1, kKiln, "ofen.aus"); }
		if (t >= 2) { f.set("ofen", 0); f.set("ofen.gebrannt", 1); boxesDirty = true; emit(EvKind::Sound, -1, kKiln + V3{0, -2, 1}, "ofentuer"); if (!f.has("ofen.geleert")) emit(EvKind::Step, -1, kKiln, "Der erste Brand", "Die Setztür steht offen. Die Ware klingt, wenn man daran klopft."); else if (!f.has("a.toepferin")) emit(EvKind::Toast, -1, kKiln, "Der Brand ist fertig."); } }
	bathHours(dh); f.set("garten", sat(f.get("garten") + dh * (.03f + .05f * nass + (f.has("a.tonrohr") ? .04f : 0.f)))); f.set("keller.kalt", std::max(0.f, f.get("keller.kalt") - dh)); f.set("wohl", std::max(0.f, f.get("wohl") - dh));
	if (!f.has("ilda.da") && f.has("ofen.lief") && hour > 7 && hour < 18 && day * 24 + hour + 1 > f.get("ofen.tag") + 4) ildaArrives();
	if (f.has("fest")) { if (hour > 22.4f || hour < 12) { f.set("fest", 0); f.set("wohl", 20); emit(EvKind::Toast, -1, kSquare, "Die Tafel leert sich. Morgen geht allen die Arbeit leichter von der Hand."); } }
	else if (!skip && f.has("fest.zahl") && hour > 18 && hour < 19 && day + 1 - f.get("fest.tag") >= kFeastEvery && !feastWhy()) startFeast(-1); // wiederkehrendes Fest; verpasst man den Abend, wird es nachgeholt
}
void Game::dryLoft() { for (const char* k : {"krug", "ziegel"}) { const std::string w = std::string("nass.") + k; f.add(std::string("trocken.") + k, f.get(w)); f.set(w, 0); } f.set("trocknung", 0); if (!f.has("a.toepferin")) emit(EvKind::Toast, -1, kPott + V3{0, 0, 4}, "Die Ware unter dem Dach ist trocken."); }
// Bewohner arbeiten nur, solange sie wirklich am Platz sind: nach einer halben bis Dreiviertelstunde Anwesenheit ein Handgriff.
// Beim Ueberspringen der Zeit (Schlafen) gilt der Tagesplan, weil niemand laeuft.
void Game::craftWork(float dh, bool skip) {
	if (f.has("fest")) return; for (Npc& q : npcs) {
		const bool il = q.name == "Ilda", ni = q.name == "Nilo", mi = q.name == "Mira"; if (!(il ? f.has("a.toepferin") && f.has("ilda.da") : (ni || mi) && f.has("a.garten"))) continue; const Spot& sp = npcSpot(q.name, f, hour); const std::string at = sp.node; const bool job = il ? at == "grube" || at == "topf.scheibe" || at == "topf.gestell" || at == "ofen.vor" || at == "ofen.schuer" : at == (ni ? "garten.2" : "keller.innen");
		if (!job) { q.work = 0; continue; } if (!skip && (!q.arrived || !q.seated || q.spot >= 90 || distXY(q.m.p, sp.off) > 1.f)) continue; const float per = il ? .5f : .75f; q.work += dh; if (q.work < per) continue; q.work -= per;
		if (ni) { if (!act(-1, "garten.ernten")) f.set("garten", sat(f.get("garten") + .06f)); } else if (mi) act(-1, "vorrat.anlegen");
		else if (at == "grube") act(-1, "ton.graben");
		else if (at == "topf.scheibe") { const int j = n(f, "krug") + n(f, "nass.krug") + n(f, "trocken.krug") + n(f, "ofen.krug"), t = n(f, "ziegel") + n(f, "nass.ziegel") + n(f, "trocken.ziegel") + n(f, "ofen.ziegel"); if (j <= t && j < kJugCap) act(-1, "krug.drehen"); else if (t + tileYield(f) <= kTileCap) act(-1, "ziegel.formen"); else if (j < kJugCap) act(-1, "krug.drehen"); }
		else if (at == "topf.gestell") { if (f.has("trocknung")) { f.add("trocknung", .15f); if (f.get("trocknung") >= 1) dryLoft(); } }
		else { act(-1, "ofen.raeumen"); const bool idle = !kilnHot(f) && !f.has("ofen.gebrannt"); if (idle && dry(f) >= 4) act(-1, "ofen.beladen"); if (idle && kilnLoad(f) >= 4) { if (!f.has("ofen.holz") && !act(-1, "ofen.holz") && f.get("bretter.vorrat") >= 1) { f.add("bretter.vorrat", -1); f.set("ofen.holz", 1); } lightKiln(-1); } }
	}
}
// Schlafen und Warten: die Welt laeuft in Viertelstunden weiter, nichts bleibt liegen
void Game::skipTo(float h) { float left = h - hour; if (left <= 0) left += 24; while (left > 0) { const float d = std::min(.25f, left); left -= d; hour += d; if (hour >= 24) { hour -= 24; day += 1; } produce(d, true); } hour = h; parcel = ParcelState{}; bornFauna(); } // ein Frachtpaket am Faden oder auf Abwegen ist ueber Nacht heimgeflogen

// ------------------------------------------------------------------ Kraefte an diesen Orten. true: etwas ist geschehen
void Game::craftWind(V3 chest, V3 d) {
	if (kilnHot(f) && f.get("ofen") < 1 && dist(chest, kKilnMouth) < 4.5f && dot(norm(flat(kKilnMouth - chest)), d) > .6f) { f.set("ofen", std::min(.999f, f.get("ofen") + .08f)); emit(EvKind::Effect, -1, kKilnMouth, "anfachen", {}, 1, d); emit(EvKind::Sound, -1, kKilnMouth, "ofen.an"); }
	const V3 l = chest - kPott; if (std::fabs(l.x) < 5 && std::fabs(l.y) < 4 && l.z > kPottF1 && l.z < kPottF1 + 4 && (f.has("nass.krug") || f.has("nass.ziegel"))) { f.add("trocknung", .12f); if (f.get("trocknung") >= 1) dryLoft(); }
}
void Game::craftWater(V3 at, float q) {
	if (std::fabs(at.x - kBeet.x) < 3.6f && std::fabs(at.y - kBeet.y) < 2.8f && std::fabs(at.z - kBeet.z) < 2) f.set("garten", sat(f.get("garten") + q * .14f)); if (distXY(at, kClay) < 2) f.set("ton.vorrat", std::min(float(kPitMax), f.get("ton.vorrat") + q * .35f));
	if (kilnHot(f) && distXY(at, kKiln) < 2.8f && std::fabs(at.z - kKiln.z - 2) < 5 && int((time) * 5) != int((time - .034) * 5)) emit(EvKind::Effect, -1, at, "dampf"); // zischt, loescht aber nichts
}
bool Game::craftFrost(V3 at) { if (dist(at, kTrough) > 1.3f || f.get("keller.kalt") > kIceHours - 1) return false; const bool was = cellarCold(f); f.set("keller.kalt", kIceHours); emit(EvKind::Effect, -1, kTrough + V3{0, 0, .05f}, "frost", {}, 1.f, {1, 0, 0}); emit(EvKind::Sound, -1, kTrough, "kraft.frost"); if (!was) emit(EvKind::Step, -1, kTrough, "Eis im Trog", "Zwei Tage lang bleibt das Gewölbe kalt genug zum Einlegen."); return true; }
bool Game::craftRoot(V3 at) { if (distXY(at, kSquare + V3{1.2f, -.2f, 0}) > 3.2f || std::fabs(at.z - kSquare.z) > 1.4f || !questAct("laube.rufen")->can(f)) return false; act(-1, "laube.rufen"); emit(EvKind::Effect, -1, kSquare + V3{-1.5f, -2.f, 0}, "wurzel", {}, 1, {5.f, 0, .1f}); emit(EvKind::Effect, -1, kSquare + V3{-1.5f, 1.6f, 0}, "wurzel", {}, 1, {5.f, 0, .1f}); emit(EvKind::Effect, -1, kSquare + V3{1.2f, -.2f, 2.4f}, "laube"); emit(EvKind::Sound, -1, kSquare, "kraft.wurzel"); emit(EvKind::Step, -1, kSquare, "Eine Laube am Dorfplatz", "Die alten Wurzeln haben zugehört. Darunter bleibt es auch bei Regen trocken."); return true; }

void Game::craftInteracts(int pl, const AddFn& add, const QuestFn& quest) const {
	const V3 pp = players[size_t(pl)].m.p + V3{0, 0, 1}; aditInteracts(pl, add);
	if (distXY(pp, kPott) < 18) {
		quest("ton.graben", "Lehm stechen", kClay + V3{0, .1f, .5f}, 2.f, .3f); quest("krug.drehen", "Krug drehen (1 Lehm)", kThrow + V3{0, 0, .8f}, 1.8f, .4f); quest("ziegel.formen", tileYield(f) > 2 ? "Drei Ziegel formen (1 Lehm)" : "Zwei Ziegel formen (1 Lehm)", kPott + V3{2.7f, -.35f, .95f}, 1.8f, .3f); if (loftUsed(f)) add("gestell", "Trockengestell ansehen", kPott + V3{1.6f, 2.5f, kPottF1 + .9f}, 2.f, false, -.1f, nullptr);
		{ const V3 t = wareSlot(n(f, "ziegel") >= kTileCap ? Ware::Tile : Ware::Jug, 5).p; if (questAct("schamotte")->can(f)) add("schamotte", n(f, "ziegel") >= kTileCap ? "Vier Ziegel zu Schamotte stossen" : "Zwei Krüge zu Schamotte stossen", t, 1.8f, false, -.1f, nullptr); }
		const V3 door = kKiln + V3{0, -1.7f, 1.1f}; if (f.has("ofen.gebrannt") || kilnHot(f)) quest("ofen.raeumen", "Ofen ausräumen", kilnHot(f) ? kKiln + V3{0, -2.3f, 1.1f} : door, 1.9f, .6f); else quest("ofen.beladen", "Trockene Ware einsetzen", door, 1.9f, .5f);
		quest("ofen.holz", "Holz auflegen (1 Brett)", kKilnMouth, 1.8f, .3f); if (questAct("ofen.zuenden")->can(f)) add("ofen.zuenden", "Feuer legen", kKilnMouth, 1.8f, false, .7f, hasPower(pl, Power::Ember) ? nullptr : "Dafür braucht es Glut. Hinter dem Wasserfall kriechen rotgoldene Falter aus dem Moos.");
	}
	if (distXY(pp, kKeller) < 16) {
		quest("garten.ernten", "Gemüse ernten", kBeet + V3{clampf(pp.x - kBeet.x, -2.6f, 2.6f), pp.y < kBeet.y ? -.2f : .2f, .5f}, 1.5f, .1f); if (!cellarCold(f)) add("keller.kuehlen", "Wasser im Trog gefrieren", kTrough, 1.8f, false, .5f, hasPower(pl, Power::Frost) ? nullptr : "Das Wasser ist nur kühl. Mit dem blauen Eis vom Gipfel liesse es sich gefrieren."); quest("vorrat.anlegen", "Vorrat einlegen (2 Gemüse, 1 Krug)", kKeller + V3{0, .1f, 1.1f}, 1.7f, .3f);
	}
	if (distXY(pp, kSquare) < 8 && f.has("a.bank")) { const V3 t = kSquare + V3{clampf(pp.x - kSquare.x, -1.f, f.has("a.tafel") ? 3.2f : 1.f), -.2f, .9f}; if (const char* w = feastWhy(); f.has("a.tafel") && !(w && !*w)) add("tafel.decken", "Tafel für alle decken", t, 1.9f, false, .4f, w); if (!f.has("laube")) add("laube.rufen", "Alte Wurzeln rufen", t, 1.9f, false, .1f, hasPower(pl, Power::Root) ? nullptr : "Unter dem Platz liegen alte Wurzeln. Wer sie rufen könnte, hätte hier ein Dach aus Ranken."); }
}
bool Game::craftUse(int pl, const std::string& id, V3 at, bool& ok) {
	auto snd = [&](const char* s) { emit(EvKind::Sound, -1, at, s); }; auto toast = [&](std::string t) { emit(EvKind::Toast, pl, at, std::move(t)); }; ok = true; if (aditUse(pl, id, at)) return true;
	if (id == "gestell") { const int w = n(f, "nass.krug") + n(f, "nass.ziegel"), d = dry(f); const float t = f.get("trocknung"); toast((d ? std::to_string(d) + (d == 1 ? " Stück ist trocken. " : " Stück sind trocken. ") : std::string()) + (w ? std::to_string(w) + (t < .35f ? " sind noch ganz feucht." : t < .7f ? " sind halb trocken." : " sind fast trocken.") + " Ein Windstoss hilft." : std::string())); return true; }
	if (id == "ofen.zuenden") { ok = lightKiln(pl); return true; } if (id == "keller.kuehlen") { ok = craftFrost(kTrough); return true; } if (id == "laube.rufen") { ok = craftRoot(kSquare); return true; }
	if (id == "tafel.decken") { if (const char* w = feastWhy()) { if (*w) toast(w); ok = false; } else startFeast(pl); return true; }
	struct M { const char *id, *snd, *text; }; static const M ms[] = {{"ton.graben", "lehm", "Zwei Klumpen Lehm in den Trog getragen."}, {"krug.drehen", "scheibe", "Ein Krug steht auf dem Trockengestell."}, {"ziegel.formen", "lehm", "Zwei Ziegel liegen zum Trocknen."}, {"ofen.beladen", "geschirr", "Die Ware steht im Ofen."}, {"ofen.holz", "nehmen", "Das Holz liegt im Schürloch."}, {"ofen.raeumen", "geschirr", "Gebrannt und eingeräumt."}, {"schamotte", "geschirr", "Zu Schamotte gestossen und unter den Lehm gemischt. Damit reisst er beim Brennen weniger."}, {"garten.ernten", "nehmen", "Drei Körbe Gemüse in den Erdkeller gebracht."}, {"vorrat.anlegen", "geschirr", "Ein Topf Vorrat steht auf dem Bord."}};
	for (const M& m : ms) if (id == m.id) { ok = act(pl, m.id); if (ok) { snd(m.snd); std::string t = m.text; if (id == "ziegel.formen" && tileYield(f) > 2) t = "Drei Ziegel liegen zum Trocknen."; if (id == "ofen.raeumen") t += " Krüge " + std::to_string(n(f, "krug")) + "/" + std::to_string(kJugCap) + ", Ziegel " + std::to_string(n(f, "ziegel")) + "/" + std::to_string(kTileCap) + "."; else if (id == "ofen.beladen") t += " " + std::to_string(kilnLoad(f)) + "/" + std::to_string(kKilnCap) + "."; else if (id == "vorrat.anlegen") t += " " + std::to_string(n(f, "vorrat")) + "/" + std::to_string(kJarCap) + "."; toast(t); if (id == "krug.drehen") emit(EvKind::Effect, -1, kThrow + V3{0, 0, .85f}, "scheibe"); } return true; }
	return false;
}
} // namespace aether
