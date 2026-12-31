// Der Mondgarten: was dort lebt und geschieht. Die Regel ist die geringe Schwere (fernSchwere); wo sie dem Spieler dient, steht hier: im Lichtkrater hebt das Licht jeden, der hineintritt, und am Rand des grossen Kraters zieht der Hungermond.
// Dazu Mena, die letzte Gaertnerin, die drei Tropfen, die dem Brunnen fehlen, die Schaetze, die Reviere und der Klang. Alles rechnet nur aus g.time. Rahmen: Aether/Fernland.h, Welt: Mond.cpp
#include "Aether/Combat.h"
#include "Aether/Fernland.h"
#include "Aether/Figure.h"
#include "Aether/Folk.h"
#include "Aether/FxKit.h"
#include "Aether/Game.h"
#include "Aether/Hero.h"
#include "Aether/Items.h"
#include "Aether/Mond.h"
#include "Aether/Stage.h"
#include "Aether/Warden.h"

namespace aether {
namespace {
constexpr V3 kUp{0, 0, 1}; constexpr V3 p_(float x, float y, float z = 0) { return kMondMitte + V3{x, y, z}; }
const V3 kHaus = p_(-58, 62, 2), kGarten = p_(12, 100, 1), kLicht = p_(-62, -106, -13), kSichel = p_(78, -116, 1), kHang = p_(72, 92, 27); // wie in Mond.cpp
struct Tropfen { const char *id, *text; V3 p; }; // drei Tropfen, die beim Biss davongeflogen sind
const Tropfen kTropfen[3] = {{"mond.tropfen1", "Er war dreissig Schritt weit oben im Licht und kein bisschen nass. Man muss ihn mit zwei Händen halten, er will weiter.", kLicht + V3{0, 0, 30}}, {"mond.tropfen2", "Im hängenden Garten haben alle Blumen die Köpfe nach ihm gedreht.", kHang + V3{-3.8f, 3.6f, 1.5f}}, {"mond.tropfen3", "Er lag zwischen zwei Zähnen des Kraters. Der eine Zahn ist beschlagen.", p_(124 + 17.3f, -54.4f, 2)}};
V3 tropfen(int i) { V3 p = kTropfen[i].p; if (i == 2) { fernwelt(Fern::Mond)->grund(p.x, p.y, p.z); p.z += 1.2f; } return p; }

void drafts(const Game&, std::vector<Updraft>& o) { o.push_back({"mond.licht", kLicht - kUp * .5f, kLicht + kUp * 46.f, 4.4f, 9.5f, true, 0, 0}); } // das Licht traegt, auch ohne Segel
void druck(Game& g, int pl, float dt) { // am grossen Krater zieht es zur Mitte, solange dort noch einer Hunger hat: im Sprung deutlich, am Boden kaum
	if (wardenBeaten(g.f, "hungermond")) return; Player& P = g.players[size_t(pl)]; Mover& m = P.m; if (P.fight.down > 0 || m.grounded() || m.mode == Move::Climb || m.mode == Move::Mantle || m.mode == Move::Sit || m.mode == Move::Ride || m.mode == Move::Swim) return; const V3 q = flat(kMondHunger - m.p); const float l = len(q); if (l < kMondHungerR + 1.f || l > kMondHungerR + 24) return;
	const V3 d = q * (1 / l); const float s = 1.9f * smooth(kMondHungerR + 24, kMondHungerR + 10, l) * dt; if (!g.world.col.ray(m.p + kUp * .7f, d, s + Mover::R + .05f).hit) m.p += d * s;
}

// ------------------------------------------------------------------ Mena: sie giesst seit hundert Jahren, und es eilt nicht
std::vector<Spot> tag() { return {{5, "mond.haustuer", Act::Look, {0, .4f, 0}, -kPi * .5f, true}, {7.5f, "mond.haus", Act::Read, {0, 0, 0}, -.6f, true}, {10, "mond.haustuer", Act::Dig, {2.2f, -.6f, 0}, -kPi * .25f, true}, {12.5f, "mond.haus", Act::Dine, {0, 0, 0}, -.6f, true}, {14, "mond.haustuer", Act::Dig, {-2.2f, -1.4f, 0}, -kPi * .75f, true}, {18, "mond.haustuer", Act::Look, {.8f, -.4f, 0}, -kPi * .4f, true}, {21.5f, "mond.haus", Act::Work, {0, 0, 0}, -.6f, true}}; }
void aussehen(Look& l) { l.style = HairStyle::Bun; l.hair = hex(0xd8dce4); l.skin = hex(0xd8b49a); l.coat = hex(0x4a5a7c); l.lining = hex(0xd2c08a); l.shirt = hex(0xe8e6dc); l.pants = hex(0x5c5a66); l.boots = hex(0x6a5644); l.trim = hex(0xd2c08a); l.cape = false; l.bag = true; l.scarfOn = true; l.scarf = hex(0x8fb0d0); l.iris = 1; l.brow = 1; }
void held(HeroLook& l) { using S = Shape8; for (const auto& q : {std::pair{S::Alter, .85f}, {S::Muskeln, -.10f}, {S::Gewicht, -.15f}, {S::Groesse, -.25f}, {S::Schultern, -.10f}, {S::Wangen, .15f}, {S::NaseLaenge, .25f}, {S::MundBreite, .10f}, {S::Mundwinkel, .25f}}) l.body[q.first] = q.second; l.body.skin = hex(0xd8b49a); l.body.lip = hex(0xa87068); l.hairC.root = hex(0xb8bcc6); l.hairC.tip = hex(0xf0f2f6); l.beard = "ohne"; }
int gefunden(const Facts& f) { int n = 0; for (const Tropfen& t : kTropfen) n += f.has(t.id); return n; }
bool rede(Facts& f, float hour, std::vector<DialogLine>& d) {
	const auto sag = [&](const char* t) { d.push_back({"Mena", t}); }; const auto erst = [&](const char* k) { const std::string q = std::string("gesagt.mena.") + k; if (f.has(q)) return false; f.set(q, 1); return true; }; const int n = gefunden(f);
	if (erst("gruss")) { sag("Nicht so fest auftreten. Du kommst sonst erst morgen wieder herunter."); sag("Mena. Ich mache den Garten. Die anderen haben aufgehört, siehst du, da knien sie. Selenar hat gesagt, wer betet, muss nicht giessen."); sag("Ich habe gegossen. Darum bin ich noch weich."); return true; }
	if (!f.has("mond.wasser") && erst("bitte")) { sag("Der Brunnen im Heckengarten steht. Nicht leer, er steht. Als der grosse Krater das erste Mal zubiss, hat das Wasser vor Schreck angehalten."); sag("Drei Tropfen sind davongeflogen. Einer hängt im Licht, dort, wo der Boden offen ist. Stell dich hinein, es trägt dich. Einer ist im hängenden Garten. Und einer liegt auf dem Rand des grossen Kraters, zwischen den Zähnen."); sag("Bring sie mir, wenn du magst. Es eilt nicht. Es hat hier noch nie geeilt."); f.set("mond.bitte", 1); return true; }
	if (!f.has("mond.wasser") && n >= 3) { sag("Alle drei. Zeig. Ja, das sind sie, der kleine war schon immer frech."); sag("So. Hörst du? Das ist Wasser, das wieder weiss, wohin. Hinauf natürlich. Wir sind auf dem Mond."); sag("Nimm das. Es lag unter den Zwiebeln, und ich grabe seit neunzig Jahren darum herum."); f.set("mond.wasser", 1); return true; }
	if (!f.has("mond.wasser") && n > 0 && erst(n == 1 ? "eins" : "zwei")) { sag(n == 1 ? "Einer! Leg ihn zu den Zwiebeln. Nicht hinlegen, hinhängen." : "Zwei. Sie erzählen einander etwas. Der dritte wird wissen wollen, was."); return true; }
	if (wardenBeaten(f, "selenar") && erst("selenar")) { sag("Selenar ist still. Hundert Jahre hat er geredet, ohne einmal zu fragen, wie es den Rosen geht."); sag("Den anderen ist inzwischen ein Finger warm geworden. Nur einer, nur beim Kleinen links. Ich habe ihn gegossen."); return true; }
	if (wardenBeaten(f, "hungermond") && erst("hunger")) { sag("Er hat das Maul zu. Ich habe Erde hineingetan und drei Lilien. Wer blüht, der beisst nicht."); return true; }
	static const char* const nacht[] = {"Schau hinauf. Da ist deine Insel. Um diese Zeit gehen bei euch die Laternen an, die zähle ich zum Einschlafen.", "Nachts ist es hier gleich hell wie am Tag. Man merkt es nur daran, dass die Lilien die Augen zumachen."};
	static const char* const am_tag[] = {"Die Glaslilien brauchen vierzig Jahre bis zur Blüte. Dann klingen sie eine Woche lang. Es lohnt sich.", "Wenn dich ein Krebs angreift, spring. Sie schauen nie nach oben, sie haben es nie nötig gehabt.", "Die Reiher sind aus Glas, bis auf den Hunger.", "Im grossen Krater fehlt jedes Jahr ein Beet. Ich habe die Schilder noch, falls er sie wiederbringt.", "Unter der gestürzten Sichel hat einmal jemand gewohnt. Den Schlüssel hat er mitgenommen, das Dach nicht.", "Ich habe eine Karte von deinem Tal gezeichnet, durch das Fernrohr. Ihr habt da einen Kater, der ist auf jeder Seite.", "Wirf etwas. Irgendetwas. Es ist jedes Mal schön."};
	static const char* const fliesst[] = {"Der Brunnen läuft hinauf und oben hört er auf. Wohin er geht, weiss er selbst.", "Die Hecken haben einen Trieb. Er ist grün. Ich habe ein Bänkchen davorgestellt.", "Seit das Wasser läuft, träume ich von Regen. Ich habe vergessen, wie herum er ging."};
	if (f.has("mond.wasser")) { const int i = int(f.get("gesagt.mena.wasser")); f.set("gesagt.mena.wasser", float((i + 1) % 6)); if (i % 2 == 0) { sag(fliesst[size_t(i / 2) % std::size(fliesst)]); return true; } }
	const bool nachts = hour > 21.5f || hour < 5.5f; const std::string k = nachts ? "gesagt.mena.nacht" : "gesagt.mena.tag"; const int i = int(f.get(k)), m = nachts ? int(std::size(nacht)) : int(std::size(am_tag)); f.set(k, float((i + 1) % m)); sag(nachts ? nacht[i % m] : am_tag[i % m]); return true;
}

// ------------------------------------------------------------------ Aufgabe
void tick(Game& g, float) {
	if (!g.authority || !g.f.has("mond.wasser") || g.f.has("mond.wasser.lohn")) return; g.f.set("mond.wasser.lohn", 1); g.mod.tasche.spoils(g, {Source::Chest, "mond.wasser", 82, 3, kHaus + V3{1.6f, -8.8f, .9f}, -1}); g.emit(EvKind::Step, -1, kHaus, "Das Wasser weiss wieder, wohin", "Im Heckengarten steigt der Brunnen. Mena hat ein Bänkchen davorgestellt."); g.emit(EvKind::Effect, -1, kGarten + kUp * 4.f, "teil", "", 1);
}
void interacts(const Game& g, int pl, const ModAdd& add) { const V3 at = g.players[size_t(pl)].m.p; for (int i = 0; i < 3; ++i) if (const V3 p = tropfen(i); dist(at, p) < 6 && !g.f.has(kTropfen[i].id)) add(kTropfen[i].id, "Tropfen auffangen", p, 3.4f, false, .2f, nullptr); }
bool use(Game& g, int pl, const std::string& id, V3, bool& ok) {
	for (int i = 0; i < 3; ++i) if (id == kTropfen[i].id) { const V3 p = tropfen(i); ok = !g.f.has(id) && dist(g.players[size_t(pl)].m.p, p) < 6; if (ok) { g.f.set(id, 1); g.f.set("mond.bitte", 1); const int n = gefunden(g.f); g.emit(EvKind::Sound, -1, p, "glocke4"); g.emit(EvKind::Effect, -1, p, "teil", "", 1); g.emit(EvKind::Step, -1, p, n == 1 ? "Ein Tropfen aus dem Brunnen" : n == 2 ? "Zwei Tropfen aus dem Brunnen" : "Alle drei Tropfen", kTropfen[i].text); if (n == 3) g.emit(EvKind::Toast, -1, p, "Bring die drei Tropfen zu Mena ins Rundhaus."); } return true; }
	return false;
}

// ------------------------------------------------------------------ Anzeige: Tropfen, der Brunnen, wenn er wieder steigt, Mondstaub, das Licht
void perle(Kit& k, V3 p, float r, float t, float w) { const float a = 1 + w * std::sin(t * 2.3f), b = 1 + w * std::sin(t * 1.9f + 2); k.sphere(Mat::Water, p, {r * a, r * b, r * (2.9f - a - b) * 1.05f}, 14, hex(0xa8d8f8)); k.sphere(Mat::Glow, p + V3{-r * .35f, r * .3f, r * .42f}, {r * .17f, r * .17f, r * .13f}, 7, hex(0xffffff)); }
void geo(const Game& g, V3 eye, Geo& out) {
	const float t = float(std::fmod(g.time, 600.)); Kit k(out, {}, 62); k.collide = false; for (int i = 0; i < 3; ++i) { const V3 p = tropfen(i) + kUp * (.12f * std::sin(t * .9f + float(i) * 2)); if (g.f.has(kTropfen[i].id) || dist(p, eye) > 70) continue; perle(k, p, .34f, t + float(i) * 3, .10f); for (int j = 0; j < 4; ++j) { const float a = t * .6f + kTau * float(j) / 4; perle(k, p + V3{std::cos(a) * .62f, std::sin(a) * .62f, .16f * std::sin(a * 2 + float(i))}, .045f + .012f * float(j % 2), t + float(j), .12f); } }
	if (g.f.has("mond.wasser") && dist(kGarten, eye) < 90) { for (int i = 0; i < 46; ++i) { const float s = float(i) * .618034f, u = s + t * .085f, f = u - std::floor(u), a = float(i) * 2.399963f + 1.4f * f, q = mix(1.5f, .25f, smooth(0, .3f, f)) + 1.7f * f * f; perle(k, kGarten + V3{std::cos(a) * q, std::sin(a) * q, 2.6f + 13.f * f}, (.05f + .07f * hash2(i, 3, 62)) * smooth(0, .06f, f) * smooth(1, .85f, f) + .002f, t + float(i), .14f); } } // Perlen steigen aus der Schale und werden oben weniger
}
void buehne(StageCtx& c) {
	const Game& g = c.g; FxKit& f = c.fx; Rng& r = f.rng; const float im = smooth(16.f, 3.f, distXY(c.eye, kLicht));
	if (r.f() < 26 * c.dt) { const V3 q = c.eye + V3{r.range(-11.f, 14.f), r.range(-11.f, 11.f), r.range(-1.7f, 4.5f)}; Burst b; b.look = r.f() < .22f ? Mote::Star : Mote::Dust; b.c0 = b.look == Mote::Star ? Col{.85f, .93f, 1.f, .55f} : Col{.80f, .85f, .95f, .32f}; b.c1 = Col{.6f, .7f, .9f, 0}; b.glow = b.look == Mote::Star ? 1.2f : .35f; b.size = b.look == Mote::Star ? .022f : .032f; b.life = 5.5f; b.v0 = .02f; b.v1 = .14f; b.cone = kPi; b.drag = 0; b.grav = .012f; b.curl = .25f; b.wind = 0; f.burst(q, kUp, 1, b); } // Staub, der nicht faellt
	static float acc = 0, stein = 0; if (distXY(c.eye, kLicht) < 80) { f.lamp(kLicht + kUp * 3.f, hex(0xd4ecff), 14, 1.1f + .2f * std::sin(float(std::fmod(g.time, 600.)) * .7f), 1); for (int i = 0; i < 3 && f.every(acc, 26, c.dt); ++i) { Burst b; b.look = i ? Mote::Pollen : Mote::Star; b.c0 = Col{.9f, .97f, 1.f, .8f}; b.c1 = Col{.6f, .8f, 1.f, 0}; b.glow = 1.6f; b.size = .05f; b.life = 5.f; b.v0 = 4; b.v1 = 9; b.cone = .05f; b.radius = 3.4f; b.drag = 0; b.grav = 0; b.curl = .5f; b.wind = 0; f.burst(kLicht + kUp * .3f, kUp, 1, b); } }
	if (im > .3f) { const Player* P = nullptr; for (const Player& q : g.players) if (distXY(q.m.p, kLicht) < 4.4f && !q.m.grounded()) P = &q; if (P && r.f() < 40 * c.dt) { Burst b; b.look = Mote::Streak; b.c0 = Col{.9f, .97f, 1.f, .6f}; b.c1 = Col{.7f, .85f, 1.f, 0}; b.glow = 1.2f; b.size = .03f; b.stretch = .05f; b.life = .8f; b.v0 = 9; b.v1 = 14; b.cone = .04f; b.radius = 1.1f; b.wind = 0; f.burst(P->m.p - kUp * .6f, kUp, 1, b); } }
	if (!wardenBeaten(g.f, "hungermond") && distXY(c.eye, kMondHunger) < kMondHungerR + 70 && f.every(stein, 5, c.dt)) { const float a = r.f() * kTau, q = kMondHungerR + r.range(2.f, 13.f); V3 o = kMondHunger + yawDir(a) * q; if (fernwelt(Fern::Mond)->grund(o.x, o.y, o.z)) { Burst b; b.look = Mote::Dust; b.c0 = Col{.8f, .83f, .9f, .4f}; b.c1 = Col{.5f, .55f, .65f, 0}; b.glow = .3f; b.size = .16f; b.grow = 2.f; b.life = 3.2f; b.v0 = 1.2f; b.v1 = 2.6f; b.cone = .3f; b.radius = 1.2f; b.drag = 0; b.grav = -.05f; b.wind = 0; f.burst(o + kUp * .2f, yawDir(a) * -1.f, 3, b); } } // der Rand broeckelt zur Mitte hin
}
void ton(const Game& g, V3 ear, const FernTon& set) { const float t = float(std::fmod(g.time, 600.)), h = wardenBeaten(g.f, "hungermond") ? 0.f : smooth(kMondHungerR + 60, kMondHungerR, distXY(ear, kMondHunger)); set(8, "tiefe", {0, 0, -9999}, .34f + .45f * h, .50f + .05f * std::sin(t * .23f) - .10f * h); set(9, "wind", {0, 0, -9999}, .10f, .42f + .03f * std::sin(t * .31f)); const float d = dist(ear, kLicht); if (d < 60) set(10, "aurelion.summen", kLicht + kUp * std::clamp(ear.z - kLicht.z, 0.f, 40.f), .55f, .74f); if (const float q = dist(ear, kGarten); q < 40 && g.f.has("mond.wasser")) set(11, "rinne", kGarten + kUp * 3.f, .6f, 1.35f); if (dist(ear, kHaus) < 16) set(12, "ofen", kHaus + V3{5.5f, -1.2f, 1}, .5f, 1); }
} // namespace
const FernLeben& mondLeben() {
	static const FernLeben l = [] { FernLeben L; L.f = Fern::Mond; L.holz = hex(0xaab0bc); L.metall = hex(0xd8d2b8); L.person = "Mena"; L.hoehe = .94f; L.tag = tag; L.aussehen = aussehen; L.held = held; L.rede = rede; L.tick = tick; L.interacts = interacts; L.use = use; L.drafts = drafts; L.druck = druck; L.geo = geo; L.buehne = buehne; L.ton = ton; const Fernwelt& W = *fernwelt(Fern::Mond);
		L.reviere = {{p_(-100, 24), 5, MobKind::Kraterkrebs, 3, 79}, {p_(-78, -56), 5, MobKind::Kraterkrebs, 3, 80}, {p_(20, -58), 5, MobKind::Versteinerter, 2, 80}, {p_(12, 66), 6, MobKind::Versteinerter, 3, 81}, {p_(62, 40), 6, MobKind::Glasreiher, 3, 82}, {p_(96, -92), 6, MobKind::Glasreiher, 3, 83}}; for (FernRevier& R : L.reviere) W.grund(R.p.x, R.p.y, R.p.z);
		L.schaetze = {{"mond.grund", "Die Kiste im Licht", kLicht + V3{-6.6f, 2.4f, 0}, 0, 80, "Seit hundert Jahren scheint es sie von unten an. Das Holz ist auf der falschen Seite ausgebleicht."}, {"mond.sichel", "Die Kiste unter der Sichel", kSichel + V3{0, -9.5f, 0}, kPi * .5f, 82, "Zwischen den Kerzen steht sie. Auf dem Deckel hat jemand mit dem Finger geschrieben: «Bin gleich zurück.»"}, {"mond.hang", "Die Kiste am Steinbaum", kHang + V3{3.4f, -2.6f, 0}, kPi * .75f, 84, "Hier oben wiegt sie fast nichts. Der Inhalt schon."}}; for (int i = 0; i < 2; ++i) W.grund(L.schaetze[size_t(i)].p.x, L.schaetze[size_t(i)].p.y, L.schaetze[size_t(i)].p.z); return L; }(); return l;
}
} // namespace aether
