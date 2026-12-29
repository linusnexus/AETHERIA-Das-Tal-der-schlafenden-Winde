// Sternsamen: aufheben, Tafeln lesen, pflanzen, drei Naechte vorsingen. Nichts davon laesst sich verderben oder verlieren.
// Fakten: samen.<i> (aufgehoben), samen.tafel.<i> (gelesen), samen.fund.<b> (Beet gefunden), samen.beet.<b> (Samen + 1),
// samen.soll.<b> (gesungene Naechte), samen.wuchs.<b> (0..3, waechst ueber die Spielzeit nach), samen.nacht.<b> (letzte gesungene Nacht + 2), samen.alle.
#include "Aether/Samen.h"
#include "Aether/Game.h"
#include "Aether/Isles.h"
#include "Wire.h"

namespace aether {
const SternDef& sternDef(int i) {
	static const SternDef d[kSterne] = {
		{"Morgenstern", {373.5f, 74.f}, 1, 2.2f, {79.6f, 13.8f}, "am Tosbecken", "Wo der Fluss vom Himmel fällt und sich unten noch einmal sammelt, liegt das erste Beet. Der Same mag den Lärm. Er hält ihn für ein Wiegenlied.", "Fünf breite Blätter, weiss wie Milch, mit einem Rand aus Morgen. Er öffnet sich als Erster und schaut allen beim Aufwachen zu.", 0xfff6e2, 0xffcf7a, 0xffe7a0},
		{"Seeauge", {349.7f, 120.9f}, 1, -.6f, {152.6f, 32.6f}, "am stillen See über dem Fall", "Über dem Fall schläft ein See und träumt vom Himmel. Dort, wo er aufwacht und sich auf den Weg macht, ist die Erde weich von Sternen.", "Viele schmale Blätter um ein helles Auge. In windstillen Nächten schaut es zurück.", 0x7fe6e0, 0xd9fff6, 0xfff3c0},
		{"Abendläuten", {331.4f, 6.5f}, 19, 1.1f, {156.5f, -129.f}, "am Fuss des Glockenturms", "Eine Glocke ruft, und das ganze Tal hebt den Kopf. Zu ihren Füssen liegt ein Ring aus Steinen. Dort wächst, wer gern geweckt wird.", "Kelche in der Farbe der Dämmerung. Wer genau hinhört, hört sie läuten, kurz bevor es dunkel wird.", 0xa98bf0, 0xe3d2ff, 0xffe2b0},
		{"Goldwelle", {447.5f, 196.f}, 20, .4f, {46.f, 12.f}, "am Bach zwischen Mühle und Fall", "Folge dem Bach vom Rad hinauf zum Rauschen. Auf halbem Weg wird er leise. Genau dort haben wir gegraben.", "Gewellte Blätter, dicht wie ein Sommerfeld. Nachts leuchtet sie so gelb, dass die Fische zu ihr heraufkommen.", 0xffd34f, 0xfff0a8, 0xffa94a},
		{"Nordkrone", {297.5f, 164.f}, 21, 2.9f, {-77.4f, 202.4f}, "auf der Nordkanzel", "Im Norden trägt ein Turm einen goldenen Baum als Hut. Vor seiner Tür beginnt der Wind. Wer dort wurzelt, fürchtet sich vor nichts mehr.", "Ein Kranz aus Strahlen, grün wie das Licht über dem Eis. Je kälter die Nacht, desto höher trägt sie ihn.", 0x9df5bf, 0xe9ffe4, 0xd8fff4},
		{"Rosenwind", {299.1f, 230.8f}, 10, 1.6f, {-77.6f, -182.6f}, "auf der Südkanzel", "Im Süden singt ein Turm, wenn niemand hinsieht. Leg den Samen dorthin, wo du ihn hören kannst.", "Fünf Blätter und fünf lange Sporne, in denen der Wind Musik macht. Die Falter kommen von weit her.", 0xf58fb6, 0xffe0ea, 0xfff0b8},
		{"Tiefblau", {261.1f, -56.8f}, 6, -1.8f, {-10.5f, 44.f}, "mitten im Dorf", "Das letzte Beet liegt bei den Menschen, zwischen einem Haus und dem, was sie für den Winter aufheben. Sie gehen jeden Tag daran vorbei.", "Ein Strahlenkranz über tiefem Blau. In ihm sieht man, wie der Himmel aussah, als es noch keine Namen für die Sterne gab.", 0x4f78f2, 0xb9d2ff, 0xf6fbff}};
	return d[size_t(std::clamp(i, 0, kSterne - 1))];
}
static std::string an(const char* k, int i) { return std::string("samen.") + k + std::to_string(i); }
V3 samenP(int i) { const SternDef& d = sternDef(i); return {d.insel.x, d.insel.y, isleTop(size_t(d.isle), d.insel.x, d.insel.y)}; }
V3 tafelP(int i) { const SternDef& d = sternDef(i); const V3 v = yawDir(d.tafelW) * 2.3f; const float x = d.insel.x + v.x, y = d.insel.y + v.y; return {x, y, isleTop(size_t(d.isle), x, y)}; }
V3 beetP(const World& w, int b) { const V2 q = sternDef(b).beet; return {q.x, q.y, w.terrain.height(q.x, q.y)}; }
bool beetSite(float x, float y, float m) { for (int b = 0; b < kSterne; ++b) if (len(V2{x, y} - sternDef(b).beet) < kBeetFrei + m) return true; return false; }
bool samenSite(float x, float y, float m) { for (int i = 0; i < kSterne; ++i) if (const V3 t = tafelP(i); len(V2{x, y} - sternDef(i).insel) < .9f + m || len(V2{x - t.x, y - t.y}) < 1.1f + m) return true; return false; }
int beetSamen(const Facts& f, int b) { const int s = int(f.get(an("beet.", b))) - 1; return s >= 0 && s < kSterne ? s : -1; }
float beetWuchs(const Facts& f, int b) { return beetSamen(f, b) < 0 ? 0 : clampf(f.get(an("wuchs.", b)), 0, 3); }
int samenBeet(const Facts& f, int i) { for (int b = 0; b < kSterne; ++b) if (beetSamen(f, b) == i) return b; return -1; }
bool samenDabei(const Facts& f, int i) { return f.has(an("", i)) && samenBeet(f, i) < 0; }
int sternBlumen(const Facts& f) { int n = 0; for (int b = 0; b < kSterne; ++b) n += beetWuchs(f, b) >= 3; return n; }
static int naechster(const Facts& f, int b) { if (samenDabei(f, b)) return b; for (int i = 0; i < kSterne; ++i) if (samenDabei(f, i)) return i; return -1; } // der, dessen Tafel dieses Beet nennt, sonst irgendeiner
static bool bluht(const Facts& f) { return f.has("garten.blueht"); }
void samenDrafts(const Facts& f, const World& w, std::vector<Updraft>& out) {
	for (int b = 0; b < kSterne; ++b) if (beetWuchs(f, b) >= 3) { const V3 p = beetP(w, b); Updraft u{"sternblume." + std::to_string(b), p, p + V3{0, 0, kSternWind}, 5.f, 6.f, true, 2.4f}; u.who = 1; out.push_back(u); }
}

// ------------------------------------------------------------------ Naechte und Wachsen
void Samen::init(Game&) { *this = Samen{}; }
int Samen::nacht(const Game& g) { return int(g.day) - (g.hour < 12 ? 1 : 0); }
const char* Samen::stumm(const Game& g, int b) const {
	const Facts& f = g.f; if (beetSamen(f, b) < 0 || f.get(an("soll.", b)) >= 3) return ""; if (f.get(an("nacht.", b)) >= float(nacht(g) + 2)) return "Für heute hat er genug gehört. Sing ihm morgen Nacht weiter.";
	return g.night() ? nullptr : "Er schläft. Sing ihm vor, wenn die Sterne stehen.";
}
void Samen::hours(Game& g, float dh, bool) { for (int b = 0; b < kSterne; ++b) if (beetSamen(g.f, b) >= 0) { const float s = g.f.get(an("soll.", b)), w = g.f.get(an("wuchs.", b)); if (w < s && s < 3) g.f.set(an("wuchs.", b), std::min(s, w + dh / 5.f)); } } // eine Nacht reicht immer
uint64_t Samen::built(const Facts& f) const { uint64_t h = 0; for (int b = 0; b < kSterne; ++b) h = h * 41 + (beetSamen(f, b) < 0 ? 0 : uint64_t(1 + beetSamen(f, b) * 4 + int(beetWuchs(f, b)))); return h; }

void Samen::satt(Game& g, int b) { // das Lied dieser Nacht ist zu Ende
	const int s = beetSamen(g.f, b), n = int(g.f.get(an("soll.", b))) + 1; const V3 p = beetP(g.world, b); g.f.set(an("wuchs.", b), std::max(g.f.get(an("wuchs.", b)), float(n - 1))); g.f.set(an("soll.", b), float(n)); g.f.set(an("nacht.", b), float(nacht(g) + 2)); lied[b] = Samenlied{};
	g.emit(EvKind::Effect, -1, p, "samen.lied", std::to_string(b), float(s));
	if (n == 1) g.emit(EvKind::Step, -1, p, "Er hat zugehört", "Die Erde hebt sich ein wenig. Bis zum Morgen steht dort ein Keim, und morgen Nacht will er das Lied noch einmal.");
	else if (n == 2) g.emit(EvKind::Step, -1, p, "Er wächst dir entgegen", "Der Keim streckt sich nach deiner Stimme. Bis zum Morgen trägt er eine Knospe. Eine Nacht noch.");
}
void Samen::auf(Game& g, int b) {
	const int s = beetSamen(g.f, b), n = sternBlumen(g.f); const V3 p = beetP(g.world, b); const SternDef& d = sternDef(s); static const char* zahl[] = {"", "", "Zwei", "Drei", "Vier", "Fünf", "Sechs"};
	g.emit(EvKind::Effect, -1, p, "samen.auf", std::to_string(b), float(s)); g.emit(EvKind::Step, -1, p, d.name, n == 1 ? "Auf einem Beet der Gärtner blüht es wieder. In ihrem Licht wagt sich nachts nichts Dunkles heran, und über ihr steigt die Luft." : n < kSterne ? std::string(zahl[std::clamp(n, 0, 6)]) + " Beete blühen. Das Lied hat eine Stimme mehr." : "Auf allen sieben Beeten blüht es. Hör zu.");
	if (n == kSterne && !g.f.has("samen.alle")) { g.f.set("samen.alle", 1); g.emit(EvKind::Effect, -1, p, "samen.alle"); g.emit(EvKind::Step, -1, p, "Sieben Sterne im Tal", "Nachts gehen jetzt überall auf den Wiesen Lichter auf. Und in deinem Segel hängt Sternenstaub: Es sinkt langsamer und zieht eine helle Spur."); }
	g.syncUpdrafts();
}

// ------------------------------------------------------------------ Handgriffe
void Samen::interacts(const Game& g, int pl, const ModAdd& add) const {
	const Facts& f = g.f; const V3 at = g.players[size_t(pl)].m.p; const Realm r = realmAt(at);
	if (r == Realm::Sky) for (int i = 0; i < kSterne; ++i) { const V3 p = samenP(i); if (dist(at, p) > 9) continue; if (bluht(f) && !f.has(an("", i))) add(an("nimm.", i), "Den summenden Samen aufheben", p + V3{0, 0, .75f}, 1.9f, false, .9f, nullptr); add(an("tafel.", i), "Tafel der Gärtner lesen", tafelP(i) + V3{0, 0, 1.15f}, 1.9f, false, .2f, nullptr); }
	if (r != Realm::Valley) return;
	for (int b = 0; b < kSterne; ++b) { const V2 q = sternDef(b).beet; if (len(at.xy() - q) > 7) continue; const V3 p = beetP(g.world, b) + V3{0, 0, .7f}; if (std::fabs(at.z - p.z) > 5) continue; const int s = beetSamen(f, b); const float w = beetWuchs(f, b);
		if (beetVerbaut(g.annexes, b, g.world)) { if (naechster(f, b) >= 0) add(an("pflanz.", b), "Einen Sternsamen pflanzen", p, 3.4f, false, .3f, "Auf dem alten Beet steht ein Anbau. Räume ihn zuerst ab."); continue; }
		if (s < 0) { if (naechster(f, b) >= 0) add(an("pflanz.", b), "Einen Sternsamen pflanzen", p, 2.9f, false, .6f, nullptr); else add(an("leer.", b), "Das leere Beet ansehen", p, 2.6f, false, -.3f, nullptr); continue; }
		if (w >= 3) { add(an("lausch.", b), std::string("Der Blume «") + sternDef(s).name + "» lauschen", p + V3{0, 0, .4f}, 2.9f, false, 0, nullptr); continue; }
		if (const char* why = stumm(g, b); !why || *why) add(an("sing.", b), w < 1 ? "Dem Samen vorsingen" : w < 2 ? "Dem Keim vorsingen" : "Der Knospe vorsingen", p, 3.2f, true, .6f, why); }
}
bool Samen::use(Game& g, int pl, const std::string& id, int, V3 at, bool& ok) {
	if (id.rfind("samen.", 0) != 0) return false; ok = false; const size_t e = id.rfind('.'); if (e < 6 || e + 2 != id.size()) return true; const std::string w = id.substr(6, e - 6); const int k = id.back() - '0'; if (k < 0 || k >= kSterne) return true; Facts& f = g.f; ok = true; auto sag = [&](const std::string& t) { g.emit(EvKind::Dialog, pl, at, "", t); };
	if (w == "nimm") { if (f.has(an("", k)) || !bluht(f)) return ok = false, true; f.set(an("", k), 1); int n = 0; for (int i = 0; i < kSterne; ++i) n += f.has(an("", i)); g.emit(EvKind::Effect, -1, samenP(k) + V3{0, 0, .7f}, "samen.nimm", std::to_string(k)); g.emit(EvKind::Step, -1, at, n == 1 ? "Ein Same, der summt" : n < kSterne ? "Noch ein Same" : "Der siebte Same", n == 1 ? "Er liegt warm in deiner Hand und klingt, als suche er etwas. Unten im Tal haben die Gärtner sieben Beete gelegt." : n < kSterne ? "Er summt denselben Ton, nur etwas höher. Die Tafel daneben weiss, wo er hingehört." : "Kein Summen mehr auf den Inseln. Alle sieben sind bei dir oder in der Erde."); }
	else if (w == "tafel") { if (!bluht(f)) sag("Die Linien im Stein sind stumpf und dunkel. Eine Sternkarte vielleicht. Sie wartet auf Licht."); else { sag(sternDef(k).tafel); if (!f.has(an("tafel.", k))) { bool neu = true; for (int i = 0; i < kSterne; ++i) neu = neu && !f.has(an("tafel.", i)); if (neu) sag("Darunter steht, kleiner: «Leg ihn in die Erde. Sing ihm drei Nächte vor. Mehr braucht es nicht.»"); f.set(an("tafel.", k), 1); g.emit(EvKind::Effect, -1, tafelP(k), "samen.tafel", std::to_string(k)); } } }
	else if (w == "leer") { f.set(an("fund.", k), 1); sag(bluht(f) ? "Ein Ring aus alten Steinen, darin weiche, dunkle Erde. Hier fehlt etwas, das leuchtet." : "Ein Ring aus alten Steinen, darin nackte Erde. Kein Halm wagt sich hinein, als hielte ihn jemand frei."); }
	else if (w == "pflanz") { const int s = naechster(f, k); if (s < 0 || beetSamen(f, k) >= 0 || beetVerbaut(g.annexes, k, g.world)) return ok = false, true; f.set(an("fund.", k), 1); f.set(an("beet.", k), float(s + 1)); f.set(an("wuchs.", k), 0); f.set(an("soll.", k), 0); f.set(an("nacht.", k), 0); g.emit(EvKind::Effect, -1, beetP(g.world, k), "samen.pflanz", std::to_string(k), float(s)); g.emit(EvKind::Step, -1, at, "In guter Erde", g.night() ? "Sein Licht schimmert durch die Krume. Die Sterne stehen schon. Sing ihm vor." : "Sein Licht schimmert durch die Krume. Komm wieder, wenn die Sterne stehen, und sing ihm vor."); }
	else if (w == "sing") { if (stumm(g, k)) return ok = false, true; if (!f.has("samen.takt")) { f.set("samen.takt", 1); g.emit(EvKind::Toast, pl, at, "Halte den Ton, solange das Licht anschwillt. Wenn es verebbt, hol Luft."); } }
	else if (w == "lausch") { const int s = beetSamen(f, k); if (s < 0) return ok = false, true; sag(sternDef(s).text); g.emit(EvKind::Effect, -1, beetP(g.world, k), "samen.lausch", std::to_string(k), float(s)); }
	else ok = false; return true;
}
bool Samen::hold(Game& g, int pl, const std::string& id, float) {
	if (id.rfind("samen.sing.", 0) != 0) return false; const int b = id.back() - '0'; if (b < 0 || b >= kSterne || stumm(g, b) || g.players[size_t(pl)].fight.down > 0 || dist(g.players[size_t(pl)].m.p, beetP(g.world, b)) > 4.4f) return false; lied[b].da = 0; return true;
}
float Samen::heldShare(const Game&, const std::string& id) const { if (id.rfind("samen.sing.", 0) != 0) return -1; const int b = id.back() - '0'; return b >= 0 && b < kSterne ? lied[b].t : -1; }

void Samen::tick(Game& g, float dt) {
	uhr += dt; const bool rum = uhr >= kWelle; if (rum) uhr = std::fmod(uhr, kWelle); const bool steigt = uhr < kWelleAuf;
	for (int b = 0; b < kSterne; ++b) { Samenlied& l = lied[b]; if (l.da > 8.9f && l.t <= 0) continue; const bool singt = l.da < .12f; l.da = std::min(9.f, l.da + dt); l.zeig = damp(l.zeig, singt ? 1.f : 0.f, 6, dt); if (!g.authority) continue; if (stumm(g, b)) { l = Samenlied{}; continue; }
		// Jede Welle zaehlt, die man mitsingt. Wer mit ihr atmet, braucht nur halb so viele; daneben singen kostet nichts
		if (singt) { if (steigt) { l.auf += dt; l.t += dt / kWelleAuf / (2.f * kVerse); } else l.t += dt * .01f; } else if (!steigt) l.ab += dt;
		if (steigt && uhr + dt >= kWelleAuf) { const bool voll = l.auf > kWelleAuf * .62f; if (voll) { const bool atem = l.verse == 0 || l.ab > (kWelle - kWelleAuf) * .4f; ++l.verse; if (atem) l.t += 1.f / (2.f * kVerse); g.emit(EvKind::Effect, -1, beetP(g.world, b), "samen.vers", std::to_string(b), atem ? 1.f : .4f); } l.auf = l.ab = 0; }
		if (l.t >= .999f) satt(g, b); }
	if (!g.authority) return; Facts& f = g.f;
	for (int b = 0; b < kSterne; ++b) if (const float s = f.get(an("soll.", b)); s > 0 && beetSamen(f, b) >= 0) { const float w = f.get(an("wuchs.", b)), ziel = s >= 3 ? 3.f : s - 1 + .4f; if (w < ziel) { f.set(an("wuchs.", b), std::min(ziel, w + dt * (s >= 3 ? .19f : .1f))); if (s >= 3 && w < 3 && beetWuchs(f, b) >= 3) auf(g, b); } } // das erste Stueck waechst vor den Augen, in der dritten Nacht geht sie ganz auf
	if ((sucht -= dt) <= 0) { sucht = .7f; if (bluht(f)) for (int b = 0; b < kSterne; ++b) if (!f.has(an("fund.", b))) { const V3 p = beetP(g.world, b); for (const Player& P : g.players) if (P.used && dist(P.m.p, p) < 6.5f) { f.set(an("fund.", b), 1); g.emit(EvKind::Step, -1, p, "Ein Beet der Gärtner", std::string("Ein Ring aus alten Steinen ") + sternDef(b).ort + ". Es steht jetzt auf deiner Karte."); break; } } }
}

// ------------------------------------------------------------------ Netz: der Takt und wie weit das Lied ist. Alles Bleibende reist als Fakt
bool Samen::put(const Game&, int, int part, std::string& out) const {
	if (part > 0) return false; int m = 0; for (int b = 0; b < kSterne; ++b) if (lied[b].da < 2.f || lied[b].t > 0) m |= 1 << b; if (!m) return false; wire::Out o; o.u8(m).u16(int(uhr * 1000)); for (int b = 0; b < kSterne; ++b) if (m >> b & 1) o.u8(int(sat(lied[b].t) * 255)).u8(lied[b].da < .2f ? 1 : 0); out = std::move(o.b); return true;
}
bool Samen::get(Game&, int part, const std::string& s) {
	if (part != 0) return false; wire::In r{s}; const int m = r.u8(); const float u = float(r.u16()) / 1000; int t[kSterne] = {}, d[kSterne] = {}; for (int b = 0; b < kSterne; ++b) if (m >> b & 1) { t[b] = r.u8(); d[b] = r.u8(); } if (!r.end() || m >> kSterne || u > kWelle + .01f) return false;
	uhr = u; for (int b = 0; b < kSterne; ++b) { lied[b].t = float(t[b]) / 255; if (d[b]) lied[b].da = 0; } return true;
}
} // namespace aether
