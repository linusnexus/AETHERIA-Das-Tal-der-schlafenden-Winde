// Die Nachklaenge und die Entscheidung am Webstuhl. Bild und Klang in VfxTale.cpp.
#include "Aether/Tale.h"
#include "Aether/Boss.h"
#include "Aether/Figure.h"
#include "Aether/Hollow.h"
#include "Aether/Isles.h"
#include "Aether/Story.h"
#include "Arch.h"

namespace aether {
using namespace layout;
static const V3 kUp{0, 0, 1};

const char* taleName(Kin3 k) { static const char* const n[4] = {"Ylva", "Sunna", "Toras", "Kind"}; return n[size_t(k)]; }

// ------------------------------------------------------------------ Die Szenen. Orte relativ zur Mitte, Blick in Bogenmass (0: nach +x)
const std::vector<TaleScene>& tales() {
	using K = Kin3; using A = Age; const float P = kPi;
	static const std::vector<TaleScene> s = {
		{"webstube", "Drei an einem Tuch", "Ylva, Sunna und Toras haben hier gewebt. An diesem Webstuhl, lange bevor das Tal einen Namen hatte.", kMill + V3{2.8f, -.6f, kMillF2},
			{{K::Ylva, A::Grown, 0, 36, {{0, {-.75f, 0}, 0, Act::Read}}}, {K::Sunna, A::Grown, 1.2f, 36, {{0, {.55f, -.95f}, 2.3f, Act::Read}}}, {K::Toras, A::Grown, 2.4f, 36, {{0, {.55f, 1.0f}, -2.3f, Act::Read}}}},
			{{4, K::Ylva, "Zieh nicht so, Toras. Der Faden hält."}, {8, K::Toras, "Nachts höre ich ihn knacken."}, {12, K::Sunna, "Du hörst nachts alles. Oben im Garten hört man nur den Morgen."}, {17.5f, K::Ylva, "Oben, unten, hier. Ein Tuch. Solange wir zu dritt daran weben, bleibt es eines."}, {23.5f, K::Toras, "Und wenn einer von uns nicht mehr weben kann?"}, {28.5f, K::Ylva, "Dann warten die anderen beiden."}}, 36},
		{"wiese", "Ein roter Drachen", "Ein Versprechen aus Kindertagen: eine Schnur, die nach oben reicht und nach unten auch.", {47.f, -13.5f, 22.8f},
			{{K::Ylva, A::Kid, 0, 36, {{0, {-3.6f, -1.8f}, 0}, {1, {.3f, .1f}, .5f}, {20, {-.3f, -.3f}, .5f}}}, {K::Sunna, A::Kid, .6f, 36, {{0, {-4.4f, -.6f}, 0}, {1.6f, {.9f, 1.4f}, -2.0f}, {13, {-1.2f, 1.3f}, -.9f}}}, {K::Toras, A::Kid, 1.4f, 36, {{0, {-5.0f, -2.6f}, 0}, {3, {-.6f, -1.6f}, 1.1f, Act::Look}}}},
			{{5, K::Sunna, "Höher! Er muss die Wolken kitzeln!"}, {9, K::Toras, "Wenn die Schnur reisst, sehen wir ihn nie wieder."}, {14, K::Ylva, "Dann weben wir eine neue. Eine, die bis ganz nach oben reicht."}, {19.5f, K::Toras, "Und nach unten auch?"}, {23.5f, K::Ylva, "Und nach unten auch. Versprochen."}, {28.5f, K::Sunna, "Wer zuerst loslässt, spült eine Woche lang das Geschirr!"}}, 36},
		{"tempel", "Ein Rand aus Schatten", "Sunna sah es zuerst: Licht und Dunkel suchten einander. Wo sie sich berühren, reisst das Tuch.", kSkyTemple + V3{-8.2f, -1.1f, .9f},
			{{K::Sunna, A::Grown, 0, 42, {{0, {.4f, .4f}, P, Act::Look}, {13, {.4f, .4f}, -1.9f}, {24, {-.6f, .9f}, -1.4f}}}, {K::Toras, A::Grown, 8, 42, {{0, {-4.6f, 1.0f}, 0}, {8.2f, {-1.0f, 1.0f}, -.9f}, {11.3f, {-.3f, -.9f}, 1.1f}}}},
			{{3.5f, K::Sunna, "Die Sonne hat einen Rand bekommen. Ganz schmal. Wie ein Riss in einer Schale."}, {11.5f, K::Toras, "Unten auch. Mein Dunkel hat ein Loch aus Licht. Die beiden suchen einander."}, {18.5f, K::Sunna, "Wenn sie sich berühren, reisst das Tuch. Überall zugleich."}, {25, K::Toras, "Ylva darf es nicht erfahren."}, {30, K::Sunna, "Ylva weiss es schon. Sie singt seit drei Tagen nicht mehr."}, {36, K::Sunna, "Aurelion bleibt bei mir. Und du? Wer bleibt bei dir?"}}, 42},
		{"thron", "Die Krone des Schattens", "Nyxar war nie ein König. Er war der Traum, den Toras hatte, als er zu lange allein war.", kThroneFore + V3{-1.f, -1.5f, 0},
			{{K::Toras, A::Grown, 0, 45, {{0, {.2f, 1.6f}, -P * .5f}, {11, {.2f, 1.6f}, P * .5f}, {17, {.2f, 1.6f}, -P * .5f}, {37, {.2f, 6.2f}, P * .5f}}}, {K::Sunna, A::Grown, 1, 40, {{0, {-.2f, -3.6f}, P * .5f}, {1.4f, {.1f, .1f}, P * .5f}}}},
			{{4.5f, K::Toras, "Jemand muss den Schatten festhalten, bis es vorbei ist."}, {9.5f, K::Sunna, "Und wer hält dich fest?"}, {14.5f, K::Toras, "Ihr zwei. Von weit weg."}, {19, K::Sunna, "Sie ist zu schwer für einen allein."}, {23.5f, K::Toras, "Falls ich hier unten vergesse, wer ich bin: Sagt mir meinen Namen. Laut. Immer wieder."}, {31, K::Sunna, "Toras."}, {34, K::Toras, "Ja. Genau so."}}, 45},
		{"schnitt", "Und wer den Faden schnitt", "Ylva hat die drei Welten getrennt, damit keine von ihnen zerreisst. Seither schlafen die Winde.", sealFront() + V3{-2.3f, -1.2f, 0},
			{{K::Ylva, A::Grown, 0, 49, {{0, {-4.2f, -1.6f}, .4f}, {.6f, {0, 0}, .45f, Act::Read}, {33, {0, 0}, .45f, Act::Look}}}},
			{{5.5f, K::Sunna, "Jetzt, Ylva. Es berührt sich gleich.", true}, {10.5f, K::Ylva, "Ich kann es neu spannen. Gebt mir nur eine Nacht."}, {15, K::Toras, "Wir haben keine Nacht.", true}, {18.8f, K::Ylva, "Dann weiss ich nicht, ob ich euch je wiederfinde."}, {23, K::Sunna, "Häng Glocken auf. Wir antworten, sobald es still ist.", true}, {31.5f, K::Ylva, "Versprochen."}, {36.5f, K::Ylva, "Sie werden singen, dass jemand den Faden zerschnitten hat."}, {42.5f, K::Ylva, "Vielleicht singt eines Tages auch jemand, wer ihn gewebt hat."}}, 49},
		{"turm", "Es antwortet doch nie jemand", "Darum die Glocken. Darum der rote Drachen. Yunas Familie hat das Versprechen gehalten, auch als niemand mehr wusste, wozu.", kTower + V3{-3.4f, 1.7f, 12.f},
			{{K::Ylva, A::Old, 0, 45, {{0, {.5f, -.7f}, P * .9f, Act::Look}, {21, {.5f, -.7f}, .9f}}}, {K::Child, A::Kid, 1.5f, 45, {{0, {3.8f, .1f}, P}, {1.8f, {1.3f, .15f}, -2.3f}, {33, {-.4f, .2f}, P * .9f, Act::Look}}}},
			{{6, K::Child, "Warum läutest du, Grossmutter? Es antwortet doch nie jemand."}, {11.5f, K::Ylva, "Heute nicht."}, {15, K::Child, "Und morgen?"}, {18, K::Ylva, "Morgen läute ich wieder."}, {22.5f, K::Child, "Und wenn du einmal nicht mehr läuten kannst?"}, {27.5f, K::Ylva, "Dann lässt du einen Drachen steigen. Einen roten. Den sehen sie am besten."}, {35, K::Child, "Wer denn?"}, {38.5f, K::Ylva, "Die beiden, die noch mit Abwaschen dran sind."}}, 45},
		{"geknuepft", "Der Faden hält", "Himmel, Tal und Tiefe hängen wieder an einem Faden. An den drei Fadensteinen trägt er dich von Welt zu Welt.", kMill + V3{2.8f, -.6f, kMillF2},
			{{K::Ylva, A::Grown, 1, 34, {{0, {-.75f, 0}, 0, Act::Read}}}, {K::Sunna, A::Grown, 9, 34, {{0, {.55f, -.95f}, 2.3f, Act::Read}}}, {K::Toras, A::Grown, 10.5f, 34, {{0, {.55f, 1.0f}, -2.3f, Act::Read}}}},
			{{3, K::Ylva, "Da ist sie ja. Die Schnur."}, {11.5f, K::Toras, "Sie knackt nicht mehr."}, {15.5f, K::Sunna, "Toras! Du hast deinen Namen behalten."}, {20.5f, K::Toras, "Jemand hat ihn laut gesagt."}, {25.5f, K::Ylva, "Ihr seid spät. Das Geschirr steht noch da."}}, 34},
		{"offen", "Die Winde wachen auf", "Die drei haben Ruhe gefunden. Vier Winde, die seit dem Schnitt schliefen, steigen wieder über dem Tal auf.", kMill + V3{2.8f, -.6f, kMillF2},
			{{K::Ylva, A::Grown, 1, 36, {{0, {-.75f, 0}, 0}, {27, {-.75f, 0}, -.9f, Act::Look}}}, {K::Sunna, A::Grown, 1, 30, {{0, {.55f, -.95f}, 2.3f}}}, {K::Toras, A::Grown, 1, 32, {{0, {.55f, 1.0f}, -2.3f}}}},
			{{3, K::Sunna, "Du lässt ihn offen."}, {10, K::Toras, "Gut so. Ein Tuch mit offenen Fäden kann noch wachsen."}, {16, K::Ylva, "Ich habe mir eure Winde geborgt, damit es hier unten still bleibt. Ihr könnt sie wiederhaben."}, {23.5f, K::Sunna, "Behaltet sie. Für die Drachen."}, {29, K::Ylva, "Schlaft gut, ihr zwei."}}, 36}};
	return s;
}
bool taleReady(const Facts& f) { return f.has("nyxar.besiegt") && f.has("aurelion.befreit") && f.has("zeichen"); }
static bool seen(const Facts& f, int i) { return f.has("nk." + std::to_string(i)); }
bool taleOpen(const Facts& f, int i) {
	if (!f.has("faden") || i < 0 || i >= kTales) return false; if (i == 0) return true; if (!seen(f, 0)) return false; if (i < 4) return true;
	for (int k = 1; k < i; ++k) if (!seen(f, k)) return false; return true;
}
const TaleLine* taleLine(int i, float t) {
	if (i < 0 || i >= int(tales().size())) return nullptr; const TaleScene& s = tales()[size_t(i)]; const TaleLine* r = nullptr; for (size_t k = 0; k < s.lines.size(); ++k) if (t >= s.lines[k].t) r = &s.lines[k]; else break;
	if (!r) return nullptr; const float hold = 2.6f + .052f * float(std::string(r->text).size()); return t < r->t + hold ? r : nullptr;
}
TalePose talePose(const World& w, int i, int a, float t) {
	const TaleScene& s = tales()[size_t(i)]; const TaleActor& A = s.actors[size_t(a)]; const float pace = A.age == Age::Kid ? 1.9f : 1.25f; TalePose q;
	V2 at = A.keys[0].at; float yaw = A.keys[0].yaw; q.act = A.keys[0].act; for (size_t k = 1; k < A.keys.size() && t >= A.keys[k].t; ++k) { // jeder Weg endet, bevor der naechste beginnt (geprueft)
		const TaleKey& K = A.keys[k]; const V2 d = K.at - at; const float L = len(d), T = L / pace, u = t - K.t; if (u < T) { const float x = u / T; q.speed = pace * smooth(0, .3f, u) * smooth(0, .3f, T - u); at = at + d * x; yaw = std::atan2(d.y, d.x); q.act = Act::Stand; } else { at = K.at; const float y0 = L > .05f ? std::atan2(d.y, d.x) : yaw; yaw = wrapPi(y0 + wrapPi(K.yaw - y0) * smooth(0, .7f, u - T)); q.act = K.act; } }
	q.p = s.at + V3{at.x, at.y, 0}; const RayHit h = w.col.ray(q.p + V3{0, 0, 1.5f}, {0, 0, -1}, 4.f, true); if (h.hit) q.p.z = h.p.z; q.yaw = yaw; q.k = smooth(A.in, A.in + 1.2f, t) * smooth(A.out, A.out - 1.8f, t); const TaleLine* l = taleLine(i, t); q.talks = l && !l->far && l->who == A.who; return q;
}

// ------------------------------------------------------------------ Was in der Welt steht
V3 threadStone(int i) { static const V3 p[3] = {{206.f, 38.5f, 302.f}, {51.5f, -16.5f, 22.3f}, {129.5f, 30.5f, -396.f}}; return p[std::clamp(i, 0, 2)]; }
V3 wakeWind(int i) { static const V3 p[kWakeWinds] = {{36.f, -32.f, 27.f}, {145.5f, -12.f, 73.f}, {-79.f, 20.f, 16.f}, {-40.7f, 46.2f, 24.f}}; return p[std::clamp(i, 0, kWakeWinds - 1)]; }
bool taleSite(Realm r, float x, float y, float m) {
	for (int i = 0; i < 3; ++i) { const V3 p = threadStone(i); if (realmAt(p) == r && len(V2{x - p.x, y - p.y}) < 1.9f + m) return true; }
	if (r == Realm::Valley) for (int i = 0; i < kWakeWinds; ++i) { const V3 p = wakeWind(i); if (len(V2{x - p.x, y - p.y}) < (m > 2 ? 7.5f : 2.4f + m)) return true; } return false; // Baeume halten mit der ganzen Krone Abstand vom Kreisflug
}
static V3 footing(const World& w, V3 p) { const RayHit h = w.col.ray(p + V3{0, 0, 6}, {0, 0, -1}, 16, true); return h.hit ? h.p : p; }
void taleDrafts(const Facts& f, const World& w, std::vector<Updraft>& out) {
	if (int(f.get("faden.ende")) != 2) return; static const char* const id[kWakeWinds] = {"wach.wiese", "wach.see", "wach.bach", "wach.hang"}; for (int i = 0; i < kWakeWinds; ++i) { V3 p = wakeWind(i); p.z = w.terrain.height(p.x, p.y); out.push_back({id[i], p, p + V3{0, 0, kWakeLift}, kWakeR, 9.5f, true, 2.6f}); }
}
void taleWorks(World& w, const Facts& f, Kit& k) {
	const int e = int(f.get("faden.ende")); if (e == 1) for (int i = 0; i < 3; ++i) { // Fadenstein: Stufe, Pfeiler mit dem alten Zeichen, darauf ein Ring, in dem der Faden haengt
		const V3 p = footing(w, threadStone(i)); static const float yaw[3] = {2.6f, 2.7f, 2.9f}; const Xf X{p, qYaw(yaw[i])}; Kit s = k; s.xf = X; s.rng = Rng(uint64_t(2300 + i)); const Col pale = i == 2 ? hex(0x8f88a4) : hex(0xd2cabb), acc = i == 0 ? hex(0xffe0a0) : i == 1 ? hex(0xffcf78) : hex(0xb98aff);
		for (int j = 0; j < 9; ++j) { const float a = kTau * float(j) / 9; s.box(Mat::Marble, V3{std::cos(a) * .82f, std::sin(a) * .82f, .02f}, {.24f, .26f, .08f}, s.vary(pale, .08f), .03f, qYaw(a)); } s.lathe(Mat::Marble, {0, 0, 0}, {{.62f, -.2f}, {.62f, .12f}, {.54f, .16f}, {0, .16f}}, 20, s.vary(pale, .04f));
		s.box(Mat::Marble, {0, 0, .62f}, {.20f, .30f, .48f}, pale, .05f); s.box(Mat::Marble, {0, 0, 1.13f}, {.25f, .35f, .06f}, s.vary(pale, .05f), .025f); signOn(s.g[Mat::Glow], X * Xf{{.205f, 0, .62f}, {}}, {0, 1, 0}, kUp, .30f, .022f, .004f, acc);
		{ std::vector<V3> r; for (int j = 0; j <= 28; ++j) { const float a = kTau * float(j) / 28; r.push_back({0, std::cos(a) * .34f, 1.56f + std::sin(a) * .34f}); } const bool c0 = s.collide; s.collide = false; s.path(Mat::Brass, r, .032f, 8, hex(0xe0b257)); s.collide = c0; }
		w.lights.push_back({p + V3{0, 0, 1.7f}, acc, 7.f, 1.1f, false}); }
	if (e == 2) for (int i = 0; i < kWakeWinds; ++i) { // Windstein: ein Kreis aus Findlingen, darin drei Stangen mit Wimpeln, die der Aufwind hochzieht
		V3 p = wakeWind(i); p.z = w.terrain.height(p.x, p.y); Kit s = k.sub(p); s.rng = Rng(uint64_t(2400 + i)); auto gz = [&](float x, float y) { return w.terrain.height(p.x + x, p.y + y) - p.z; };
		for (int j = 0; j < 11; ++j) { const float a = kTau * float(j) / 11 + .1f * float(i), r = 1.75f + s.rng.range(-.12f, .14f); const V3 q{std::cos(a) * r, std::sin(a) * r, gz(std::cos(a) * r, std::sin(a) * r)}; rock(s, q + V3{0, 0, .05f}, {s.rng.range(.18f, .32f), s.rng.range(.16f, .26f), s.rng.range(.14f, .26f)}, uint32_t(2410 + i * 20 + j)); }
		for (int j = 0; j < 3; ++j) { const float a = kTau * float(j) / 3 + .5f, x = std::cos(a) * 1.35f, y = std::sin(a) * 1.35f, z = gz(x, y), H = 2.7f + .35f * float(j); s.beam(Mat::Timber, {x, y, z - .3f}, {x * 1.12f, y * 1.12f, z + H}, .045f, .045f, hex(0x7a5638)); const bool c0 = s.collide; s.collide = false; s.sphere(Mat::Brass, {x * 1.12f, y * 1.12f, z + H + .06f}, {.06f, .06f, .06f}, 10, hex(0xe0b257));
			for (int m = 0; m < 3; ++m) { const float h0 = z + H - .12f - .42f * float(m); const V3 o{x * 1.1f, y * 1.1f, h0}, u = norm(V3{std::cos(a + 1.3f), std::sin(a + 1.3f), .75f}); const Col c = m % 2 ? hex(0xefe5cd) : hex(0xc8402c); s.triFace(Mat::Cloth, o, o - V3{0, 0, .26f}, o + u * .62f - V3{0, 0, .08f}, c); s.triFace(Mat::Cloth, o, o + u * .62f - V3{0, 0, .08f}, o - V3{0, 0, .26f}, c); } s.collide = c0; } }
}

// ------------------------------------------------------------------ Regeln
void Game::tickTale(float dt) {
	TaleState& T = tale; T.veil = std::max(0.f, T.veil - dt * .8f); T.sure = std::max(0.f, T.sure - dt); if (T.scene < 0) return; const TaleScene& s = tales()[size_t(T.scene)]; T.t += dt;
	if (authority) { bool near_ = false; for (const Player& p : players) near_ |= p.used && dist(p.m.p, s.at) < 32; T.lost = near_ ? 0.f : T.lost + dt;
		if (T.lost > 3) { emit(EvKind::Effect, -1, s.at, "nachklang.aus"); T.scene = -1; return; } // alle weggelaufen: der Nachklang verblasst und laesst sich neu wecken
		if (T.t >= s.end) { const bool first = T.scene >= kTales ? !f.has("faden.ende") : !seen(f, T.scene); if (T.scene >= kTales) f.set("faden.ende", T.scene == kTaleKnot ? 1.f : 2.f); else f.set("nk." + std::to_string(T.scene), 1); if (first) emit(EvKind::Step, -1, s.at, s.title, s.after); T.scene = -1; refresh(); } }
	else if (T.t >= s.end + 1) T.scene = -1;
}
void Game::taleInteracts(int pl, const AddFn& add) const {
	const V3 pp = players[size_t(pl)].m.p; if (f.has("faden") && tale.scene < 0) { static const char* const id[kTales] = {"nachklang.0", "nachklang.1", "nachklang.2", "nachklang.3", "nachklang.4", "nachklang.5"};
		for (int i = 0; i < kTales; ++i) { const V3 p = tales()[size_t(i)].at; if (dist(pp, p) < 6 && taleOpen(f, i) && !(i == 0 && taleChoice())) add(id[i], seen(f, i) ? "Nachklang noch einmal sehen" : "Nachklang wecken", p + V3{0, 0, 1.15f}, 1.7f, false, seen(f, i) ? .1f : .9f, nullptr); }
		if (taleChoice() && dist(pp, tales()[0].at) < 6) { const V3 p = tales()[0].at + V3{0, 0, 1.15f}; add("faden.knuepfen", tale.sure > 0 && tale.pick == 1 ? "Ja: den Faden knüpfen" : "Den Faden wieder knüpfen", p + V3{0, -.75f, 0}, 1.7f, false, 1.f, nullptr); add("faden.lassen", tale.sure > 0 && tale.pick == 2 ? "Ja: den Faden offen lassen" : "Den Faden offen lassen", p + V3{0, .75f, 0}, 1.7f, false, 1.f, nullptr); } }
	if (int(f.get("faden.ende")) == 1) for (int i = 0; i < 3; ++i) { const V3 p = threadStone(i); if (dist(pp, p) > 7) continue; static const char* const id[3] = {"faden.himmel", "faden.tal", "faden.tiefe"}; static const char* const nm[3] = {"Am Faden nach Elysara", "Am Faden nach Lärchenfall", "Am Faden nach Umbrael"}; const V3 dn = norm(flat(p - pp), {1, 0, 0}), s{-dn.y, dn.x, 0}; int n = 0; for (int j = 0; j < 3; ++j) if (j != i) add(id[j], nm[j], V3{p.x, p.y, pp.z + 1.2f} + s * (n++ ? .55f : -.55f), 2.f, false, .3f, nullptr); }
}
bool Game::taleUse(int pl, const std::string& id, V3 at, bool& ok) {
	if (id.rfind("nachklang.", 0) == 0 && id.size() == 11) { const int i = id[10] - '0'; if (!taleOpen(f, i) || tale.scene >= 0) return true; ok = true; taleBegin(i); return true; }
	if (id == "faden.knuepfen" || id == "faden.lassen") { if (!taleChoice() || tale.scene >= 0) return true; ok = true; const int k = id == "faden.lassen" ? 2 : 1; if (tale.sure > 0 && tale.pick == k) { tale.sure = 0; taleBegin(k == 1 ? kTaleKnot : kTaleOpen); return true; }
		tale.pick = k; tale.sure = 12; emit(EvKind::Dialog, pl, at, "Yuna", k == 1 ? "Knüpfst du ihn, sind die drei Welten wieder verbunden, und du kannst am Faden reisen. Die Winde bleiben still. Es gibt kein Zurück. Fass den Faden noch einmal an, wenn du sicher bist." : "Lässt du ihn offen, wachen die alten Winde über dem Tal auf, und die drei dürfen ruhen. Die Welten bleiben getrennt. Es gibt kein Zurück. Fass den Faden noch einmal an, wenn du sicher bist."); return true; }
	static const char* const go[3] = {"faden.himmel", "faden.tal", "faden.tiefe"}; for (int i = 0; i < 3; ++i) if (id == go[i]) { if (int(f.get("faden.ende")) != 1) return true; ok = true; Player& P = players[size_t(pl)]; const V3 c = threadStone(i), to = footing(world, c + V3{-1.6f, .5f * float(pl) - .5f, 0}) + V3{0, 0, .05f};
		emit(EvKind::Effect, -1, to, "faden.reise", std::to_string(pl), float(i), P.m.p); P.m.teleport(to, wrapPi(yawOf(c - to))); taleFeel(events.back()); return true; }
	return false;
}
bool Game::taleChoice() const { return taleOpen(f, 5) && seen(f, 5) && !f.has("faden.ende"); }
void Game::taleBegin(int i) { tale.scene = i; tale.t = tale.lost = 0; emit(EvKind::Effect, -1, tales()[size_t(i)].at, "nachklang", {}, float(i)); }
void Game::taleFeel(const GameEvent& e) { // jeder Rechner spielt den Nachklang mit eigener Uhr
	if (e.a == "nachklang") { tale.scene = std::clamp(int(e.k), 0, int(tales().size()) - 1); tale.t = 0; } else if (e.a == "nachklang.aus") tale.scene = -1; else if (e.a == "faden.reise") { tale.veil = 1; tale.rider = std::atoi(e.b.c_str()); }
}
float Game::taleDusk(V3 cam) const { // die Finsternis in der Erinnerung an den Schnitt
	if (tale.scene != 4 || cam.z < 0) return 0; return smooth(kTaleDark, kTaleCut - 3, tale.t) * smooth(kTaleCut + 9, kTaleCut + 1.5f, tale.t) * smooth(70, 35, dist(cam, tales()[4].at));
}

// ------------------------------------------------------------------ Tagebuch und Gespraeche
QuestStep taleStep(const Facts& f) {
	if (!taleReady(f) || f.has("faden.ende")) return {"", "", "", {}}; const auto& s = tales(); const V3 yuna = kMill + V3{.8f, -.4f, kMillF2};
	if (!f.has("faden")) return {"faden", "Der Webstuhl läuft allein", "Aurelion ist frei, Nyxar schläft. Und in der Weberei hat sich heute Nacht der Webstuhl bewegt. Sprich mit Yuna.", yuna};
	if (!seen(f, 0)) return {"faden.0", "Ein Knoten aus Licht", "Neben dem Webstuhl hängt ein leuchtender Knoten in der Luft. Fass ihn an.", s[0].at};
	int n = 0; for (int i = 1; i < 4; ++i) n += seen(f, i); if (n < 3) { static const char* const w[4] = {"", "auf der Wiese vor dem Dorf", "im Tempel von Elysara", "vor der Thronhalle in Umbrael"}; static thread_local std::string t; t = "Weitere Knoten leuchten"; bool first = true; int next = -1; for (int i = 1; i < 4; ++i) if (!seen(f, i)) { t += std::string(first ? " " : ", ") + w[i]; first = false; if (next < 0) next = i; } t += ". Die Reihenfolge ist deine Sache."; return {"faden.1", "Nachklänge", t.c_str(), s[size_t(next)].at}; }
	if (!seen(f, 4)) return {"faden.4", "Und wer den Faden schnitt", "Am Siegelstein beim Bergsee ist ein neuer Knoten erschienen. Er flackert.", s[4].at};
	if (!seen(f, 5)) return {"faden.5", "Der letzte Nachklang", "Oben auf der Galerie des Glockenturms wartet noch jemand.", s[5].at};
	return {"faden.6", "Zwei Enden", "In der Webstube hängen die beiden Enden des Fadens. Knüpf sie zusammen, oder lass sie offen. Es gilt für immer.", s[0].at};
}
bool taleTalk(Facts& f, const std::string& npc, std::vector<DialogLine>& d) {
	auto say = [&](const char* t) { d.push_back({npc, t}); }; auto once = [&](const char* k) { const std::string key = std::string("gesagt.") + k; if (f.has(key)) return false; f.set(key, 1); return true; }; const int e = int(f.get("faden.ende"));
	if (npc == "Yuna") {
		if (taleReady(f) && !f.has("faden")) { f.set("faden", 1); say("Setz dich. Nein, bleib lieber stehen. Heute Nacht ist der Webstuhl gelaufen. Das Rad stand still, ich habe nachgesehen."); say("Er hat eine einzige Reihe gewebt. Gold von oben, Violett von unten, und dazwischen unser Leinen."); say("Seither hängt dort drüben ein Knoten aus Licht in der Luft. Ich habe ihn nicht angefasst. Ich glaube, er wartet auf dich."); return true; }
		if (!f.has("faden")) return false;
		if (seen(f, 0) && once("yuna.nk0")) { say("Du hast sie gesehen? Hier, in meiner Stube?"); say("Ylva. So hiess die Erste in unserer Reihe. Ihr Name steht innen im Webstuhl, ganz klein. Von Geschwistern hat mir niemand etwas gesagt."); return true; }
		if (seen(f, 4) && once("yuna.nk4")) { say("Dann war es Ylva. Unsere Ylva hat den Faden zerschnitten."); say("«Und wer den Faden schnitt, der webte ihn auch.» Meine Grossmutter hat sich nie versungen. Wir haben nur aufgehört zuzuhören."); return true; }
		if (seen(f, 5) && !e && once("yuna.nk5")) { say("Einen roten Drachen. Seit hundert Jahren webt jede von uns einen, und keine wusste, warum."); say("Die beiden Enden hängen neben dem Webstuhl. Ich könnte sie knüpfen. Aber du bist hinaufgestiegen und hinunter, nicht ich. Entscheide du."); return true; }
		if (e == 1 && once("yuna.ende1")) { say("Er summt, wenn man danebensteht. Wie jemand, der beim Arbeiten leise singt."); say("Gestern lag eine Feder aus Elysara auf dem Fensterbrett, und daneben ein Kristallsplitter. Ich glaube, sie wechseln sich mit dem Abwasch ab."); return true; }
		if (e == 2 && once("yuna.ende2")) { say("Hörst du das Dach? So klingt es, wenn der Wind ausgeschlafen hat."); say("Die offenen Enden habe ich gesäumt, nicht vernäht. Falls eines Tages jemand weiterweben möchte."); return true; }
	}
	if (!e) return false;
	if (npc == "Nilo" && once("nilo.faden")) { say(e == 1 ? "Ich hab am Faden gezupft. Nur ganz wenig! Dann hat von oben jemand zurückgezupft." : "Bei der Wiese kann man sich jetzt auf den Wind LEGEN! Ich bin bis zur Dachrinne gekommen. Yuna weiss nichts davon."); return true; }
	if (npc == "Fenja" && once("fenja.faden")) { say(e == 1 ? "Der Faden hat drei Farben, aber nur einen Drall. So etwas kann man gar nicht spinnen. Ich versuche es trotzdem." : "Yuna sagt, ein offener Faden sei keine Schlamperei, wenn man ihn mit Absicht offen lässt. Ich merke mir das für meine Arbeiten."); return true; }
	if (npc == "Mira" && once("mira.faden")) { say(e == 1 ? "Von hier nach Elysara in einem Atemzug! Meine Mutter hätte endlich gewusst, für wen die zwei Teller waren." : "Vier neue Winde, und alle gehen in meine Richtung. Ich trage die Post jetzt am halben Vormittag aus. Zwei Teller stelle ich trotzdem hin."); return true; }
	if (npc == "Aurel" && once("aurel.faden")) { say(e == 1 ? "Eine tragende Verbindung über dreihundert Meter, und sie besteht aus Licht. Ich frage nicht mehr. Ich grüsse sie nur noch." : "Ich habe jede Schindel zweimal genagelt. Der neue Wind hat höflich angeklopft und ist weitergezogen."); return true; }
	if (npc == "Ilda" && once("ilda.faden")) { say(e == 1 ? "Mein Krug steht jetzt still am Fenster. Er hat wohl gefunden, wonach er sich umgedreht hat." : "Der Krug hat aufgehört zu glühen. Er ist einfach nur noch ein Krug, und er sieht sehr zufrieden aus."); return true; }
	return false;
}
} // namespace aether
