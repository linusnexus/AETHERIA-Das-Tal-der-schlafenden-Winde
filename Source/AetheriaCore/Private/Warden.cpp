#include "Aether/Warden.h"
#include "Aether/Arena.h"
#include "Aether/Game.h"
#include "Wardens/Wardens.h"
#include "Wire.h"
#include <algorithm>

namespace aether {
const std::vector<WardenDef>& wardenDefs() {
	static const std::vector<WardenDef> d = {
		{"mahlgast", "Mahlgast, der vergessene Mühlstein", 5, "tal", "Untere Mühle", 4, false},
		{"saeumer", "Der letzte Säumer", 85, "nebel", "Alte Wechselstation", 15, true},
		{"eldorn", "Eldorn, der Waldträger", 100, "nebel", "Lichtung im Nebelwald", 13, true},
		{"velune", "Velune, die Nachtschwärmerin", 92, "nebel", "Erloschener Leuchtturm", 13, true},
		{"heimweh", "Heimweh, das wandernde Haus", 88, "nebel", "Moor hinter Heimholz", 16, true},
		{"ormund", "Ormund, der Glöckner der Ebbe", 96, "kueste", "Glockenbank", 16, true},
		{"glimmrachen", "Glimmrachen", 18, "kueste", "Nebelbucht", 14, false},
		{"thalassa", "Thalassa, die Herrin der Ebbe", 20, "kueste", "Gezeitentempel", 20, true},
		{"halmar", "Halmar, der Sturmläufer", 19, "gras", "Offene Steppe", 9, false},
		{"hortulan", "Graf Hortulan", 21, "gras", "Kornkammer", 9, false},
		{"strohkoenig", "Der Strohkönig", 24, "gras", "Galgenhügel ohne Galgen", 12, true},
		{"unk", "Muhme Unk", 25, "dorn", "Laternenteich", 10, false},
		{"hecke", "Der Heckenschneider", 27, "dorn", "Verwachsener Garten", 9, false},
		{"ysra", "Ysra, die Mutter der Dornen", 29, "dorn", "Rosenkessel", 17, true},
		{"nyxar", "Nyxar, Herrscher der Schatten", 31, "umbrael", "Halle der versunkenen Krone", 12, true},
		{"aurelion", "Aurelion, Wächter Elysaras", 34, "elysara", "Sonnenrad", 14, true},
		{"trommler", "Donnerbauch", 36, "glas", "Trommelpass", 18, false},
		{"siebenschnur", "Siebenschnur", 38, "glas", "Über dem Glasgrat", 30, false},
		{"skerrin", "Skerrin, der Scherbenengel", 40, "glas", "Gipfelnest", 14, true},
		{"reif", "Rauh und Reif", 42, "frost", "Gefrorener See", 9, false},
		{"frostine", "Frostine, die letzte Tänzerin", 44, "frost", "Eistheater", 3.2f, false},
		{"firnvater", "Firnvater", 47, "frost", "Gletscherkessel", 24, true},
		{"schlacke", "Morr, der Schlackenwurm", 49, "asche", "Glutsee", 28, false},
		{"aschenbraut", "Die Aschenbraut", 52, "asche", "Verbrannte Kapelle", 6, false},
		{"vharok", "Vharok, die Esse", 55, "asche", "Krater", 20, true},
		{"zeigerstich", "Zeigerstich", 57, "uhr", "Sonnenuhr", 15, false},
		{"sandmann", "Der Sandmann", 59, "uhr", "Oase", 4, false},
		{"orun", "Orun, Hüter der letzten Stunde", 62, "uhr", "Stundentempel", 18, true},
		{"kaelis", "Kaelis, die Sturmreiterin", 64, "sturmreich", "Gewitterring", 11, true},
		{"kantor", "Der Kantor", 66, "stadt", "Hohle Kathedrale", 17, false},
		{"astrolab", "Astrolab", 68, "sturmreich", "Rand des Himmels", 20, true},
		{"prismahydra", "Prismahydra", 70, "kristall", "Kristallabgrund", 22, true},
		{"koenig", "Der kopflose König", 74, "stadt", "Thronplatz", 6, true},
		{"silber", "Meister Silber", 76, "spiegel", "Werkstatt", 4, false},
		{"doppel", "Der Doppelgänger", 78, "spiegel", "Gespiegelter Dorfplatz", 1.8f, true},
		{"eclipse", "Eclipse", 81, "leere", "Über dem Riss", 30, true},
		{"riss", "Der Riss", 84, "leere", "Dort, wo der Faden riss", 30, true},
		// Gerippe, Tintenarchiv, Mondgarten: neue Hueter immer hinten, die Nummer steht in Netz und Tabellen
		{"gallrich", "Gallrich, der Untermieter", 34, "gerippe", "Magen des Himmelswals", 15, false},
		{"rippmeister", "Der Rippenmeister", 38, "gerippe", "Werkstatt der Rippen", 19, true},
		{"zensor", "Der Zensor", 54, "archiv", "Gestrichener Saal", 8, false},
		{"tintenmaul", "Mutter Tinte", 58, "archiv", "Tintenmeer", 21, true},
		{"selenar", "Selenar, der Steinpriester", 79, "mond", "Steingarten", 16, false},
		{"hungermond", "Der Hungermond", 83, "mond", "Grosser Krater", 34, true}};
	return d;
}
const WardenDef& wardenDef(int i) { const auto &d = wardenDefs(), &t = turmWaechter(); return i < int(d.size()) ? d[size_t(std::max(0, i))] : t[std::min(size_t(i) - d.size(), t.size() - 1)]; }
int wardenIndex(const std::string& id) { const int n = int(wardenDefs().size() + turmWaechter().size()); for (int i = 0; i < n; ++i) if (id == wardenDef(i).id) return i; return -1; }
int wardenLevel(int i, int rank) { return std::min(kMaxFoe, wardenDef(i).level + 12 * (std::clamp(rank, 1, kWardenRanks) - 1)); }
bool wardenBeaten(const Facts& f, const std::string& id) { return id == "nyxar" ? f.has("nyxar.besiegt") : id == "aurelion" ? f.has("aurelion.befreit") : f.has("boss." + id + ".siege"); }
const WKit* wardenKit(int i) { // die Saetze der einzelnen Hueter, einmal gebaut
	static const std::vector<const WKit*> all = [] { std::vector<const WKit*> o(wardenDefs().size() + turmWaechter().size(), nullptr); for (const auto& v : {wardenKits(), turmKits()}) for (const WKit* k : v) if (const int n = wardenIndex(k->id); n >= 0) o[size_t(n)] = k; return o; }(); return i >= 0 && i < int(all.size()) ? all[size_t(i)] : nullptr;
}

static bool abseits(const WardenDef& d) { const std::string r = d.region; return r == "gerippe" || r == "archiv" || r == "mond"; } // Welten neben der Geschichte: ihre Hueter halten den letzten Saeumer nicht auf, sonst schloesse sich in alten Staenden wieder, was schon offen war

// ------------------------------------------------------------------ Freischaltung: Woerter mit Leerzeichen. «=id» besiegt, «2@nebel» so viele Siege ueber verschiedene Hueter des Gebiets, «*» alle anderen, «<85» alle unter dieser Stufe, sonst ein Fakt
namespace {
struct Gate { const char* id; const char* need; const char* why; };
const Gate kGates[] = {
	{"mahlgast", "glocke.1", "Erst muss die erste Glocke wieder läuten."},
	{"saeumer", "<85", "Er dreht sich nicht um. Solange noch ein anderer Hüter wacht, bist du ihm zu leicht."}, {"heimweh", "=saeumer", "Das Haus lässt niemanden ein, der den letzten Säumer nicht kennt."}, {"velune", "=saeumer =eclipse", "Sie kommt erst, wenn die schwarze Sonne vom Himmel ist und der letzte Säumer ruht."}, {"eldorn", "=ormund =velune =riss", "Der Wald auf seinem Kopf rührt sich nicht. Erst müssen Ormund und Velune ruhen, und der Riss muss zu sein."},
	{"ormund", "=heimweh =eclipse", "Unter der Sandbank schlägt etwas im Takt deines Herzens. Es wartet, bis Heimweh ruht und die schwarze Sonne erlischt."}, {"glimmrachen", "=mahlgast", "Solange der Mühlstein rollt, bleibt das Licht draussen auf dem Wasser."}, {"thalassa", "=glimmrachen", "Sie wartet, bis das falsche Licht in der Bucht erlischt."},
	{"halmar", "glocke.2", "Erst die zweite Glocke ruft ihn über die Steppe."}, {"hortulan", "glocke.2", "Die Kornkammer öffnet sich erst nach der zweiten Glocke."}, {"strohkoenig", "=halmar =hortulan", "Halmar und Graf Hortulan stehen noch vor ihm."},
	{"unk", "glocke.3", "Der Teich bleibt dunkel, bis die dritte Glocke läutet."}, {"hecke", "glocke.3", "Der Garten öffnet sich erst nach der dritten Glocke."}, {"ysra", "=thalassa =strohkoenig 1@dorn", "Thalassa, der Strohkönig und ein Hüter des Dornenwalds müssen zuerst Ruhe finden."},
	{"nyxar", "umbrael.offen", "Der Weg nach Umbrael ist noch zu."}, {"aurelion", "garten.blueht", "Erst muss der Lichtbaum erwachen."},
	{"trommler", "faden.ende", "Der Riss im Tuch ist noch nicht aufgegangen."}, {"siebenschnur", "faden.ende", "Der Riss im Tuch ist noch nicht aufgegangen."}, {"skerrin", "=trommler =siebenschnur", "Trommelpass und Himmelsschnur sind noch nicht frei."},
	{"reif", "faden.ende", "Der Riss im Tuch ist noch nicht aufgegangen."}, {"frostine", "faden.ende", "Der Riss im Tuch ist noch nicht aufgegangen."}, {"firnvater", "=reif =frostine", "Der See und das Eistheater sind noch nicht still."},
	{"schlacke", "=skerrin =firnvater", "Erst müssen der Scherbenengel und Firnvater Ruhe finden."}, {"aschenbraut", "=skerrin =firnvater", "Erst müssen der Scherbenengel und Firnvater Ruhe finden."}, {"vharok", "=schlacke =aschenbraut", "Der Krater öffnet sich, wenn Morr und die Aschenbraut frei sind."},
	{"zeigerstich", "=skerrin =firnvater", "Erst müssen der Scherbenengel und Firnvater Ruhe finden."}, {"sandmann", "=skerrin =firnvater", "Erst müssen der Scherbenengel und Firnvater Ruhe finden."}, {"orun", "=zeigerstich =sandmann", "Der Tempel öffnet sich, wenn Zeigerstich und der Sandmann ruhen."},
	{"kaelis", "=vharok =orun", "Vharok und Orun halten das Tor noch zu."}, {"kantor", "=vharok =orun", "Vharok und Orun halten das Tor noch zu."}, {"astrolab", "=kaelis", "Kaelis bewacht den Weg zum Rand des Himmels."}, {"prismahydra", "=kantor", "Der Gesang des Kantors versiegelt den Abgrund."}, {"koenig", "=kantor =kaelis", "Zwei dienen ihm noch: Einer singt in der leeren Stadt, einer hält das Sturmtor."},
	{"silber", "=koenig =kaelis", "Der Spiegel bleibt blind, bis der kopflose König ruht."}, {"doppel", "=silber", "Der letzte Spiegel ist noch nicht gegossen."}, {"eclipse", "=doppel", "Erst musst du dir selbst begegnet sein."}, {"riss", "=eclipse", "Die schwarze Sonne steht noch vor dem Riss."},
	{"gallrich", "=halmar", "Solange Halmar über die Steppe jagt, findet niemand den Weg in den Wal."}, {"rippmeister", "=gallrich", "Der Untermieter liegt noch quer im Bauch. Dahinter hört man klopfen."},
	{"zensor", "=aschenbraut", "Das Archiv lässt niemanden ein, der noch Asche an den Händen hat."}, {"tintenmaul", "=zensor", "Solange der Zensor streicht, bleibt das Meer stumm."},
	{"selenar", "=silber", "Der Mond ist noch ein Spiegel. Erst muss der ruhen, der ihn poliert hat."}, {"hungermond", "=selenar", "Der Steinpriester hält ihm noch das Maul zu."}};
bool holds(const Facts& f, const std::string& w, bool plan) {
	const auto& D = wardenDefs(); auto zaehlt = [&](int i) { return plan || wardenBuilt(i); }; // wer noch nicht gebaut ist, haelt niemanden auf: sonst waere Gebautes unerreichbar
	if (w == "*") { for (int i = 0; i < int(D.size()); ++i) if (zaehlt(i) && std::string(D[size_t(i)].id) != "eldorn" && !wardenBeaten(f, D[size_t(i)].id)) return false; return true; }
	if (w[0] == '<') { const int lim = std::atoi(w.c_str() + 1); for (int i = 0; i < int(D.size()); ++i) if (zaehlt(i) && !abseits(D[size_t(i)]) && D[size_t(i)].level < lim && !wardenBeaten(f, D[size_t(i)].id)) return false; return true; }
	if (w[0] == '=') { const std::string id = w.substr(1); const int i = wardenIndex(id); return wardenBeaten(f, id) || (i >= 0 && !zaehlt(i)); } if (const size_t a = w.find('@'); a != std::string::npos) { int n = 0; for (const WardenDef& d : wardenDefs()) n += w.substr(a + 1) == d.region && wardenBeaten(f, d.id); return n >= std::atoi(w.c_str()); } return f.has(w);
}
}
bool wardenBuilt(int i) { if (i < 0 || i >= int(wardenDefs().size())) return false; const std::string id = wardenDefs()[size_t(i)].id; return wardenKit(i) || id == "nyxar" || id == "aurelion"; }
const char* wardenWhy(const Facts& f, int i, bool plan) {
	const std::string id = wardenDefs()[size_t(i)].id; if (wardenBeaten(f, id)) return nullptr; for (const Gate& q : kGates) if (id == q.id) { std::string s = q.need; size_t a = 0; while (a < s.size()) { size_t b = s.find(' ', a); if (b == std::string::npos) b = s.size(); if (!holds(f, s.substr(a, b - a), plan)) return q.why; a = b + 1; } return nullptr; } return "Dieser Hüter schläft noch.";
}

// ------------------------------------------------------------------ Geometrie
float WardenFight::phaseT() const { const WMove* m = move(); if (!m) return 0; return t < m->windup ? t / m->windup : t < m->windup + m->active ? 1 + (t - m->windup) / m->active : 2 + std::min(1.f, (t - m->windup - m->active) / m->recover); }
V3 WardenFight::at(V3 q) const { return p + V3{0, 0, air} + rot(qYaw(yaw), q); }
static const WHit& hitOf(const WKit& k, const WardenZone& z) { return k.moves[z.mv].hits[z.hit]; }
float zoneRadius(const WKit& k, const WardenZone& z) { const WHit& h = hitOf(k, z); return h.form == WArea::Wave ? h.r0 + h.speed * std::max(0.f, z.t) : h.r1; }
float zoneDur(const WHit& h) { return h.form == WArea::Wave ? (h.r1 - h.r0) / h.speed : h.dur; }
bool zoneHits(const WKit& k, const WardenZone& z, V3 q, float pad) {
	const WHit& h = hitOf(k, z); const V3 d = q - z.p; if (h.form == WArea::Shot) { const float up = clampf(z.p.z - q.z, .3f, 1.5f); return dist(q + V3{0, 0, up}, z.p) < h.r1 + pad; }
	if (d.z > h.lift || d.z < -2.2f) return false; const float l = len(flat(d)); const V3 f = yawDir(z.yaw); const float x = d.x * f.x + d.y * f.y, y = d.y * f.x - d.x * f.y;
	switch (h.form) {
	case WArea::Disc: case WArea::Ring: case WArea::Safe: return l < h.r1 + pad && l >= h.r0 - (h.form == WArea::Safe ? 0.f : pad) - (h.r0 <= 0 ? 1 : 0);
	case WArea::Wave: return std::fabs(l - zoneRadius(k, z)) < .32f + pad;
	case WArea::Sector: return l < h.r1 + pad && l >= h.r0 && (l < .4f || std::fabs(wrapPi(std::atan2(y, x))) < h.half + pad / std::max(l, .5f));
	case WArea::Strip: return x > -pad && x < h.len + pad && std::fabs(y) < h.half + pad;
	default: return false; }
}

// ------------------------------------------------------------------ Verwaltung
WardenFight* Wardens::find(int i) { for (WardenFight& w : fights) if (w.who == i) return &w; return nullptr; } const WardenFight* Wardens::find(int i) const { for (const WardenFight& w : fights) if (w.who == i) return &w; return nullptr; }
const WardenFight* Wardens::near(V3 p) const { const WardenFight* b = nullptr; float bd = 1e9f; for (const WardenFight& w : fights) if (const float l = distXY(w.home, p); l < w.R + 14 && l < bd && std::fabs(w.home.z - p.z) < 40) { bd = l; b = &w; } return b; }
int Wardens::openRank(const Facts& f, int i) const { return std::clamp(int(f.get(std::string("boss.") + wardenDefs()[size_t(i)].id + ".rang")), 1, kWardenRanks); }
WardenFight* Wardens::start(Game& g, int i, int rank, V3 home, float R) {
	const WKit* k = wardenKit(i); if (!g.authority || !k || find(i) || fights.size() >= 3) return nullptr; WardenFight w; w.who = i; w.rank = std::clamp(rank, 1, kWardenRanks); w.home = home; w.R = R; w.p = w.np = home; int n = 0; const Player* first = nullptr; for (const Player& P : g.players) if (P.used && distXY(P.m.p, home) < R + 12) { ++n; if (!first) first = &P; }
	w.scale = 1 + .6f * float(std::max(0, n - 1)); w.full = w.hp = k->hp * w.scale; w.yaw = w.nyaw = first ? yawOf(flat(first->m.p - home)) : 0; w.st = WSt::Wake; w.wait.fill(3); fights.push_back(w); g.emit(EvKind::Effect, -1, home, "hueter.wach", k->id, float(w.rank)); return &fights.back();
}
void Wardens::idle(WardenFight& w, float r) { w.st = WSt::Idle; w.t = 0; w.mv = -1; w.rest = r; w.air = 0; for (WardenZone& z : w.zones) z.own = false; }
void Wardens::act(Game& g, WardenFight& w, int mv, float t0) {
	const WKit& k = w.kit(); const WMove& m = k.moves[size_t(mv)]; for (WardenZone& z : w.zones) z.own = false; w.st = WSt::Act; w.mv = mv; w.t = t0; ++w.seq; w.made.fill(0); w.done = 0; for (uint8_t& u : w.wait) u = uint8_t(std::min(u + 1, 40)); w.wait[size_t(mv)] = 0; w.aim = w.target >= 0 ? g.players[size_t(w.target)].m.p : w.p + yawDir(w.yaw) * 4.f; w.hold = w.phase > 1 && t0 <= 0 && rng.f() < .16f * float(w.phase - 1) ? rng.range(.3f, .55f) : 0; // ab dem zweiten Abschnitt kommt mancher Schlag spaeter als gedacht
	g.emit(EvKind::Effect, -1, w.p, "hueter.zug", std::string(k.id) + "." + m.key, float(w.phase), yawDir(w.yaw));
}
void Wardens::reel(Game& g, WardenFight& w, V3 dir) { w.st = WSt::Reel; w.t = 0; w.poise = 0; w.mv = -1; w.air = 0; w.v = {}; w.zones.erase(std::remove_if(w.zones.begin(), w.zones.end(), [](const WardenZone& z) { return z.own; }), w.zones.end()); g.emit(EvKind::Effect, -1, w.p + V3{0, 0, w.kit().h * .6f}, "hueter.bricht", w.kit().id, 1, dir); for (Player& P : g.players) if (P.used && distXY(P.m.p, w.home) < w.R + 8 && P.fight.down <= 0) P.fight.light = std::min(g.maxLight(), P.fight.light + .5f); }
static const char* vergeblich(const WardenFight& w) { // warum nichts geschieht
	if (const WGuard* q = w.guard(); q && q->why) return q->why;
	switch (w.art()) { case WSeal::Pair: return "Alles prallt ab. Seine Diener müssen fast zugleich fallen, sonst stehen sie wieder auf."; case WSeal::Order: return "Alles prallt ab. Nur der leuchtende Diener lässt sich treffen."; case WSeal::Decoy: return "Alles prallt ab. Eines der Bilder ist echt. Die anderen beissen."; case WSeal::Lure: return "Dagegen hilft keine Klinge. Nur seine eigene Kraft."; case WSeal::Stand: return "Die Zeichen am Boden halten ihn. Man muss darauf stehen bleiben.";
	case WSeal::Parry: return "Der Panzer springt nur, wenn man seinen Schlag abwehrt."; case WSeal::Back: return "Von vorn ist nichts zu machen. Er hat auch einen Rücken."; case WSeal::Gap: return "Er ist zu. Offen steht er erst, wenn er sich verausgabt hat."; default: return w.guards() == 1 ? "Alles prallt ab. Einer seiner Diener steht noch." : "Alles prallt ab. Zuerst müssen seine Diener fallen."; }
}
bool WardenFight::open(const WAide& a) const { const WSeal s = art(); if (s == WSeal::Decoy) return a.id == echt; if (s != WSeal::Order) return s != WSeal::Lure && s != WSeal::Stand; for (const WAide& o : aides) if (o.st != WSt::Down) return o.id == a.id; return false; } // Order: in der Folge, in der sie kamen
bool WardenFight::gap() const { const WMove* m = move(); if (!m || t < m->windup + m->active) return false; if (m->tags & kWGap) return true; for (const WMove& o : kit().moves) if (o.tags & kWGap) return false; return true; }
void Wardens::burst(Game& g, WardenFight& w, V3 dir) { const WKit& k = w.kit(); w.need = 0; w.seal = 0; w.echt = 0; for (WAide& a : w.aides) if (a.st != WSt::Down) { a.hp = 0; a.st = WSt::Down; a.t = 0; } w.zones.erase(std::remove_if(w.zones.begin(), w.zones.end(), [](const WardenZone& z) { return z.by && z.t < 0; }), w.zones.end()); g.emit(EvKind::Effect, -1, w.p + V3{0, 0, k.h * .5f}, "hueter.schutzbricht", k.id, 1, dir); if (w.hittable()) reel(g, w, dir); }
void Wardens::crack(Game& g, WardenFight& w, int pl, V3 at, V3 dir) { if (w.need == 0) return; --w.need; w.ruhe = 0; w.flash = 0; if (pl >= 0 && pl < int(g.players.size())) { FightState& F = g.players[size_t(pl)].fight; F.glow = std::min(1.f, F.glow + .08f); } g.emit(EvKind::Effect, -1, at, "hueter.riss", w.kit().id, float(w.need), dir); if (w.need == 0) burst(g, w, dir); }
void Wardens::hurt(Game& g, WardenFight& w, int pl, float dmg, float stagger, V3 at, V3 dir, float mul) {
	if (!w.hittable()) return; if (w.warded()) { w.press = std::min(8.f, w.press + .2f); const WSeal art = w.art(); if (w.need > 0 && w.ruhe > .3f && ((art == WSeal::Back && dot(norm(flat(at - w.p), yawDir(w.yaw)), yawDir(w.yaw)) < -.2f) || (art == WSeal::Gap && w.gap()) || (art == WSeal::Parry && stagger >= 2 && w.st == WSt::Act && w.move() && w.t < w.move()->windup && w.ruhe > 1.2f))) { crack(g, w, pl, at, dir); return; } g.emit(EvKind::Effect, -1, at, "hueter.schutz", w.kit().id, float(w.guards()), dir); if (w.told > 7) { w.told = 0; g.emit(EvKind::Toast, -1, at, vergeblich(w)); } return; }
	const WKit& k = w.kit(); const WardenDef& D = wardenDef(w.who); const bool open = w.st == WSt::Reel; const float d = dmg * w.soft(); w.hp -= d; w.flash = 0; w.press = std::min(8.f, w.press + .5f + .25f * dmg); if (!open) w.poise += stagger * std::max(1.f, mul);
	if (pl >= 0 && pl < int(g.players.size())) { FightState& F = g.players[size_t(pl)].fight; F.glow = std::min(1.f, F.glow + .04f + .008f * dmg); } g.emit(EvKind::Effect, -1, at, "klinge.treffer", open ? "hueter.offen" : mul > 1 ? "hueter.schwach" : "hueter", d, dir);
	const float edge = w.full * k.share(w.phase); if (w.hp <= edge + .001f) {
		if (w.phase >= k.phases) { w.hp = 0; w.aides.clear(); w.need = w.seal = 0; w.st = WSt::Down; w.t = 0; w.mv = -1; w.air = 0; w.zones.clear(); if (wardenTurm(w.who)) { g.emit(EvKind::Effect, -1, w.p + V3{0, 0, k.h * .5f}, "hueter.faellt", k.id, float(w.rank), dir); g.mod.rpg.felled(g, w.p, w.level(), 20); g.mod.tasche.spoils(g, {Source::Field, k.id, w.level(), 1, pl >= 0 && pl < int(g.players.size()) ? g.players[size_t(pl)].m.p : w.p, -1}); return; } /* den einmaligen Lohn gibt der Turm */ const std::string f = std::string("boss.") + k.id; const bool firstWin = !g.f.has(f + ".siege"), top = float(w.rank) >= g.f.get(f + ".rang"); g.emit(EvKind::Effect, -1, w.p + V3{0, 0, k.h * .5f}, "hueter.faellt", k.id, float(w.rank), dir); g.mod.rpg.felled(g, w.p, w.level(), (D.main ? 24.f : 15.f) * (firstWin ? 3.f : 1.f)); g.mod.tasche.spoils(g, {D.main ? Source::Main : Source::Field, k.id, w.level(), w.rank, pl >= 0 && pl < int(g.players.size()) ? g.players[size_t(pl)].m.p : w.p, -1}); g.f.add(f + ".siege", 1); if (top && w.rank < kWardenRanks) g.f.set(f + ".rang", float(w.rank + 1)); g.mod.kopfgeld.hueterFiel(g, w.who, w.rank, w.p); }
		else { w.hp = edge; ++w.phase; w.st = WSt::Shift; w.t = 0; w.mv = -1; w.air = 0; w.poise = 0; w.zones.clear(); g.emit(EvKind::Effect, -1, w.p + V3{0, 0, k.h * .5f}, "hueter.wandel", k.id, float(w.phase), dir); for (Player& P : g.players) if (P.used && distXY(P.m.p, w.home) < w.R + 8 && P.fight.down <= 0) P.fight.light = std::min(g.maxLight(), P.fight.light + 1.f); }
		return; }
	if (!open && w.poise >= k.poise * std::sqrt(w.scale)) reel(g, w, dir);
}
// ------------------------------------------------------------------ Diener
void Wardens::summon(Game& g, WardenFight& w, const WGuard& q) {
	const WKit& k = w.kit(); w.seal = uint8_t(&q - k.guard.data() + 1); w.ruhe = 0; if (q.aide < 0) { w.need = uint8_t(std::max(1, q.n)); g.emit(EvKind::Effect, -1, w.p, "hueter.ruft", k.id, float(q.n), yawDir(w.yaw)); if (q.call && *q.call) g.emit(EvKind::Toast, -1, w.p, q.call); return; } if (q.aide >= int(k.aides.size())) return; int here = 0; for (const Player& P : g.players) here += P.used && distXY(P.m.p, w.home) < w.R + 8; const WAideDef& D = k.aides[size_t(q.aide)]; const int n = std::min(kMaxAides - w.guards(), q.n + q.each * std::max(0, here - 1) + (w.rank >= 3 ? 1 : 0)); if (n <= 0) return;
	const V3 to = w.target >= 0 && w.target < int(g.players.size()) ? g.players[size_t(w.target)].m.p : w.p + yawDir(w.yaw); const float mid = yawOf(flat(to - w.p)); g.emit(EvKind::Effect, -1, w.p, "hueter.ruft", k.id, float(n), yawDir(w.yaw)); if (q.call && *q.call) g.emit(EvKind::Toast, -1, w.p, q.call);
	for (int i = 0; i < n; ++i) { WAide a; a.id = ++w.aid ? w.aid : ++w.aid; a.kind = uint8_t(q.aide); a.hp = D.hp; a.t = -.25f * float(i); a.rest = 1.f + .7f * float(i); V3 p = w.p + yawDir(mid + kTau * (float(i) + .5f) / float(n)) * (k.r + 3.4f); if (D.speed <= 0) p = w.home + yawDir(mid + kTau * (float(i) + .5f) / float(n)) * (w.R * (.52f + .14f * float(i & 1))); /* was fest steht, steht weit auseinander */ if (const V3 e = flat(p - w.home); len(e) > w.R - 1.5f) p = w.home + e * ((w.R - 1.5f) / len(e)); if (const float z = g.world.ground(p + V3{0, 0, 3}); z > w.home.z - 25) p.z = z; a.p = a.np = p; a.yaw = a.nyaw = yawOf(flat(to - p)); w.aides.push_back(a); g.emit(EvKind::Effect, -1, p, "hueter.diener", std::string(k.id) + "." + std::to_string(int(a.id)), float(i), yawDir(a.yaw)); }
	if (q.art == WSeal::Decoy) w.echt = w.aides[w.aides.size() - 1 - size_t(rng.next() >> 4) % size_t(n)].id;
}
void Wardens::hurtAide(Game& g, WardenFight& w, WAide& a, int pl, float dmg, float stagger, V3 at, V3 dir) {
	const WKit& k = w.kit(); if (a.st == WSt::Down || (a.st == WSt::Wake && a.t < kAideWake * .5f)) return; const WSeal art = w.art(); if (art != WSeal::Decoy && !w.open(a)) { g.emit(EvKind::Effect, -1, at, "hueter.schutz", std::string(k.id) + "." + std::to_string(int(a.id)), float(w.guards()), dir); if (w.told > 5) { w.told = 0; g.emit(EvKind::Toast, -1, at, vergeblich(w)); } return; } a.hp -= dmg; a.flash = 0; if (k.aides[a.kind].speed > 0) a.v += flat(dir) * std::min(5.f, 1.5f + stagger); if (pl >= 0 && pl < int(g.players.size())) { FightState& F = g.players[size_t(pl)].fight; F.glow = std::min(1.f, F.glow + .04f + .008f * dmg); } g.emit(EvKind::Effect, -1, at, "klinge.treffer", "hueter.diener", dmg, dir); auto forget = [&] { w.zones.erase(std::remove_if(w.zones.begin(), w.zones.end(), [&](const WardenZone& z) { return z.by == a.id && z.t < 0; }), w.zones.end()); };
	if (a.hp > 0) { if (a.st != WSt::Reel && (stagger >= 1 || a.st != WSt::Act)) { forget(); a.st = WSt::Reel; a.t = 0; } return; }
	if (art == WSeal::Decoy && a.id != w.echt) { // das falsche Bild platzt: sein eigener Zug schlaegt dort ein, wo es stand
		forget(); const int mv = k.move(k.aides[a.kind].move); a.hp = 0; a.st = WSt::Down; a.t = 0; g.emit(EvKind::Effect, -1, a.p + V3{0, 0, k.aides[a.kind].h * .5f}, "hueter.trug", std::string(k.id) + "." + std::to_string(int(a.id)), float(w.guards()), dir); if (mv >= 0) { const WMove& m = k.moves[size_t(mv)]; for (size_t i = 0; i < m.hits.size() && w.zones.size() < 40; ++i) { const WHit& x = m.hits[i]; WardenZone z; z.id = ++w.zid; z.mv = uint8_t(mv); z.hit = uint8_t(i); z.t = -x.warn; z.own = false; z.by = a.id; z.yaw = wrapPi(a.yaw + x.turn); z.p = a.p; w.zones.push_back(z); g.emit(EvKind::Effect, -1, z.p, "hueter.zeichen", std::string(k.id) + "." + m.key + "." + std::to_string(i), x.warn, yawDir(z.yaw)); } } return; }
	fell(g, w, a, dir);
}
void Wardens::fell(Game& g, WardenFight& w, WAide& a, V3 dir) {
	const WKit& k = w.kit(); const WSeal art = w.art(); const uint8_t id = a.id; w.zones.erase(std::remove_if(w.zones.begin(), w.zones.end(), [&](const WardenZone& z) { return z.by == id && z.t < 0; }), w.zones.end()); a.hp = 0; a.st = WSt::Down; a.t = 0; w.ruhe = 0; g.emit(EvKind::Effect, -1, a.p + V3{0, 0, k.aides[a.kind].h * .5f}, "hueter.dienerfaellt", std::string(k.id) + "." + std::to_string(int(id)), float(w.guards()), dir); for (Player& P : g.players) if (P.used && distXY(P.m.p, w.home) < w.R + 8 && P.fight.down <= 0) P.fight.light = std::min(g.maxLight(), P.fight.light + .25f);
	if (w.guards() == 0 || (art == WSeal::Decoy && id == w.echt)) burst(g, w, dir);
}
void Wardens::siegel(Game& g, WardenFight& w, float dt, const std::vector<int>& alive) { // was die Schutzarten je Bild tun. Eine Aenderung je Aufruf: Bruch raeumt die Listen auf
	const WKit& k = w.kit(); w.ruhe += dt; const WGuard* q = w.guard(); if (!q) return; if (q->art >= WSeal::Parry && q->art < WSeal::Own && w.ruhe > 26 && w.need > 1 && w.st == WSt::Idle) { crack(g, w, -1, w.p + V3{0, 0, k.h * .5f}, {1, 0, 0}); return; } // niemand haengt fuer immer fest
	const float zeit = q->zeit > 0 ? q->zeit : q->art == WSeal::Pair ? 7.f : 1.6f;
	for (WAide& a : w.aides) { const WAideDef& D = k.aides[a.kind];
		if (q->art == WSeal::Pair && a.st == WSt::Down && a.t > zeit) { a.st = WSt::Wake; a.t = 0; a.hp = D.hp * .6f; a.flash = 9; g.emit(EvKind::Effect, -1, a.p, "hueter.steht", std::string(k.id) + "." + std::to_string(int(a.id)), 1, yawDir(a.yaw)); }
		if (a.st == WSt::Down || (a.st == WSt::Wake && a.t < kAideWake)) continue;
		if (q->art == WSeal::Stand) { bool da = false; for (int i : alive) { const V3 p = g.players[size_t(i)].m.p; da |= distXY(p, a.p) < D.r + .5f && std::fabs(p.z - a.p.z) < 2; } a.steh = clampf(a.steh + (da ? dt / zeit : -dt * .12f), 0, 1); if (a.steh >= 1) { fell(g, w, a, {1, 0, 0}); return; } }
		if (q->art == WSeal::Lure && w.ruhe > 1.2f) { bool hin = w.act_rush() && distXY(w.p, a.p) < k.r + D.r + .5f; for (const WardenZone& z : w.zones) if (!hin && !z.by && z.t >= 0 && !z.back) { const WHit& h = k.moves[z.mv].hits[z.hit]; if (h.bite > 0 && h.form != WArea::Safe && !(h.flags & kWSoft)) hin = h.form == WArea::Shot ? dist(z.p, a.p + V3{0, 0, D.h * .5f}) < h.r1 + D.r + D.h * .4f : zoneHits(k, z, {a.p.x, a.p.y, z.p.z}, D.r); } if (hin) { fell(g, w, a, norm(flat(a.p - w.p), {1, 0, 0})); return; } } }
}
void Wardens::aides(Game& g, WardenFight& w, float dt, const std::vector<int>& alive) { // hoechstens zwei greifen zugleich an, die anderen kreisen und warten
	const WKit& k = w.kit(); int busy = 0; for (const WAide& a : w.aides) busy += a.st == WSt::Act; for (WAide& a : w.aides) { const WAideDef& D = k.aides[a.kind]; const V3 before = a.p; const int mv = k.move(D.move); if (a.st == WSt::Down || mv < 0 || alive.empty()) { a.nv = {}; continue; } const WMove& m = k.moves[size_t(mv)];
		if (std::find(alive.begin(), alive.end(), a.target) == alive.end()) a.target = alive[size_t(rng.next() >> 4) % alive.size()]; const Player& T = g.players[size_t(a.target)]; const V3 q = flat(T.m.p - a.p); const float l = len(q); auto face = [&](float rate) { a.yaw = wrapPi(a.yaw + clampf(wrapPi(yawOf(q) - a.yaw), -rate * dt, rate * dt)); };
		switch (a.st) {
		case WSt::Wake: face(3); if (a.t > kAideWake) { a.st = WSt::Idle; a.t = 0; } break;
		case WSt::Idle: { face(6); const V3 side = V3{-q.y, q.x, 0} * (1 / std::max(l, .1f)) * ((a.id & 1) ? 1.f : -1.f); V3 want = norm(q) * clampf((l - D.stand) * 1.2f, -D.speed * .6f, D.speed) + side * (D.speed * .4f * sat(1.4f - std::fabs(l - D.stand) * .3f)); for (const WAide& o : w.aides) if (o.id != a.id && o.st != WSt::Down) if (const V3 e = flat(a.p - o.p); len(e) < 2.6f) want += norm(e, side) * (2.6f - len(e)) * 2.f; if (const V3 e = flat(a.p - w.p); len(e) < k.r + D.r + .6f) want += norm(e, side) * 3.f; if (D.speed <= 0) want = {}; /* Laterne, Knoten, Spiegel: steht fest */ a.v = damp(a.v, want, 5, dt); a.p += a.v * dt; a.rest -= dt; if (a.rest <= 0 && busy < 2 && l < m.far && l > m.near) { ++busy; a.st = WSt::Act; a.t = 0; a.made = false; } break; }
		case WSt::Act: { const WHit& h = m.hits[0]; const float lock = std::max(0.f, h.at - h.warn); if (a.t < lock) { face(m.turn); a.v = damp(a.v, norm(q) * clampf((l - m.stop) * 3, 0, m.run), 8, dt); a.p += a.v * dt; } else if (!a.made) { a.made = true; a.v = {}; for (size_t i = 0; i < m.hits.size() && w.zones.size() < 40; ++i) { const WHit& x = m.hits[i]; WardenZone z; z.id = ++w.zid; z.mv = uint8_t(mv); z.hit = uint8_t(i); z.t = a.t - x.at; z.own = false; z.by = a.id; z.yaw = wrapPi(a.yaw + x.turn); z.p = a.p + rot(qYaw(a.yaw), V3{x.off.x, x.off.y, 0}); w.zones.push_back(z); g.emit(EvKind::Effect, -1, z.p, "hueter.zeichen", std::string(k.id) + "." + m.key + "." + std::to_string(i), -z.t, yawDir(z.yaw)); } }
			if (m.rush > 0 && a.t >= m.windup && a.t < m.windup + m.active) a.p += yawDir(a.yaw) * (m.rush * dt); if (a.t > m.len()) { a.st = WSt::Idle; a.t = 0; a.rest = D.rest * rng.range(.7f, 1.4f); a.target = -1; } break; }
		case WSt::Reel: a.v = damp(a.v, V3{}, 6, dt); a.p += a.v * dt; if (a.t > kAideReel) { a.st = WSt::Idle; a.t = 0; a.rest = std::max(a.rest, .6f); } break;
		default: break; }
		if (const V3 e = flat(a.p - w.home); len(e) > w.R - .6f) { const V3 n = w.home + e * ((w.R - .6f) / len(e)); a.p.x = n.x; a.p.y = n.y; } if (const float gz = g.world.ground(a.p + V3{0, 0, 2.5f}); gz > w.home.z - 25) a.p.z = damp(a.p.z, gz, 16, dt); a.nv = (a.p - before) * (1 / std::max(dt, 1e-4f)); }
}
float Wardens::soft(const Foe& t) const { // so viel von einem Hieb geht durch
	if (t.kind != FoeKind::Warden) return 1; for (const WardenFight& w : fights) if (w.who == t.idx) { const int d = t.id >> 8; if (!d) return w.warded() ? 0.f : w.soft(); for (const WAide& a : w.aides) if (a.id == d) return a.st != WSt::Down && (w.art() == WSeal::Decoy || w.open(a)) ? 1.f : 0.f; return 0; } return 0;
}
bool Wardens::struck(Game& g, const Foe& t, const Hit& h, float dmg) { if (t.kind != FoeKind::Warden) return false; WardenFight* w = find(t.id & 255); if (!w) return false; if (const int d = t.id >> 8) { for (WAide& a : w->aides) if (a.id == d) { hurtAide(g, *w, a, h.pl, dmg, h.stagger, h.at, h.dir); return true; } return false; } if (!w->hittable()) return false; hurt(g, *w, h.pl, dmg, h.stagger, h.at, h.dir, t.mul); return true; }
void Wardens::foes(const Game&, std::vector<Foe>& out) const {
	for (const WardenFight& w : fights) if (w.art() != WSeal::Stand) for (const WAide& a : w.aides) if (a.st != WSt::Down && !(a.st == WSt::Wake && a.t < kAideWake * .5f)) { const WAideDef& D = w.kit().aides[a.kind]; Foe t; t.kind = FoeKind::Warden; t.id = uint16_t(w.who | a.id << 8); t.idx = w.who; t.level = w.level(); t.r = D.r; t.a = a.p + V3{0, 0, D.r}; t.b = a.p + V3{0, 0, std::max(D.r, D.h - D.r)}; out.push_back(t); }
	for (const WardenFight& w : fights) if (w.hittable()) { const WKit& k = w.kit(); Foe t; t.kind = FoeKind::Warden; t.id = uint16_t(w.who); t.idx = w.who; t.level = w.level(); t.big = true;
		if (k.parts.empty()) { t.r = k.r; t.a = w.at({0, 0, k.r * .8f}); t.b = w.at({0, 0, std::max(k.r, k.h - k.r)}); out.push_back(t); } else for (size_t i = 0; i < k.parts.size(); ++i) { const WPart& q = k.parts[i]; t.part = uint8_t(i); t.a = w.at(q.a); t.b = w.at(q.b); t.r = q.r; t.mul = q.mul; out.push_back(t); } }
}
void Wardens::boxes(const Game& g, std::vector<DynBox>& out) const {
	for (const WardenFight& w : fights) if (w.kit().boxes) w.kit().boxes(g, w, out);
	for (const ArenaDef& a : arenas()) { const int i = wardenIndex(a.warden); if (!wardenKit(i) || find(i)) continue; const WardenSpot s = wardenSpot(g, i); if (!s.ok) continue; DynBox b; b.c = s.p + V3{0, 0, a.heap.z}; b.h = a.heap; b.q = qYaw(a.yaw); b.mat = uint8_t(Mat::Stone); out.push_back(b); } // der Schlafende
}
void Wardens::interacts(const Game& g, int pl, const ModAdd& add) const {
	const Player& P = g.players[size_t(pl)]; for (int i = 0; i < int(wardenDefs().size()); ++i) { const WKit* k = wardenKit(i); if (!k || find(i)) continue; const WardenSpot s = wardenSpot(g, i); if (!s.ok || distXY(P.m.p, s.p) > 12) continue; const std::string id = k->id; const char* why = wardenWhy(g.f, i); if (!why && !g.armed(pl)) why = "Ohne Waffe weckst du ihn besser nicht."; const int top = openRank(g.f, i); static const char* const roman[] = {"I", "II", "III", "IV", "V"};
		const ArenaDef* A = arenaOf(k->id); const float weit = std::max(3.6f, A ? std::hypot(A->heap.x, A->heap.y) + 1.6f : 0.f); /* von jeder Seite und Ecke des Schlafenden aus */
		add("hueter." + id, wardenBeaten(g.f, id) ? std::string("Erinnerung wecken: Rang ") + roman[top - 1] + ", Stufe " + std::to_string(wardenLevel(i, top)) : std::string(k->call ? k->call : wardenDefs()[size_t(i)].name) + " (Stufe " + std::to_string(wardenLevel(i, 1)) + ")", s.p + V3{0, 0, 1}, weit, true, 2.f, why); }
}
bool Wardens::use(Game& g, int pl, const std::string& id, int arg, V3, bool& ok) {
	if (id.rfind("hueter.", 0) != 0) return false; ok = false; const int i = wardenIndex(id.substr(7)); if (i < 0 || !wardenKit(i)) return true; const WardenSpot s = wardenSpot(g, i); if (!s.ok || wardenWhy(g.f, i) || !g.armed(pl)) return true; const int top = openRank(g.f, i); WardenFight* w = start(g, i, arg >= 1 && arg <= top ? arg : top, s.p, s.r); ok = w != nullptr; if (const ArenaDef* a = arenaOf(wardenDefs()[size_t(i)].id); w && a) w->yaw = w->nyaw = a->yaw; /* so lag er da */ return true;
}
void Wardens::take(Wardens& neu) { (void)neu; } // laufende Kaempfe kommen ueber die schnellen Meldungen

// ------------------------------------------------------------------ Lauf
void Wardens::tick(Game& g, float dt) {
	quiet += dt; for (WardenFight& w : fights) { const WKit& k = w.kit(); quiet = 0; const WMove* m = w.move(); const bool pause = w.hold > 0 && m && w.t >= m->windup * .8f && w.t < m->windup; if (pause) w.hold -= dt; else w.t += dt; w.flash += dt; w.told += dt; for (WAide& a : w.aides) { a.t += dt; a.flash += dt; } w.aides.erase(std::remove_if(w.aides.begin(), w.aides.end(), [liegt = w.art() == WSeal::Pair && w.guards() > 0](const WAide& a) { return a.st == WSt::Down && a.t > kAideDown && !liegt; }), w.aides.end());
		for (WardenZone& z : w.zones) if (!(pause && z.own && z.t < 0)) { z.t += dt; const WHit& h = hitOf(k, z); if (h.form == WArea::Shot && z.t > 0) z.p += z.v * dt; if ((h.flags & kWOnBody) && z.own) { z.yaw = wrapPi(w.yaw + h.turn + h.spread.x * float(z.k)); z.p = w.p + rot(qYaw(w.yaw), V3{h.off.x, h.off.y, 0}); } }
		for (Player& P : g.players) if (P.used && w.hittable() && w.air < 1.2f) { const V3 q = flat(P.m.p - w.p); const float l = len(q), r = k.r * .82f + .25f; if (l < r && l > .01f && P.m.p.z - w.p.z < k.h * .8f && P.m.p.z > w.p.z - 2) P.m.p += q * ((r - l) / l * std::min(1.f, 9 * dt)); } // man steht nicht in ihm
		for (const WardenZone& z : w.zones) if ((hitOf(k, z).flags & kWPull) && z.t > -.35f) for (Player& P : g.players) if (P.used && P.ready && P.m.dashT >= Mover::kDashSafe) { const V3 q = flat(z.p - P.m.p); const float l = len(q); if (l > 1.2f && l < hitOf(k, z).r1 * 1.9f) P.m.p += q * (hitOf(k, z).speed * .2f / l * dt); }
		if (!g.authority) { w.age += dt; w.p = damp(w.p, w.np + w.nv * std::min(w.age, .2f), 14, dt); w.yaw = wrapPi(w.yaw + wrapPi(w.nyaw - w.yaw) * (1 - std::exp(-12 * dt))); for (WAide& a : w.aides) { a.p = damp(a.p, a.np + a.nv * std::min(w.age, .2f), 14, dt); a.yaw = wrapPi(a.yaw + wrapPi(a.nyaw - a.yaw) * (1 - std::exp(-12 * dt))); } w.zones.erase(std::remove_if(w.zones.begin(), w.zones.end(), [&](const WardenZone& z) { return z.t > zoneDur(hitOf(k, z)) + .1f; }), w.zones.end()); } else host(g, w, dt); }
	if (g.authority && fights.empty()) { ruf += dt; if (ruf > 1) { ruf = 0; for (const ArenaDef& a : arenas()) { const int i = wardenIndex(a.warden); const std::string id = std::string("boss.") + a.warden + ".ruf"; if (!wardenKit(i) || g.f.has(id) || wardenWhy(g.f, i)) continue; const float n = warte[i] += 1; if (n > 40) { g.f.set(id, 1); g.emit(EvKind::Toast, -1, {a.p.x, a.p.y, a.z}, a.call); } } } } // sobald er offen ist, meldet er sich einmal
	if (g.authority) for (size_t i = 0; i < fights.size();) { WardenFight& w = fights[i]; if (w.st == WSt::Sleep || (w.st == WSt::Down && w.t > w.kit().down)) fights.erase(fights.begin() + ptrdiff_t(i)); else ++i; }
}
void Wardens::spawn(Game& g, WardenFight& w, const std::vector<int>& alive) { // Flaechen des laufenden Zugs, sobald ihr Zeichen faellig ist
	const WKit& k = w.kit(); const WMove& m = *w.move(); for (size_t i = 0; i < m.hits.size(); ++i) { const WHit& h = m.hits[i]; while (w.made[i] < h.n) {
			const float at = h.at + h.step * float(w.made[i]); if (w.t < at - h.warn) break; const int j = w.made[i]++; const int reps = (h.flags & kWEach) ? int(alive.size()) : 1;
			for (int e = 0; e < reps && w.zones.size() < 40; ++e) { WardenZone z; z.id = ++w.zid; z.mv = uint8_t(w.mv); z.hit = uint8_t(i); z.k = uint8_t(j); z.t = std::min(-.05f, w.t - at); const int who = (h.flags & kWEach) ? alive[size_t(e)] : w.target; const V3 tp = who >= 0 ? g.players[size_t(who)].m.p : w.aim; z.yaw = w.yaw + h.turn; V3 base = w.p; float by = w.yaw;
				if (h.flags & kWAim) { base = h.step > 0 || (h.flags & kWEach) ? tp : w.aim; if (h.step > 0 && who >= 0) base += clampLen(flat(g.players[size_t(who)].m.v) * std::min(h.warn, .8f) * .5f, 2.f); by = yawOf(flat(base - w.p)); } if (h.flags & kWLast) { for (const WardenZone& q : w.zones) if (q.mv == z.mv && q.hit + 1 == z.hit) { base = q.p; by = q.yaw; } }
				z.p = base + rot(qYaw(by), V3{h.off.x, h.off.y, 0}); if (h.spread.y > 0) { const float a = rng.f() * 2 * kPi, l = (h.form == WArea::Safe ? .65f + .35f * rng.f() /* nie schon da, wo er steht */ : std::sqrt(rng.f())) * h.spread.y * (j > 0 || h.n == 1 ? 1.f : 0.f); z.p += yawDir(a) * l; } if (h.form == WArea::Strip && !(h.flags & (kWOnBody | kWAim | kWLast))) by = yawOf(flat(w.aim - w.p)); /* dorthin dreht er sich noch */ z.yaw = wrapPi(by + h.turn + h.spread.x * (float(j) - ((h.flags & kWOnBody) ? 0.f : .5f * float(h.n - 1))));
				if (h.form != WArea::Shot) { if (const float gz = g.world.ground(z.p + V3{0, 0, 2.5f}); gz > w.home.z - 25) z.p.z = gz; } else { z.p = w.at({h.off.x, h.off.y, k.h * .62f}); const V3 to = tp + V3{0, 0, .95f} + flat(who >= 0 ? g.players[size_t(who)].m.v : V3{}) * (dist(tp, z.p) / h.speed * .45f) - z.p; const float a = h.spread.x * (float(j) - .5f * float(h.n - 1)); z.v = rot(qYaw(a), norm(to, yawDir(w.yaw))) * h.speed; z.yaw = yawOf(flat(z.v)); }
				w.zones.push_back(z); g.emit(EvKind::Effect, -1, z.p, "hueter.zeichen", std::string(k.id) + "." + m.key + "." + std::to_string(i), -z.t, yawDir(z.yaw)); } } }
}
void Wardens::zones(Game& g, WardenFight& w, float dt, const std::vector<int>& alive) {
	const WKit& k = w.kit(); const int L = w.level(); for (size_t i = 0; i < w.zones.size();) { WardenZone& z = w.zones[i]; const WMove& m = k.moves[z.mv]; const WHit& h = m.hits[z.hit]; const float dur = zoneDur(h); bool gone = z.t > dur;
		if (z.t >= 0 && !z.shown) { z.shown = true; g.emit(EvKind::Effect, -1, z.p, "hueter.trifft", std::string(k.id) + "." + m.key + "." + std::to_string(z.hit), float(z.k), h.form == WArea::Shot ? z.v : yawDir(z.yaw)); }
		if (z.t >= 0 && !gone) {
			if (h.flags & kWAgain) { z.again += dt; if (z.again > .9f) { z.again = 0; z.mask = 0; } }
			if (h.form == WArea::Shot) { if (z.back) { if (distXY(z.p, w.p) < k.r + .5f) { const V3 at = z.p, d = norm(z.v); w.zones.erase(w.zones.begin() + ptrdiff_t(i)); if (w.hittable()) { hurt(g, w, -1, g.land(-1, 3.f, L, at, d, false), k.poise * .25f, at, d); if (!w.hittable() || w.st == WSt::Reel) return; } continue; } }
				else if ((h.flags & kWChase) && z.t < 1.6f && !alive.empty()) { int best = alive[0]; for (int a : alive) if (dist(g.players[size_t(a)].m.p, z.p) < dist(g.players[size_t(best)].m.p, z.p)) best = a; const V3 want = norm(g.players[size_t(best)].m.p + V3{0, 0, 1} - z.p); z.v = norm(damp(norm(z.v), want, 1.7f, dt)) * h.speed; }
				if (z.p.z < g.world.ground(z.p + V3{0, 0, 1.5f}) + .05f || distXY(z.p, w.home) > w.R + 16) { gone = true; g.emit(EvKind::Effect, -1, z.p, "hueter.splittert", std::string(k.id) + "." + m.key + "." + std::to_string(z.hit), 1, norm(z.v)); } }
			if (!z.back && h.bite > 0) for (int a : alive) { if (gone || z.mask >> a & 1) continue; Player& P = g.players[size_t(a)]; V3 feet = P.m.p; if (h.form != WArea::Shot) if (const float gz = g.world.ground(P.m.p + V3{0, 0, .5f}); gz > w.home.z - 25) feet.z = z.p.z + (P.m.p.z - gz); /* am Hang zaehlt die Hoehe ueber dem Boden, nicht ueber dem Hueter */ if (!zoneHits(k, z, feet, h.form == WArea::Shot ? .35f : h.form == WArea::Safe ? 0.f : .15f)) continue;
				Bite b; b.n = h.bite; b.push = h.push; b.level = L; b.elem = h.elem; b.build = h.build; b.kind = FoeKind::Warden; b.from = uint16_t(w.who); b.dodge = !(h.flags & kWNoDodge); b.block = !(h.flags & kWNoBlock); b.parry = b.block && !(h.flags & kWNoParry); const bool body = !z.by && ((h.flags & kWOnBody) || h.form == WArea::Sector); b.at = h.form == WArea::Shot ? z.p - norm(z.v) * .5f : body ? w.p : z.p; const V3 away = h.form == WArea::Shot ? flat(z.v) : flat(P.m.p - (body ? w.p : z.p)); b.dir = norm(away, yawDir(w.yaw)); if (h.form == WArea::Safe) b.dir = b.dir * -1.f;
				const Took t = g.bite(a, b); if (t == Took::None) continue; z.mask |= 1u << a;
				if (t == Took::Parried && !z.by && w.need > 0 && w.art() == WSeal::Parry) { const V3 da = P.m.p + V3{0, 0, 1.2f}, hin = b.dir * -1.f; if (h.form == WArea::Shot) gone = true; if (w.ruhe > .3f) { const bool letzter = w.need == 1; crack(g, w, a, da, hin); if (letzter) return; } if (gone) break; continue; }
				if (t == Took::Parried && z.by) { const uint8_t by = z.by; for (WAide& d : w.aides) if (d.id == by) { hurtAide(g, w, d, a, .8f, 3, d.p + V3{0, 0, .8f}, b.dir * -1.f); break; } return; /* die Liste der Flaechen kann jetzt eine andere sein */ }
				if (t == Took::Parried) { if (h.form == WArea::Shot) { z.back = true; z.t = .01f; z.v = norm(w.p + V3{0, 0, k.h * .5f} - z.p) * h.speed * 1.5f; } else if (z.own && w.hittable()) { hurt(g, w, a, .4f, k.poise * .36f, P.m.p + V3{0, 0, 1.2f}, b.dir * -1.f); if (w.st != WSt::Act) return; } } else if (h.form == WArea::Shot && t != Took::Dodged) gone = true; } }
		if (gone) w.zones.erase(w.zones.begin() + ptrdiff_t(i)); else ++i; }
}
void Wardens::host(Game& g, WardenFight& w, float dt) {
	const WKit& k = w.kit(); std::vector<int> alive; for (size_t i = 0; i < g.players.size(); ++i) { const Player& P = g.players[i]; if (P.used && P.fight.down <= 0 && !P.fight.home && distXY(P.m.p, w.home) < w.R + 8 && std::fabs(P.m.p.z - w.home.z) < 30) alive.push_back(int(i)); }
	if (w.st == WSt::Down) return; w.empty = alive.empty() ? w.empty + dt : 0; if (w.empty > 3.2f) { w.st = WSt::Sleep; g.emit(EvKind::Effect, -1, w.p, "hueter.schlaeft", k.id); return; } if (alive.empty()) { w.zones.clear(); for (WAide& a : w.aides) if (a.st == WSt::Act) { a.st = WSt::Idle; a.t = 0; a.rest = 1.5f; } if (w.st == WSt::Act) idle(w, 1.5f); return; }
	if (std::find(alive.begin(), alive.end(), w.target) == alive.end()) w.target = alive[size_t(rng.next() >> 4) % alive.size()]; const Player& T = g.players[size_t(w.target)]; const V3 q = flat(T.m.p - w.p); const float l = len(q), pace = 1 - .13f * float(w.phase - 1) - .04f * float(w.rank - 1); w.press = std::max(0.f, w.press - dt * .8f); w.shy = l > k.stand + 7 ? w.shy + dt : std::max(0.f, w.shy - dt * 2);
	auto face = [&](V3 to, float rate) { const V3 d = flat(to - w.p); if (len(d) > .05f) w.yaw = wrapPi(w.yaw + clampf(wrapPi(yawOf(d) - w.yaw), -rate * dt, rate * dt)); }; auto stay = [&] { if (const V3 e = flat(w.p - w.home); len(e) > w.R - k.r) { const V3 n = w.home + e * ((w.R - k.r) / len(e)); w.p.x = n.x; w.p.y = n.y; return true; } return false; };
	const V3 before = w.p; zones(g, w, dt, alive); if (w.st == WSt::Down) return; if (!w.aides.empty()) aides(g, w, dt, alive); if (w.warded()) siegel(g, w, dt, alive); if (w.st == WSt::Idle && w.called < w.phase) { w.called = uint8_t(w.phase); for (const WGuard& u : k.guard) if (u.phase == w.phase) summon(g, w, u); }
	switch (w.st) {
	case WSt::Wake: { FilmRun& film = g.mod.film; const std::string szene = std::string("auftritt.") + k.id; if (film.will && !film.an && w.t < .3f && !wardenTurm(w.who) && !g.f.has("film." + szene) && !wardenBeaten(g.f, k.id)) film.start(g, szene, w.target); // das erste Mal: man schaut zu, wie er aufwacht
		const bool kino = film.an && film.def.id == szene; if (kino && !film.steht) w.t = std::min(w.t, .1f); if (w.t > 1) face(T.m.p, 1.4f); if (w.t > k.wake && !kino) { const std::string n = wardenDef(w.who).name; const size_t c = n.find(", "); std::string title = c == std::string::npos ? std::string("Stufe ") + std::to_string(w.level()) : n.substr(c + 2); g.emit(EvKind::Step, -1, w.p, n.substr(0, c), title); idle(w, .5f); } break; }
	case WSt::Idle: {
		face(T.m.p, k.turn * (w.art() == WSeal::Back ? .45f : 1.f)); const V3 side = V3{-q.y, q.x, 0} * (1 / std::max(l, .1f)) * ((w.seq & 2) ? 1.f : -1.f); const float gap = l - k.stand; w.v = damp(w.v, norm(q) * clampf(gap * .9f, -k.speed * .6f, k.speed) + side * (k.speed * .35f * sat(1 - std::fabs(gap) * .2f)), 3, dt); w.p += w.v * dt; stay(); if (w.t < w.rest * pace * (w.guards() > 0 && w.art() < WSeal::Lure ? 1.9f : 1.f)) break;
		std::vector<float> ws(k.moves.size(), 0.f); float sum = 0; for (size_t i = 0; i < k.moves.size(); ++i) { const WMove& m = k.moves[i]; if (m.from > w.phase || (m.tags & (kWChain | kWAide)) || w.wait[i] == 0) continue; float x = m.weight; if (l < m.near || l > m.far) x *= .06f; if (m.tags & kWNear) x *= w.press > 3 ? 4.f : .5f; if (m.tags & kWFar) x *= w.shy > 1.6f ? 5.f : 1.f; if ((m.tags & kWOpen) && w.wait[i] > 20) x *= 6; x *= 1 + .3f * float(std::min<int>(w.wait[i], 12)); if (k.pick && !k.pick(g, w, m, x)) continue; ws[i] = x; sum += x; }
		if (sum <= 0) { w.wait.fill(3); break; } float x = rng.f() * sum; int mv = 0; for (size_t i = 0; i < ws.size(); ++i) if (ws[i] > 0) { mv = int(i); x -= ws[i]; if (x <= 0) break; } if (alive.size() > 1 && rng.f() < .5f) w.target = alive[size_t(rng.next() >> 4) % alive.size()]; w.folge = 0; act(g, w, mv); break; }
	case WSt::Act: {
		const WMove& m = *w.move(); const float t0 = w.t - dt, first = m.hits.empty() ? m.windup : m.hits[0].at; const float lock = m.hits.empty() ? m.windup * .8f : std::max(.05f, first - m.hits[0].warn); if (w.t < (m.rush > 0 ? m.windup : std::max(lock, m.windup * .45f))) { if (w.t < lock) w.aim = T.m.p; face(w.aim, m.turn); if (m.run > 0 && w.t < m.windup) w.p += norm(q) * clampf((l - m.stop) * 3, 0, m.run) * dt; }
		if (m.leap > 0) { const float a = first * .42f; if (w.t > a && w.t <= first + dt) { const float s = sat((w.t - a) / std::max(.05f, first - a)); w.air = m.leap * 4 * s * (1 - s); const V3 d = flat(w.aim - w.p); const float left = std::max(dt, first - w.t); w.p += d * std::min(1.f, dt / left); } else w.air = 0; }
		if (m.rush > 0 && w.t >= m.windup && t0 < m.windup) for (const WardenZone& z : w.zones) if (z.own && m.hits[z.hit].form == WArea::Strip) w.yaw = z.yaw; // rollt genau dort, wo es stand
		if (m.rush > 0 && w.t >= m.windup && t0 < m.windup + m.active) { w.p += yawDir(w.yaw) * (m.rush * std::min(1.f, (w.t - m.windup) * 5 + .2f) * dt); if (stay()) { g.emit(EvKind::Effect, -1, w.p + yawDir(w.yaw) * k.r, "hueter.prallt", std::string(k.id) + "." + m.key, 1, yawDir(w.yaw)); w.t = m.windup + m.active + .001f; } }
		stay(); spawn(g, w, alive); if (w.t < m.len()) { if (m.next && w.folge < 1 + w.phase && w.t > m.windup + m.active + m.recover * .35f && !w.done) { w.done = 1; if (rng.f() < m.chain * (.6f + .25f * float(w.phase))) { const int n = k.move(m.next); if (n >= 0 && k.moves[size_t(n)].from <= w.phase) { ++w.folge; act(g, w, n); } } } break; }
		idle(w, k.rest * rng.range(.75f, 1.25f)); break; }
	case WSt::Reel: if (w.t > k.reel) idle(w, .3f); break;
	case WSt::Shift: face(T.m.p, 1.2f); w.p += flat(w.home - w.p) * std::min(1.f, .7f * dt); if (w.t > k.shift) idle(w, .2f); break;
	default: break; }
	if (k.tick) k.tick(g, w, k, dt); if (const float gz = g.world.ground(w.p + V3{0, 0, 3}); gz > w.home.z - 25) w.p.z = damp(w.p.z, gz + k.hover, 12, dt); w.nv = (w.p - before) * (1 / std::max(dt, 1e-4f));
}

// ------------------------------------------------------------------ Netz: je Kampf eine Meldung. Groessen stehen in den Daten, hier gehen nur Orte und Zeiten
bool Wardens::put(const Game& g, int pl, int part, std::string& out) const {
	const V3 at = g.players[size_t(pl)].m.p; std::vector<const WardenFight*> n; for (const WardenFight& w : fights) if (dist(w.home, at) < 260) n.push_back(&w); if (part >= std::max<int>(1, int(n.size())) || (n.empty() && quiet > 2)) return false; wire::Out o; o.u8(int(n.size())); if (n.empty()) { out = std::move(o.b); return true; } const WardenFight& w = *n[size_t(part)];
	o.u8(w.who).u8(int(w.st)).u8(w.mv + 1).u8(w.phase | w.rank << 4).u8(w.seq).u8(w.target + 1).f(w.t).f(w.hp).f(w.full).q(w.poise, 400).q(std::min(w.flash, 9.f), 10).v(w.home).f(w.R).qv(w.p - w.home, 90).qv(w.nv, 60).q(w.yaw, kPi).q(w.air, 60); for (float x : w.x) o.f(x); o.u8(w.seal).u8(w.need).u8(w.echt); o.u8(int(w.aides.size())); for (const WAide& a : w.aides) o.u8(a.id).u8(a.kind | int(a.st) << 4).q(std::max(-2.f, a.t), 32).q(a.hp, 200).q(a.steh, 2).q(std::min(a.flash, 9.f), 10).qv(a.p - w.home, 120).qv(a.nv, 60).q(a.yaw, kPi); const size_t nz = std::min<size_t>(w.zones.size(), 32); o.u8(int(nz));
	for (size_t i = 0; i < nz; ++i) { const WardenZone& z = w.zones[i]; o.u8(z.id).u8(z.mv).u8(z.hit).u8(z.k | (z.own ? 64 : 0) | (z.back ? 128 : 0)).qv(z.p - w.home, 120).q(z.yaw, kPi).q(z.t, 32); if (hitOf(w.kit(), z).form == WArea::Shot) o.qv(z.v, 80); } out = std::move(o.b); return true;
}
bool Wardens::get(Game& g, int part, const std::string& b) {
	wire::In r{b}; const int n = r.u8(); if (!r.ok || n > 3 || part >= std::max(1, n)) return false; if (n == 0) { if (!r.end()) return false; fights.clear(); return true; } WardenFight w; w.who = r.u8(); const int st = r.u8(); w.mv = r.u8() - 1; const int pr = r.u8(); w.phase = pr & 15; w.rank = pr >> 4; w.seq = uint8_t(r.u8()); w.target = r.u8() - 1; w.t = r.f(); w.hp = r.f(); w.full = r.f(); w.poise = r.q(400); w.flash = r.q(10); w.home = r.v(); w.R = r.f(); w.np = w.home + r.qv(90); w.nv = r.qv(60); w.nyaw = r.q(kPi); w.air = r.q(60); for (float& x : w.x) x = r.f(); w.seal = uint8_t(r.u8()); w.need = uint8_t(r.u8()); w.echt = uint8_t(r.u8()); const WKit* k = wardenKit(w.who); if (k && w.seal > k->guard.size()) return false; const int na = r.u8(); if (!r.ok || !k || na > kMaxAides * 2) return false; for (int i = 0; i < na; ++i) { WAide a; a.id = uint8_t(r.u8()); const int f = r.u8(); a.kind = uint8_t(f & 15); const int s = f >> 4; if (!a.id || a.kind >= k->aides.size() || s < int(WSt::Wake) || s >= int(WSt::Count) || s == int(WSt::Shift)) return false; a.st = WSt(s); a.t = r.q(32); a.hp = r.q(200); a.steh = r.q(2); a.flash = r.q(10); a.np = a.p = w.home + r.qv(120); a.nv = r.qv(60); a.nyaw = a.yaw = r.q(kPi); w.aides.push_back(a); } const int nz = r.u8();
	if (!r.ok || !k || st < 1 || st >= int(WSt::Count) || w.mv >= int(k->moves.size()) || w.phase < 1 || w.phase > k->phases || w.rank < 1 || w.rank > kWardenRanks || !wire::inWorld(w.home) || w.R < 5 || w.R > 80 || w.full <= 0 || nz > 32 || w.t < 0) return false; w.st = WSt(st); if (w.target >= int(g.players.size())) w.target = -1;
	for (int i = 0; i < nz; ++i) { WardenZone z; z.id = uint8_t(r.u8()); z.mv = uint8_t(r.u8()); z.hit = uint8_t(r.u8()); const int f = r.u8(); z.k = uint8_t(f & 63); z.own = f & 64; z.back = f & 128; z.p = w.home + r.qv(120); z.yaw = r.q(kPi); z.t = r.q(32); if (!r.ok || z.mv >= k->moves.size() || z.hit >= k->moves[z.mv].hits.size()) return false; if (hitOf(*k, z).form == WArea::Shot) z.v = r.qv(80); w.zones.push_back(z); } if (!r.end()) return false;
	w.p = w.np; w.yaw = w.nyaw; if (WardenFight* old = find(w.who)) { for (WAide& a : w.aides) for (const WAide& b2 : old->aides) if (a.id == b2.id && dist(a.np, b2.p) < 6) { a.p = b2.p; a.yaw = b2.yaw; } if (dist(old->p, w.np) < 8) { w.p = old->p; w.yaw = old->yaw; } *old = std::move(w); } else { if (fights.size() >= 3) fights.clear(); fights.push_back(std::move(w)); } if (int(fights.size()) > n) fights.erase(fights.begin()); return true;
}
void Wardens::silent(Game&) { fights.clear(); }
} // namespace aether
