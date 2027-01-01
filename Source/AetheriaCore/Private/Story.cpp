// Auftakt der grossen Geschichte. Fakten: glocke.4, glocke.5 (gehoert), zeichen (Yuna hat erzaehlt), himmel.offen, umbrael.offen (Wege frei),
// lied (Toene der laufenden Runde), lied.runde (geschaffte Runden), himmel.betreten, umbrael.betreten.
#include "Aether/Tale.h"
#include "Aether/Boss.h"
#include "Aether/Game.h"
#include "Aether/Hollow.h"
#include "Aether/Karte.h"
#include "Aether/Isles.h"
#include "Arch.h"

namespace aether {
using namespace layout;
static const V3 kUp{0, 0, 1};

float answerOpen(float t) { return smooth(kAnswer.open0, kAnswer.open1, t); }
float riseGrow(float t) { const float x = sat((t - kRise.water) / (kRise.done - kRise.water)); return x * x * (3 - 2 * x); }
V3 sealFront() { return kSeal + yawDir(kSealYaw) * 1.25f; }
V3 sealEye() { return kSeal + yawDir(kSealYaw) * .30f + yawDir(kSealYaw + kPi * .5f) * .52f + V3{0, 0, .46f}; }

// ------------------------------------------------------------------ Das alte Zeichen
const std::vector<std::vector<V2>>& oldSign() {
	static const std::vector<std::vector<V2>> s = [] {
		std::vector<std::vector<V2>> o; auto arc = [&](float r, float a0, float a1, int n, V2 c = {}) { std::vector<V2> l; for (int i = 0; i <= n; ++i) { const float a = mix(a0, a1, float(i) / float(n)); l.push_back({c.x + std::cos(a) * r, c.y + std::sin(a) * r}); } o.push_back(l); };
		arc(.27f, 0, kTau, 28); arc(.62f, rad(28), rad(152), 18); arc(.62f, rad(208), rad(332), 18); o.push_back({{0, -1}, {0, -.27f}}); o.push_back({{0, .27f}, {0, 1}}); // Tal, Himmel, Tiefe, Faden
		for (float e : {-1.f, 1.f}) o.push_back({{0, e}, {.075f, e * 1.09f}, {0, e * 1.18f}, {-.075f, e * 1.09f}, {0, e}}); return o;
	}(); return s;
}
void signOn(Mesh& M, const Xf& at, V3 right, V3 up, float size, float w, float lift, Col c) {
	const V3 n = norm(cross(right, up)); for (const auto& l : oldSign()) { const uint32_t o = uint32_t(M.v.size()); const size_t N = l.size(); const bool loop = len(l.front() - l.back()) < 1e-3f; for (size_t i = 0; i < N; ++i) {
		const V2 a = l[i ? i - 1 : loop ? N - 2 : 0], b = l[i + 1 < N ? i + 1 : loop ? 1 : N - 1]; const V2 d = (b - a) * (1 / std::max(1e-4f, len(b - a))), s{-d.y, d.x}; for (float e : {-1.f, 1.f}) { const V2 q = l[i] * size + s * (e * w * .5f); M.add({at.at(right * q.x + up * q.y + n * lift), at.dir(n), e * .5f + .5f, float(i) / float(N), c}); } }
		for (uint32_t i = 0; i + 1 < uint32_t(N); ++i) { const uint32_t q = o + i * 2; if (lift >= 0) M.quad(q, q + 2, q + 3, q + 1); else M.quad(q, q + 1, q + 3, q + 2); } }
}

// ------------------------------------------------------------------ Orte
int songNote(uint32_t seed, int i) { // nie dreimal derselbe Ton, und die ersten drei klingen nie alle gleich
	int a = -1, b = -1, q = 0; for (int k = 0; k <= i; ++k) { q = int(hash2(int(seed % 9973u) + k * 31, 417 + k) * 3) % 3; if (q == a && (a == b || k == 2)) q = (q + 1) % 3; b = a; a = q; } return q;
}
static V3 gateAlong() { return norm(V3{-.12f, 1, 0}); }
V3 songCrystal(int i, float* h) { static const float x[3] = {-1.15f, .02f, 1.0f}, y[3] = {1.05f, 1.45f, 1.35f}, L[3] = {2.2f, 1.6f, 1.12f}; const V3 al = gateAlong(), side{al.y, -al.x, 0}; if (h) *h = L[i]; return kCrystalGate + side * x[i] - al * y[i] - V3{0, 0, .1f}; }
Col songColor(int i) { static const Col c[3] = {hex(0x4a62ff), hex(0xff6fcf), hex(0xffcf78)}; return c[std::clamp(i, 0, 2)]; }

static Xf gateSlab() { const V3 al = gateAlong(), side{al.y, -al.x, 0}; return {kCrystalGate - side * 1.95f - al * 2.05f + V3{0, 0, .62f}, qYaw(yawOf(-al) + .35f) * qPitch(-.12f)}; } // kleine Platte neben der Sperre
// Der Siegelstein steht von Anfang an am Ufer: eine Platte aus blassem Stein, das Zeichen mit Messing ausgelegt, davor eine Oese fuer eine Schnur
bool storySite(float x, float y, float m) { return len(V2{x - kSeal.x, y - kSeal.y}) < 2.2f + m; }
void buildStory(World& w) {
	Geo& g = w.geo("siegel"); const Quat q = qYaw(kSealYaw); Kit k(g, {kSeal, q}, 1201); const Col pale = hex(0xd2cabb); // derselbe helle Stein wie der Tempel in Elysara
	for (int i = 0; i < 13; ++i) { const float a = kTau * float(i) / 13 + .2f, r = 1.55f + .25f * float(i % 3); const V3 p{std::cos(a) * r + .5f, std::sin(a) * r, 0}; const V3 W = k.xf.at(p); const float gz = w.terrain.height(W.x, W.y) - kSeal.z; k.box(Mat::Marble, {p.x, p.y, gz - .06f}, {.34f + .08f * float(i % 2), .26f, .09f}, k.vary(pale, .1f), .03f, qYaw(a)); }
	k.box(Mat::Marble, {.55f, 0, -.09f}, {.95f, .78f, .13f}, k.vary(pale, .06f), .04f); k.box(Mat::Marble, {0, 0, .10f}, {.42f, 1.02f, .30f}, k.vary(pale, .05f), .06f);
	const V3 T{-.03f, 0, 1.55f}; const Quat lean = qPitch(-.035f); // die Platte: unten breit, oben gerundet
	{ const int N = 14; std::vector<V2> e{{-.86f, -1.25f}, {.86f, -1.25f}, {.90f, .55f}}; for (int i = 1; i < N; ++i) { const float a = kPi * float(i) / N; e.push_back({std::cos(a) * .90f, .55f + std::sin(a) * .74f}); } e.push_back({-.90f, .55f}); const float H = .19f; const V3 mid{0, 0, 0}; auto P = [&](V2 v, float x) { return T + rot(lean, V3{x, v.x, v.y}); };
		for (size_t i = 0; i < e.size(); ++i) { const V2 a = e[i], b = e[(i + 1) % e.size()], ia = a * .955f, ib = b * .955f; const Col c = k.vary(pale, .03f); k.triFace(Mat::Marble, P({0, 0}, H), P(ia, H), P(ib, H), c); k.quad(Mat::Marble, P(ia, H), P(a, H - .05f), P(b, H - .05f), P(ib, H), c); k.quad(Mat::Marble, P(a, H - .05f), P(a, -H), P(b, -H), P(b, H - .05f), c); k.triFace(Mat::Marble, P({0, 0}, -H), P(b, -H), P(a, -H), c); } (void)mid; k.colBox(T, {H, .88f, 1.27f}, Mat::Marble, lean); }
	{ Mesh& B = g[Mat::Brass]; signOn(B, k.xf * Xf{T + rot(lean, V3{.19f, 0, -.05f}), lean}, {0, 1, 0}, kUp, .72f, .050f, .010f, hex(0xe8b85a)); }
	{ const bool c0 = k.collide; k.collide = false; const V3 e = k.xf.toLocal(sealEye()); std::vector<V3> p; for (int i = 0; i <= 16; ++i) { const float a = kTau * float(i) / 16; p.push_back(e + V3{0, std::cos(a) * .075f, std::sin(a) * .075f}); } k.path(Mat::Iron, p, .014f, 6, hex(0x4a423c)); k.tube(Mat::Iron, e - V3{.16f, 0, 0}, e, .02f, .02f, 6, hex(0x4a423c)); // Moospolster am Fuss
		for (int i = 0; i < 9; ++i) { const float y = k.rng.range(-.95f, .95f); k.sphere(Mat::Rock, {.40f + k.rng.range(-.04f, .05f), y, .06f + k.rng.range(0, .12f)}, {.07f, .15f, .05f}, 8, Col{0, 0, 0, 1}); } k.collide = c0; }
	rock(k, {-.7f, 1.35f, .05f}, {.62f, .5f, .55f}, 1203); rock(k, {-.5f, -1.5f, -.02f}, {.5f, .62f, .42f}, 1204); w.lights.push_back({kSeal + yawDir(kSealYaw) * .9f + V3{0, 0, 1.6f}, hex(0xffd890), 5.f, .35f, true});
	{ Kit s(w.geo("tiefe.zeichen"), gateSlab(), 1207); s.box(Mat::Marble, {0, 0, -.02f}, {.07f, .40f, .62f}, hex(0x8f88a4), .035f); s.box(Mat::Marble, {-.02f, 0, -.66f}, {.16f, .52f, .10f}, hex(0x7f7892), .03f); }
	Arch A{w}; w.nav.add("siegel", sealFront() + yawDir(kSealYaw) * .35f); w.nav.link("siegel", "seesteg.a"); A.place("siegelstein", "Siegelstein am Bergsee", "", PlaceKind::Landmark, sealFront(), 0, "siegel");
}

// Was mit der Geschichte dazukommt: leuchtende Einlage im Stein, die singenden Kristalle vor der Sperre
void storyWorks(World& w, const Facts& f, Kit& k) {
	if (f.has("himmel.offen")) { const Xf s{kSeal, qYaw(kSealYaw)}; const Quat lean = qPitch(-.035f); signOn(k.g[Mat::Glow], s * Xf{V3{-.03f, 0, 1.55f} + rot(lean, V3{.19f, 0, -.05f}), lean}, {0, 1, 0}, kUp, .72f, .030f, .016f, hex(0xffcf78)); w.lights.push_back({kSeal + yawDir(kSealYaw) * .8f + V3{0, 0, 1.6f}, hex(0xffcf78), 6.f, .9f, false}); }
	const bool open = f.has("umbrael.offen"), lit = f.has("glocke.5"); for (int i = 0; i < 3; ++i) { if (open && i == 1) continue; /* der mittlere zerspringt mit der Sperre */ float h; const V3 p = songCrystal(i, &h); Col c = lit || open ? songColor(i) : mix(songColor(i), hex(0x4a4660), .55f); c.a = open ? .8f : lit ? .75f : .16f; const V3 out = norm(flat(p - kCrystalGate) + gateAlong() * .6f, {1, 0, 0}); crystal(k, p, norm(kUp + out * .10f), h, .20f + .055f * h, c); for (int j = 0; j < 3; ++j) { const float a = 2.1f * float(j) + float(i); crystal(k, p + yawDir(a) * .30f, norm(kUp + yawDir(a) * .5f), h * (.26f + .05f * float(j)), .07f, c); } }
	{ const Xf s = gateSlab(); signOn(k.g[lit ? Mat::Glow : Mat::Brass], s, {0, 1, 0}, kUp, .36f, .024f, .075f, lit ? hex(0xb98aff) : hex(0x8f6f3c)); if (lit) w.lights.push_back({s.at({.6f, 0, .1f}), hex(0xa070ff), 3.f, .35f, false}); }
}

// ------------------------------------------------------------------ Regeln
void Game::tickStory(float dt) {
	StoryState& S = story; const float a0 = S.answer, r0 = S.rise; auto hit = [](float o, float n, float x) { return o < x && n >= x; };
	S.answer = std::min(S.answer + dt, 1e3f); S.rise = std::min(S.rise + dt, 1e3f); S.gate = std::min(S.gate + dt, 1e3f); for (float& q : S.ring) q = std::min(q + dt, 9.f); if (!authority) return;
	// Die Antwort: nach dem Himmelsband, sobald jemand draussen im Tal einen Moment Ruhe hat. Bricht das Spiel mittendrin ab, beginnt sie neu.
	if (f.has("himmelsband") && !f.has("glocke.5") && !S.answering() && band.t > kAnswerAfterBand) {
		bool out = false; for (const Player& p : players) out |= p.used && realmAt(p.m.p) == Realm::Valley && p.m.p.z > 0 && p.fight.down <= 0 && world.shelter(p.m.p + V3{0, 0, 1.2f}) < .6f; S.quiet = out ? S.quiet + dt : std::max(0.f, S.quiet - dt);
		if (S.quiet > kAnswerQuiet) { S.quiet = 0; S.answer = 0; if (weather == Weather::Rain || rain > .1f) { weather = Weather::Cloudy; weatherT = 60; f.set("wetter.regenfolgt", 0); } emit(EvKind::Effect, -1, kSquare, "antwort"); }
	}
	if (hit(a0, S.answer, kAnswer.fourth)) f.set("glocke.4", 1); if (hit(a0, S.answer, kAnswer.fifth)) f.set("glocke.5", 1);
	if (hit(a0, S.answer, kAnswer.title)) emit(EvKind::Step, -1, kSquare, "Zwei fremde Glocken", "Eine antwortet aus dem Himmel, eine tief aus dem Fels. Yuna hat etwas gefunden.");
	if (hit(r0, S.rise, kRise.done)) { f.set("himmel.offen", 1); emit(EvKind::Step, -1, kSeal, "Der Himmelsstrom", "Das Wasser steigt zu den Inseln. Spring über die Trittsteine hinein und lass dich tragen."); }
	for (const Player& p : players) if (p.used && p.m.grounded()) { const int blatt = mapSheet(p.m.p); /* Turm, Risse und ferne Welten liegen auch hoch oben und tief unten, sind aber weder Elysara noch Umbrael */ if (blatt == 1 && p.m.p.z > 280 && !f.has("himmel.betreten")) { f.set("himmel.betreten", 1); emit(EvKind::Step, -1, p.m.p, "Elysara", "Das Reich über den Wolken. Irgendwo hier hat die vierte Glocke geläutet."); } if (blatt == 2 && p.m.p.z < -300 && !f.has("umbrael.betreten")) { f.set("umbrael.betreten", 1); emit(EvKind::Step, -1, p.m.p, "Umbrael", "Das Reich unter dem Stein. Hier unten hat die fünfte Glocke geläutet. Hinter dem Rosenfeld liegt ein Thron, und jemand träumt noch davon."); } }
	// Kristalle: solange niemand spielt, singen sie ihr Lied vor
	if (!f.has("glocke.5") || f.has("umbrael.offen")) { S.play = -1; return; } bool near_ = false; for (const Player& p : players) near_ |= p.used && dist(p.m.p, kCrystalGate) < 9.5f; if (!near_) { S.play = -1; S.beat = 1.2f; if (f.has("lied")) f.set("lied", 0); return; }
	const int n = f.has("lied.runde") ? kSongLen : kSongFirst; S.beat -= dt; if (S.beat > 0) return; if (S.play < 0) { S.play = 0; f.set("lied", 0); } const int c = songNote(seed, S.play); emit(EvKind::Effect, -1, songCrystal(c), "lied", "vor", float(c)); storyRing(events.back()); S.beat = kSongBeat; if (++S.play >= n) { S.play = -1; S.beat = kSongRest; }
}
void Game::storyInteracts(int pl, const AddFn& add) const {
	const V3 pp = players[size_t(pl)].m.p; if (dist(pp, kSeal) < 6) {
		const V3 at = kSeal + yawDir(kSealYaw) * .45f + V3{0, 0, 1.15f}; if (f.has("himmel.offen") || story.rising()) {} else if (f.has("zeichen")) add("siegel.drachen", "Yunas Drachen am Stein steigen lassen", at, 1.8f, false, .9f, nullptr); else add("siegel.stein", "Stein ansehen", at, 1.8f, false, .1f, nullptr); }
	if (f.has("glocke.5") && !f.has("umbrael.offen") && dist(pp, kCrystalGate) < 6) { static const char* const id[3] = {"lied.0", "lied.1", "lied.2"}; static const char* const nm[3] = {"Tiefen Kristall anschlagen", "Mittleren Kristall anschlagen", "Hohen Kristall anschlagen"}; for (int i = 0; i < 3; ++i) add(id[i], nm[i], songCrystal(i) + V3{0, 0, .95f} - gateAlong() * .25f, 1.5f, false, .5f, nullptr); }
	else if (!f.has("glocke.5") && dist(pp, kCrystalGate) < 5) add("kristall.stumm", "Kristalle ansehen", kCrystalGate - gateAlong() * 1.3f + V3{0, 0, 1.1f}, 1.7f, false, -.1f, nullptr);
}
bool Game::storyUse(int pl, const std::string& id, V3 at, bool& ok) {
	Player& P = players[size_t(pl)]; if (id == "kristall.stumm") { emit(EvKind::Dialog, pl, at, "", "Dunkle Kristalle versperren den Gang. Legt man das Ohr daran, summt es, sehr weit unten."); return ok = true; }
	if (id == "siegel.stein") { emit(EvKind::Dialog, pl, at, "", f.has("glocke.5") ? "Ein Ring, darüber ein Bogen, darunter ein Bogen, und ein Faden durch alle drei. Das Messing ist warm. Yuna kennt jedes Muster im Tal." : "Ein Ring, zwei Bögen, ein Faden hindurch. Daneben eine Öse, blank gerieben, als hätte hier lange eine Schnur gezogen."); return ok = true; }
	if (id == "siegel.drachen") { story.rise = 0; story.who = pl; P.m.yaw = wrapPi(kSealYaw + kPi); emit(EvKind::Effect, -1, kSeal, "siegel", std::to_string(pl)); return ok = true; }
	if (id.rfind("lied.", 0) != 0 || id.size() != 6) return false; const int i = std::clamp(id[5] - '0', 0, 2), n = f.has("lied.runde") ? kSongLen : kSongFirst; StoryState& S = story; if (S.play >= 0) f.set("lied", 0); S.play = -1; const int k = int(f.get("lied")); const bool good = i == songNote(seed, k);
	emit(EvKind::Effect, -1, songCrystal(i), "lied", good ? "gut" : "falsch", float(i)); storyRing(events.back()); ok = true; if (!good) { f.set("lied", 0); S.beat = 1.9f; return true; } S.beat = 6.f; if (k + 1 < n) { f.set("lied", float(k + 1)); return true; } f.set("lied", 0);
	if (n == kSongFirst) { f.set("lied.runde", 1); S.beat = 2.2f; emit(EvKind::Toast, -1, at, "Die Kristalle nehmen dein Lied auf. Es geht noch weiter."); return true; }
	f.set("umbrael.offen", 1); S.gate = 0; emit(EvKind::Effect, -1, kCrystalGate + V3{0, 0, 1.8f}, "sperre"); emit(EvKind::Step, -1, kCrystalGate, "Der Weg in die Tiefe", "Hinter den Kristallen fällt ein Schlund ab. Ein warmer Wind steigt herauf, der Gleiter wird ihn mögen."); return true;
}
bool Game::storyEcho(int pl, V3 p) { // der Echoblick laesst die Kristalle sofort vorsingen
	if (!f.has("glocke.5") || f.has("umbrael.offen") || dist(p, kCrystalGate) > 9.5f) return false; story.play = -1; story.beat = .7f; emit(EvKind::Toast, pl, kCrystalGate, "Hör zu, dann schlag die Kristalle in derselben Reihenfolge an."); return true;
}
void Game::storyFeel(const GameEvent& e) { // jeder Rechner spielt die Szenen mit eigener Uhr
	if (e.a == "antwort") story.answer = 0; else if (e.a == "siegel") { story.rise = 0; story.who = std::atoi(e.b.c_str()); } else if (e.a == "sperre") story.gate = 0; else if (e.a == "baum") grove.t = 0; else storyRing(e);
}
void Game::storyRing(const GameEvent& e) { if (e.a == "lied") { const int i = std::clamp(int(e.k), 0, 2); story.ring[i] = 0; story.dull[i] = e.b == "falsch"; } }

float Game::skyOpen() const { if (story.rising() && !f.has("himmel.offen")) return 1 + riseGrow(story.rise); if (f.has("himmel.offen")) return 2 + (f.has("garten.blueht") ? 1.f : grove.waking() ? wakeBloom(grove.t) : 0.f); if (f.has("glocke.5")) return 1; return story.answering() ? answerOpen(story.answer) : 0.f; }

// Yunas Drachen nach den fuenf Glocken: erst in der Weberei, dann am Siegelstein, zuletzt hoch ueber dem Himmelsquell
bool Game::kiteTale() const { return kiteT < 0 && f.has("drachen.gestiegen") && (f.has("glocke.5") || f.has("himmel.offen")); }
Xf Game::kiteTalePose() const {
	const float t = float(std::fmod(time, 3600.)), sw = .10f * std::sin(t * 1.3f), ro = .16f * std::sin(t * 2.1f + 1);
	const V3 top = kSkyWell + V3{5.f, -4.f, 27.f} + V3{std::sin(t * .31f) * 1.6f, std::sin(t * .23f + 1) * 1.6f, std::sin(t * .47f) * .7f}; const Quat up = qYaw(-2.3f + sw) * qPitch(-.85f + .5f * ro) * qRoll(ro);
	if (story.rising()) { const float s = story.rise; const V3 hand = sealFront() + V3{0, 0, 1.45f}, over{kLake.x, kLake.y, 0}; const float lift = smooth(.35f, kRise.tie + .6f, s); if (s < kRise.tie) return {hand + V3{0, 0, 1.9f * lift} + yawDir(kSealYaw + kPi) * (.6f * lift), qYaw(kSealYaw + kPi + sw) * qPitch(-.5f - .5f * lift) * qRoll(ro)};
		const V3 a = hand + V3{0, 0, 1.9f} + yawDir(kSealYaw + kPi) * .6f; const float u = sat((s - kRise.tie) / (kRise.done - .5f - kRise.tie)), e = u * u * (3 - 2 * u), an = -2.3f + u * 9.f, r = mix(14.f, 5.f, e); const V3 c = V3{over.x, over.y, mix(a.z, top.z, e)} + yawDir(an) * r; const V3 p = mix(a, c, smooth(0, .22f, u)); return {mix(p, top, smooth(.82f, 1, u)), slerp(qYaw(an + kPi * .5f) * qPitch(-1.0f) * qRoll(ro * 1.6f), up, smooth(.8f, 1, u))}; }
	if (f.has("himmel.offen")) return {top, up};
	return {kMill + V3{1.05f, -3.60f, kMillF2 + 1.70f}, qYaw(-kPi * .5f) * Quat::axis({0, 1, 0}, -kPi * .5f)}; // haengt an der Wand der Webstube, das Zeichen zum Raum
}

// ------------------------------------------------------------------ Tagebuch und Gespraeche
QuestStep storyStep(const Facts& f) {
	if (!f.has("glocke.5")) return {"antwort", "Etwas klingt nach", "Die drei Glocken sind verstummt, die Luft nicht. Bleib einen Moment draussen und hör hin.", kSquare};
	const V3 yuna = kMill + V3{.8f, -.4f, kMillF2}; if (!f.has("zeichen")) return {"zeichen", "Zwei fremde Glocken", "Eine antwortete aus dem Himmel, eine aus der Tiefe. Sprich mit Yuna, der Drachen ist zu ihr zurückgekommen.", yuna};
	const bool up = f.has("himmel.offen"), down = f.has("umbrael.offen"); static const char* const sky = "Lass Yunas Drachen am Siegelstein beim Bergsee steigen. Er kennt den Weg nach oben."; static const char* const deep = "Hinter dem Wasserfall singen Kristalle. Hör zu und schlag sie in derselben Reihenfolge an.";
	if (up && !f.has("himmel.betreten")) return {"hinauf", "Hinauf nach Elysara", "Spring über die Trittsteine in den Himmelsstrom. Er trägt dich bis zu den Inseln.", kSkyWell + V3{0, 0, 4}};
	if (down && !f.has("umbrael.betreten")) return {"hinab", "Hinab nach Umbrael", "Hinter den Kristallen beginnt der Schlund. Spring, und öffne den Gleiter erst, wenn du unten Licht siehst.", kLanding};
	if (const QuestStep q = groveStep(f); *q.id) return q;
	if (!up && !down) return {"wahl", "Himmel oder Tiefe", "Am Bergsee steht ein Stein mit dem Zeichen, hinter dem Wasserfall singen Kristalle. Du entscheidest, wem du zuerst antwortest.", sealFront()};
	if (!up) return {"himmel", "Der Ruf aus dem Himmel", sky, sealFront()}; if (!down) return {"tiefe", "Der Ruf aus der Tiefe", deep, kCrystalGate - gateAlong() * 2.2f}; return taleStep(f);
}
bool storyTalk(Facts& f, const std::string& npc, std::vector<DialogLine>& d) {
	if (!f.has("glocke.5")) return false; auto say = [&](const char* t) { d.push_back({npc, t}); }; auto once = [&](const char* k) { const std::string key = std::string("gesagt.") + k; if (f.has(key)) return false; f.set(key, 1); return true; };
	if (npc == "Yuna") {
		if (!f.has("zeichen")) { f.set("zeichen", 1); f.set("yuna.getroffen", 1); say("Vier. Ich habe vier gezählt. Und die fünfte kam durch die Fusssohlen."); say("Der Drachen lag heute auf dem Balkon, ohne Schnur, ohne einen Kratzer. Schau auf das Tuch: ein Ring, zwei Bögen, ein Faden. Das habe ich nicht gewebt."); say("Meine Grossmutter sang davon. Elysara über den Wolken, Umbrael unter dem Stein, und unser Tal dazwischen wie der Schuss zwischen den Kettfäden. Eines Morgens waren beide fort."); say("Dasselbe Zeichen steht auf dem Stein am Bergsee. Nimm den Drachen mit. Ich glaube, er will nach Hause."); return true; }
		if (once("yuna.reiche")) { say("Im Lied gibt es eine Zeile, die niemand mehr mitsingt. «Und wer den Faden schnitt, der webte ihn auch.»"); say("Als Kind dachte ich, meine Grossmutter hätte sich versungen."); return true; }
		if (f.has("himmel.betreten") && once("yuna.elysara")) { say("Weisser Stein, und Gras wie Silber? Und niemand dort?"); say("Dann hat jemand anderes die Glocke geläutet. Oder sie läutet von selbst. Ich weiss nicht, was mir lieber wäre."); return true; }
		if (f.has("garten.linse") && !f.has("garten.blueht") && once("yuna.linse")) { say("Eine Linse, sagst du. Meine Grossmutter nannte sie «das Auge, das den Morgen festhält»."); say("Im Lied wandert das Licht dreimal weiter, von Hand zu Hand. Vielleicht waren es gar keine Hände."); return true; }
		if (f.has("garten.blueht") && once("yuna.bluete")) { say("Heute Nacht hat etwas geläutet, ganz weich. Ich stand auf dem Balkon und roch Lindenblüten. Hier wächst keine Linde."); say("Die Gärtner haben ihn also nur schlafen gelegt. Man legt nichts schlafen, zu dem man nicht zurückkommen will."); return true; }
		if (f.has("umbrael.betreten") && once("yuna.umbrael")) { say("Du riechst nach Regen, der nie gefallen ist."); say("Leuchtende Bäume unter unseren Füssen. Und ich weiche hier oben Flachs ein."); return true; }
	}
	else if (npc == "Aurel") {
		if (once("aurel.antwort")) { say("Inseln. Über meinem Dach. Ohne einen einzigen Balken darunter."); say("Ich habe die Dachlatten nachgezählt, nur zur Sicherheit. Es sind noch alle da."); return true; }
		if (f.has("himmel.offen") && once("aurel.strom")) { say("Wasser läuft bergab. Das war bis heute das Einzige, worauf ich mich verlassen habe."); return true; }
		if (f.has("garten.blueht") && once("aurel.bluete")) { say("Eine Brücke aus Blütenblättern. Ohne Geländer, ohne Widerlager. Und sie hält?"); say("Sag mir bitte nicht, wie viele Nägel drin sind. Ich will heute noch schlafen."); return true; }
		if (f.has("umbrael.offen") && once("aurel.schlund")) { say("Ein Loch bis unter die Welt, gleich hinter der Rinne. Und ich habe mich über zwei lose Bohlen aufgeregt."); return true; }
	}
	else if (npc == "Mira") {
		if (once("mira.antwort")) { say("Hast du gesehen, wie die Wolken zur Seite gegangen sind? Wie Leute, die jemandem Platz machen."); say("Meine Mutter stellte immer zwei Teller zu viel auf den Tisch. «Für oben und unten.» Ich dachte, sie könne nicht zählen."); return true; }
		if (f.has("garten.blueht") && once("mira.bluete")) { say("Zwischen den Inseln hängen seit gestern helle Bögen, wie Stege aus Morgenlicht. Die Leute bleiben auf der Strasse stehen und vergessen ihre Einkäufe."); say("Wenn da oben noch ein Blatt übrig ist: Ich hätte einen Tisch, dem es stehen würde."); return true; }
		if (f.has("himmel.offen") && once("mira.strom")) { say("Nimm Brot mit. Ich weiss nicht, was die da oben essen, aber Wolken machen bestimmt nicht satt."); return true; }
	}
	else if (npc == "Nilo") {
		if (once("nilo.antwort")) { say("Da oben sind BERGE! Umgekehrte!"); say("Wenn da jemand wohnt, sieht er uns dann beim Zähneputzen zu?"); return true; }
		if (f.has("garten.blueht") && once("nilo.bluete")) { say("Warst DU das mit dem Licht? Es ist von unten nach oben gewachsen! Ich hab auf dem Dach gezählt, bis neun!"); say("Das mit dem Dach sagst du bitte nicht weiter."); return true; }
		if (f.has("himmel.offen") && once("nilo.strom")) { say("Yunas Drachen steht jetzt höher als alle Drachen der Welt. Ich hab ihm gewinkt."); return true; }
	}
	else if (npc == "Fenja") {
		if (once("fenja.antwort")) { say("Die tiefe Glocke hat die Webkämme zum Zittern gebracht. Alle gleichzeitig."); say("Hinter dem Wasserfall leuchtet es seither. Violett. Ich war nicht dort. Ich schwöre."); return true; }
		if (f.has("garten.blueht") && once("fenja.bluete")) { say("Mir ist ein Blütenblatt auf den Webstuhl geweht, so gross wie eine Decke. Man kann den Faden darin sehen, wenn man es gegen das Licht hält."); say("Ein einziger Faden. Von der Spitze bis zum Stiel. Wer webt denn so?"); return true; }
		if (f.has("umbrael.offen") && once("fenja.lied")) { say("Du hast den Kristallen das Lied zurückgesungen? Ich kann es auch schon. Hör: tief, hoch … nein, warte."); return true; }
	}
	else if (npc == "Ilda") {
		if (once("ilda.antwort")) { say("Im Süden erzählt man, der Lehm habe eine Erinnerung. Als die tiefe Glocke schlug, ist mir ein Krug in der Hand geglüht. Ungebrannt."); say("Ich habe ihn aufgehoben. Man wirft nichts weg, was von selbst glüht."); return true; }
		if (f.has("garten.blueht") && once("ilda.bluete")) { say("Der Krug, der von selbst geglüht hat, steht jetzt am Fenster. Seit dein Baum blüht, dreht er sich mit dem Henkel zu ihm hin."); say("Jeden Morgen stelle ich ihn zurück. Jeden Abend tut er es wieder. Ich glaube, wir mögen uns."); return true; }
	}
	return false;
}
} // namespace aether
