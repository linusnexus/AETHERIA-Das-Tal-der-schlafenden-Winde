// Das Gerippe: was dort lebt und geschieht. Der Wal atmet noch: alle vierzig Sekunden faehrt ein Stoss vom Herzen durchs Schiff zum Schlund und aus dem Atemloch nach oben.
// Er kuendigt sich fuenf Sekunden vorher an (Sog, Ton, wehende Fasern), traegt den Gleiter und reisst um, wer frei steht. Hinter Bein und in den Kampfplaetzen ist es still.
// Alles rechnet nur aus g.time, darum gilt es bei Gastgeber und Gaesten gleich. Rahmen: Aether/Fernland.h, Welt: Gerippe.cpp
#include "Aether/Combat.h"
#include "Aether/Fernland.h"
#include "Aether/Figure.h"
#include "Aether/Folk.h"
#include "Aether/FxKit.h"
#include "Aether/Game.h"
#include "Aether/Gerippe.h"
#include "Aether/Hero.h"
#include "Aether/Items.h"
#include "Aether/Stage.h"
#include "Aether/Warden.h"

namespace aether {
constexpr float kGerippeAtem = 40, kGerippeStoss = 6, kGerippeSog = 5, kGerippeBei = .6f; // Sekunden von Stoss zu Stoss, Dauer, Ansage, und wann der jaehe Schub kommt
float gerippeAtem(double t); float gerippeAtem(double t) { const float p = float(t - std::floor(t / double(kGerippeAtem)) * double(kGerippeAtem)); if (p < kGerippeStoss) return smooth(0, .5f, p) * smooth(kGerippeStoss, kGerippeStoss - 2.f, p); return p > kGerippeAtem - kGerippeSog ? -(p - kGerippeAtem + kGerippeSog) / kGerippeSog : 0; }
namespace {
constexpr V3 kUp{0, 0, 1}, kZug{-1, 0, 0}; // so faehrt der Stoss: vom Herzen zum Schlund
constexpr V3 p_(float x, float y, float z = 0) { return kGerippeMitte + V3{x, y, z}; }
const V3 kLoch = p_(-36, -78), kHaus = p_(80, 42); const Xf kDeck{p_(-68, 45, -1.6f), qYaw(.25f) * qRoll(.12f) * qPitch(-.05f)}; // wie in Gerippe.cpp
struct Ohr { const char *id, *text; V3 p; }; // drei Gehoerknoechelchen, die der Wal verloren hat
const Ohr kOhr[3] = {{"gerippe.ohr1", "Der Hammer. Er ist so gross wie dein Arm und summt, wenn du ihn drehst.", kDeck.at({-7.9f, 1.35f, .98f})}, {"gerippe.ohr2", "Der Amboss. Unten sitzt noch Harz, darin steckt eine Mücke aus einem anderen Jahrhundert.", p_(-91.9f, -59.6f, 19.05f)}, {"gerippe.ohr3", "Der Steigbügel, der kleinste Knochen im ganzen Tier. Zum Tragen brauchst du trotzdem beide Hände.", p_(106.5f, -42.5f, 0)}};
struct Pfahl { float x, y; }; const Pfahl kPfahl[] = {{-128, 8}, {-112, 1}, {-97, 10}, {-24, 14}, {-9, 27}, {18, 24}, {42, 16}, {66, 17}, {96, 9}, {88, -34}, {56, -52}, {14, -65}, {-22, -52}, {-40, -62}, {-70, -45}, {-112, -24}}; // Knochen am Weg, an denen Fasern haengen: sie zeigen den Atem an

float still(V3 p) { // 0: hier geht kein Wind
	auto um = [&](V3 c, float r, float s) { return smooth(r, r + s, distXY(p, c)); }; float k = std::min(um(kGerippeGallrich, kGerippeGallrichR + 3, 6), um(kGerippeMeister, kGerippeMeisterR + 1, 5)); k = std::min(k, um(kHaus, 8.5f, 3)); k = std::min(k, um(kGerippeRast, 5, 3)); k = std::min(k, um(kGerippeRast2, 5, 3)); return k * smooth(-168.f, -150.f, p.x) * smooth(150.f, 118.f, p.x);
}
void drafts(const Game& g, std::vector<Updraft>& o) {
	const float k = gerippeAtem(g.time); const bool an = k > .05f; o.push_back({"gerippe.loch", kLoch - kUp * .6f, kLoch + kUp * 27.f, 4.2f, 15.f * std::max(k, 0.f), an, 0, 0}); // aus dem Atemloch bis ueber den Korb
	o.push_back({"gerippe.schiff", p_(-34, 12, 11), p_(-142, 1, 9), 11.f, 12.f * std::max(k, 0.f), an, 0, 1}); o.push_back({"gerippe.rueck", p_(84, -34, 14), p_(-20, -62, 16), 11.f, 12.f * std::max(k, 0.f), an, 0, 1}); // durchs Schiff, nur mit offenem Segel
}
void druck(Game& g, int pl, float dt) {
	const float a = gerippeAtem(g.time); if (a <= .02f) return; Player& P = g.players[size_t(pl)]; Mover& m = P.m; if (P.fight.down > 0 || m.mode == Move::Climb || m.mode == Move::Mantle || m.mode == Move::Sit || m.mode == Move::Ride || m.mode == Move::Swim) return;
	float k = a * still(m.p); if (k <= .02f) return; if (g.world.col.ray(m.p + kUp * 1.f, kZug * -1.f, 4.5f).hit) k *= .12f; // im Schutz von Bein und Wand
	const double jetzt = g.time - double(kGerippeBei); const bool jaeh = std::floor(jetzt / double(kGerippeAtem)) != std::floor((jetzt - double(dt)) / double(kGerippeAtem));
	if (jaeh && k > .45f && m.grounded()) { m.mode = Move::Air; m.modeTime = 0; m.airTime = 0; m.p.z += .10f; m.v = V3{-7.5f, 0, 4.8f}; g.emit(EvKind::Effect, pl, m.p, "gerippe.umgerissen", {}, 1, kZug); return; } // der jaehe Anfang reisst von den Fuessen
	const V3 d = kZug * ((m.grounded() ? 2.6f : m.mode == Move::Glide ? 3.5f : 4.5f) * k * dt); const float l = len(d); if (l > 1e-5f && !g.world.col.ray(m.p + kUp * .7f, kZug, l + Mover::R + .05f).hit) m.p += d;
}

// ------------------------------------------------------------------ Hedda: sie zaehlt die Atemzuege und wohnt in einem Halswirbel
std::vector<Spot> tag() { return {{5.5f, "gerippe.haustuer", Act::Look, {0, -.2f, 0}, -kPi * .5f, true}, {8, "gerippe.haus", Act::Read, {-.4f, .4f, 0}, 2.2f, true}, {11, "gerippe.haustuer", Act::Dig, {2.6f, -.6f, 0}, -kPi * .8f, true}, {13, "gerippe.haus", Act::Dine, {-.4f, .4f, 0}, 2.2f, true}, {15, "gerippe.haustuer", Act::Look, {-1.8f, -.6f, 0}, -kPi * .6f, true}, {21, "gerippe.haus", Act::Work, {-.4f, .4f, 0}, 2.2f, true}}; }
void aussehen(Look& l) { l.style = HairStyle::Bun; l.hair = hex(0x5a3a28); l.skin = hex(0xc08a64); l.coat = hex(0x7a6a44); l.lining = hex(0xc98a3a); l.shirt = hex(0xe4d8bc); l.pants = hex(0x4a3e34); l.boots = hex(0x3c2e24); l.trim = hex(0xd8c8a0); l.cape = false; l.bag = true; l.scarfOn = true; l.scarf = hex(0xc98a3a); l.iris = 2; l.brow = 1; }
void held(HeroLook& l) { using S = Shape8; for (const auto& q : {std::pair{S::Alter, .30f}, {S::Muskeln, .25f}, {S::Gewicht, .30f}, {S::Groesse, -.35f}, {S::Schultern, .15f}, {S::Wangen, .35f}, {S::NaseLaenge, -.15f}, {S::MundBreite, .30f}, {S::Mundwinkel, .35f}}) l.body[q.first] = q.second; l.body.skin = hex(0xc08a64); l.body.lip = hex(0xa0605a); l.hairC.root = hex(0x4a2e20); l.hairC.tip = hex(0x7a5034); l.beard = "ohne"; }
int ohren(const Facts& f) { int n = 0; for (const Ohr& o : kOhr) n += f.has(o.id); return n; }
bool rede(Facts& f, float hour, std::vector<DialogLine>& d) {
	const auto sag = [&](const char* t) { d.push_back({"Hedda", t}); }; const auto erst = [&](const char* k) { const std::string q = std::string("gesagt.hedda.") + k; if (f.has(q)) return false; f.set(q, 1); return true; }; const int n = ohren(f);
	if (erst("gruss")) { sag("Halt dich fest! Nein, noch nicht. In, warte, neunzehn Sekunden."); sag("Ich bin Hedda. Ich zähle, wie oft er atmet. Alle vierzig Sekunden, seit elf Jahren. Tot ist er trotzdem, da sind sich alle einig, nur er nicht."); sag("Wenn die Fasern an den Pfählen nach hinten zeigen, holt er Luft. Dann stell dich hinter eine Rippe, oder mach das Segel auf."); return true; }
	if (!f.has("gerippe.ohr") && erst("bitte")) { sag("Er hört uns nicht, weisst du. Drei kleine Knochen fehlen ihm im Ohr: Hammer, Amboss, Steigbügel."); sag("Einer liegt in der Kajüte des Schiffs, das im Harz steckt. Einen hat der Stoss in den hinteren Korb getragen, dort kommst du nur mit dem Atem hinauf. Und einer liegt am Rand der Werkstatt. Da gehe ich nicht hin."); f.set("gerippe.bitte", 1); return true; }
	if (!f.has("gerippe.ohr") && n >= 3) { sag("Alle drei! Gib her. So, und so, und der Steigbügel zuletzt. Sei jetzt einmal still."); sag("Hast du das gehört? Er hat gewartet. Er hat einen Atemzug lang gewartet, weil ich etwas gesagt habe."); sag("Nimm das hier, das habe ich in seinem Bauch gefunden. Mir ist es zu schwer, und ich muss jetzt reden. Elf Jahre, das dauert."); f.set("gerippe.ohr", 1); return true; }
	if (!f.has("gerippe.ohr") && n > 0 && erst(n == 1 ? "eins" : "zwei")) { sag(n == 1 ? "Der erste! Leg ihn aufs Regal. Er zittert, merkst du das? Kurz bevor er Luft holt." : "Zwei von dreien. Mit zweien hört man schon das Tiefe, glaube ich. Mich also nicht."); return true; }
	if (wardenBeaten(f, "gallrich") && erst("gallrich")) { sag("Im Magen ist es ruhig. Der Untermieter hat nie Miete gezahlt, ich habe ihm Zettel geschrieben."); sag("Dahinter klopft es jetzt lauter. Da baut einer, und er baut nicht für uns."); return true; }
	if (wardenBeaten(f, "rippmeister") && erst("meister")) { sag("Das Klopfen hat aufgehört. Er wollte aus dem Wal ein Haus machen. Dabei war er schon eins."); return true; }
	static const char* const nacht[] = {"Nachts atmet er langsamer. Es sind trotzdem vierzig Sekunden. Ich atme schneller, das ist es.", "Das Harz leuchtet nach. Man braucht hier keine Lampe, nur Geduld mit den Motten."};
	static const char* const am_tag[] = {"Die Egel fressen Bernstein. Darum glühen sie. Tritt keinen platt, das klebt wochenlang.", "Am Atemloch trägt dich der Stoss bis in die Körbe. Oben warten, bis er wieder ausatmet, dann hinüber.", "Zwischen zwei Rippen steht die Haut wie ein Fenster. Draussen ist Himmel. Ich habe nachgesehen.", "Hinter Bein bist du sicher. Hinter Moos nicht, das habe ich für dich ausprobiert.", "Im Magen riecht es nach altem Keller und Zitrone. Wenn es nur nach Keller riecht, lauf.", "Das Schiff im Harz hiess «Zuversicht». Das Schild hängt bei mir über dem Bett."};
	static const char* const hoert[] = {"Heute habe ich ihm vom Regen erzählt. Er kannte ihn nur von oben.", "Er hört am liebsten Listen. Ich lese ihm mein Zählbuch vor.", "Sag etwas zu ihm, wenn du gehst. Er merkt sich Schritte."};
	if (f.has("gerippe.ohr")) { const int i = int(f.get("gesagt.hedda.hoert")); f.set("gesagt.hedda.hoert", float((i + 1) % 6)); if (i % 2 == 0) { sag(hoert[size_t(i / 2) % std::size(hoert)]); return true; } }
	const bool nachts = hour > 21.5f || hour < 5.5f; const std::string k = nachts ? "gesagt.hedda.nacht" : "gesagt.hedda.tag"; const int i = int(f.get(k)), m = nachts ? int(std::size(nacht)) : int(std::size(am_tag)); f.set(k, float((i + 1) % m)); sag(nachts ? nacht[i % m] : am_tag[i % m]); return true;
}

// ------------------------------------------------------------------ Aufgabe
void tick(Game& g, float) {
	if (!g.authority || !g.f.has("gerippe.ohr") || g.f.has("gerippe.ohr.lohn")) return; g.f.set("gerippe.ohr.lohn", 1); g.mod.tasche.spoils(g, {Source::Chest, "gerippe.ohr", 36, 3, kHaus + V3{1.6f, -.6f, .9f}, -1}); g.emit(EvKind::Step, -1, kHaus, "Er hört wieder", "Hedda hat die drei Knöchelchen eingesetzt. Seither spricht sie mit ihm."); g.emit(EvKind::Effect, -1, kHaus + kUp * 4.f, "gerippe.hoert");
}
void interacts(const Game& g, int pl, const ModAdd& add) { const V3 at = g.players[size_t(pl)].m.p; for (const Ohr& o : kOhr) if (dist(at, o.p) < 5 && !g.f.has(o.id)) add(o.id, "Knöchelchen aufheben", o.p + kUp * .4f, 2.2f, false, .6f, nullptr); }
bool use(Game& g, int pl, const std::string& id, V3, bool& ok) {
	for (const Ohr& o : kOhr) if (id == o.id) { ok = !g.f.has(o.id) && dist(g.players[size_t(pl)].m.p, o.p) < 5; if (ok) { g.f.set(o.id, 1); g.f.set("gerippe.bitte", 1); const int n = ohren(g.f); g.emit(EvKind::Sound, -1, o.p, "moebel"); g.emit(EvKind::Effect, -1, o.p + kUp * .4f, "teil", "", 1); g.emit(EvKind::Step, -1, o.p, n == 1 ? "Ein Knöchelchen aus dem Ohr" : n == 2 ? "Zwei Knöchelchen aus dem Ohr" : "Alle drei Knöchelchen", o.text); if (n == 3) g.emit(EvKind::Toast, -1, o.p, "Bring die drei Hedda im Wirbelhaus."); } return true; }
	return false;
}

// ------------------------------------------------------------------ Anzeige: Fasern an den Pfaehlen, die Knoechelchen, Staub im Zug
void knochen(Kit& k, V3 a, V3 b, float r, Col c) { k.path(Mat::Leather, {a, mix(a, b, .5f), b}, r * .7f, 7, c, r * .7f); for (V3 e : {a, b}) k.sphere(Mat::Leather, e, {r, r * .85f, r}, 7, c); }
void geo(const Game& g, V3 eye, Geo& out) {
	const float a = gerippeAtem(g.time), t = float(std::fmod(g.time, 600.)); Kit k(out, {}, 61); k.collide = false; const Fernwelt& W = *fernwelt(Fern::Gerippe);
	for (size_t i = 0; i < std::size(kPfahl); ++i) { V3 o = p_(kPfahl[i].x, kPfahl[i].y); if (distXY(o, eye) > 70 || !W.grund(o.x, o.y, o.z)) continue; const float h = 2.7f + .5f * std::sin(float(i) * 2.3f), sch = .12f * std::sin(float(i) * 1.7f); const V3 oben = o + V3{sch, .1f, h}; k.path(Mat::Leather, {o - kUp * .4f, o + V3{sch * .3f, 0, h * .5f}, oben, oben + V3{.05f, .45f, .22f}}, .085f, 7, hex(0xc4b48c), .045f); k.sphere(Mat::Leather, oben, {.12f, .12f, .10f}, 7, hex(0xb09c72));
		const float zug = a > 0 ? a * (.35f + .65f * still(o)) : a * .55f; for (int j = 0; j < 7; ++j) { const V3 q = oben + V3{0, -.30f + .13f * float(j), .02f + .04f * float(j % 2)}; const float L = 1.0f + .35f * std::sin(float(j * 5 + int(i))), fl = std::sin(t * (a > .1f ? 17.f : 1.6f + .2f * float(j)) + float(j) * 1.9f + float(i)); std::vector<V3> p{q}; for (int s = 1; s <= 5; ++s) { const float u = float(s) / 5; const float an = clampf(zug * 1.45f + (.05f + .12f * std::fabs(zug)) * fl * u, -1.5f, 1.5f); p.push_back(p.back() + V3{-std::sin(an), .05f * std::sin(t * 2.1f + float(s + j)), -std::cos(an)} * (L / 5)); } k.path(Mat::Rope, p, .016f, 4, j % 3 ? hex(0xd8b48c) : hex(0xe8a848), .005f); } } // im Sog zeigen sie zum Herzen, im Stoss zum Schlund
	for (int i = 0; i < 3; ++i) { const Ohr& o = kOhr[i]; if (g.f.has(o.id) || dist(o.p, eye) > 60) continue; V3 p = o.p; if (i == 2) W.grund(p.x, p.y, p.z); p.z += .32f; const Col c = hex(0xf0e2b8); const V3 x = yawDir(.6f + 2.f * float(i)), y{-x.y, x.x, 0}; if (i == 0) { knochen(k, p - x * .55f, p + x * .35f, .10f, c); knochen(k, p + x * .35f - y * .24f + kUp * .10f, p + x * .35f + y * .26f, .15f, c); } else if (i == 1) { knochen(k, p - x * .3f, p + x * .25f + kUp * .28f, .15f, c); knochen(k, p - x * .3f, p + y * .42f - x * .1f, .10f, c); } else { std::vector<V3> b; for (int j = 0; j <= 12; ++j) { const float w = kPi * float(j) / 12; b.push_back(p + x * (.30f * std::cos(w)) + kUp * (.42f * std::sin(w) - .15f)); } k.path(Mat::Leather, b, .06f, 7, c); knochen(k, p - x * .36f - kUp * .15f, p + x * .36f - kUp * .15f, .075f, c); k.sphere(Mat::Leather, p + kUp * .32f, {.10f, .09f, .10f}, 8, c); } for (float s : {-1.f, 1.f}) k.sphere(Mat::Glow, p + x * (.12f * s) + kUp * .14f, {.022f, .022f, .022f}, 6, hex(0xffc060)); }
}
void buehne(StageCtx& c) {
	const Game& g = c.g; FxKit& f = c.fx; Rng& r = f.rng; const float a = gerippeAtem(g.time); static float vor = 0; if (a < -.01f && vor >= -.01f) f.play("wal.holt", c.eye + kZug * -14.f + kUp * 4.f, 1.f, .62f); if (a > .02f && vor <= .02f) { f.play("wal.blas", c.eye + kZug * -9.f + kUp * 3.f, 1.f, .60f); f.kick(.12f, kZug); } vor = a;
	const float s = still(c.eye); const int viel = a > .05f ? int(2 + 7 * a * (.3f + .7f * s)) : a < 0 ? 2 : 1; for (int i = 0; i < viel; ++i) { // Staub und Flocken: im Ruhigen schweben sie, im Stoss werden sie zu Streifen
		const V3 q = c.eye + V3{r.range(-9.f, 13.f), r.range(-10.f, 10.f), r.range(-1.6f, 5.f)}; Burst b; b.look = a > .05f ? Mote::Streak : Mote::Dust; b.c0 = Col{1.f, .84f, .58f, a > .05f ? .40f * s : .30f}; b.c1 = Col{.8f, .6f, .4f, 0}; b.glow = a > .05f ? .6f : .5f; b.size = a > .05f ? .035f : .030f; b.life = a > .05f ? .6f : 2.6f; b.v0 = a > .05f ? 14.f * a : a < 0 ? -2.2f * a : .15f; b.v1 = b.v0 * 1.6f; b.cone = a > .05f ? .06f : a < 0 ? .3f : kPi; b.stretch = a > .05f ? .05f : 0; b.drag = 0; b.grav = 0; b.curl = a > .05f ? .1f : .5f; b.wind = 0; if (a > .05f && s < .1f) continue; f.burst(q, a < 0 ? kZug * -1.f : kZug, 1, b); }
	if (const float d = distXY(kLoch, c.eye); d < 90) { f.lamp(kLoch + kUp * 1.5f, hex(0xffb870), 9, .5f + 1.4f * std::max(a, 0.f), 1); static float acc = 0; if (a > .05f) for (int i = 0; i < 4 && f.every(acc, 60 * a, c.dt); ++i) { Burst b; b.look = Mote::Smoke; b.c0 = Col{.95f, .85f, .66f, .30f}; b.c1 = Col{.7f, .6f, .45f, 0}; b.glow = .3f; b.size = .7f; b.grow = 2.4f; b.life = 1.7f; b.v0 = 11 * a; b.v1 = 18 * a; b.cone = .12f; b.radius = 2.2f; b.drag = .35f; b.grav = -.5f; b.wind = 0; f.burst(kLoch + kUp * .4f, kUp, 2, b); b.look = Mote::Streak; b.size = .05f; b.grow = 1; b.stretch = .05f; b.c0.a = .6f; f.burst(kLoch + kUp * .4f, kUp, 2, b); } }
}
void ton(const Game& g, V3 ear, const FernTon& set) { const float a = gerippeAtem(g.time), s = still(ear), tief = float(std::fmod(g.time, 600.)); set(8, "durchzug", {0, 0, -9999}, std::max(a, 0.f) * (.25f + .75f * s), .72f + .3f * std::max(a, 0.f)); set(9, "tiefe", {0, 0, -9999}, .30f + (a < 0 ? .5f * -a : 0.f), .55f + .04f * std::sin(tief * .4f)); set(10, "grotte", {0, 0, -9999}, .30f, .8f); const float d = dist(ear, kLoch); if (d < 45) set(12, "durchzug", kLoch, .18f + .8f * std::max(a, 0.f), .5f); }
} // namespace
const FernLeben& gerippeLeben() {
	static const FernLeben l = [] { FernLeben L; L.f = Fern::Gerippe; L.holz = hex(0xd8ccae); L.metall = hex(0xe0a848); L.person = "Hedda"; L.hoehe = .96f; L.tag = tag; L.aussehen = aussehen; L.held = held; L.rede = rede; L.tick = tick; L.interacts = interacts; L.use = use; L.drafts = drafts; L.druck = druck; L.geo = geo; L.buehne = buehne; L.ton = ton;
		L.reviere = {{p_(-88, -13), 5, MobKind::Rippenlaeufer, 2, 33}, {p_(-104, -42), 5, MobKind::Aasmotte, 3, 33}, {p_(-10, -84), 5, MobKind::Aasmotte, 3, 35}, {p_(28, 44), 6, MobKind::Magenegel, 3, 35}, {p_(52, -74), 5, MobKind::Magenegel, 2, 36}, {p_(98, 48), 5, MobKind::Rippenlaeufer, 3, 37}}; for (FernRevier& R : L.reviere) fernwelt(Fern::Gerippe)->grund(R.p.x, R.p.y, R.p.z);
		L.schaetze = {{"gerippe.kajuete", "Die Kapitänskiste", kDeck.at({-9.7f, -1.2f, .42f}), .25f, 34, "Obenauf liegt das Logbuch der «Zuversicht». Letzter Eintrag: «Wolke voraus. Seltsame Wolke.»"}, {"gerippe.korb", "Die Kiste im Atemkorb", p_(-89.2f, -56.4f, 19), -1.2f, 36, "Jemand hat sie mit dem Stoss heraufgeschickt. Der Zettel sagt: «Für den Nächsten, der fliegt.»"}, {"gerippe.nische", "Die Kiste in der Rippennische", p_(-103.5f, 45.5f, .8f), -kPi * .5f, 35, "Der Bernstein hat den Deckel zugeklebt und den Inhalt frisch gehalten."}}; fernwelt(Fern::Gerippe)->grund(L.schaetze[2].p.x, L.schaetze[2].p.y, L.schaetze[2].p.z); return L; }(); return l;
}
} // namespace aether
