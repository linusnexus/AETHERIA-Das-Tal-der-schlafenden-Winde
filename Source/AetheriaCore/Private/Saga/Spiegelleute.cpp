// Die fuenf von drueben: gleich gebaut wie ihre Geschwister im Tal, nur ordentlicher, kuehler und sehr hoeflich.
// Wo jemand ist, folgt allein aus den Fakten und der Uhr. So sieht jedes Geraet dasselbe, ohne dass etwas im Spielstand steht.
#include "Daten.h"
#include "Aether/Figure.h"
#include "Aether/Folk.h"
#include "Aether/Game.h"
#include "Aether/Hero.h"
#include "Aether/Layout.h"
#include "Aether/Region.h"

namespace aether {
using namespace layout;
const std::vector<MirrorFolk>& mirrorFolk() { static const std::vector<MirrorFolk> v = {{"Olin", "Nilo", 4, .72f}, {"Arim", "Mira", 3, .95f}, {"Anuy", "Yuna", 1, .97f}, {"Lerua", "Aurel", 2, 1.04f}, {"Ajnef", "Fenja", 5, .76f}}; return v; }
int mirrorIndex(const std::string& n) { const auto& M = mirrorFolk(); for (size_t i = 0; i < M.size(); ++i) if (n == M[i].name) return int(i); return -1; }
static std::string stepNow(const Facts& f) { const int i = sagaAt(f); return i < 0 ? "" : sagaSteps()[size_t(i)].id; }

int mirrorAt(const Facts& f, int i, int day, float hour) {
	if (!f.has("faden.ende")) return 0; const std::string z = stepNow(f); const bool drueben = f.has("szene.4.spiegel"), genaeht = f.has("szene.5.naht"), wach = hour > 6.4f && hour < 20.8f;
	if (z == "4.teller" || z == "5.naht") return 1; // zum Essen und zum letzten Stich kommen alle
	if (i == 0) { if (z == "4.links") return 1; if (!f.has("szene.4.links")) return 0; if (z == "4.olin") return 2; if (!f.has("szene.4.olin")) return wach ? 1 : 0; const int w = int(f.get("wahl.olin")); if (z == "5.laternen" && w != 2) return 1; return w == 1 ? (wach ? 1 : 0) : w == 3 ? (hour > 7 && hour < 18 ? 1 : 2) : 2; }
	if (genaeht && hour > 9 && hour < 17 && (day % 7 + 7) % 7 == i * 2 - 2) return 1; // danach kommt an vier Tagen der Woche jemand herueber
	return drueben || z == "4.spiegel" ? 2 : 0;
}
bool niloAway(const Facts& f) { return !f.has("szene.4.olin") && (f.has("szene.4.links") || stepNow(f) == "4.links") && sagaPortal("spiegel"); }

void mirrorPeople(Game& g) { const auto& M = mirrorFolk(); for (size_t i = 0; i < M.size(); ++i) { Npc n; n.name = M[i].name; n.height = M[i].h; n.style = uint8_t(kMirrorStyle + i); n.w.agile = true; n.m.p = {0, 0, -900}; g.npcs.push_back(std::move(n)); } }
static const char* node(const Game& g, V3 p) { const int n = g.world.nav.nearest(p); return n < 0 ? "" : g.world.nav.n[size_t(n)].id.c_str(); } // die Wegpunkte bleiben stehen, solange die Welt steht
static std::vector<Spot> hier(const Game& g, int i) { // Tag im Tal, an Stellen, die sonst frei sind
	struct T { float h; Act a; V3 p; float yaw; }; static const std::vector<T> t[] = {
		{{6.f, Act::Work, kHome + V3{1.2f, -6.4f, 0}, 1.2f}, {9.f, Act::Look, kSquare + V3{-5.4f, -.6f, 0}, .2f}, {12.f, Act::Talk, kHome + V3{1.2f, -6.4f, 0}, 1.2f}, {14.f, Act::Read, kSquare + V3{5.6f, 1.4f, 0}, 2.8f}, {18.f, Act::Look, kHome + V3{-1.8f, -6.8f, 0}, -1.2f}},
		{{6.f, Act::Read, kSquare + V3{-5.4f, -.6f, 0}, .2f}}, {{6.f, Act::Look, kSquare + V3{-1.f, 5.6f, 0}, 1.1f}}, {{6.f, Act::Look, kCarp + V3{6.2f, 1.6f, 0}, 3.f}}, {{6.f, Act::Play, kSquare + V3{5.2f, 2.8f, 0}, 2.8f}}};
	std::vector<Spot> s; for (const T& q : t[i]) s.push_back({q.h, node(g, q.p), q.a == Act::Play ? Act::Talk : q.a, q.p, q.yaw}); return s;
}
static std::vector<Spot> dort(const Game& g, int i) { // Tag drueben, im Kreis um die Mitte des gespiegelten Platzes
	const SagaPlace& p = *sagaPlace("spiegelplatz"); const V3 m = sagaSpot(g, p); auto at = [&](float a, float r) { return m + yawDir(p.yaw + a) * r; }; static const Act tun[] = {Act::Look, Act::Read, Act::Look, Act::Work, Act::Look}; std::vector<Spot> s;
	for (int k = 0; k < 4; ++k) { const float a = kTau * float(i) / 5 + (k % 2 ? .5f : 0.f), r = 3.4f + .7f * float((i + k) % 3); const V3 q = at(a, r); s.push_back({5.f + 5.f * float(k), node(g, q), k % 2 ? Act::Talk : tun[i], q, wrapPi(p.yaw + a + kPi)}); } return s;
}
void mirrorTick(Game& g) {
	const V3 there = sagaPlace("spiegelplatz")->there; const int near = sagaPortal("spiegel") ? g.world.nav.nearest(there) : -1; const bool steht = near >= 0 && dist(g.world.nav.n[size_t(near)].p, there) < 60; // der Ort entsteht vielleicht erst, wenn jemand kommt
	for (Npc& n : g.npcs) if (n.mirror() && n.style != kTurmWache) { const int i = n.style - kMirrorStyle; int w = mirrorAt(g.f, i, int(g.day), g.hour); if (w == 2 && !steht) w = 0; const std::string home = w == 1 ? "tal" : w == 2 ? "spiegel" : ""; if (home == n.home) continue; n.home = home; n.spot = -1; if (!w) { n.day.clear(); n.act = Act::Stand; n.m.p = {0, 0, -900}; continue; } n.day = w == 1 ? hier(g, i) : dort(g, i); if (!g.mod.saga.holds(n.name)) g.npcPlace(n); }
}

// ------------------------------------------------------------------ Aussehen: dieselben Leute in Silber und Wasser
static Col cool(Col c, float k) { const float l = c.r * .3f + c.g * .55f + c.b * .15f; Col o{mix(c.r, l * .92f + .05f, k), mix(c.g, l * .98f + .06f, k), mix(c.b, l * 1.08f + .09f, k), c.a}; return o; }
Look mirrorLook(int style) {
	Look l = npcLook(mirrorFolk()[size_t(style - kMirrorStyle)].style); l.seed += 5000; for (Col* c : {&l.coat, &l.lining, &l.shirt, &l.pants, &l.scarf, &l.trim}) *c = cool(*c, .8f); l.hair = cool(l.hair, .35f); if (l.style == HairStyle::Messy) l.style = HairStyle::Short; return l;
}
HeroLook mirrorHero(int style) {
	const int i = style - kMirrorStyle; HeroLook l = folkHero(mirrorFolk()[size_t(i)].style); static const char* const frisur[] = {"scheitel", "knoten", "halb", "scheitel", "pony"}; l.hair = frisur[i]; for (Col* c : {&l.hairC.root, &l.hairC.tip, &l.hairC.streak}) *c = cool(*c, .35f); const auto kind = l.body.kid; clampHero(l); l.body.kid = kind; /* clampHero kennt nur Erwachsene, Olin ist aber so klein wie Nilo */ return l;
}

// ------------------------------------------------------------------ Was sie sagen, wenn gerade nichts ansteht
bool mirrorTalk(Facts& f, const std::string& npc, std::vector<DialogLine>& d) {
	const int i = mirrorIndex(npc); if (i < 0) return false; static const char* const t[5][5] = {
		{"Verzeihung, stehe ich im Weg? Ich habe gemessen. Es sind anderthalb Schritte Platz.", "Nilo sagt, man darf hier Steine in den Bach werfen. Einfach so. Ich habe einen geworfen. Ich denke noch darüber nach.", "Bei euch wird das Brot weniger, wenn man davon isst. Das ist so ehrlich.", "Ich habe heute ein Loch in der Hose. Fenja sagt, das sei nichts Besonderes. Für mich schon.", "Wenn ich lache, zieht es links. Bei Nilo zieht es rechts. Zusammen sind wir ein ganzes Gesicht."},
		{"Guten Tag. Ich hätte einen Brief für Sie. Er ist noch leer, aber bereits zugestellt.", "Ihre Mira läuft. Ich gehe. Wir kommen gleichzeitig an, das wundert uns beide.", "Hier gibt es Umwege! Man hat mir gesagt, das seien Fehler. Ich finde sie ausgezeichnet.", "Ich habe zum ersten Mal Post bekommen. Es war eine Rechnung. Ich habe sie gerahmt.", "Bitte entschuldigen Sie meine Eile. Ich übe sie noch."},
		{"Ein Tuch, das am Abend noch da ist. Ich habe mich hineingesetzt und mich nicht mehr getraut aufzustehen.", "Yuna fühlt mit den Fingern, was ich mit den Augen nicht sehe. Wir haben beschlossen, dass das zusammen reicht.", "Ich habe einen Knoten gemacht. Er hält. Verzeihung, ich zeige ihn allen.", "Vorwärts weben ist wie eine Treppe hinuntergehen, ohne zu zählen.", "Man sagte mir, dies hier sei schief. Ich konnte nicht aufhören hinzusehen. Es war so lebendig."},
		{"Guter Winkel. Zweiundneunzig Grad. Ich bin ganz gerührt.", "Aurel hat mir einen Hobel geliehen. Es sind Späne herausgekommen. Richtige.", "Bei uns knarrt nichts. Ich habe heute dreimal auf Ihrer Treppe gestanden, nur deswegen.", "Ich habe ein Brett falsch abgesägt. Aurel hat genickt. Er sagt, jetzt sei ich Zimmermann.", "Er redet nicht viel, Ihr Aurel. Ich auch nicht. Es war ein langes, gutes Gespräch."},
		{"Hören Sie? Da ist etwas umgefallen! Und dort auch! Es ist herrlich hier.", "Ich habe eine Liste gemacht von allem, was klirrt. Darf ich an Ihre Flasche klopfen?", "Fenja hat mir einen Kreisel geschenkt. Er fällt am Schluss immer um. Immer! Darauf kann man sich verlassen.", "Ich habe mich gestern verspätet. Ich habe mich sehr gefreut und mich dann entschuldigt.", "Wenn etwas zerbricht, sagt man hier «Scherben bringen Glück». Ich habe schon elf Tassen Glück."}};
	const std::string k = std::string("gesagt.spiegel.") + npc; const int n = int(f.get(k)); f.set(k, float((n + 1) % 5)); d.push_back({npc, t[i][n % 5]}); return true;
}
} // namespace aether
