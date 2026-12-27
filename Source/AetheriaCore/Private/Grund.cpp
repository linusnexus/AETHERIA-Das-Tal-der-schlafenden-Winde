#include "GrundBau.h"
#include "Aether/Grund.h"
#include "Aether/Folk.h"
#include "Aether/Game.h"
#include "Aether/Outland.h"
#include "Aether/Region.h"
#include "Zeile.h"
#include <algorithm>

namespace aether {
// ------------------------------------------------------------------ Die vierzehn
const std::vector<LotDef>& lots() {
	using K = LotKind; using R = Realm; static const std::vector<LotDef> L = {
		{"erlenacker", "Erlenacker", "Ein Acker über dem Bach, zugewachsen, seit der letzte Bauer ins Dorf zog. Die Erde darunter ist schwarz und gut.", "Am Südufer von Lärchenfall", K::Field, 0, R::Valley, {-26, -20}, .23f, 9, 8, {1.2f, -10.5f}, 4, .75, "", "gemuese", 10},
		{"stegwald", "Stegwald", "Junge Lärchen am Talweg. Wer hier auslichtet, hat jeden Morgen Holz und nach dem Regen Harz.", "Am Talweg nach Dreistegen", K::Wood, 0, R::Valley, {-74, 31}, -.58f, 9, 8, {-62.4f, 15.2f}, 6, 1.2, "", "bretter", 10},
		{"muehlufer", "Mühlufer", "Flaches Land am Altwasser unter der alten Mühle. Der Lehm klebt an den Stiefeln, die Töpfer zahlen dafür.", "Bei der unteren Mühle", K::Shore, 0, R::Valley, {-197, 1}, .17f, 9, 8, {-173.6f, 13.1f}, 8, 1.8, "", "ton", 10},
		{"schieferbruch", "Schieferbruch", "Hier brachen die Leute von Valdoria den Stein für ihre Dächer. Die Platten liegen noch, wie sie gefallen sind.", "Auf der Hochebene über Valdoria", K::Quarry, 0, R::Valley, {200, -48}, 1.07f, 9, 8, {210.2f, -29.3f}, 10, 2.5, "", "ziegel", 12},
		{"pilzhain", "Pilzhain", "Zwischen den Stämmen steht der Nebel, und unter dem Nebel stehen die Pilze. Im Dunkeln leuchten die Hüte.", "Im Nebelwald, am Weg", K::Wood, 1, R::Valley, {-517, 370}, -1.77f, 13, 11, {-519.7f, 351.9f}, 10, 3, "", "bretter", 12},
		{"salzwiese", "Salzwiese", "Bei Sturm kommt das Meer bis hierher und lässt sein Salz da. Flache Becken, und die Sonne macht den Rest.", "An der Küste, über dem Strand", K::Shore, 2, R::Valley, {-678, -87}, -2.36f, 13, 11, {-691.2f, -98.8f}, 15, 3.5, "", "ton", 14},
		{"windacker", "Windacker", "Flachs steht hier blau bis zum Himmel, wenn ihn einer sät. Der Wind drischt mit.", "Im Grasmeer, beim Rastplatz", K::Field, 3, R::Valley, {-587, -411}, -2.31f, 13, 11, {-610.6f, -426.6f}, 19, 4, "", "flachs", 12},
		{"rosengarten", "Rosengarten", "Die Dornen haben eine Mauer gebaut und den Garten dahinter vergessen. Die Rosen nicht.", "Im Dornenland, am Weg", K::Field, 4, R::Valley, {-73, -573}, -1.07f, 13, 11, {-61.8f, -588.8f}, 25, 4.5, "", "gemuese", 14},
		{"blausenke", "Blaue Senke", "Eine Mulde, in der die Kristalle nachwachsen wie anderswo der Klee. Nachts, also immer, ist sie das hellste Stück weit und breit.", "In Umbrael, südlich von Nocthollow", K::Crystal, kRegUmbrael, R::Deep, {182, 1}, 1.45f, 9, 8, {160.7f, 40.9f}, 32, 5, "", "lichtsplitter", 14},
		{"wolkengarten", "Wolkengarten", "Erde, die einmal jemand in Körben heraufgetragen hat. Alles wächst hier schneller und schmeckt nach Morgen.", "In Elysara, bei Seraphina", K::Field, kRegElysara, R::Sky, {350, 108}, -2.3f, 9, 8, {324.4f, 81.4f}, 34, 5.5, "", "gemuese", 14},
		{"klingfeld", "Klingfeld", "Wo Skerrins Scherben fielen, stehen heute Kristalle. Wenn der Wind dreht, klingt das ganze Feld.", "Auf dem Glasgrat, beim Rastplatz", K::Crystal, 5, R::Valley, {538, 554}, 2.33f, 13, 11, {509.5f, 565.6f}, 36, 6, "skerrin", "lichtsplitter", 16},
		{"eisbruch", "Eisbruch", "Altes Eis, klar bis auf den Grund. Man sägt es in Blöcke, und in manchem steckt ein Frostkern.", "In den Frostgipfeln, am Pass", K::Quarry, 6, R::Valley, {-15, 523}, 2.69f, 13, 11, {-36.4f, 530.4f}, 42, 6.7, "firnvater", "", 24},
		{"obsidianbruch", "Obsidianbruch", "Vharoks Glut ist hier zu schwarzem Glas erstarrt. Die Kanten schneiden Leder, und die Schmiede wissen es.", "In den Aschelanden, unter dem Weg", K::Quarry, 7, R::Valley, {572, -58}, .31f, 13, 11, {596.4f, -48.8f}, 50, 7.8, "vharok", "ziegel", 18},
		{"glassand", "Glassand", "Der Blitz schlägt jede Stunde an derselben Stelle ein. Wo er trifft, wird der Sand zu Glas.", "In der Wüste der Uhren, unter dem Weg", K::Crystal, 8, R::Valley, {637, -381}, 2.68f, 13, 11, {610.6f, -372.6f}, 57, 9, "orun", "lichtsplitter", 20}};
	return L;
}
int lotNo(const std::string& id) { const auto& L = lots(); for (size_t i = 0; i < L.size(); ++i) if (id == L[i].id) return int(i); return -1; }
const char* lotKindName(LotKind k) { static const char* const n[] = {"Feld", "Wald", "Steinbruch", "Kristallfeld", "Uferland"}; return n[size_t(k)]; }

LotWork lotWork(const LotDef& l, int s) {
	static const LotWork field[] = {{"Bestelltes Feld", "Gejätet, umgegraben, eingesät. Ein Zaun hält die Rehe draussen."}, {"Geräteschopf", "Ein Dach für Karren, Sense und Körbe, mit einer Bank an der Wand."}, {"Hof", "Ein Haus mit Stube und Bett. Wer hier aufwacht, ist ausgeruht bis zum Abend."}};
	static const LotWork wood[] = {{"Holzplatz", "Ausgelichtet und aufgeräumt: Beigen, Sägebock und junge Bäume für die nächsten Jahre."}, {"Sägeschopf", "Ein Dach über der Säge, damit das Holz trocken bleibt."}, {"Waldhaus", "Ein Haus zwischen den Stämmen, mit Stube und Bett. Wer hier schläft, ist ausgeruht bis zum Abend."}};
	static const LotWork quarry[] = {{"Abbauwand", "Ein sauberer Anschnitt mit Keilen, Winde und Schlitten."}, {"Werkhütte", "Ein Dach über dem Bock, an dem die Blöcke zugerichtet werden."}, {"Haus am Bruch", "Stube und Bett hinter dicker Wand. Wer hier schläft, ist ausgeruht bis zum Abend."}};
	static const LotWork glass[] = {{"Kristallbeete", "Gefasste Beete, in denen die Kristalle gerade wachsen statt durcheinander."}, {"Schleifhütte", "Ein Dach über Schleifstein und Regal."}, {"Haus am Feld", "Stube, Bett und Abende ohne Lampe. Wer hier schläft, ist ausgeruht bis zum nächsten."}};
	static const LotWork clay[] = {{"Lehmgrube", "Gestochen, abgestützt, mit Brettern zum Gehen."}, {"Trockenschopf", "Ein Dach, unter dem die Ziegel trocknen."}, {"Uferhaus", "Stube und Bett einen Schritt vom Wasser. Wer hier schläft, ist ausgeruht bis zum Abend."}};
	static const LotWork salt[] = {{"Salzbecken", "Vier flache Becken mit Holzrand. Den Rest macht die Sonne."}, {"Salzschopf", "Ein Dach für Rechen, Körbe und die weissen Haufen."}, {"Haus an der Küste", "Stube, Bett und das Meer vor der Tür. Wer hier schläft, ist ausgeruht bis zum Abend."}};
	const LotWork* w = l.kind == LotKind::Field ? field : l.kind == LotKind::Wood ? wood : l.kind == LotKind::Quarry ? quarry : l.kind == LotKind::Crystal ? glass : std::string(l.id) == "salzwiese" ? salt : clay; return w[size_t(std::clamp(s, 1, kLotStages) - 1)];
}

// ------------------------------------------------------------------ Preise und Ertrag
// Ein gewoehnlicher Gegner bringt 4 * growth(Stufe) Funken (Items.cpp). Eine Stunde Spiel zaehlt hier als 140 solche: rund 60 Gegner, dazu Hueter, Bitten und Verkauftes.
static double worth(const LotDef& l) { return 4 * double(growth(float(l.level))); }
static double tidy(double v) { const double s = v < 1000 ? 10 : v < 20000 ? 100 : 500; return std::round(v / s) * s; }
double lotPrice(const LotDef& l) { return tidy(l.hours * 140 * worth(l)); }
Yield lotYield(const LotDef& l, int stage) {
	static const double fu[] = {10, 16, 24, 36}; static const double ra[] = {1, 2, 3, 4}, wa[] = {1, 2, 3, 5}; const size_t s = size_t(std::clamp(stage, 0, kLotStages)); const double k = 1 + std::clamp((l.hours - .75) / 8.25, 0., 1.); // teures Land traegt bis doppelt so viel
	return {std::floor(worth(l) * k * fu[s]), std::max(1, int(ra[s] * l.raw * .1 + .5)), *l.ware ? int(wa[s] * (l.level > 30 ? 1.5 : 1) + .5) : 0};
}
LotCost lotCost(const LotDef& l, int stage) { static const double k[] = {0, .5, .9, 1.5}; static const char* const g[] = {"", "bretter:4", "bretter:6,ziegel:4", "bretter:10,ziegel:8"}; static const int n[] = {0, 3, 6, 10}; const size_t s = size_t(std::clamp(stage, 0, kLotStages)); return {tidy(lotPrice(l) * k[s]), g[s], matFor(l.level), n[s]}; }

// ------------------------------------------------------------------ Lage
float soilAt(const World& w, V3 at, float x, float y) { return folkGround(w, realmAt(at), x, y); }
static V2 out2(const LotDef& l, float x, float y) { const V3 d = rot(qYaw(l.yaw), {x, y, 0}); return {l.p.x + d.x, l.p.y + d.y}; }
static V2 in2(const LotDef& l, float x, float y) { const V3 d = rot(qYaw(-l.yaw), {x - l.p.x, y - l.p.y, 0}); return {d.x, d.y}; }
V3 lotPoint(const World& w, const LotDef& l, float x, float y) { const V2 q = out2(l, x, y); return {q.x, q.y, folkGround(w, l.realm, q.x, q.y)}; }
Xf lotFrame(const World& w, const LotDef& l) { return {{l.p.x, l.p.y, lotPoint(w, l, l.hx, 0).z}, qYaw(l.yaw)}; }
V3 lotSign(const World& w, const LotDef& l) { return lotPoint(w, l, l.hx + .9f, 2.1f); }
V3 lotChest(const World& w, const LotDef& l) { return lotPoint(w, l, l.hx - 2.6f, 1.7f); }
int lotAt(Realm r, float x, float y, float m) { const auto& L = lots(); for (size_t i = 0; i < L.size(); ++i) { const LotDef& l = L[i]; if (l.realm != r || std::fabs(x - l.p.x) > 20 + m || std::fabs(y - l.p.y) > 20 + m) continue; const V2 q = in2(l, x, y); if (std::fabs(q.x) < l.hx + m && std::fabs(q.y) < l.hy + m) return int(i); } return -1; }
bool lotSite(Realm r, float x, float y, float m) {
	for (const LotDef& l : lots()) { if (l.realm != r || std::fabs(x - l.p.x) > 50 + m || std::fabs(y - l.p.y) > 50 + m) continue; const V2 q = in2(l, x, y); if (std::fabs(q.x) < l.hx + m && std::fabs(q.y) < l.hy + m) return true;
		const V2 a = out2(l, l.hx, 0), d = l.road - a; const float t = sat(dot(V2{x, y} - a, d) / dot(d, d)); if (len(V2{x, y} - (a + d * t)) < 1.3f + m) return true; } return false; // der Zugang zum Weg
}
LotPart lotPart(const LotDef& l, int s) { // hinten rechts das Haus, hinten links die Arbeit, vorn links der Unterstand
	const float X = l.hx, Y = l.hy; if (s == 3) return {{-X * .5f + .1f, -Y * .5f + .1f}, {X * .5f - .7f, Y * .5f - .5f}}; if (s == 1) return {{-X * .5f + .4f, Y * .5f + .3f}, {X * .5f - 1.f, Y * .5f - 1.1f}}; return {{X * .28f, Y * .5f + 1.1f}, {X * .17f, Y * .5f - 1.9f}};
}
bool lotBare(Realm r, float x, float y, float m) {
	const int i = lotAt(r, x, y, 2.4f + m); if (i < 0) return false; const LotDef& l = lots()[size_t(i)]; const V2 q = in2(l, x, y); if (std::fabs(q.y) < 1.f + m && q.x > -.4f) return true; if (len(q - V2{l.hx - 2.6f, 1.7f}) < .8f + m || len(q - V2{l.hx + .9f, 2.1f}) < .6f + m) return true;
	for (int s = 1; s <= kLotStages; ++s) { const LotPart p = lotPart(l, s); if (std::fabs(q.x - p.c.x) < p.h.x + m && std::fabs(q.y - p.c.y) < p.h.y + m) return true; }
	for (int b = 0; b < kLotBeds; ++b) { const LotPart p = lotBed(l, b); if (p.h.x > 0 && std::fabs(q.x - p.c.x) < p.h.x + m && std::fabs(q.y - p.c.y) < p.h.y + m) return true; } return false;
}
LotPart lotBed(const LotDef& l, int i) {
	if (l.kind != LotKind::Field) return {{}, {}}; const float X = l.hx, Y = l.hy; const auto box = [](float x0, float x1, float y0, float y1) { return LotPart{{(x0 + x1) * .5f, (y0 + y1) * .5f}, {(x1 - x0) * .5f, (y1 - y0) * .5f}}; };
	return i == 0 ? box(-X + .8f, -.75f, 1.35f, Y - .65f) : i == 1 ? box(1.5f, X - .75f, -Y + .75f, -1.45f) : box(X * .45f + .4f, X - .75f, 3.2f, Y - .7f);
}
void buildLots(World& w) {
	for (const LotDef& l : lots()) { const std::string b = std::string("grund.") + l.id; const V3 tor = lotPoint(w, l, l.hx + 1.4f, 0); int via = -1; float best = 6; for (size_t i = 0; i < w.nav.n.size(); ++i) { const NavNode& q = w.nav.n[i]; if (q.to.empty() || realmAt(q.p) != l.realm || q.id.rfind("grund.", 0) == 0) continue; if (const float d = len(V2{q.p.x, q.p.y} - l.road); d < best) { best = d; via = int(i); } }
		int last = w.nav.add(b + ".tor", tor); if (via >= 0) { const V3 z = w.nav.n[size_t(via)].p; const int n = int(distXY(tor, z) / 9); int k = last; for (int i = 1; i <= n; ++i) { V3 q = mix(tor, z, float(i) / float(n + 1)); q.z = folkGround(w, l.realm, q.x, q.y); const int e = w.nav.add(b + ".zugang" + std::to_string(i), q); w.nav.link(k, e); k = e; } w.nav.link(k, via); }
		for (const auto& [id, x] : {std::pair<const char*, float>{".kiste", l.hx - 2.6f}, {".hof", 1.2f}}) { const int e = w.nav.add(b + id, lotPoint(w, l, x, 0)); w.nav.link(last, e); last = e; }
		const bool far = l.region != 0; w.places.push_back({b, l.name, b, PlaceKind::Landmark, lotPoint(w, l, 0, 0), 0, w.nav.find(b + ".hof"), far}); w.places.push_back({b + ".schild", std::string("Schild am ") + l.name, b, PlaceKind::Landmark, lotSign(w, l), 0, w.nav.find(b + ".tor"), far}); }
}

// ------------------------------------------------------------------ Besitz
static double whole(double v) { return std::floor(v + 1e-6); } // drei Tage in Viertelstunden ergeben sonst 2.9999999
static const LotDef* def(int i) { return i >= 0 && i < int(lots().size()) ? &lots()[size_t(i)] : nullptr; }
const Holding* Grund::of(int i) const { const LotDef* l = def(i); if (l) for (const Holding& h : land) if (h.lot == l->id) return &h; return nullptr; }
Holding* Grund::at(int i) { return const_cast<Holding*>(of(i)); }
bool Grund::ownAt(V3 p, float m) const { return !land.empty() && mine(lotAt(realmAt(p), p.x, p.y, m)); }
bool Grund::open(const Facts& f, int i) const { const LotDef* l = def(i); if (!l) return false; const int w = *l->warden ? wardenIndex(l->warden) : -1; return w < 0 || !wardenBuilt(w) || wardenBeaten(f, l->warden); } // wen es noch nicht gibt, der wird nicht verlangt
bool Grund::ready(int i) const { const Holding* h = of(i); return h && (whole(h->funken) >= 1 || whole(h->raw) >= 1 || whole(h->ware) >= 1); }
bool Grund::warm(const Game& g, int i) const {
	const Holding* h = of(i); if (!h || h->stage < kLotStages) return false; if (g.hour > 17.4f && g.hour < 22.4f) return true; for (const Player& p : g.players) if (p.used && lotAt(realmAt(p.m.p), p.m.p.x, p.m.p.y) == i) return true; return false;
}
bool Grund::rest(Game& g, int pl, V3 at) {
	if (!g.mod.hueter.fights.empty() || g.nyx.fighting() || g.aur.fighting()) { g.emit(EvKind::Toast, pl, at, "Jetzt schläft niemand. Irgendwo wird gerade gekämpft."); return false; } const int i = lotAt(realmAt(at), at.x, at.y, 1); if (!mine(i)) return false;
	g.skipTo(kLotWake); g.refresh(); for (size_t k = 0; k < g.players.size(); ++k) { Player& P = g.players[k]; if (!P.used) continue; if (int(k) != pl && lotAt(realmAt(P.m.p), P.m.p.x, P.m.p.y, 1) != i) { g.emit(EvKind::Toast, int(k), P.m.p, "Ein neuer Morgen."); continue; }
		P.m.stamina = P.m.breath = 1; if (P.fight.down <= 0) P.fight.light = std::max(P.fight.light, g.maxLight()); g.mod.handel.tonic({P.id, "Ausgeruht", 1, Boon::Wind, kLotRest, std::min(kMealTime, (kLotDusk - kLotWake) / g.hoursPerSec)}); g.emit(EvKind::Toast, int(k), at, "Ein neuer Morgen im eigenen Bett. Du bist ausgeruht bis zum Abend."); } return true;
}
float Grund::full(int i) const { const Holding* h = of(i); if (!h) return 0; const Yield y = lotYield(*def(i), h->stage); return y.funken > 0 ? float(std::min(1., h->funken / (y.funken * double(kLotDays)))) : 0; }
void Grund::hours(Game&, float dh, bool skip) {
	if (land.empty() || !(dh > 0)) return; if (skip) { dh = std::min(dh, awake); awake -= dh; } else awake = std::min(kLotAwake, awake + dh); if (dh <= 0) return;
	for (Holding& h : land) { const Yield y = lotYield(*def(lotNo(h.lot)), h.stage); const auto more = [&](double& v, double day) { const double top = day * double(kLotDays); if (v < top) v = std::min(top, v + day * double(dh) / 24); }; more(h.funken, y.funken); more(h.raw, y.raw); more(h.ware, y.ware); }
}
static bool within(const LotDef& l, const LotPart& r, V3 p, float m) { if (realmAt(p) != l.realm) return false; const V2 q = in2(l, p.x, p.y); return std::fabs(q.x - r.c.x) < r.h.x + m && std::fabs(q.y - r.c.y) < r.h.y + m; }
std::vector<LotGap> lotGaps(const Game& g, int lot) {
	std::vector<LotGap> o; const LotDef* l = def(lot); if (!l || l->kind != LotKind::Field) return o; const auto near = [&](V3 p) { return realmAt(p) == l->realm && std::fabs(p.x - l->p.x) < 26 && std::fabs(p.y - l->p.y) < 26; };
	for (const Annex& a : g.annexes) if (near(a.p)) { const HouseSpec s = annexSpec(a.variant); o.push_back({in2(*l, a.p.x, a.p.y), {s.hx + .6f, s.hy + .6f}, a.yaw - l->yaw}); } for (const Furn& f : g.furn) if (near(f.p)) o.push_back({in2(*l, f.p.x, f.p.y), {.7f, .7f}, f.yaw - l->yaw}); return o;
}
static bool annexOn(const LotDef& l, const LotPart& r, const Annex& a) { const HouseSpec s = annexSpec(a.variant); for (float x = -1; x < 1.01f; x += .25f) for (float y = -1; y < 1.01f; y += .25f) if (within(l, r, a.p + rot(qYaw(a.yaw), {x * s.hx, y * s.hy, 0}), .2f)) return true; return false; }
std::string Grund::why(const Game& g, int pl, int i) const {
	const LotDef* l = def(i); if (!l || pl < 0 || pl >= int(g.players.size())) return "Das gibt es nicht."; const Stats* s = g.mod.rpg.stats(g, pl); const double have = s ? s->funken : 0; const Holding* h = of(i);
	if (!h) { if (!open(g.f, i)) { const std::string n = wardenDefs()[size_t(wardenIndex(l->warden))].name; return "Erst muss " + n.substr(0, n.find(',')) + " Ruhe finden."; } return have < lotPrice(*l) ? "Dafür fehlen dir Funken." : ""; }
	if (h->stage >= kLotStages) return "Hier ist alles gebaut."; const LotCost c = lotCost(*l, h->stage + 1); if (have < c.funken) return "Dafür fehlen dir Funken."; const Pack* p = g.mod.tasche.pack(g, pl); const auto it = p ? p->mats.find(c.mat) : std::map<std::string, int>::const_iterator{}; const int m = p && it != p->mats.end() ? it->second : 0; if (m < c.n) return "Es fehlt: " + std::to_string(c.n - m) + " × " + matName(c.mat);
	Facts f = g.f; std::string w; if (!payCost(f, c.goods, true, &w)) return w; const LotPart r = lotPart(*l, h->stage + 1); for (const Annex& a : g.annexes) if (annexOn(*l, r, a)) return "Auf dem Bauplatz steht noch ein Anbau. Baue ihn zuerst ab."; for (const Furn& q : g.furn) if (within(*l, r, q.p, .3f)) return "Auf dem Bauplatz stehen noch Möbel."; for (const Player& q : g.players) if (q.used && within(*l, r, q.m.p, .6f)) return "Auf dem Bauplatz steht noch jemand."; return "";
}

// ------------------------------------------------------------------ Handgriffe
void Grund::interacts(const Game& g, int pl, const ModAdd& add) const {
	const V3 p = g.players[size_t(pl)].m.p; const int i = lotAt(realmAt(p), p.x, p.y, 5); const LotDef* l = def(i); if (!l) return; const Holding* h = of(i); add(std::string("grund.") + l->id, h ? std::string(l->name) + " verwalten" : std::string("Schild lesen: ") + l->name, lotSign(g.world, *l) + V3{0, 0, 1.2f}, 2.3f, false, .1f, nullptr);
	if (h) add(std::string("grund.kiste.") + l->id, "Ertrag abholen", lotChest(g.world, *l) + V3{0, 0, .5f}, 2.f, false, .15f, ready(i) ? nullptr : "Die Kiste ist noch leer.");
	if (h && h->stage >= kLotStages) { const V3* b = nullptr; for (const V3& q : lotHome(g.world, i).beds) if (!b || dist(q, p) < dist(*b, p)) b = &q; if (b) add(std::string("grund.bett.") + l->id, "Im eigenen Bett schlafen", *b + V3{0, 0, .2f}, 1.6f, false, .1f, nullptr); }
}
bool Grund::use(Game& g, int pl, const std::string& id, int, V3 at, bool& ok) {
	if (id.rfind("grund.", 0) != 0) return false; if (id.rfind("grund.kiste.", 0) == 0) { ok = g.authority && order(g, pl, "leeren", lotNo(id.substr(12)), at, 0); return true; } if (id.rfind("grund.bett.", 0) == 0) { ok = g.authority && rest(g, pl, at); return true; }
	ok = lotNo(id.substr(6)) >= 0; if (!ok) return true; if (g.authority && g.mod.rpg.level(g, pl) <= 0) g.mod.rpg.settle(g, pl); g.emit(EvKind::Pattern, pl, at, id); return true; // die Seite oeffnet, wer dort steht
}
bool Grund::order(Game& g, int pl, const std::string& what, int n, V3, float) {
	const LotDef* l = def(n); if (!g.authority || !l || pl < 0 || pl >= int(g.players.size()) || !g.players[size_t(pl)].used) return false; const bool box = what == "leeren"; if (!box && what != "kauf" && what != "ausbau") return false;
	const V3 p = g.players[size_t(pl)].m.p; const auto say = [&](const char* s) { g.emit(EvKind::Toast, pl, p, s); return false; }; if (realmAt(p) != l->realm || (dist(p, lotChest(g.world, *l)) > kLotReach && (box || dist(p, lotSign(g.world, *l)) > kLotReach))) return say(box ? "Dafür musst du bei der Kiste stehen." : "Dafür musst du am Schild stehen.");
	if (g.mod.rpg.level(g, pl) <= 0) g.mod.rpg.settle(g, pl); g.mod.tasche.grant(g, pl); if (!g.mod.rpg.stats(g, pl)) return false; return box ? empty(g, pl, n) : what == "kauf" ? buy(g, pl, n) : grow(g, pl, n);
}
bool Grund::buy(Game& g, int pl, int i) {
	if (mine(i)) return false; const LotDef& l = lots()[size_t(i)]; const V3 at = lotSign(g.world, l) + V3{0, 0, 1.2f}; const auto no = [&](const std::string& s) { g.emit(EvKind::Toast, pl, at, s); return false; }; if (const std::string w = why(g, pl, i); !w.empty()) return no(w); if (!g.mod.rpg.pay(g, pl, lotPrice(l))) return no("Dafür fehlen dir Funken.");
	Holding h; h.lot = l.id; h.who = lineEsc(g.players[size_t(pl)].name); land.push_back(h); g.emit(EvKind::Step, -1, at, l.name, "Das Land gehört jetzt euch. In der Kiste sammelt sich, was es trägt."); g.emit(EvKind::Effect, -1, at, "grund.kauf", l.id, float(pl)); return true;
}
bool Grund::grow(Game& g, int pl, int i) {
	Holding* h = at(i); const LotDef& l = lots()[size_t(i)]; const V3 p = lotFrame(g.world, l).p; const auto no = [&](const std::string& s) { g.emit(EvKind::Toast, pl, p, s); return false; }; if (!h) return no("Das Land gehört dir noch nicht."); if (const std::string w = why(g, pl, i); !w.empty()) return no(w);
	const LotCost c = lotCost(l, h->stage + 1); if (!g.mod.rpg.pay(g, pl, c.funken)) return no("Dafür fehlen dir Funken."); payCost(g.f, c.goods, false, nullptr); g.mod.tasche.grant(g, pl).mats[c.mat] -= c.n; ++h->stage; g.emit(EvKind::Effect, -1, p, "grund.ausbau", l.id, float(h->stage)); g.emit(EvKind::Sound, -1, p, "bau"); return true;
}
bool Grund::empty(Game& g, int pl, int i) {
	Holding* h = at(i); const LotDef& l = lots()[size_t(i)]; const V3 p = lotChest(g.world, l) + V3{0, 0, .6f}; const auto no = [&](const char* s) { g.emit(EvKind::Toast, pl, p, s); return false; }; if (!h) return no("Das Land gehört dir noch nicht."); const std::string ware = l.ware, mat = matFor(l.level);
	const double fu = whole(h->funken); const int raw = int(whole(h->raw)); int n = int(whole(h->ware)); const bool store = ware == "flachs"; if (store) n = std::min(n, std::max(0, storeCap(g.f) - storeUsed(g.f))); // Flachs braucht Platz im Lager, der Rest bleibt in der Kiste
	if (fu < 1 && raw < 1 && n < 1) return no(store && whole(h->ware) >= 1 ? "Das Lager in Lärchenfall ist voll." : "Die Kiste ist noch leer."); h->funken = std::max(0., h->funken - fu); h->raw = std::max(0., h->raw - raw); h->ware = std::max(0., h->ware - n); g.mod.rpg.credit(g, pl, fu); if (raw) g.mod.tasche.grant(g, pl).mats[mat] += raw; if (n) g.f.add(ware, float(n));
	std::string s = "Abgeholt: "; const char* sep = ""; const auto put = [&](const std::string& q) { s += sep + q; sep = ", "; }; if (fu >= 1) put(std::to_string(int64_t(fu)) + " Funken"); if (raw) put(std::to_string(raw) + " × " + matName(mat)); if (n) put(std::to_string(n) + " × " + itemName(ware)); g.emit(EvKind::Toast, pl, p, s + "."); g.emit(EvKind::Effect, -1, p, "grund.ernte", l.id, float(pl)); return true;
}

// ------------------------------------------------------------------ Speichern
void Grund::save(ModLines& l, bool) const { if (land.empty()) return; { std::string s = "w"; LineOut{s}.n(awake); l.push_back(s); } for (const Holding& h : land) { std::string s = "l " + h.lot + " " + lineEsc(h.who); LineOut{s}.n(h.stage).n(h.funken).n(h.raw).n(h.ware); l.push_back(s); } }
bool Grund::read(const ModLines& l, int) {
	for (const std::string& s : l) { LineIn r{s}; const std::string k = r.word(); if (k == "w") { const float a = r.f(); if (!r.ok || !(a >= 0 && a <= kLotAwake)) return false; awake = a; continue; } if (k != "l") return false; Holding h; h.lot = r.word(); h.who = r.word(); h.stage = r.whole(0, kLotStages); h.funken = r.n(); h.raw = r.n(); h.ware = r.n(); const int i = lotNo(h.lot);
		if (!r.ok || r.more() || i < 0 || mine(i) || !(h.funken >= 0) || !(h.raw >= 0) || !(h.ware >= 0)) return false; const Yield y = lotYield(lots()[size_t(i)], h.stage); h.funken = std::min(h.funken, y.funken * kLotDays); h.raw = std::min(h.raw, double(y.raw) * kLotDays); h.ware = std::min(h.ware, double(y.ware) * kLotDays); land.push_back(std::move(h)); } return true;
}
static uint64_t seed64(const std::string& s) { uint64_t h = 1469598103934665603ull; for (char c : s) h = (h ^ uint8_t(c)) * 1099511628211ull; return h; }
uint64_t Grund::sig() const { uint64_t h = 0; for (const Holding& q : land) { const int i = lotNo(q.lot); h = h * 1099511628211ull + seed64(q.lot) + uint64_t(q.stage) * 7919 + uint64_t(full(i) * 10) * 31 + uint64_t(ready(i)); } return h; }
uint64_t Grund::built(const Facts&) const { uint64_t h = 0; for (const Holding& q : land) h += (seed64(q.lot) | 1) * uint64_t(q.stage + 1); return h; }
} // namespace aether
