// Das Tintenarchiv: was dort lebt und geschieht. Die eigene Regel: wer an einem Pult einen Satz liest, laesst die Bruecke entstehen, die darin steht. Nach zwei Minuten verblasst sie.
// Alle zweieinhalb Minuten weht ein Papiersturm durch die Schluchten: er kuendigt sich an, schiebt und schneidet, wer frei steht. Hinter Regalen, bei Rastlichtern, auf den Inseln und in den Kampfplaetzen ist es still.
// Bruecken stehen als Fakt archiv.satz.<n> (Ablauf in g.time), der Sturm rechnet nur aus g.time: so gilt beides bei Gastgeber und Gaesten gleich. Rahmen: Aether/Fernland.h, Welt: Archiv.cpp, Lage: ArchivBau.h
#include "ArchivBau.h"
#include "Aether/Combat.h"
#include "Aether/Fernland.h"
#include "Aether/Figure.h"
#include "Aether/Folk.h"
#include "Aether/FxKit.h"
#include "Aether/Game.h"
#include "Aether/Hero.h"
#include "Aether/Items.h"
#include "Aether/Stage.h"
#include "Aether/Warden.h"

namespace aether {
using namespace tinte;
float archivSturm(double t); int archivSatz(const Game& g, int i, std::vector<DynBox>* out); // auch fuer Tests/archiv_tests.cpp
constexpr float kSturmAlle = 150, kSturmDauer = 24, kSturmRuf = 6; // Sekunden von Sturm zu Sturm, Dauer, Ansage davor
float archivSturm(double t) { const float p = float(t - std::floor(t / double(kSturmAlle)) * double(kSturmAlle)) - (kSturmAlle - kSturmDauer); if (p >= 0) return smooth(0, 2.f, p) * smooth(kSturmDauer, kSturmDauer - 4.f, p); return p > -kSturmRuf ? (-p - kSturmRuf) / kSturmRuf : 0; } // 0..1 weht, -1..0 kuendigt sich an
namespace {
V3 sturmDir(double t) { return yawDir(float(int(std::floor(t / double(kSturmAlle))) % 7) * 2.4f + .4f); }

// ------------------------------------------------------------------ Geschriebene Bruecken
constexpr float kWachs = 3.0f, kBlass = 15.f, kDiele = 1.5f; // so lange schreibt sie sich, so lange flackert sie vor dem Ende, so lang ist ein Wort
std::string fakt(int i) { return "archiv.satz." + std::to_string(i); }
float rest(const Game& g, int i) { const double u = double(g.f.get(fakt(i))); if (u <= 0) return -99; const float r = float(u - g.time); return r > kSatzZeit + 1.f ? -99.f : r; } // Sekunden bis zum Verblassen; ein Fakt aus einer anderen Zeitrechnung gilt nicht
struct Wort { V3 p; Quat q; float k; bool da; float hx; }; // eine Diele: Mitte, Lage, wie weit sie da ist
int woerter(int i) { const Satz& s = saetze()[size_t(i)]; return std::max(3, int(dist(s.a, s.b) / kDiele + .5f)); }
Wort wort(int i, int j, float r) {
	const Satz& s = saetze()[size_t(i)]; const int n = woerter(i); const float L = dist(s.a, s.b), u = (float(j) + .5f) / float(n), alt = kSatzZeit - r, ein = (kWachs - .4f) * float(j) / float(n), weg = (kWachs - .4f) * (1 - float(j) / float(n)); const V3 d = norm(s.b - s.a);
	Wort w; w.k = r <= 0 ? 0.f : smooth(ein, ein + .4f, alt) * sat((r - weg) * 2.5f + .0f); w.da = w.k > .45f; w.hx = L / float(n) * .5f - .03f; w.p = mix(s.a, s.b, u) + V3{0, 0, .28f * std::sin(u * kPi) - .13f}; w.q = Quat::between({1, 0, 0}, d); return w; // leicht gewoelbt, Oberkante buendig mit Ufer und Insel
}
} // namespace
int archivSatz(const Game& g, int i, std::vector<DynBox>* out) { const float r = rest(g, i); if (r <= 0) return 0; int m = 0; for (int j = 0; j < woerter(i); ++j) { const Wort w = wort(i, j, r); if (!w.da) continue; ++m; if (out) { DynBox b; b.c = w.p; b.h = {w.hx + .03f, 1.2f, .13f}; b.q = w.q; b.mat = uint8_t(Mat::Planks); b.flags = kTriThin | kTriMoving; out->push_back(b); } } return m; }
namespace {
void boxes(const Game& g, std::vector<DynBox>& out) { for (int i = 0; i < kSaetze; ++i) archivSatz(g, i, &out); }

// ------------------------------------------------------------------ Papiersturm
float still(V3 p) { // 0: hier weht es nicht
	auto um = [&](V3 c, float r, float s) { return smooth(r, r + s, distXY(p, c)); }; float k = std::min(um(kArchivZensor, kArchivZensorR + 2, 5), um(kArchivTinte, kArchivTinteR + 2, 5)); k = std::min(k, um(kBinderei, 9.5f, 3)); k = std::min(k, std::min(um(kArchivRast, 6, 3), um(kArchivRast2, 6, 3))); for (const Insel& i : inseln()) k = std::min(k, um(i.p, i.r - 1, 3)); return p.z > kZ + 24 ? 0.f : k;
}
float schutz(const Game& g, V3 p) { const float k = still(p); return k > .02f && g.world.col.ray(p + kUp * 1.f, sturmDir(g.time) * -1.f, 5.f).hit ? k * .1f : k; } // im Windschatten eines Regals
bool frei(const Player& P) { const Mover& m = P.m; return P.used && P.fight.down <= 0 && m.mode != Move::Climb && m.mode != Move::Mantle && m.mode != Move::Sit && m.mode != Move::Ride && m.mode != Move::Swim; }
void druck(Game& g, int pl, float dt) {
	const float a = archivSturm(g.time); if (a <= .02f) return; Player& P = g.players[size_t(pl)]; Mover& m = P.m; if (!frei(P)) return; const float k = a * schutz(g, m.p); if (k <= .02f) return; const float boe = .65f + .35f * std::sin(float(std::fmod(g.time, 300.)) * 2.7f);
	const V3 z = sturmDir(g.time), d = z * ((m.grounded() ? 1.7f : m.mode == Move::Glide ? 3.6f : 3.f) * k * boe * dt); const float l = len(d); if (l > 1e-5f && !g.world.col.ray(m.p + kUp * .7f, z, l + Mover::R + .05f).hit) m.p += d;
}

// ------------------------------------------------------------------ Aufgabe: drei Seiten, die Balz fehlen
struct Seite { const char* id; V3 p; const char* text; };
const Seite kSeiten[3] = {{"archiv.seite1", kFoliant + V3{8.4f, -3.5f, 2.35f}, "«… und wer hier entlangkommt, soll wissen, dass auf der anderen Seite jemand wartet.» Unten rechts ein Fettfleck."}, {"archiv.seite2", ort(3.6f, 98.2f, 1.9f), "Eine halbe Seite über Brot, eine halbe über das Meer. Der Übergang ist nicht einmal schlecht."}, {"archiv.seite3", ort(-92.f, 95.f, .5f), "Der letzte Satz fehlt. Am Rand steht in kleiner Schrift: «Lieber offen lassen?»"}};
int seiten(const Facts& f) { int n = 0; for (const Seite& s : kSeiten) n += f.has(s.id); return n; }

void tick(Game& g, float dt) {
	for (int i = 0; i < kSaetze; ++i) { const double u = double(g.f.get(fakt(i))); if (u <= 0) continue; const float r = float(u - g.time), alt = kSatzZeit - r; if ((alt > -.5f && alt < kWachs + .5f) || (r < kWachs + .5f && r > -6) || std::floor(g.time) != std::floor(g.time - double(dt))) g.touchBoxes(); if (g.authority && (r < -5 || r > kSatzZeit + 1)) { g.f.set(fakt(i), 0); g.touchBoxes(); } }
	if (!g.authority) return; const float a = archivSturm(g.time); // alle fuenf Sekunden schneidet eine Bahn Papier, wer mitten im Sturm steht. Nie bis zum Ende
	if (a > .85f && !g.peaceful && std::floor(g.time / 5) != std::floor((g.time - double(dt)) / 5)) for (int i = 0; i < int(g.players.size()); ++i) { Player& P = g.players[size_t(i)]; if (frei(P) && fernAt(P.m.p) == Fern::Archiv && P.fight.light > 1.2f && schutz(g, P.m.p) > .6f) g.wound(i, .3f, sturmDir(g.time), 2.5f, true); }
	if (g.f.has("archiv.buch") && !g.f.has("archiv.buch.lohn")) { g.f.set("archiv.buch.lohn", 1); g.mod.tasche.spoils(g, {Source::Chest, "archiv.buch", 56, 3, kBinderei + V3{2.4f, 2.9f, 1.f}, -1}); g.emit(EvKind::Step, -1, kBinderei, "Ein Buch mit offenem Ende", "Balz Kettling hat die drei Seiten eingebunden. Auf dem Rücken steht noch kein Titel."); g.emit(EvKind::Sound, -1, kBinderei + kUp, "moebel"); }
}
void interacts(const Game& g, int pl, const ModAdd& add) {
	const V3 at = g.players[size_t(pl)].m.p; const auto& P = pulte(); for (size_t i = 0; i < P.size(); ++i) if (dist(at, P[i].p) < 4) add("archiv.lies" + std::to_string(P[i].satz), rest(g, P[i].satz) > kWachs ? "Satz nochmals lesen" : "Satz lesen", P[i].p + yawDir(P[i].yaw) * .7f + kUp * 1.1f, 2.4f, false, .7f, nullptr);
	for (const Seite& s : kSeiten) if (dist(at, s.p) < 5 && !g.f.has(s.id)) add(s.id, "Seite aufheben", s.p, 2.4f, false, .65f, nullptr);
}
bool use(Game& g, int pl, const std::string& id, V3, bool& ok) {
	const V3 at = g.players[size_t(pl)].m.p;
	if (id.rfind("archiv.lies", 0) == 0) { const int i = id.size() == 12 ? id[11] - '0' : -1; ok = false; if (i < 0 || i >= kSaetze) return true; for (const Pult& p : pulte()) ok |= p.satz == i && dist(at, p.p) < 5; if (!ok) return true;
		if (!g.authority) return true; const float r = rest(g, i); g.f.set(fakt(i), float(g.time + double(r > kWachs ? kSatzZeit - kWachs : kSatzZeit))); g.touchBoxes(); // steht sie schon, bleibt sie stehen und die Zeit beginnt neu
		g.emit(EvKind::Sound, -1, at + kUp, "zettel"); g.emit(EvKind::Toast, pl, at, saetze()[size_t(i)].text); if (!g.f.has("archiv.gelesen")) { g.f.set("archiv.gelesen", 1); g.emit(EvKind::Step, -1, at, "Geschriebene Brücken", "Was im Satz steht, steht jetzt auch über der Tinte. Nach zwei Minuten verblasst es, die Pulte drüben lesen in beide Richtungen."); } return true; }
	for (const Seite& s : kSeiten) if (id == s.id) { ok = !g.f.has(s.id) && dist(at, s.p) < 5; if (ok && g.authority) { g.f.set(s.id, 1); g.f.set("archiv.bitte", 1); const int n = seiten(g.f); g.emit(EvKind::Sound, -1, s.p, "zettel"); g.emit(EvKind::Effect, -1, s.p, "teil", "", 1); g.emit(EvKind::Step, -1, s.p, n == 1 ? "Eine lose Seite" : n == 2 ? "Zwei lose Seiten" : "Drei lose Seiten", s.text); if (n == 3) g.emit(EvKind::Toast, -1, s.p, "Bring die drei Seiten in die letzte Binderei."); } return true; }
	return false;
}

// ------------------------------------------------------------------ Balz Kettling, der letzte Buchbinder
std::vector<Spot> tag() { return {{5.5f, "archiv.tuer", Act::Look, {-1.2f, -.4f, 0}, kPi * .5f, true}, {7, "archiv.werkbank", Act::Work, {0, 0, 0}, -kPi * .5f, true}, {11.5f, "archiv.fenster", Act::Read, {0, 0, 0}, kPi * .5f, true}, {13, "archiv.werkbank", Act::Work, {-1.f, 0, 0}, -kPi * .5f, true}, {18, "archiv.tuer", Act::Stand, {1.4f, .2f, 0}, kPi * .4f, true}, {20, "archiv.fenster", Act::Read, {0, 0, 0}, kPi * .5f, true}, {23, "archiv.werkbank", Act::Work, {.4f, 0, 0}, -kPi * .5f, true}}; }
void aussehen(Look& l) { l.style = HairStyle::Messy; l.hair = hex(0xc8c2b4); l.beard = true; l.skin = hex(0xd8a888); l.coat = hex(0x33453c); l.lining = hex(0xc8b890); l.shirt = hex(0xe6dcc4); l.pants = hex(0x4a4038); l.boots = hex(0x35281f); l.trim = hex(0xb8934c); l.apron = true; l.cape = false; l.iris = 1; }
void held(HeroLook& l) { using S = Shape8; for (const auto& q : {std::pair{S::Alter, .85f}, {S::Muskeln, -.10f}, {S::Gewicht, .05f}, {S::Groesse, .30f}, {S::Schultern, -.20f}, {S::Nacken, -.2f}, {S::NaseLaenge, .45f}, {S::NaseHoecker, .35f}, {S::Wangenknochen, .4f}, {S::Haende, .35f}, {S::BrauenWulst, .3f}, {S::OhrGroesse, .3f}, {S::Mundwinkel, .1f}}) l.body[q.first] = q.second; l.body.skin = hex(0xd8a888); l.body.lip = hex(0xa87466); l.hairC.root = hex(0xa8a294); l.hairC.tip = hex(0xe0dace); }
bool rede(Facts& f, float hour, std::vector<DialogLine>& d) {
	const auto sag = [&](const char* t) { d.push_back({"Balz Kettling", t}); }; const auto erst = [&](const char* k) { const std::string q = std::string("gesagt.balz.") + k; if (f.has(q)) return false; f.set(q, 1); return true; }; const int n = seiten(f);
	if (erst("gruss")) { sag("Füsse abstreifen. Nicht wegen des Bodens, wegen der Tinte."); sag("Kettling, Balz. Buchbinder. Hier liegt jeder Satz, den je einer weggelegt hat, und ich bin der Einzige, der noch Faden hat."); sag("Wenn du übers Meer willst: Lies laut, was auf den Pulten steht. Dann steht es da. Zwei Minuten, länger hält kein Versprechen."); return true; }
	if (!f.has("archiv.buch") && n >= 3) { sag("Drei Seiten. Lass sehen. Fettfleck, Brot, offenes Ende. Ja, das sind sie."); sag("Ich habe das Buch vor neun Jahren geheftet und nie zugemacht. Man merkt ja, wenn etwas fehlt, man weiss nur nicht was."); sag("So. Leim muss trocknen. Nimm die Kiste neben dem Tisch, die hat ein Leser hiergelassen, der nicht mehr gelesen hat."); f.set("archiv.buch", 1); return true; }
	if (!f.has("archiv.buch") && !f.has("archiv.bitte") && erst("bitte")) { sag("Mir fehlen drei Seiten. Der letzte Sturm hat sie aus der Heftlade geholt, und ich laufe keinem Papier mehr nach."); sag("Eine habe ich auf dem grossen Folianten landen sehen. Eine flog hinaus auf die Inseln, zum zweiten Pult. Und eine Richtung Fass, ans Ufer."); f.set("archiv.bitte", 1); return true; }
	if (!f.has("archiv.buch") && n > 0 && erst(n == 1 ? "eins" : "zwei")) { sag(n == 1 ? "Das ist eine. Lies sie nicht zu Ende, sie hat kein Ende. Das kommt auf der dritten." : "Zwei. Die passen aneinander, siehst du? Brot und Meer. Da hat einer Hunger gehabt."); return true; }
	if (wardenBeaten(f, "zensor") && erst("zensor")) { sag("Im Saal ist es laut geworden. All die Wörter, die er gestrichen hat, reden jetzt durcheinander."); sag("Er hat auch bei mir einmal angefangen. Auf Seite vier. Ich habe das Buch einfach zugeklappt, mit ihm drin. Gehalten hat es nicht."); return true; }
	if (wardenBeaten(f, "tintenmaul") && erst("tinte")) { sag("Das Meer ist stiller. Ich habe eine Flasche davon abgefüllt. Für Notizen."); sag("Sie war nicht böse, die Alte. Sie hat nur alles behalten, was je einer hineingeschrieben hat. Davon wird jeder so."); return true; }
	static const char* const nacht[] = {"Nachts rascheln sie. Das sind die Letterlinge, die ordnen sich um. Meistens zu nichts Nettem.", "Mach die Kerze aus, wenn du gehst. Das hier ist die einzige Regel.", "Ich schlafe oben. Wenn der Bücherwurm kommt, poltert er zuerst gegen den dritten Band."};
	static const char* const tags[] = {"Wenn die Blätter auf dem Boden anfangen zu zittern, stell dich hinter ein Regal. Papier schneidet, wenn man es lässt.", "Der Bücherwurm frisst sich von hinten nach vorn. Darum kennt er immer nur das Ende.", "Die Wände hier? Sämtliche Protokolle eines Gemeinderats. Dreihundert Bände. Hält warm.", "Ein Loseblatt fliegt dir ins Gesicht und will gelesen werden. Tu es nicht. Es ist immer eine Rechnung.", "Auf der Galerie steht noch eine Kiste vom alten Bibliothekar. Er hat gesagt, er kommt gleich wieder.", "Schwarze Balken auf den Rücken heisst: Da war der Zensor. Er kommt immer zweimal."};
	static const char* const buch[] = {"Ich habe es nochmals gelesen. Das Ende fehlt immer noch. Es ist besser so.", "Auf den Rücken schreibe ich nichts. Wer es aus dem Regal zieht, soll sich wundern."};
	const int z = int(f.get("gesagt.balz.reihe")); f.set("gesagt.balz.reihe", float((z + 1) % 60)); if (f.has("archiv.buch") && z % 4 == 3) { sag(buch[size_t(z / 4) % std::size(buch)]); return true; } const bool nachts = hour > 21.5f || hour < 5.5f; sag(nachts ? nacht[size_t(z) % std::size(nacht)] : tags[size_t(z) % std::size(tags)]); return true;
}

// ------------------------------------------------------------------ Anzeige
void zeichen(Mesh& M, V3 o, V3 x, V3 y, float g, uint32_t h, Col c) { // ein geschriebenes Zeichen aus zwei bis vier Strichen, liegt in der Ebene x y
	const V3 n = norm(cross(x, y)); const V2 P[6] = {{0, 0}, {0, 1}, {.6f, 1}, {.6f, 0}, {.3f, .5f}, {.6f, .5f}}; const int m = 2 + int(h % 3u); int a = int(h >> 3) % 6; for (int i = 0; i < m; ++i) { int b = int(h >> (5 + 3 * i)) % 6; if (b == a) b = (b + 1) % 6; const V3 u = o + x * (P[a].x * g) + y * (P[a].y * g), v = o + x * (P[b].x * g) + y * (P[b].y * g), q = norm(cross(n, v - u)) * (g * .07f); vier(M, u - q, v - q, v + q, u + q, n, c, c); a = b; }
}
void bruecke(const Game& g, int i, Geo& out) { // jedes Wort ist eine Diele: dunkles Papier, die Schrift leuchtet, haengende Tinte an den Raendern
	const float r = rest(g, i); if (r <= 0) return; const float t = float(std::fmod(g.time, 600.)), warn = r < kBlass ? .55f + .45f * std::sin(t * mix(16.f, 6.f, r / kBlass)) : 1.f, matt = r < kBlass ? mix(.55f, 1.f, r / kBlass) : 1.f; Kit k(out, {}, 71); k.collide = false; Mesh& G = out[Mat::Glow]; const Col schrift = mix(hex(0x5a8cff), hex(0xdfe9ff), .35f) * (warn * matt), rand = kGold * (.9f * matt);
	for (int j = 0; j < woerter(i); ++j) { const Wort w = wort(i, j, r); if (w.k <= .01f) continue; const uint32_t h = uint32_t(hash2(i * 31 + j, j * 17, 8931) * 1e6f); const float s = w.k, hx = w.hx * s, br = 1.18f * s; const V3 p = w.p - kUp * ((1 - s) * .9f); const V3 x = rot(w.q, {1, 0, 0}), y = rot(w.q, {0, 1, 0}), z = rot(w.q, {0, 0, 1});
		k.box(Mat::Cloth, p + z * .07f, {hx, br, .05f}, hex(j & 1 ? 0x22263a : 0x2b2f45), .02f, w.q); k.box(Mat::Plaster, p - z * .02f, {hx * .97f, br * .98f, .04f}, kParchAlt * .8f, 0, w.q); for (float e : {-1.f, 1.f}) { k.box(Mat::Brass, p + y * (e * br) + z * .08f, {hx, .035f, .065f}, rand, .01f, w.q); if ((h >> (e > 0 ? 3 : 5)) & 1) k.path(Mat::Glass, {p + y * (e * br) + x * (hx * .3f), p + y * (e * (br + .03f)) - kUp * (.25f + .1f * float(h % 5)), p + y * (e * br) - kUp * (.5f + .22f * float(h % 4) + .05f * std::sin(t * 2 + float(j)))}, .035f, 5, kTinte * 2.f, .006f); }
		if (s > .6f) for (int c = 0; c < 5; ++c) zeichen(G, p + z * .125f + y * (br * (.72f - .36f * float(c))) - x * (hx * .55f), x, y * -1.f, .34f * s, uint32_t(hash2(int(h % 977u) + c, c * 7, 8933) * 4e6f), schrift); }
}
void geo(const Game& g, V3 eye, Geo& out) {
	const float t = float(std::fmod(g.time, 600.)); for (int i = 0; i < kSaetze; ++i) if (dist(mix(saetze()[size_t(i)].a, saetze()[size_t(i)].b, .5f), eye) < 95) bruecke(g, i, out);
	for (const Seite& s : kSeiten) if (!g.f.has(s.id) && dist(s.p, eye) < 60) { const V3 p = s.p + kUp * (.12f * std::sin(t * 1.4f + s.p.x)); blatt(out[Mat::Cloth], p - kUp * .28f, norm(kUp + yawDir(t * .5f) * .25f), yawDir(t * .7f), .46f, .62f, .14f * std::sin(t * 2.1f), kParch * 1.1f, 7, .5f); Kit k(out, {}, 5); k.collide = false; k.path(Mat::Glow, {p + yawDir(t * .7f) * .24f - kUp * .25f, p + yawDir(t * .7f) * .27f + kUp * .3f}, .010f, 4, hex(0xffe6b0)); }
	for (const Pult& q : pulte()) if (dist(q.p, eye) < 40) { const V3 o = q.p + yawDir(q.yaw) * .75f + kUp * (1.75f + .05f * std::sin(t * 1.3f + q.p.x)), x = yawDir(q.yaw - kPi * .5f); const bool an = rest(g, q.satz) > 0; for (int c = 0; c < 5; ++c) zeichen(out[Mat::Glow], o + x * (-.5f + .22f * float(c)) + kUp * (.04f * std::sin(t * 2 + float(c))), x, kUp, .15f, uint32_t(hash2(q.satz * 9 + c, 3, 8934) * 4e6f), an ? hex(0xffdf9a) : hex(0x7aa4ff)); } // ueber dem Pult schwebt der Anfang des Satzes
}
Burst papier(float s) { Burst b; b.look = Mote::Petal; b.c0 = Col{.93f, .87f, .74f, .95f}; b.c1 = Col{.85f, .78f, .62f, 0}; b.glow = .22f; b.size = .15f * s; b.sizeVar = .5f; b.life = 2.6f; b.spin = 4; b.curl = .7f; b.grav = .5f; b.drag = .5f; b.flags = kLit; b.wind = 0; return b; }
void buehne(StageCtx& c) {
	const Game& g = c.g; FxKit& f = c.fx; Rng& r = f.rng; const float a = archivSturm(g.time), t = float(std::fmod(g.time, 600.)); const V3 z = sturmDir(g.time); static float vor = 0; if (a < -.01f && vor >= -.01f) { f.play("ton.wirbel", c.eye - z * 18.f + kUp * 3.f, .5f, .5f); f.play("zettel", c.eye - z * 6.f, .8f, .7f); } if (a > .02f && vor <= .02f) { f.play("turm.boe", c.eye - z * 9.f + kUp * 2.f, 1.f, .8f); f.kick(.08f, z); } vor = a;
	const float s = schutz(g, c.eye); static float acc[4] = {};
	if (a > .02f) for (int i = 0; i < 12 && f.every(acc[0], 30 + 190 * a * (.25f + .75f * s), c.dt); ++i) { const V3 q = c.eye - z * r.range(2.f, 15.f) + V3{-z.y, z.x, 0} * r.range(-11.f, 11.f) + kUp * r.range(-1.6f, 5.f); Burst b = papier(r.f() < .2f ? 2.1f : 1.f); b.v0 = 10 * a; b.v1 = 17 * a; b.cone = .22f; b.life = 1.7f; b.drag = .1f; b.curl = 1.1f; b.spin = 9; f.burst(q, z, 1, b); if (i % 4 == 0) { Burst w = b; w.look = Mote::Streak; w.c0 = Col{1, .95f, .82f, .35f}; w.c1 = Col{1, .95f, .82f, 0}; w.size = .03f; w.stretch = .05f; w.curl = 0; w.flags = 0; w.life = .6f; f.burst(q, z, 1, w); } } // der Sturm: Seiten in Bahnen, dazwischen helle Schnitte
	else if (a < 0) { for (int i = 0; i < 3 && f.every(acc[0], 26 * -a, c.dt); ++i) { Burst b = papier(.8f); b.v0 = .4f; b.v1 = 1.8f; b.cone = .9f; f.burst(f.onGround(c.eye + V3{r.range(-9.f, 9.f), r.range(-9.f, 9.f), 0}, .1f), kUp - z * .4f, 1, b); } } // vorher heben sich die losen Blaetter und ziehen ihm entgegen
	if (f.every(acc[1], 5, c.dt)) { Burst b = papier(.75f); b.v0 = .1f; b.v1 = .5f; b.life = 5; b.cone = kPi; b.grav = .35f; b.drag = 1; f.burst(c.eye + V3{r.range(-13.f, 13.f), r.range(-13.f, 13.f), r.range(1.f, 8.f)}, kUp * -1.f, 1, b); } if (f.every(acc[2], 14, c.dt)) { Burst b; b.look = Mote::Dust; b.c0 = Col{1, .86f, .62f, .30f}; b.c1 = Col{1, .8f, .5f, 0}; b.glow = .5f; b.size = .025f; b.life = 4; b.v0 = .05f; b.v1 = .3f; b.cone = kPi; b.curl = .5f; b.wind = 0; f.burst(c.eye + V3{r.range(-8.f, 8.f), r.range(-8.f, 8.f), r.range(-1.5f, 4.f)}, kUp, 1, b); }
	for (int i = 0; i < 2 && f.every(acc[3], 8, c.dt); ++i) { const V3 q = c.eye + yawDir(r.range(0, kTau)) * r.range(4.f, 38.f); if (tinte::tinte(q.x, q.y) > -3) continue; const V3 w{q.x, q.y, kPegel + .03f}; if (r.f() < .55f) { f.ring(w, kUp, .1f, r.range(.8f, 2.2f), .10f, 1.8f, Col{.24f, .36f, .75f, .5f}, .7f, Paint::RingSoft); Burst b; b.look = Mote::Bubble; b.c0 = Col{.08f, .11f, .24f, .95f}; b.c1 = Col{.1f, .16f, .4f, 0}; b.glow = .1f; b.size = .12f; b.life = 1.2f; b.v0 = .3f; b.v1 = 1; b.wind = 0; f.burst(w, kUp, 3, b); } else { Burst b; b.look = Mote::Rune; b.c0 = Col{.45f, .62f, 1, .9f}; b.c1 = Col{.4f, .55f, 1, 0}; b.glow = 1.6f; b.size = .16f; b.life = 3; b.v0 = .3f; b.v1 = .8f; b.cone = .4f; b.curl = .4f; b.grav = -.1f; b.wind = 0; f.burst(w, kUp, 1, b); } } // aus der Tinte steigen Zeichen
	for (int i = 0; i < kSaetze; ++i) { const float q = rest(g, i); if (q <= 0) continue; const Satz& S = saetze()[size_t(i)]; const V3 m = mix(S.a, S.b, .5f); if (dist(m, c.eye) > 80) continue; const float alt = kSatzZeit - q; const int n = woerter(i); if (alt < kWachs) { const int j = int(alt / (kWachs - .4f) * float(n)), j0 = int((alt - c.dt) / (kWachs - .4f) * float(n)); if (j < n) { const V3 p = wort(i, j, q).p; f.lamp(p + kUp * .6f, hex(0x8ab0ff), 5, 1.4f); if (j != j0) { f.burst(p + kUp * .2f, kUp, 9, [&] { Burst b = papier(.7f); b.look = Mote::Rune; b.c0 = Col{.6f, .75f, 1, 1}; b.c1 = Col{.4f, .6f, 1, 0}; b.glow = 2; b.size = .14f; b.v0 = .6f; b.v1 = 2.4f; b.cone = 1.2f; b.life = 1.1f; b.flags = 0; return b; }()); f.ring(p + kUp * .16f, kUp, .3f, 1.7f, .1f, .35f, hex(0x9abcff), 1.4f, Paint::RingInk); f.play(j % 2 ? "klang.hoch" : "klang.mitte", p, .4f, .9f + .05f * float(j % 6)); } } }
		else f.lamp(m + kUp * 1.2f, hex(0x7aa0ff), 9, q < kBlass ? .35f + .25f * std::sin(t * 9) : .6f, 1); if (q < kWachs) { static float ab = 0; if (f.every(ab, 24, c.dt)) { Burst b; b.look = Mote::Ink; b.c0 = Col{.05f, .07f, .16f, .95f}; b.c1 = Col{.05f, .07f, .16f, 0}; b.size = .2f; b.life = 1; b.v0 = .2f; b.v1 = 1; b.grav = 7; b.flags = kLit; b.radius = .8f; f.burst(wort(i, int(r.range(0, float(n) - .01f)), q).p, -kUp, 2, b); } } }
}
void ton(const Game& g, V3 ear, const FernTon& set) {
	const float a = archivSturm(g.time), s = still(ear), t = float(std::fmod(g.time, 600.)); set(8, "durchzug", {0, 0, -9999}, .10f + .85f * std::max(a, 0.f) * (.3f + .7f * s) + .25f * std::max(-a, 0.f), .95f + .35f * std::max(a, 0.f)); set(9, "tiefe", {0, 0, -9999}, .26f, .7f + .05f * std::sin(t * .3f)); // Papierwind und das Atmen der Regale
	const float ufer = std::max(0.f, tinte::tinte(ear.x, ear.y)); if (ufer < 40) set(10, "grotte", {ear.x, ear.y, kPegel}, .85f * (1 - ufer / 40), .62f); set(12, "windharfe", kSeitenbaum + kUp * 16.f, .35f, .7f); if (dist(ear, kBinderei) < 30) set(13, "ofen", kBinderei + V3{-5.4f, -4.4f, .9f}, .55f, 1); if (dist(ear, kFass) < 45) set(14, "bach", kFass + V3{0, -6, 0}, .5f, .55f);
}
} // namespace
const FernLeben& archivLeben() {
	static const FernLeben l = [] { FernLeben L; L.f = Fern::Archiv; L.holz = hex(0x5a3a26); L.metall = hex(0xd0a848); L.person = "Balz Kettling"; L.hoehe = 1.04f; L.tag = tag; L.aussehen = aussehen; L.held = held; L.rede = rede; L.tick = tick; L.interacts = interacts; L.use = use; L.boxes = boxes; L.druck = druck; L.geo = geo; L.buehne = buehne; L.ton = ton; const auto p = [](float x, float y) { return kArchivMitte + V3{x, y, 0}; };
		L.reviere = {{p(-78, 4), 5, MobKind::Letterling, 3, 52}, {p(-104, -26), 5, MobKind::Loseblatt, 3, 53}, {p(-104, 60), 5, MobKind::Letterling, 3, 54}, {p(20, -48), 5, MobKind::Loseblatt, 3, 54}, {p(-34, -74), 5, MobKind::Buecherwurm, 2, 55}, {p(-62, -136), 6, MobKind::Letterling, 4, 56}, {p(66, 14), 5, MobKind::Buecherwurm, 2, 56}, {p(80, -118), 6, MobKind::Buecherwurm, 2, 57}, {p(38, -140), 5, MobKind::Loseblatt, 4, 57}}; for (FernRevier& R : L.reviere) fernwelt(Fern::Archiv)->grund(R.p.x, R.p.y, R.p.z);
		L.schaetze = {{"archiv.galerie", "Die Kiste des Bibliothekars", ort(-92.f, -14.6f, 7.62f), kPi * .5f, 53, "Darin ein Schlüsselbund und ein Zettel: «Bin gleich zurück.» Der Zettel ist sehr alt."}, {"archiv.lampe", "Die Kiste unter der Leselampe", inseln()[2].p + V3{2.6f, -3.2f, 0}, 2.2f, 56, "Wer so weit hinausliest, bekommt auch etwas. Das steht im Deckel, von Hand."}, {"archiv.erste", "Die Kiste der ersten Fassung", inseln()[4].p + V3{-2.4f, 2.6f, 0}, -.8f, 58, "Obenauf liegt eine Seite mit nur einem Wort. Es ist durchgestrichen, und darunter steht es noch einmal."}}; return L; }(); return l;
}
} // namespace aether
