// Daten fuer die HTML-Oberflaeche. Liest nur, rechnet keine Regeln. Felder und Beispiele: Web/ui/lagen.js
#include "Aether/Turm.h"
#include "Aether/Region.h"
#include "Regions/Regions.h"
#include "Aether/Fern.h"
#include "Aether/HudData.h"
#include "Aether/Aurelion.h"
#include "Aether/Bath.h"
#include "Aether/Boss.h"
#include "Aether/Errand.h"
#include "Aether/Layout.h"
#include "Aether/Session.h"
#include "Aether/Tale.h"
#include "Aether/Karte.h"
#include "ViewJson.h"

namespace aether {
// ------------------------------------------------------------------ Seiten: eine Zeile je Seite, false heisst «jetzt nichts zu zeigen»
bool viewHandel(Session& s, Json& j); bool viewTalk(Session& s, Json& j); bool viewEnd(Session& s, Json& j); bool viewJournal(Session& s, Json& j); bool viewBook(Session& s, Json& j); bool viewGrund(Session& s, Json& j); // Private/View<Seite>.cpp
bool pagePause(Session& s, Json& j); bool pageOptions(Session& s, Json& j); bool pageKeys(Session& s, Json& j); bool pageCoop(Session& s, Json& j); // Private/ViewMenu.cpp
bool viewBag(Session& s, Json& j); bool viewTraits(Session& s, Json& j); bool viewSkills(Session& s, Json& j); // Private/ViewTasche.cpp
bool viewBuild(Session& s, Json& j); bool viewPattern(Session& s, Json& j); /* Private/ViewBauen.cpp */ bool viewMap(Session& s, Json& j); bool viewMapWays(Session& s, Json& j); bool viewMapPlan(int sheet, Json& j); // Private/ViewKarte.cpp
bool viewHeld(Session& s, Json& j); bool viewHeldAll(Session& s, Json& j); // Private/ViewHero.cpp
struct UiPage { const char* name; bool (*write)(Session&, Json&); };
static const UiPage kUiPages[] = {
	{"laden", viewHandel}, {"grund", viewGrund}, {"gespraech", viewTalk}, {"abspann", viewEnd}, {"tagebuch", viewJournal}, {"hueterbuch", viewBook},
	{"karte", viewMap}, {"muster", viewPattern}, {"kartenwege", viewMapWays}, {"tasche", viewBag}, {"werte", viewTraits}, {"fertigkeiten", viewSkills},
	{"held", viewHeld}, {"heldkatalog", viewHeldAll},
	{"pause", pagePause}, {"einstellungen", pageOptions}, {"tasten", pageKeys}, {"koop", pageCoop},
};
// Auftraege der Seiten, die keine Order sind (Textform wie «anlegen 12 waffe1»): eine Zeile je Leser
using UiDeed = bool (*)(Session&, const std::string&);
static const std::vector<UiDeed> kUiDeeds = {};

static const char* const kArmSign[] = {"schwert", "grossschwert", "zwillinge", "speer", "hammer", "bogen", "stab", "sense"};
static const char* const kElemSign[] = {"", "licht", "glut", "frost", "sturm", "dorn", "flut"};
static const char* const kPageName[] = {"", "titel", "pause", "tagebuch", "einstellungen", "einstellungen", "staende", "staende", "koop", "muster", "laden", "gespraech", "held", "grund", "abspann", "karte", "tasche", "werte", "fertigkeiten"}; // wie enum Page
std::string gearSign(const Gear& q); double worthOf(const Gear& q); // auch fuer ViewHandel.cpp
std::string gearSign(const Gear& q) { if (q.weapon()) return kArmSign[size_t(q.arm())]; for (const char* w : {"kopf", "brust", "haende", "beine"}) if (q.def.size() > 5 && q.def.find(std::string(".") + w) != std::string::npos) return w; return "talisman"; }
double worthOf(const Gear& q) { return double(q.power()) * double(growth(float(q.level))); }

// ------------------------------------------------------------------ Blick
struct Eye { // Weltpunkt -> Bildanteile 0..1
	V3 p; Quat inv; float kx, ky; Eye(const Show& s, float w, float h) : p(s.cam.out.p), inv(s.cam.out.q.inv()) { const float t = std::tan(rad(viewFov(s.cam.out.fov, w, h)) * .5f); kx = .5f / t; ky = kx * w / std::max(1.f, h); }
	bool at(V3 w, V2& o) const { const V3 d = rot(inv, w - p); if (d.x < .15f) return false; o = {.5f + d.y * kx / d.x, .5f - d.z * ky / d.x}; return true; }
	bool in(V3 w, float m, V2& o) const { return at(w, o) && o.x > m && o.x < 1 - m && o.y > m && o.y < 1 - m; }
	// Zeichen, das nie verschwindet: im Bild am Ort, sonst auf der Linie von der Mitte dorthin am Rahmen. Derselbe Rahmen gilt fuer beides, darum springt beim Uebergang nichts. Hinter der Kamera sinkt es nach unten, damit es links und rechts um die Figur herum wandert statt durch sie hindurch
	bool pin(V3 w, V2& o, float& a) const { const V3 d = norm(rot(inv, w - p), {1, 0, 0}); V2 v{d.y * kx, smooth(0.f, -1.f, d.x) - d.z * ky}; const float edge = std::max(std::fabs(v.x) / kRimX, (v.y < 0 ? -v.y / kRimT : v.y / kRimB)); const bool in = d.x > 0 && edge <= d.x; const float k = 1 / (in ? d.x : std::max(edge, 1e-4f)); o = {.5f + v.x * k, .5f + v.y * k}; a = std::atan2(v.x * ky, -v.y * kx); return in; }
	static constexpr float kRimX = .46f, kRimT = .40f, kRimB = .36f; // Mitte bis Rahmen: Seiten, oben, unten
	float side(V3 w) const { const V3 d = rot(inv, w - p); return std::atan2(d.y, d.x); }                       // 0 vorn, > 0 rechts
};
static void spot(Json& j, V2 q) { j.put("x", double(q.x), 4).put("y", double(q.y), 4); }
static void pin(Json& j, const Eye& e, V3 w) { V2 q; float a = 0; const bool in = e.pin(w, q, a); spot(j, q); if (!in) j.put("rand", double(a), 3); } // rand: Richtung des Pfeils im Bild, 0 oben, > 0 rechts herum

// ------------------------------------------------------------------ Was zwischen zwei Bildern geschieht
constexpr float kBundleT = .45f; constexpr int kBundle = 4; // Zwillingsklingen und Mehrfachtreffer ergeben eine Zahl, aber hoechstens so lange nach dem ersten Treffer und hoechstens so viele
static bool mine(const GameEvent& e, int pl) { return e.b == std::to_string(pl); }
void HudFeed::put(std::string t, bool note) { out.push_back({std::move(t), note}); if (out.size() > kWait) out.erase(out.begin()); }
void HudFeed::tell(const std::string& t) { // jede Meldung kommt durch Hud::toast, auch die aus dem Spielablauf
	for (int r = 0; r < int(Rarity::Count); ++r) if (t.rfind(std::string(rarityName(Rarity(r))) + ": ", 0) == 0) return; // Funde haben ihre eigene Karte
	Json j; j.open('{').put("e", "meldung").put("t", t).close('}'); for (const Said& q : out) if (q.note && q.json == j.s) return; put(std::move(j.s), true);
}
void HudFeed::event(const Game& g, const GameEvent& e, int pl) {
	if (e.player >= 0 && e.player != pl) return; Json j; j.open('{'); auto go = [&] { j.close('}'); put(std::move(j.s)); };
	const Player& P = g.players[size_t(pl)]; const bool near = dist(e.p, P.m.p) < 90;
	switch (e.kind) {
	case EvKind::Step: case EvKind::Upgrade: if (e.a.rfind("Stufe ", 0) == 0) return; j.put("e", "moment").put("t", e.a).put("s", e.b).put("bau", e.kind == EvKind::Upgrade); go(); break;
	case EvKind::Effect:
		if (e.a == "schaden") { if (!near || e.b.empty() || std::atoi(e.b.c_str()) != pl) return; const bool crit = e.b.back() == 'v'; for (Num& n : nums) if (n.age < kBundleT && n.hits > 0 && n.hits < kBundle && dist(n.p, e.p) < 1.6f) { n.n += e.k; n.t = std::min(n.t, .10f); n.crit |= crit; ++n.hits; return; } nums.push_back({++numId, e.p, e.k, 0, crit, 1}); if (nums.size() > 14) nums.erase(nums.begin()); return; }
		if (e.a == "wurfscheibe") { if (e.k > 0) nums.push_back({++numId, e.p, e.k, 0, !e.b.empty() && e.b.back() == 'l', 0}); return; }
		if (e.a == "getroffen" && mine(e, pl)) { if (bites.size() < 8) bites.push_back(e.d * -1.f); return; }
		if ((e.a == "pariert" || e.a == "geblockt" || e.a == "block.bricht" || e.a == "ausgewichen") && mine(e, pl)) { j.put("e", "wort").put("a", e.a); go(); return; }
		if (e.a == "beute" && int(e.k) == pl) { j.put("e", "ware").put("id", e.b).put("n", itemName(e.b)); go(); return; }
		if (e.a == "stufe.auf" && mine(e, pl)) { const Stats* st = g.mod.rpg.stats(g, pl); const int L = int(e.k + .5f); j.put("e", "stufe").put("n", L).put("pkt", st ? st->open() : 0); for (int i = 0; i < 3; ++i) if (kSkillLevel[i] == L && L > 1) j.put("kunst", g.mod.waffen.skillName(g, pl, blowOf(g.mod.waffen.arm(g, pl), Blow(int(Blow::F1) + i)))); go(); return; }
		if (e.a == "tasche.nimm") { const Pack* p = g.mod.tasche.pack(g, pl); const Gear* q = nullptr; if (p) for (const Gear& x : p->all) if (int(x.rar) == int(e.k) && (!q || x.id > q->id) && std::find(shown.begin(), shown.end(), x.id) == shown.end()) q = &x; if (q) shown.push_back(q->id); if (shown.size() > 40) shown.erase(shown.begin()); /* mehrere auf einmal: jedes Stueck einmal */ j.put("e", "fund").put("r", int(e.k)); if (q) { double worn = -1; for (int i = 0; i < kSlots; ++i) if (q->fits(GearSlot(i))) { const Gear* w = p->at(GearSlot(i)); const double v = w && w->id != q->id ? worthOf(*w) : 0; worn = worn < 0 ? v : std::min(worn, v); } const double v = worthOf(*q); j.put("id", q->id).put("n", q->name()).put("z", gearSign(*q)).put("st", q->level).put("b", worn < 0 ? 0 : v > worn * 1.02 ? 1 : v < worn * .98 ? -1 : 0); } go(); return; }
		if (e.a == "hueter.bricht" || e.a == "nyxar.bricht" || e.a == "aurelion.gefesselt" || e.a == "aurelion.stuerzt") { if (near) { j.put("e", "bricht"); go(); } return; }
		if (e.a == "hueter.faellt" || e.a == "nyxar.frei" || e.a == "aurelion.frei") { if (!near) return; std::string n = e.a == "nyxar.frei" ? "Nyxar" : "Aurelion", t = e.a == "nyxar.frei" ? "Der Thron ist leer." : "Das Siegel ist gelöst.", a = e.a == "nyxar.frei" ? "nyxar" : "aurelion"; int st = e.a == "nyxar.frei" ? 31 : 34;
			if (e.a == "hueter.faellt") { const int i = wardenIndex(e.b); if (i < 0) return; const std::string full = wardenDef(i).name; const size_t c = full.find(", "); n = full.substr(0, c); t = c == std::string::npos ? "" : full.substr(c + 2); if (!t.empty() && t[0] >= 'a' && t[0] <= 'z') t[0] = char(t[0] - 32); a = "hueter"; st = wardenLevel(i, std::max(1, int(e.k + .5f))); }
			j.put("e", "sieg").put("n", n).put("t", t).put("a", a).put("st", st).put("rang", std::max(1, e.a == "hueter.faellt" ? int(e.k + .5f) : 1)).put("band", a == "aurelion" ? "Befreit" : "Besiegt"); go(); return; }
		return;
	default: return;
	}
}
static const char* placeLine(const std::string& id) { return id == "laerchenfall" ? "Das Dorf unter den Lärchen" : id == "valdoria" ? "Bergdorf am See" : id == "dreistegen" ? "Drei Stege, ein Fluss" : id == "seraphina" ? "Über den Wolken" : id == "nocthollow" ? "Wo das Licht leise spricht" : ""; }
void HudFeed::tick(const Game& g, float dt, int pl) {
	const Player& P = g.players[size_t(pl)]; for (Num& n : nums) n.age += dt; for (size_t i = nums.size(); i-- > 0;) if ((nums[i].t += dt) > (nums[i].crit ? 1.35f : 1.05f)) nums.erase(nums.begin() + ptrdiff_t(i));
	for (auto& [k, l] : lives) { l.t += dt; l.seen += dt; } for (auto it = lives.begin(); it != lives.end();) it = it->second.seen > 1 ? lives.erase(it) : std::next(it);
	std::vector<Foe> F; g.foes(F); for (const Foe& t : F) { float k = -1; if (t.kind == FoeKind::Mob) { const Mob& b = g.mobs[size_t(t.idx)]; k = sat(b.hp / b.full()); } else if (t.kind == FoeKind::Beast) k = sat(g.fauna[size_t(t.idx)].hp / 6); if (k < 0 || dist(t.mid(), P.m.p) > 60) continue; const auto [it, neu] = lives.try_emplace(t.key()); Life& l = it->second; if (!neu && k < l.k - .001f) l.t = 0; l.k = k; l.seen = 0; }
	optT += dt; stepT += dt; ortT += dt;
	// Erfahrung und Funken: was dazukommt, kurz gesammelt, damit fuenf kleine Wesen eine Zeile ergeben
	if (const Stats* st = g.mod.rpg.stats(g, pl)) { if (funken >= 0) { const float dx = st->level == level ? st->xp - xp : st->level > level ? levelXp(level) - xp + st->xp : 0; const double df = st->funken - funken; if (dx > .05f) { pendXp += dx; pendT = 0; } if (df > .5) { pendFunken += float(df); pendT = 0; } } funken = st->funken; xp = st->xp; level = st->level; }
	if ((pendT += dt) > .45f && (pendXp > .5f || pendFunken > .5f)) { Json j; j.open('{').put("e", "lohn").put("xp", double(pendXp)).put("funken", double(pendFunken)).close('}'); put(std::move(j.s)); pendXp = pendFunken = 0; }
	// Niederlage
	const bool down = P.fight.down > 0; if (down && !wasDown) { Json j; j.open('{').put("e", "niederlage").close('}'); put(std::move(j.s)); nums.clear(); } wasDown = down;
	// Wo bin ich: Ortsnamen beim Ankommen, frueh genug und nie zweimal kurz hintereinander
	if (ortT > .5f) { ortT = 0; std::string id, name; const Realm r = realmAt(P.m.p); const auto& V = villages(); if (r == Realm::Valley && distXY(P.m.p, layout::kSquare) < 30) { id = "laerchenfall"; name = "Lärchenfall"; } for (size_t i = 0; i < V.size(); ++i) if (V[i].realm == r && distXY(P.m.p, villageMid(i)) < 42) { id = V[i].id; name = V[i].name; }
		if (fernAt(P.m.p) == Fern::Turm) { const std::string o = "turm" + std::to_string(g.mod.turm.plan().stimmung); if (ort != o) { Json j; j.open('{').put("e", "ort").put("t", turmStimmung(g.mod.turm.plan().stimmung)).put("s", "Turm der Winde").close('}'); put(std::move(j.s)); ort = o; } hatte = "da"; return; }
		if (fernAt(P.m.p) != Fern::Kein) { const RegionDef& d = regionBook(regionAt(P.m.p)).def; if (ort != d.id) { Json j; j.open('{').put("e", "ort").put("t", d.name).put("s", d.line).close('}'); put(std::move(j.s)); ort = d.id; } hatte = "da"; return; }
		if (id.empty() && r != Realm::Valley) { id = r == Realm::Sky ? "elysara" : "umbrael"; name = realmName(r); } if (!id.empty() && id != ort) { if (!hatte.empty() || r != Realm::Valley || id != "laerchenfall") { Json j; j.open('{').put("e", "ort").put("t", name).put("s", placeLine(id)).close('}'); put(std::move(j.s)); } } if (!id.empty()) ort = id; else if (r == Realm::Valley) { bool weit = distXY(P.m.p, layout::kSquare) > 70; for (size_t i = 0; i < V.size(); ++i) if (V[i].realm == r && distXY(P.m.p, villageMid(i)) < 80) weit = false; if (weit) ort.clear(); } hatte = "da"; }
}
uint32_t HudFeed::revision(const Session& s) { if (optT > .5f) { optT = 0; std::string t = s.o.save(); if (t != optText) { optText = std::move(t); ++rev; } } return rev; }

// ------------------------------------------------------------------ Hueter: ein Balken fuer alle
struct BossBar { std::string id, name, title, word; int level = 0, rank = 1, phases = 3; float k = 1, guard = 0, show = 1, dark = 0; bool open = false, hit = false; const char* look = "hueter"; };
static bool bossBar(const Game& g, V3 p, BossBar& o) {
	if (const NyxState& B = g.nyx; B.on() && inThrone(p)) { o.id = o.look = "nyxar"; o.name = "Nyxar"; o.title = "Königin der letzten Nacht"; o.level = 31; o.show = B.st == NyxSt::Wake ? smooth(kNyxWake - 1.6f, kNyxWake - .4f, B.t) : B.st == NyxSt::Fade ? 1 - smooth(0, 1.4f, B.t) : 1.f; o.k = B.share(); o.open = B.st == NyxSt::Reel; o.guard = o.open ? 1 - sat(B.t / kNyxReel) : sat(B.poise / (kNyxPoise * std::sqrt(B.scale))); o.word = "Kern offen"; o.hit = B.flash < .12f; if (const float dk = B.dark(); dk > .01f) { bool ok = false; for (int8_t i : B.lit) if (i >= 0) ok |= len(p.xy() - kThrone.xy() - hexC(i)) < kLitR + .25f; o.dark = dk * (ok ? .16f : .42f); } return true; }
	if (const AurState& A = g.aur; A.on() && inCrown(p)) { const bool bound = A.st == AurSt::Bound; o.id = o.look = "aurelion"; o.name = "Aurelion"; o.title = "Der gefesselte Morgen"; o.level = 34; o.show = A.st == AurSt::Wake ? smooth(kAurWake - 1.6f, kAurWake - .4f, A.t) : A.st == AurSt::Free ? 1 - smooth(0, 1.4f, A.t) : 1.f; o.k = A.share(); o.open = A.st == AurSt::Reel || bound; o.guard = A.st == AurSt::Reel ? 1 - sat(A.t / kAurReel) : bound ? 1 - sat(A.t / kAurBound) : sat(A.poise / (kAurPoise * std::sqrt(A.scale))); o.word = bound ? "Himmelssiegel " + std::to_string(std::min(A.seals + 1, kSeals)) + " von " + std::to_string(kSeals) : "Herz offen"; o.hit = A.flash < .12f; return true; }
	if (const WardenFight* w = g.mod.hueter.near(p); w && w->st != WSt::Sleep) { const WKit& K = w->kit(); const std::string full = wardenDef(w->who).name; const size_t c = full.find(", "); o.id = K.id; o.name = full.substr(0, c); o.title = c == std::string::npos ? "" : full.substr(c + 2); o.level = w->level(); o.rank = w->rank; o.phases = K.phases; o.show = w->st == WSt::Wake ? smooth(K.wake - 1.6f, K.wake - .4f, w->t) : w->st == WSt::Down ? 1 - smooth(0, 1.4f, w->t) : 1.f; o.k = w->share(); o.open = w->st == WSt::Reel; o.guard = o.open ? 1 - sat(w->t / K.reel) : sat(w->poise / (K.poise * std::sqrt(w->scale))); o.word = "Haltung gebrochen"; o.hit = w->flash < .12f; return true; }
	return false;
}

// ------------------------------------------------------------------ Turm der Winde: Stockwerk, Regel, was noch fehlt
static void turmTafel(Json& j, const Game& g, int pl) {
	const Turm& U = g.mod.turm; const TurmStock& s = U.plan(); static const char* const lage[] = {"leer", "ansage", "lauf", "frei"}; static const char* const zeichen[] = {"wellen", "gezeichnet", "schwund", "aufstieg", "lichter", "waechter"}; static const char* const regel[] = {"", "gegenwind", "dunkel", "flink", "zehrend"};
	j.key("turm").open('{').put("nr", s.nr).put("von", kTurmStock).put("a", zeichen[size_t(s.art)]).put("t", turmArtName(s.art)).put("st", s.stufe).put("lage", lage[size_t(U.lage)]).put("best", U.best(g, pl)); if (s.regel != TurmRegel::Keine) j.put("r", regel[size_t(s.regel)]).put("rn", turmRegelName(s.regel)); if (s.wellen > 1 && s.art != TurmArt::Aufstieg && s.art != TurmArt::Waechter) j.put("welle", std::min(U.welle, s.wellen)).put("wellen", s.wellen); if (!U.frei() && s.art != TurmArt::Aufstieg && s.art != TurmArt::Waechter) j.put("rest", U.kaempft() ? U.rest : 0);
	if (s.art == TurmArt::Aufstieg && !U.frei()) j.put("hoch", double(sat((g.players[size_t(pl)].m.p.z - kTurmMid.z) / turmSchacht(s.nr).hoch)), 2); if (s.art == TurmArt::Lichter) { j.key("licht").open('['); for (float l : U.licht) j.num(double(sat(l)), 2); j.close(']'); } if (s.regel == TurmRegel::Gegenwind && U.kaempft()) { float d = 0; const V2 b = turmBoe(s, U.t, &d); if (d > .01f || len(b) > .5f) j.put("boe", double(d), 2); } j.close('}');
}

// ------------------------------------------------------------------ Ein Bild
const std::string& HudFeed::write(Session& s) {
	const Game& g = s.g; const Hud& h = s.hud; const int pl = s.local; const Player& P = g.players[size_t(pl)]; const FightState& F = P.fight; const Mover& m = P.m; const Eye eye(s.s, h.ui.w > 1 ? h.ui.w : 1920.f, h.ui.h > 1 ? h.ui.h : 1080.f); const Stats* st = g.mod.rpg.stats(g, pl); const int lvl = st ? st->level : 0; const auto far = [](int foe, int own) { return own > 0 && foe - own >= kTooStrong; };
	Json j; j.s.reserve(3000); j.open('{'); j.put("rev", revision(s)).put("welt", s.epoch).put("seite", kPageName[size_t(h.page) < std::size(kPageName) ? size_t(h.page) : 0]); if (h.page == Page::Keys) j.put("wert", "tasten"); if (h.page == Page::Save) j.put("wert", "sichern"); if (h.page == Page::Load) j.put("wert", "laden"); if (h.page == Page::Journal && h.atPlans) j.put("wert", "ausbau");
	if (h.build && !h.outBuild) j.put("alt", "bauen"); if (h.telescope) j.put("alt", "fernrohr"); if (!s.title && g.introLocks()) j.put("alt", "vorspann"); if (s.fade > .001f) j.put("vorhang", double(s.fade), 3); if (s.usesPad()) j.put("pad", 1);
	const bool an = !s.title && !g.introLocks(); j.put("an", int(an)); auto said = [&] { if (out.empty() && bites.empty()) return; j.key("ereignis").open('['); for (const Said& e : out) j.raw(e.json); for (V3 d : bites) j.open('{').put("e", "getroffen").put("w", double(eye.side(eye.p + d * 10.f)), 3).close('}'); j.close(']'); out.clear(); bites.clear(); };
	if (!an) { std::erase_if(out, [](const Said& e) { return !e.note; }); bites.clear(); said(); j.close('}'); text = std::move(j.s); return text; }
	if (h.build && h.outBuild) { j.key("bauen"); viewBuild(s, j); }
	BossBar B; const bool boss = bossBar(g, m.p, B); bool near = boss; for (const Mob& b : g.mobs) near |= b.st != MobSt::Fade && dist(b.p, m.p) < 26; const bool armed = g.armed(pl);
	{ // Ich
		const float top = g.maxLight(); j.key("ich").open('{').put("l", double(F.light), 2).put("lv", double(top), 1).put("a", double(m.stamina), 3); if (m.breath < .995f) j.put("atem", double(m.breath), 3); if (m.mode == Move::Ride && m.rideWild < 0) j.put("greif", double(m.rideKraft), 3); if (Greif::zahm(g)) j.put("zahm", 1); if (armed) j.put("g", double(F.glow), 3);
		if (near || F.light < top - .02f || (F.drawn() && armed) || F.hurt < 6 || (F.glow > .02f && g.mobHour())) j.put("k", 1); if (F.hurt < 1.2f) j.put("wund", double(F.hurt), 2); if (F.down > 0) j.put("ab", double(F.down > 1.1f ? smooth(2.3f, 1.25f, F.down) : smooth(0, 1.f, F.down)), 3); if (const char* wo = m.mode == Move::Climb ? "wand" : m.mode == Move::Glide ? "gleiter" : m.mode == Move::Swim ? "wasser" : m.mode == Move::Air && m.airTime > .25f ? "luft" : m.mode == Move::Ride ? (m.rideAir ? "schwingen" : "sattel") : nullptr) j.put("wo", wo); if (F.charge > .08f) j.put("laden", double(sat(F.charge / std::max(.1f, chargeTime(g.mod.waffen.arm(g, pl))))), 2);
		if (st) j.put("st", lvl).put("xp", double(st->xp / levelXp(st->level)), 3).put("pkt", st->open()).put("funken", st->funken); V2 q; if (eye.at(m.p + V3{0, 0, 1.25f}, q)) { j.put("x", double(q.x), 4).put("y", double(q.y), 4); } j.close('}');
	}
	{ j.key("zustand").open('['); auto stand = [&](const char* z, float k, const char* n) { j.open('{').put("z", z).put("k", double(sat(k)), 2).put("n", n).close('}'); }; if (const float w = g.warmth(pl) / kWarmMax; w > 0) stand("warm", w, "Warm vom Bad"); if (P.soak > .3f) stand("nass", P.soak, "Nass"); j.close(']'); }
	if (armed) { const Arm A = g.mod.waffen.arm(g, pl); const Pack* p = g.mod.tasche.pack(g, pl); auto arm = [&](const Gear* q, Arm a) { j.put("z", kArmSign[size_t(a)]).put("r", q ? int(q->rar) : 0).put("n", q ? q->name() : std::string(armName(a))); if (q && q->elem != Elem::None) j.put("el", kElemSign[size_t(q->elem)]); };
		j.key("hand").open('{'); arm(p ? g.mod.tasche.held(g, pl) : nullptr, A); if (p) if (const Gear* two = p->at(GearSlot(1 - p->hand))) { j.key("zwei").open('{'); arm(two, two->arm()); j.close('}'); } j.close('}');
		j.key("kunst").open('['); for (int i = 0; i < 3; ++i) { const Strike sk = blowOf(A, Blow(int(Blow::F1) + i)); if (sk == Strike::None) continue; j.open('{').put("id", strikeDef(sk).key).put("n", g.mod.waffen.skillName(g, pl, sk)); if (sk != Strike::Wave && lvl > 0 && lvl < kSkillLevel[i]) j.put("ab", kSkillLevel[i]); else { const float c = std::max(.01f, std::min(1.f, glowCost(sk))); j.put("k", double(sat(F.glow / c)), 3); if (F.glow >= c - .01f) j.put("ok", 1); if (F.cur == sk) j.put("jetzt", 1); } j.close('}'); } j.close(']'); if ((A == Arm::Bow || A == Arm::Staff) && (F.drawn() || F.guard >= 0)) j.put("kreuz", 1); }
	{ bool any = false; for (int i = 0; i < int(Power::Count); ++i) any |= g.hasPower(pl, Power(i)); if (any) { j.key("kraft").open('{').put("i", powerDef(P.cast.sel).key); j.key("da").open('['); for (int i = 0; i < int(Power::Count); ++i) if (g.hasPower(pl, Power(i))) j.text(powerDef(Power(i)).key); j.close(']'); if (P.cast.st != Cast::Idle) j.put("an", 1); if (P.cast.sel == Power::Water && P.cast.water > .01f) j.put("m", double(sat(P.cast.water)), 2); j.close('}'); } }
	if (g.f.has("a.lichtkrug")) { j.key("krug").open('{').put("n", g.jugs(pl)).put("von", g.bagCap()); if (g.tossFree(pl)) j.put("frei", 1); if (P.toss.aim) j.put("zielt", 1); j.close('}'); }
	{ // Ziel, Bitte, Kompass
		const QuestStep q = questStep(g.f, m.p); if (stepId != q.id) { stepId = q.id; stepT = 0; } const float yaw = yawOf(rot(s.s.cam.out.q, {1, 0, 0})); auto way = [&](V3 to) { const V3 d = to - m.p; j.put("m", double(len(flat(d)))).put("w", double(wrapPi(yawOf(d) - yaw)), 3); if (std::fabs(d.z) > 4) j.put("h", double(d.z)); };
		const Turm& U = g.mod.turm; const bool turm = U.stock > 0 && fernAt(m.p) == Fern::Turm; if (turm) turmTafel(j, g, pl); j.key("ziel").open('{'); if (turm) { const TurmStock& t = U.plan(); j.put("id", "turm").put("t", "Turm der Winde").put("s", U.frei() ? "Tritt in die Windsäule. Sie trägt dich ein Stockwerk höher." : turmArtRat(t.art)); way(U.frei() ? turmSaeule(t) : kTurmMid); } else { j.put("id", q.id).put("t", q.title).put("s", q.text); if (stepT < 13) j.put("neu", double(stepT), 1); way(q.target); } j.close('}'); const MapMark mark = mapMark(g, pl); const bool mine = !turm && mark.on && mark.sheet == mapSheet(m.p); if (h.compass) j.key("kompass").open('{').put("y", double(yaw), 4).close('}'); if (mine) { j.key("marke").open('{'); way(mark.p); j.close('}'); } const V3 b = g.errandGoal(pl); const bool ask = !turm && b.z > -900 && realmAt(b) == realmAt(m.p);
		if (ask) { const int i = int(g.f.get("bitte.folgen")) - 1; j.key("bitte").open('{').put("t", i >= 0 && i < int(errands().size()) ? errands()[size_t(i)].title : "").put("s", i >= 0 && i < int(errands().size()) ? errandTodo(g.f, i) : std::string()); way(b); j.close('}'); }
		j.key("punkte").open('['); auto point = [&](const char* a, V3 w, const std::string& n) { j.open('{').put("a", a); pin(j, eye, w); if (!n.empty()) j.put("n", n); j.put("m", double(dist(w, m.p))).close('}'); }; if (!boss && (h.compass || stepT < 13)) { /* im Hueterkampf fuehrt kein Zeichen weg */ if (turm) { if (U.frei() && dist(turmSaeule(U.plan()), m.p) > 4) point("ziel", turmSaeule(U.plan()) + V3{0, 0, 1.9f}, "Hinauf"); } else if (realmAt(q.target) == realmAt(m.p) && dist(q.target, m.p) > 7) point("ziel", q.target + V3{0, 0, 1.9f}, ""); if (ask && h.compass && dist(b, m.p) > 5) point("bitte", b + V3{0, 0, 1.7f}, ""); if (mine && h.compass) point("marke", mark.p + V3{0, 0, 1.8f}, ""); }
		if (g.parcelThere() && P.cast.sel == Power::Thread && g.hasPower(pl, Power::Thread) && g.parcel.who < 0 && g.parcelAim(pl)) point("paket", g.parcel.p - V3{0, 0, .36f}, "Heranziehen"); for (const Drop& d : g.mod.tasche.drops) if (d.who == P.id && dist(d.at, m.p) < 30) { V2 q2; if (eye.in(d.at + V3{0, 0, .7f}, .02f, q2)) { j.open('{').put("a", "beute").put("r", int(d.gear.rar)).put("n", d.gear.name()); spot(j, q2); j.put("m", double(dist(d.at, m.p))).close('}'); } } j.close(']'); }
	{ bool any = false; for (size_t i = 0; i < g.players.size(); ++i) any |= int(i) != pl && g.players[i].used; if (any) { j.key("freunde").open('['); for (size_t i = 0; i < g.players.size(); ++i) { const Player& Q = g.players[i]; if (int(i) == pl || !Q.used) continue; j.open('{').put("n", Q.name).put("l", double(sat(Q.fight.light / std::max(1.f, g.maxLight()))), 2).put("st", g.mod.rpg.level(g, int(i))).put("m", double(dist(Q.m.p, m.p))); if (Q.fight.down > 0) j.put("ab", 1); V2 q; if (dist(Q.m.p, m.p) < 90 && eye.in(Q.m.p + V3{0, 0, 2.15f}, .03f, q)) spot(j, q); j.close('}'); } j.close(']'); } }
	// Handlung
	if (!h.useId.empty() && h.dialog.empty() && h.promptId == h.useId) { V2 q; if (!eye.at(h.promptPos + V3{0, 0, .28f}, q)) q = {.5f, .6f}; j.key("tat").open('{').put("id", h.promptId).put("t", h.promptText); spot(j, q); if (h.useHold) j.put("halten", 1); if (!h.promptWhy.empty()) j.put("warum", h.promptWhy); j.close('}'); } else if (P.holdUse) { j.key("tat").open('{').put("id", P.holdId).put("haelt", 1).put("t", h.promptText); if (const float k = g.holdShare(P.holdId); k >= 0) j.put("k", double(k), 3); j.close('}'); }
	if (!h.dialog.empty()) j.key("rede").open('{').put("wer", h.dialog[0].who).put("t", h.dialog[0].text).put("rest", int(h.dialog.size()) - 1).close('}');
	else if (g.tale.scene >= 0 && dist(m.p, tales()[size_t(g.tale.scene)].at) < 20) if (const TaleLine* l = taleLine(g.tale.scene, g.tale.t)) j.key("klang").open('{').put("wer", taleName(l->who)).put("t", l->text).close('}');
	if (h.dialog.empty() && g.tale.scene < 0) if (const DialogLine* l = g.mod.saga.line(g, pl)) j.key("klang").open('{').put("wer", l->who).put("t", l->text).close('}'); // Worte eines Hueters
	if (g.tale.veil > .01f && g.tale.rider == pl) j.put("schleier", double(smooth(0, .8f, g.tale.veil)), 3); if (!h.hint.empty() && h.dialog.empty()) j.put("hinweis", h.hint); if (s.o.subtitles && !h.subs.empty()) { j.key("toene").open('['); for (const Hud::Note& n : h.subs) j.text(n.text); j.close(']'); }
	// Gegner: Balken ueber dem Kopf fuer das festgehaltene Ziel und alles, was eben getroffen wurde
	{ std::vector<Foe> A; g.foes(A); j.key("gegner").open('['); int n = 0; for (const Foe& t : A) { if (n >= 6 || t.part) continue; const auto it = lives.find(t.key()); const bool fix = lock && t.key() == lock; if (it == lives.end() && !fix) continue; if (!fix && it->second.t > 4) continue; std::string name; V3 top = std::max(t.a.z, t.b.z) > t.a.z ? t.b : t.a; float k = it == lives.end() ? 1.f : it->second.k; if (t.kind == FoeKind::Mob) name = mobDef(g.mobs[size_t(t.idx)].kind).name; else if (t.kind == FoeKind::Beast) name = kinDef(g.fauna[size_t(t.idx)].kin).name; else if (t.kind != FoeKind::Puppet) continue; V2 q; if (!eye.in(top + V3{0, 0, t.r + .35f}, .02f, q)) continue;
		j.open('{').put("id", t.key()).put("n", name).put("k", double(k), 3).put("st", t.level); spot(j, q); if (fix) j.put("fest", 1); if (far(t.level, lvl)) j.put("stark", 1); j.close('}'); ++n; } j.close(']');
		if (const int teil = h.feed.part; lock) for (const Foe& t : A) if (t.key() == lock && int(t.part) == teil) { V2 q; if (eye.in(t.mid(), .01f, q)) { j.key("fest").open('{'); spot(j, q); j.put("gross", int(t.big)).close('}'); } break; } }
	if (boss && B.show > .01f) { j.key("hueter").open('{').put("id", B.id).put("a", B.look).put("n", B.name).put("t", B.title).put("st", B.level).put("rang", B.rank).put("k", double(B.k), 4).put("h", double(B.guard), 3).put("teile", B.phases).put("da", double(B.show), 2); if (B.open) j.put("offen", 1).put("wort", B.word); if (B.hit) j.put("hit", 1); if (far(B.level, lvl)) j.put("stark", 1); j.close('}'); } if (B.dark > .01f) j.put("finster", double(B.dark), 3);
	{ j.key("droht").open('['); auto threat = [&](V3 p, float k) { V2 q; if (eye.in(p, .05f, q)) return; j.open('{').put("w", double(eye.side(p)), 3).put("k", double(sat(k)), 2).close('}'); }; for (const Mob& b : g.mobs) if (b.target == pl && (b.st == MobSt::Windup || (b.st == MobSt::Strike && b.t < .3f))) threat(b.mid(), b.st == MobSt::Windup ? b.t / mobDef(b.kind).windup : 1.f); if (const WardenFight* w = g.mod.hueter.near(m.p); w && w->move() && w->target == pl && w->phaseT() < 1.2f) threat(w->p + V3{0, 0, w->kit().h * .5f}, w->phaseT()); j.close(']'); }
	if (!nums.empty()) { j.key("zahlen").open('['); for (const Num& n : nums) { V2 q; if (!eye.at(n.p + V3{0, 0, .4f}, q)) continue; j.open('[').num(n.id).num(double(q.x), 4).num(double(q.y), 4).num(double(n.n)).num(n.hits ? (n.crit ? 1 : 0) : (n.crit ? 3 : 2)).num(double(n.t), 2).close(']'); } j.close(']'); }
	if (const int w = g.lureWave(); w > 0 && distXY(m.p, layout::kLure) < 46) { static const char* n[] = {"Erste Welle", "Zweite Welle", "Letzte Welle"}; j.key("welle").open('{').put("t", n[std::clamp(w, 1, 3) - 1]).put("n", g.lureLeft); if (g.lureT < 0) j.put("pause", double(sat(1 + g.lureT / 3.f)), 2); j.close('}'); }
	if (const RangeState& R = g.range; R.t >= 0 && distXY(m.p, throwStand()) < 30) j.key("bahn").open('{').put("p", R.pts).put("serie", R.streak).put("zeit", double(std::max(0.f, kRangeTime - R.t)), 1).put("von", double(kRangeTime)).put("sterne", int(R.pts >= 14) + int(R.pts >= 28) + int(R.pts >= 45)).close('}');
	said();
	j.close('}'); text = std::move(j.s); return text;
}

// ------------------------------------------------------------------ Ausgaenge
const std::string& uiBild(Session& s) { return s.hud.feed.write(s); }
const std::string& uiFest(Session& s) {
	static std::string t; Json j; j.s.reserve(6000); const Options& o = s.o; j.open('{').put("rev", s.hud.feed.revision(s)); static const char* const kFarben[] = {"", "rotgruen", "blau", "stark"};
	j.key("opt").open('{').put("text", double(o.text), 2).put("ruhig", o.reduced).put("immer", o.hudAlways).put("zahlen", o.numbers).put("untertitel", o.subtitles).put("ortstafeln", o.places).put("farben", kFarben[std::clamp(int(o.palette + .5f), 0, 3)]).close('}');
	j.key("tasten").open('['); for (const Binding& b : o.keys) j.open('{').put("id", b.key).put("name", b.name).put("a", b.a.empty() ? "" : Options::keyLabel(b.a)).put("b", b.b.empty() ? "" : Options::keyLabel(b.b)).put("pad", !b.pad.empty() ? Options::keyLabel(b.pad) : b.id == Do::Greif ? "LB + Steuerkreuz hoch" : "").close('}'); j.close(']');
	j.key("buch").open('['); for (const char* k : {"karte", "tasche", "werte", "fertigkeiten", "tagebuch", "hueterbuch", "grund"}) j.text(k); j.close(']'); // Reiter des Buchs: was die Oberflaeche zeigen kann, neue Seiten hier ergaenzen
	j.key("kraefte").open('['); for (int i = 0; i < int(Power::Count); ++i) { const PowerDef& d = powerDef(Power(i)); j.open('{').put("id", d.key).put("n", d.name).put("s", d.hint).put("lernen", d.learn).close('}'); } j.close(']').close('}'); t = std::move(j.s); return t;
}
const std::string& uiFrage(); static std::string asked; const std::string& uiFrage() { return asked; } // «werte 3 0 1 0»: was hinter dem Namen steht, liest die Seite hier
const std::string& uiSeite(Session& s, const std::string& full) { static std::string t; Json j; const size_t gap = std::min(full.find(' '), full.size()); const std::string name = full.substr(0, gap); asked = full.size() > gap && full.size() < 80 ? full.substr(gap + 1) : ""; if (name.rfind("kartenplan.", 0) == 0) { t = viewMapPlan(std::atoi(name.c_str() + 11), j) ? std::move(j.s) : "null"; return t; } for (const UiPage& p : kUiPages) if (name == p.name && p.write(s, j)) { t = std::move(j.s); return t; } t = "null"; return t; }
// Kurzform «modul.tat[.womit] zahl» fuer Auftraege an Regelbausteine, etwa «handel.kauf 3». Wird in die Netzform gesetzt, damit nur eine Stelle prueft
static bool shortOrder(const std::string& t, Order& o) { const size_t gap = t.find(' '), dot = t.find('.'); if (gap == std::string::npos || dot == 0 || dot >= gap || gap > 80 || t.size() - gap - 1 > 7 || t.size() == gap + 1 || t.find_first_not_of("0123456789", gap + 1) != std::string::npos) return false; return readOrder(std::to_string(int(Ord::Mod)) + t.substr(gap) + " 0 0 0 0 " + t.substr(0, gap), o); }
int uiAuftrag(Session& s, const std::string& t) { Order q; if (t.size() > 256) return 0; if (readOrder(t, q)) { s.hud.orders.push_back(q); return 1; } for (UiDeed d : kUiDeeds) if (d(s, t)) return 1; if (!shortOrder(t, q)) return 0; s.hud.orders.push_back(q); return 1; }

// Befehle: alles, was das Programm betrifft und keine Spielregel ist
int uiBefehl(Session& s, const std::string& n, const std::string& w) {
	Hud& h = s.hud; auto ask = [&](HostReq::K k, const std::string& v = {}) { h.req.push_back({k, v}); return 1; }; auto slot = [&] { for (const char* k : Session::kSlots) if (w == k) return true; return false; };
	if (n == "seite") { static const std::pair<const char*, Page> P[] = {{"titel", Page::Title}, {"pause", Page::Menu}, {"tagebuch", Page::Journal}, {"einstellungen", Page::Options}, {"staende", Page::Save}, {"koop", Page::Coop}, {"muster", Page::Pattern}, {"grund", Page::Land}, {"karte", Page::Map}, {"tasche", Page::Bag}, {"werte", Page::Traits}, {"fertigkeiten", Page::Skills}}; if (w == kPageName[size_t(h.page)]) return 1; if (w == "titel" && !s.title) return 0; /* der Titel gehoert zum Zustand, dorthin fuehrt der Befehl titel */ for (const auto& p : P) if (w == p.first) { if (w == "staende" && (s.title || h.page == Page::Load)) h.open(Page::Load); else h.open(p.second); return 1; } if (w.empty()) { for (int i = 0; i < 4 && h.page != Page::None && h.page != Page::Title; ++i) h.close(); return 1; } return 0; }
	if (n == "rede") { if (!h.dialog.empty()) h.dialog.erase(h.dialog.begin()); return 1; } if (n == "kompass") { h.compass = w.empty() ? !h.compass : w == "1"; return 1; } if (n == "hinweis") { h.hint.clear(); return 1; }
	if (n == "neu") return ask(HostReq::New); if (n == "laden") return slot() ? ask(HostReq::Load, w) : 0; if (n == "sichern") return slot() && w != "auto" ? ask(HostReq::Save, w) : 0; if (n == "titel") return ask(HostReq::ToTitle); if (n == "ende") return ask(HostReq::Quit);
	if (n == "koop.auf") return ask(HostReq::Host); if (n == "koop.weg") return ask(HostReq::Leave); if (n == "koop.zu") { h.address = w.substr(0, 45); return ask(HostReq::Join, h.address); } if (n == "name") { s.o.name = firstLetters(w, 24); s.named(); h.feed.stale(); return ask(HostReq::Options); }
	if (n == "option") { const size_t e = w.find('='); if (e == std::string::npos) return 0; const std::string k = w.substr(0, e), v = w.substr(e + 1); const float f = std::strtof(v.c_str(), nullptr); int ok = 0; for (const auto* L : {&Options::sliders(), &Options::extraSliders()}) for (const Options::Slider& q : *L) if (k == q.key && std::isfinite(f)) { s.o.*q.v = clampf(f, q.lo, q.hi); ok = 1; } for (const auto* L : {&Options::toggles(), &Options::extraToggles()}) for (const Options::Toggle& q : *L) if (k == q.key) { s.o.*q.v = v == "1" || v == "true"; ok = 1; } if (ok) h.feed.stale(); return ok; }
	if (n == "optionen.sichern") return ask(HostReq::Options); if (n == "tasten.neu") { s.o.resetKeys(); h.feed.stale(); return ask(HostReq::Options); }
	if (n == "taste") { const size_t a = w.find(' '), b = a == std::string::npos ? a : w.find(' ', a + 1); if (b == std::string::npos) return 0; const std::string k = w.substr(0, a), key = w.substr(b + 1); const int sl = std::atoi(w.substr(a + 1).c_str()); if (sl < 0 || sl > 2 || key.size() > 40) return 0; for (const Binding& q : s.o.keys) if (k == q.key) { if (key == "-") { if (q.id == Do::Pause || q.id == Do::Use) return 0; } const auto before = s.o.keys; const std::string with = s.o.rebind(q.id, sl, key == "-" ? "" : key); for (const Do must : {Do::Pause, Do::Use}) { const Binding &m = s.o.keys[size_t(must)], &w0 = before[size_t(must)]; if ((m.a.empty() && m.b.empty() && !(w0.a.empty() && w0.b.empty())) || (m.pad.empty() && !w0.pad.empty())) { s.o.keys = before; return 0; } } // ohne diese beiden kaeme niemand mehr weiter
		 if (!with.empty()) h.toast("Getauscht mit «" + with + "»."); h.feed.stale(); ask(HostReq::Options); return 1; } return 0; }
	if (n.rfind("held.", 0) == 0) return s.hero.act(n.substr(5), w) ? 1 : 0;
	return s.command(n, w) ? 1 : 0; // was nur Session kennt: regler, schalter, bauen, aussen, zurueck
}
} // namespace aether
