// Gebiete: Verzeichnis, Fakten, Himmel, Wetter und Blitz. Jedes Gebiet hat seine Zeilen in Regions/<Kennung>.cpp.
#include "Aether/Berg.h"
#include "Aether/Turm.h"
#include "Aether/Sturm.h"
#include "Aether/Archiv.h"
#include "Aether/Fern.h"
#include "Aether/Gerippe.h"
#include "Aether/Mond.h"
#include "Regions/Regions.h"
#include "Aether/Warden.h"
#include "Aether/Game.h"
#include "Aether/Isles.h"
#include "Aether/Hollow.h"
#include "Aether/Layout.h"

namespace aether {
// ------------------------------------------------------------------ Verzeichnis
using BookFn = const RegionBook& (*)();
static const BookFn kBooks[kRegions] = {regionTal, regionNebel, regionKueste, regionGras, regionDorn, regionGlas, regionFrost, regionAsche, regionUhr, regionElysara, regionUmbrael, regionSturmreich, regionKristall, regionStadt, regionSpiegel, regionLeere, regionGerippe, regionArchiv, regionMond};
const RegionBook& regionBook(int r) { return kBooks[std::clamp(r, 0, int(kRegions) - 1)](); }
const std::vector<RegionDef>& regions() { static const std::vector<RegionDef> v = [] { std::vector<RegionDef> o; for (int i = 0; i < kRegions; ++i) o.push_back(regionBook(i).def); return o; }(); return v; }
int regionNo(const std::string& id) { const auto& v = regions(); for (size_t i = 0; i < v.size(); ++i) if (id == v[i].id) return int(i); return -1; }

// Orte hinter Portalen und das Sturmreich: Raeume, die spaeter gebaut werden. Bis dahin steht nur fest, wo sie liegen. Tiefer als Umbrael zaehlt fuer realmAt weiter als Tiefe.
struct RegionBox { int region; V3 c, half; };
static const RegionBox kBoxes[] = {{kRegMond, kMondMitte + V3{0, 0, 100}, {260, 260, 260}}, /* steht vor dem Sturmreich, dessen Kasten es ueberdeckt */ {kRegSturm, {0, 0, 1000}, {900, 900, 420}}, {kRegKristall, {640, 60, -430}, {210, 210, 150}}, {kRegStadt, {-360, 60, -430}, {230, 230, 150}}, {kRegSpiegel, {0, 0, -1250}, {420, 420, 250}}, {kRegLeere, {0, 0, -2100}, {700, 700, 400}}, {kRegGerippe, kGerippeMitte + V3{0, 0, 40}, {260, 260, 180}}, {kRegArchiv, kArchivMitte + V3{0, 0, 40}, {260, 260, 180}}};
int regionAt(V3 p) {
	if (fernAt(p) == Fern::Turm) return int(Land::Kueste); if (fernAt(p) == Fern::Riss) return int(Land::Tal); // dort steht der Turm, hier der Nahtrahmen
	for (const RegionBox& b : kBoxes) if (std::fabs(p.x - b.c.x) <= b.half.x && std::fabs(p.y - b.c.y) <= b.half.y && std::fabs(p.z - b.c.z) <= b.half.z) return b.region;
	const Realm r = realmAt(p); return r == Realm::Sky ? int(kRegElysara) : r == Realm::Deep ? int(kRegUmbrael) : int(landAt(p.x, p.y));
}

// ------------------------------------------------------------------ Fakten
static bool factOne(const Facts& f, const std::string& k) { constexpr size_t n = 8; return k.size() > n && k.compare(k.size() - n, n, ".besiegt") == 0 ? wardenBeaten(f, k.substr(0, k.size() - n)) : f.has(k); }
template <class F> static void eachFact(const char* gate, F&& q) { const std::string s = gate; for (size_t a = 0; a < s.size();) { size_t b = s.find(' ', a); if (b == std::string::npos) b = s.size(); if (b > a) q(s.substr(a, b - a)); a = b + 1; } }
bool factHolds(const Facts& f, const std::string& gate) { bool ok = true; eachFact(gate.c_str(), [&](const std::string& k) { ok = ok && factOne(f, k); }); return ok; }
bool regionOpen(const Facts& f, int r) { return r >= 0 && r < kRegions && factHolds(f, regionBook(r).def.gate); }
const char* regionWhy(const Game& g, int r) {
	if (r < 0 || r >= kRegions || regionOpen(g.f, r)) return nullptr; const RegionDef& d = regionBook(r).def; int have = 0; std::string left; // von zweien ist einer geschafft: sagen, wer noch fehlt
	static const std::map<std::string, const char*> nm = {{"skerrin.besiegt", "Skerrin"}, {"firnvater.besiegt", "der Firnvater"}, {"vharok.besiegt", "Vharok"}, {"orun.besiegt", "Orun"}, {"koenig.besiegt", "der kopflose König"}, {"kaelis.besiegt", "Kaelis"}, {"halmar.besiegt", "Halmar"}, {"aschenbraut.besiegt", "die Aschenbraut"}, {"silber.besiegt", "Meister Silber"}};
	eachFact(d.gate, [&](const std::string& k) { if (factOne(g.f, k)) ++have; else if (const auto it = nm.find(k); it != nm.end()) left += (left.empty() ? "" : " und ") + std::string(it->second); });
	if (!have || left.empty()) return d.why; static thread_local std::string t[kRegions]; t[r] = std::string("Einer ruht schon, und der Sturm ist leiser geworden. Jetzt fehlt noch ") + left + "."; return t[r].c_str();
}

// ------------------------------------------------------------------ Himmel
void dayMix(float h, float w[4]) {
	h = std::fmod(h + 48.f, 24.f); const float rise = smooth(4.5f, 6.2f, h), day = smooth(7.3f, 10.f, h), eve = smooth(16.2f, 18.5f, h), dark = smooth(19.5f, 21.3f, h);
	w[0] = rise * (1 - day); w[1] = day * (1 - eve); w[2] = eve * (1 - dark); w[3] = 1 - rise + dark * eve; const float s = w[0] + w[1] + w[2] + w[3]; for (int i = 0; i < 4; ++i) w[i] /= s;
}
// Die Toene sind Verhaeltnisse zum gewohnten Himmel, nachts also gross. Sie duerfen erst wechseln, wenn der Himmel selbst schon dunkel ist, und nur im Verhaeltnis: sonst leuchtet die Daemmerung grell orange
static void tonMix(float h, float w[4]) {
	h = std::fmod(h + 48.f, 24.f); const float rise = smooth(4.3f, 5.4f, h), day = smooth(7.3f, 10.f, h), eve = smooth(16.2f, 18.5f, h), dark = smooth(20.2f, 21.4f, h); w[0] = rise * (1 - day); w[1] = day * (1 - eve); w[2] = eve * (1 - dark); w[3] = 1 - rise + dark * eve; const float s = w[0] + w[1] + w[2] + w[3]; for (int i = 0; i < 4; ++i) w[i] /= s;
}
static Col tonWeg(int r, const float w[4], Col RegionAir::* c) { V3 l; for (int k = 0; k < 4; ++k) if (w[k] > 0) { const Col q = regionAir(r, k).*c; l += V3{std::log(std::max(q.r, 1e-4f)), std::log(std::max(q.g, 1e-4f)), std::log(std::max(q.b, 1e-4f))} * w[k]; } return {std::exp(l.x), std::exp(l.y), std::exp(l.z), 1}; }
const RegionAir& regionAir(int r, int part) { return regionBook(r).air[std::clamp(part, 0, 3)]; }
RegionAir over(int part, Col zenith, Col horizon, Col sun, float haze, float mist, Col mistC) { // der gewohnte Talhimmel dieser Tageszeit (AeSkyValley, AeSunColor), gemittelt ueber die Himmelsrichtungen
	static const Col zen[4] = {{.146f, .272f, .564f, 1}, {.115f, .285f, .60f, 1}, {.146f, .272f, .564f, 1}, {.012f, .022f, .070f, 1}}, hor[4] = {{.76f, .73f, .70f, 1}, {.62f, .78f, .86f, 1}, {.76f, .73f, .70f, 1}, {.045f, .075f, .150f, 1}}, light[4] = {{2.41f, 1.46f, .87f, 1}, {2.25f, 1.86f, 1.36f, 1}, {2.41f, 1.46f, .87f, 1}, {.16f, .24f, .42f, 1}};
	auto by = [](Col a, Col b) { return Col{a.r / b.r, a.g / b.g, a.b / b.b, 1}; }; RegionAir a; a.zenith = by(zenith, zen[part]); a.horizon = by(horizon, hor[part]); a.sun = by(sun, light[part]); a.haze = haze; a.mist = mist; a.mistC = mistC; a.mistC.a = 1; return a;
}
static void addAir(RegionAir& o, const RegionAir& a, float k) {
	auto c = [k](Col& x, const Col& y) { x.r += y.r * k; x.g += y.g * k; x.b += y.b * k; x.a += y.a * k; }; c(o.sun, a.sun); c(o.zenith, a.zenith); c(o.horizon, a.horizon); c(o.ground, a.ground); c(o.grade, a.grade); c(o.mistC, a.mistC);
	o.haze += a.haze * k; o.wind += a.wind * k; o.mist += a.mist * k; o.mistTop += a.mistTop * k; o.sat += a.sat * k; o.contrast += a.contrast * k; o.stars += a.stars * k; o.dark += a.dark * k;
}
static RegionAir noAir() { RegionAir a; a.sun = a.zenith = a.horizon = a.ground = a.grade = a.mistC = {0, 0, 0, 0}; a.haze = a.wind = a.mist = a.mistTop = a.sat = a.contrast = a.stars = a.dark = 0; return a; }

constexpr float kStill = 255.f;   // so weit reicht das alte Tal, wie es immer war
constexpr float kSoft = 45.f;     // Himmel und Wetter mitteln ueber diesen Umkreis: Uebergaenge werden 80 bis 140 m breit
static const V2 kTaps[5] = {{0, 0}, {kSoft, 0}, {-kSoft, 0}, {0, kSoft}, {0, -kSoft}};
static bool stillValley(V3 p) { return sqr(p.x) + sqr(p.y) < sqr(kStill - kSoft); }
static void skyMix(V3 p, float w[kRegions]) { // Gewichte aller Gebiete, Summe 1, stetig ueber Ort und Hoehe
	std::fill(w, w + int(kRegions), 0.f); if (stillValley(p)) w[0] = 1; else for (const V2 t : kTaps) { float l[kLands]; landMix(p.x + t.x, p.y + t.y, l); for (size_t k = 0; k < kLands; ++k) w[k] += l[k] * .2f; }
	auto lay = [&](int r, float k) { if (k <= 0) return; for (int i = 0; i < kRegions; ++i) w[i] *= 1 - k; w[r] += k; }; lay(kRegElysara, smooth(kDeckZ - 30.f, kDeckZ + 40.f, p.z)); lay(kRegUmbrael, smooth(8.f, -52.f, p.z));
	if (fernAt(p) == Fern::Mond) { std::fill(w, w + int(kRegions), 0.f); w[kRegMond] = 1; return; } for (const RegionBox& b : kBoxes) { const V3 d{std::fabs(p.x - b.c.x) - b.half.x, std::fabs(p.y - b.c.y) - b.half.y, std::fabs(p.z - b.c.z) - b.half.z}; lay(b.region, 1 - smooth(-50.f, 0.f, std::max(d.x, std::max(d.y, d.z)))); }
}
static Clime clime(const Game& g, V3 p) { Clime c; c.t = g.time; c.hour = g.hour; c.day = g.sun(); c.rain = g.rain; c.cloud = g.cloud; c.seed = g.seed; c.p = p; return c; }
static void addWeather(Weather2& o, const Weather2& a, float k) { float* const x = &o.rain; const float* const y = &a.rain; static_assert(sizeof(Weather2) == 11 * sizeof(float)); for (int i = 0; i < 11; ++i) x[i] += y[i] * k; }
static Weather2 weatherMix(const Clime& c, const float w[kRegions]) { Weather2 o; o.cloud = 0; for (int i = 0; i < kRegions; ++i) if (w[i] > .0005f) addWeather(o, regionBook(i).weather(c), w[i]); return o; }

static SkyTone turmLuft(const Game& g) { // im Turm der Winde: je Stimmung eine eigene Luft, unabhaengig von der Uhr; bei Dunkelheit bleibt nur ein Rest
	struct Luft { Col zen, hor, sun; float haze, mist; Col mistC; float sat, stars; }; static const Luft L[kTurmStimmungen] = {{{.045f, .070f, .055f, 1}, {.17f, .20f, .14f, 1}, {.95f, 1.0f, .66f, 1}, 1.6f, .30f, {.30f, .36f, .26f, 1}, 1, 0}, {{.10f, .070f, .050f, 1}, {.36f, .25f, .15f, 1}, {1.7f, 1.15f, .62f, 1}, 1.5f, .18f, {.52f, .38f, .24f, 1}, 1.04f, 0}, {{.13f, .30f, .58f, 1}, {.72f, .80f, .80f, 1}, {2.5f, 2.0f, 1.42f, 1}, 1.0f, .12f, {.86f, .88f, .80f, 1}, 1.08f, 0}, {{.045f, .062f, .11f, 1}, {.22f, .28f, .38f, 1}, {.72f, .90f, 1.30f, 1}, 2.2f, .35f, {.34f, .42f, .54f, 1}, .90f, 0}, {{.045f, .065f, .22f, 1}, {.78f, .56f, .46f, 1}, {2.3f, 1.62f, 1.05f, 1}, .9f, .22f, {.90f, .72f, .62f, 1}, 1.06f, 2.2f}};
	const TurmStock& s = g.mod.turm.plan(); const Luft& l = L[size_t(std::clamp(s.stimmung, 0, kTurmStimmungen - 1))]; const float d = s.regel == TurmRegel::Dunkel ? .22f : 1.f; float part[4]; dayMix(g.hour, part); RegionAir a = noAir(); for (int k = 0; k < 4; ++k) if (part[k] > 0) addAir(a, over(k, l.zen * d, l.hor * d, l.sun * d, l.haze, l.mist, l.mistC * d), part[k]);
	SkyTone t; t.sun = a.sun; t.zenith = a.zenith; t.horizon = a.horizon; t.ground = {1, 1, 1, 1}; t.haze = a.haze; t.dark = 0; t.sat = l.sat; t.contrast = 1; t.wind = s.regel == TurmRegel::Gegenwind ? 2.2f : 1.f + .012f * float(s.nr); t.mist = l.mist; t.mistTop = kTurmMid.z + 1.2f; t.stars = l.stars; t.mistC = a.mistC; t.grade = {1, 1, 1, 0}; return t;
}
static SkyTone rissLuft(const Game& g) { // kein Tag, keine Nacht: jeder Riss hat seinen Ton
	const RissPlan& P = g.mod.riss.plan(); const RissTon& l = rissTon(P.ton); const float d = P.regel(kRissDunkel) ? .30f : 1.f; float part[4]; dayMix(g.hour, part); RegionAir a = noAir(); for (int k = 0; k < 4; ++k) if (part[k] > 0) addAir(a, over(k, l.zen * d, l.hor * d, l.sun * d, l.haze, l.mist, l.mistC * d), part[k]);
	SkyTone t; t.sun = a.sun; t.zenith = a.zenith; t.horizon = a.horizon; t.ground = {1, 1, 1, 1}; t.haze = a.haze; t.dark = 0; t.sat = l.sat; t.contrast = 1; t.wind = 1.1f; t.mist = l.mist; t.mistTop = kRissMid.z - 7.f; t.stars = l.stars; t.mistC = a.mistC; t.grade = {1, 1, 1, 0}; return t;
}
static SkyTone himmelTon(const Game& g, V3 cam) {
	if (fernAt(cam) == Fern::Turm) return turmLuft(g); if (fernAt(cam) == Fern::Riss) return rissLuft(g);
	float w[kRegions], part[4]; skyMix(cam, w); dayMix(g.hour, part); SkyTone t; t.mistC = {.8f, .84f, .88f, 1}; const float dusk = g.eclipse(cam); t.dark = dusk; if (w[0] >= 1) return t;
	RegionAir a = noAir(); for (int r = 0; r < kRegions; ++r) if (w[r] > 0) for (int k = 0; k < 4; ++k) if (part[k] > 0) addAir(a, regionAir(r, k), w[r] * part[k]);
	{ float q[4]; tonMix(g.hour, q); a.sun = a.zenith = a.horizon = {0, 0, 0, 0}; for (int r = 0; r < kRegions; ++r) if (w[r] > 0) for (Col RegionAir::* n : {&RegionAir::sun, &RegionAir::zenith, &RegionAir::horizon}) { const Col v = tonWeg(r, q, n); Col& o = a.*n; o = {o.r + v.r * w[r], o.g + v.g * w[r], o.b + v.b * w[r], o.a + w[r]}; } }
	Weather2 W; W.cloud = 0; if (stillValley(cam)) W = weatherMix(clime(g, cam), w); else for (const V2 q : kTaps) addWeather(W, weatherMix(clime(g, cam + V3{q.x, q.y, 0}), w), .2f); // Nebelbaenke bekommen einen weichen Rand
	const float out = 1 - w[0], st = stormAt(shutLands(g.f), cam.x, cam.y) * smooth(kDeckZ + 20.f, kDeckZ - 50.f, cam.z) * smooth(-60.f, -10.f, cam.z), night = part[3]; auto toward = [](Col& c, Col q, float k) { c = mix(c, Col{c.r * q.r, c.g * q.g, c.b * q.b, c.a}, sat(k)); };
	// Wetter faerbt die Luft: Sand gelb und dicht, Schneetreiben weiss, Gewitter schiefergrau, Asche braun
	const float sand = W.sand * out, snow = smooth(.35f, 1.f, W.snow) * out, ash = smooth(.40f, 1.f, W.ash) * out, th = W.thunder * out, fog = W.fog * out, hint = W.warn * out, sandy = w[int(Land::Uhr)], cool = w[int(Land::Glas)] + w[int(Land::Frost)] + w[kRegSturm];
	a.haze += 6.5f * sqr(sand) + 5.f * snow + 2.4f * ash + 1.8f * fog + 1.2f * th + 3.f * st; a.mist = sat(a.mist + .75f * fog); a.mistTop += 5.f * fog;
	toward(a.sun, {.62f, .52f, .40f, 1}, sand); toward(a.zenith, {1.35f, 1.f, .62f, 1}, sand); toward(a.horizon, {1.02f, .84f, .60f, 1}, sand); toward(a.sun, {.60f, .62f, .68f, 1}, snow); toward(a.zenith, {1.5f, 1.3f, 1.15f, 1}, snow * (1 - night)); toward(a.sun, {.52f, .44f, .40f, 1}, ash); toward(a.zenith, {.72f, .62f, .56f, 1}, ash);
	toward(a.sun, {.42f, .48f, .60f, 1}, th); toward(a.zenith, {.42f, .46f, .52f, 1}, th); toward(a.horizon, {.50f, .54f, .60f, 1}, th); toward(a.zenith, {.66f, .68f, .74f, 1}, hint * cool); toward(a.horizon, {.80f, .64f, .46f, 1}, hint * sandy); toward(a.sun, {.55f, .60f, .68f, 1}, st); toward(a.horizon, {.70f, .76f, .84f, 1}, st);
	a.sat *= 1 - .20f * th - .14f * snow - .18f * st - .10f * fog; a.contrast *= 1 - .10f * snow - .10f * sand - .06f * fog; a.stars *= (1 - sat(W.cloud * 1.2f - .5f)) * (1 - .9f * sand) * (1 - .8f * fog); a.wind *= 1 + .9f * W.gust * out + 1.1f * st;
	if (sand > .01f) a.grade = mix(a.grade, Col{1.12f, .98f, .78f, .5f}, sat(sand)); if (snow > .01f) a.grade = mix(a.grade, Col{.95f, 1.f, 1.06f, .45f}, snow);
	if (w[int(Land::Nebel)] > 0) if (static const LandSite* const hl = landSite("dorf.elfen"); hl) { // ueber der Lichtung von Hochlaub steht der Nebel duenner: Farbe unten, Tiefe zwischen den Staemmen
		const float k = 1 - smooth(55.f, 150.f, len(cam.xy() - hl->p)); a.mist *= 1 - .74f * k; a.haze *= 1 - .46f * k; a.sat *= 1 + .10f * k; toward(a.sun, {1.22f, 1.12f, .92f, 1}, k * (1 - night)); }
	float base = 0, land = 0, ground = 0; for (size_t k = 0; k < kLands; ++k) { base += w[k] * landDef(Land(k)).base; land += w[k]; } if (land > .01f) { base /= land; for (const V2 q : kTaps) ground += .2f * std::max(kSeaZ, outland(cam.x + q.x * 1.4f, cam.y + q.y * 1.4f)); } // Nebel liegt in den Mulden, nicht auf den Kuppen
	t.sun = a.sun; t.zenith = a.zenith; t.horizon = a.horizon; t.ground = a.ground; t.haze = a.haze; t.dark = std::max(a.dark, dusk); t.sat = a.sat; t.contrast = a.contrast; t.wind = a.wind; t.mist = sat(a.mist); t.mistTop = land > .01f ? mix(base, ground, .6f * smooth(kStill, 340.f, len(cam.xy()))) + a.mistTop : a.mistTop; t.stars = a.stars; t.mistC = a.mistC; t.grade = a.grade; return t;
}

SkyTone skyTone(const Game& g, V3 cam) { // im Berg weder Dunst noch Bodennebel, und der Himmel hoert auf zu faerben, je tiefer man steht
	SkyTone t = himmelTon(g, cam); const float b = bergAnteil(cam); if (b <= 0) return t; const float tief = smooth(kLochX0 + 26.f, kLochX0 + 48.f, cam.x), d = mix(1.f, mix(.40f, .05f, tief), b); const auto zu = [&](Col& c, float k, Col ton) { c = mix(c, Col{c.r * k * ton.r, c.g * k * ton.g, c.b * k * ton.b, c.a}, b); };
	zu(t.zenith, d, {1.15f, .95f, .80f, 1}); zu(t.horizon, d, {1.15f, .95f, .80f, 1}); zu(t.ground, d, {1, 1, 1, 1}); zu(t.sun, 1 - tief, {1, 1, 1, 1}); t.haze = mix(t.haze, .30f, b); { const LandSite* const D = landSite("dorf.zwerge"); const float s = smooth(kSchachtMitte.x - 24.f, kSchachtMitte.x - 15.f, cam.x) * b; t.mist = t.mist * (1 - b) + .42f * s; if (s > 0 && D) { t.mistTop = mix(t.mistTop, D->z - 9.f, std::min(1.f, s * 4)); t.mistC = mix(t.mistC, Col{.34f, .19f, .095f, 1}, std::min(1.f, s * 4)); } } /* im Schacht liegt unten warmer Dunst, nach oben klar */ t.sat = mix(t.sat, 1.04f, b); t.contrast = mix(t.contrast, 1.16f, b); t.stars *= 1 - b; t.wind *= 1 - b; t.grade = mix(t.grade, Col{1.03f, 1.f, .95f, .35f}, b); return t;
}

// ------------------------------------------------------------------ Wetter
Spell spell(const Clime& c, uint32_t salt, float period, float length, float ramp, float lead) {
	const double k = std::floor(c.t / double(period)); const float room = std::max(1.f, period - length - lead - 6.f), start = lead + 3.f + room * hash2(int(std::fmod(k, 1048576.0)), int(c.seed & 0xffffu), salt), x = float(c.t - k * double(period)) - start;
	return {smooth(0, ramp, x) * smooth(length, length - ramp, x), smooth(-lead, -lead * .3f, x) * smooth(ramp, 0, x)};
}
float patches(const Clime& c, float size, V2 v, uint32_t salt) { auto at = [&](float p, float q) { return float(std::fmod((double(p) - double(q) * c.t) / double(size), 65536.0)); }; return vnoise(at(c.p.x, v.x), at(c.p.y, v.y), salt + (c.seed & 0xffffu) * 131u); }
static bool inside(V3 p) { return p.z <= kDeckZ && p.z > -30.f && sqr(p.x) + sqr(p.y) < sqr(kStill); }
Weather2 weatherAt(const Game& g, V3 p) {
	if (bergInnen(p)) { Weather2 w; w.cloud = 0; return w; } // im Berg gibt es kein Wetter
	if (fernAt(p) == Fern::Riss) { Weather2 w; w.cloud = .1f; w.gust = .15f; return w; } if (fernAt(p) == Fern::Turm) { Weather2 w; const int k = g.mod.turm.plan().stimmung; w.cloud = k == 3 ? .8f : k == 4 ? .1f : .2f; w.gust = k == 3 ? .7f : .2f; w.spores = k == 2 ? .5f : 0.f; return w; } const Clime c = clime(g, p); if (inside(p)) return regionTal().weather(c); const int r = regionAt(p); if (r >= int(kLands)) return regionBook(r).weather(c); if (p.z <= -30.f) { Weather2 w; return w; }
	float w[kRegions] = {}; landMix(p.x, p.y, w); return weatherMix(c, w);
}
float foeSight(const Game& g, V3 p) { if (inside(p)) return 1; const Weather2 w = weatherAt(g, p); return clampf(1.f - .60f * w.sand - .30f * w.fog - .30f * smooth(.4f, 1.f, w.snow) - .22f * smooth(.4f, 1.f, w.ash), .45f, 1.f); }
float Game::rainAt(V3 p) const { return bergInnen(p) ? 0.f : inside(p) ? rain : weatherAt(*this, p).rain; }
float Game::cloudAt(V3 p) const { return bergAnteil(p) >= 1 ? 0.f : inside(p) ? cloud : realmAt(p) == Realm::Valley || fernAt(p) == Fern::Sturm || fernAt(p) >= Fern::Gerippe ? weatherAt(*this, p).cloud : cloud; }
float Game::wetAt(V3 p) const { // draussen gibt es keinen gespeicherten Boden: nass ist, wo es eben noch geregnet hat oder Wasser steht
	if (inside(p)) return std::max(wet, rain); if (realmAt(p) != Realm::Valley || p.z <= -30.f) return weatherAt(*this, p).rain;
	float w[kRegions] = {}; landMix(p.x, p.y, w); Clime c = clime(*this, p); float o = 0; for (const float back : {0.f, 25.f, 70.f}) { c.t = time - double(back); const float k = weatherMix(c, w).rain * (1 - back / 130.f); o = std::max(o, k); } o = std::max(o, w[0] * std::max(wet, rain)); return sat(std::max(o, landWet(p.x, p.y)));
}

// ------------------------------------------------------------------ Blitz: Feld aus Zellen, jede wuerfelt alle 6.5 Sekunden. Er sucht sich die hoechste Stelle.
void strikesNear(const Game& g, V3 near, float r, std::vector<Strike2>& out) {
	constexpr float C = 200, T = 6.5f; Clime c = clime(g, near); const int reg = regionAt(near); const bool isle = reg == kRegSturm; if (!isle && (realmAt(near) != Realm::Valley || inside(near))) return;
	{ float w[kLands]; landMix(near.x, near.y, w); if (!isle && w[size_t(Land::Glas)] < .02f && r < 150) return; }
	const int x0 = int(std::floor((near.x - r) / C)), x1 = int(std::floor((near.x + r) / C)), y0 = int(std::floor((near.y - r) / C)), y1 = int(std::floor((near.y + r) / C)); const double n0 = std::floor(g.time / double(T));
	for (int y = y0; y <= y1; ++y) for (int x = x0; x <= x1; ++x) for (int k = -1; k <= 1; ++k) {
		const double n = n0 + k; const int slot = int(std::fmod(n, 1048576.0)); const uint32_t key = uint32_t(x + 512) * 1024u + uint32_t(y + 512); const double at = (n + .1 + .8 * double(hash2(slot, int(key), 131))) * double(T); const float age = float(g.time - at); if (age < -kStrikeWarn || age > 5) continue;
		V3 p{(float(x) + .5f) * C, (float(y) + .5f) * C, near.z}; float best = -1e9f; for (uint32_t j = 0; j < 6; ++j) { const float qx = (float(x) + hash2(slot, int(key), 140 + j)) * C, qy = (float(y) + hash2(slot, int(key), 150 + j)) * C, l = isle ? -1e8f : landHeight(qx, qy); float h = l; if (float iz; isle && sturmGrund(qx, qy, iz)) h = iz; if (h > best) { best = h; p = {qx, qy, h}; } } if (isle) { if (best < 0) continue; /* neben den Inseln trifft er nur Wolken */ float d = 14; const V3 o = p; for (const V3& s : sturmStangen()) if (const float e = distXY(s, o); e < d) { d = e; p = s; } } if (distXY(p, near) > r) continue;
		c.p = p; c.t = at; float w[kRegions] = {}; if (isle) w[kRegSturm] = 1; else landMix(p.x, p.y, w); const float th = weatherMix(c, w).thunder; if (hash2(slot, int(key), 160) > .85f * smooth(.25f, .9f, th)) continue; out.push_back({p, age, uint32_t(slot) * 4099u + key}); }
}
bool strikeAt(const Game& g, V3 near, float& age, V3& at) { std::vector<Strike2> v; strikesNear(g, near, 260, v); bool hit = false; for (const Strike2& s : v) if (s.age >= 0 && (!hit || s.age < age)) { hit = true; age = s.age; at = s.at; } return hit; }
} // namespace aether
