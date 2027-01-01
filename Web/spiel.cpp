// Das Spiel fuer den Browser: eine Session, ein Frame, sonst nur Ausgaenge. Alle Zeiger gelten bis zum naechsten Aufruf.
// Eingaben: tasten, tippen, schritt. Ausgaben: bild_aus.h (Zeichner), tafel (Oberflaeche des Kerns), klang_aus.h (Klang), ui_aus.h (HTML-Oberflaeche), Module.sichern (Dateien).
#include "Aether/Fernwelt.h"
#include "Aether/Chute.h"
#include "Aether/Errand.h"
#include "Aether/Tale.h"
#include "Aether/Realm.h"
#include "Aether/Hero.h"
#include "Aether/Items.h"
#include "Aether/Session.h"
#include "Aether/Body.h"
#include "Aether/Larder.h"
#include "bild_aus.h"
#include "klang_aus.h"
#include "ui_aus.h"
#if __has_include("stand_aus.h") // Spielstaende mit Karten und Vorgaengern (Web/ui/staende.js)
#include "stand_aus.h"
#define STAND_NEU stand::quelle(S, files)
#else
#define STAND_NEU (void)0
#endif
#include <emscripten.h>
#include <cmath>
#include <cstdint>
#include <map>
#include <vector>
using namespace aether;

namespace {
Session S; Game& g = S.g; Show& s = S.s; Frame F;
std::map<std::string, std::string> files;                       // alles, was gespeichert ist; der Browser legt jede Aenderung ab
bool alt = false; /* alter Zeichner */ InputState in; float W = 1280, H = 720; uint32_t epoch = 0; std::vector<Cue> cues; std::string out;
uint8_t byte(float x) { return eckeByte(x); }

EM_JS(void, upload, (const char* id, int mat, const void* v, int nv, const void* i, int ni, const void* inst, int n), {
	Module.mesh(UTF8ToString(id), mat, HEAPU8.slice(v, v + nv * 28),
		HEAPU32.slice(i >>> 2, (i >>> 2) + ni),
		n ? HEAPF32.slice(inst >>> 2, (inst >>> 2) + n * 12) : null);
});
void mesh(const char* id, int mat, const Mesh& m, const std::vector<float>& inst = {}) {
	if (m.i.empty()) return;
	static std::vector<Ecke28> vertices;
	vertices.clear();
	vertices.reserve(m.v.size());
	for (const auto& v : m.v) vertices.push_back(ecke28(v));
	upload(id, mat, vertices.data(), vertices.size(), m.i.data(), m.i.size(), inst.data(), inst.size() / 12);
}
void geo(const Geo& a, const std::vector<float>& inst = {}) {
	for (int k = 0; k < int(Mat::Count); ++k) mesh(a.id.c_str(), k, a.m[k], inst);
}
void fest(size_t i) { // festes Netz der Welt: die Ecken liegen schon gepackt da (World::packen)
	const Geo& a = g.world.geos[i]; for (size_t k = 0; k < size_t(Mat::Count); ++k) if (const auto* d = g.world.gepackt(i, k); d && !a.m[k].i.empty()) upload(a.id.c_str(), int(k), d->data(), int(d->size()), a.m[k].i.data(), int(a.m[k].i.size()), nullptr, 0); else mesh(a.id.c_str(), int(k), a.m[k]);
}
} // namespace
#include "land_aus.h"
namespace {
void lights(const std::vector<Light>& ls) {
	for (const auto& l : ls) EM_ASM({
		Module.lights.push([$0,$1,$2,$3,$4,$5,$6,$7,$8]);
	}, l.p.x,l.p.y,l.p.z,l.c.r,l.c.g,l.c.b,l.radius,l.power,l.indoor ? 2 : int(l.nightOnly));
}
void actors() { // nur fuer den alten Zeichner (?bild=alt): alles Bewegliche in jedem Bild neu
	Geo combined;
	auto put = [&](const Geo& a, Xf x) {
		for (size_t k = 0; k < size_t(Mat::Count); ++k)
			if (!a.m[k].empty()) combined.m[k].append(a.m[k], x);
	};
	auto figure = [&](const Figure& f) { Geo a; f.build(a); put(a, {f.origin, {}}); };
	if (!s.cam.hideLocal) figure(s.pl[size_t(S.local)]);
	for (size_t i = 0; i < s.np.size(); ++i)
		if (s.npVisible[i] && dist(g.npcs[i].m.p, s.cam.out.p) < 90) figure(s.np[i]);
	for (size_t i = 0; i < g.world.dyn.size(); ++i)
		if (s.dynOn[i]) put(g.world.dyn[i].geo, s.dynX[i]);
	for (const Part& p : s.parts) for (auto x : p.at) put(p.geo, x);
	Geo fx, solid;
	s.fx.build(g, s.pl, s.cam.out, fx);
	put(fx, {s.fx.origin, {}});
	s.fx.solids(g, solid);
	geo(combined); geo(solid); geo(s.canal); geo(s.night); geo(g.buildGeo);
	lights(s.lights);
}
void staude(size_t k) { // eine Pflanzensorte mit allen Standorten
	const World& w = g.world; const auto& a = w.protos[k]; std::vector<float> data;
	for (const auto& i : w.orte(k)) { if (i.proto != k) continue; const auto& p = i.x.p; const auto& q = i.x.q; data.insert(data.end(), {p.x,p.y,p.z,i.scale,q.x,q.y,q.z,q.w,i.tint.r,i.tint.g,i.tint.b,1.f}); }
	if (!data.empty()) { geo(a, data); if (k < w.mittel.size() && !w.mittel[k].id.empty()) geo(w.mittel[k], data); }
}
std::vector<uint8_t> fernLicht[kFernOrte]; // vorgerechnete Verdeckung je Ort, dieselbe Reihenfolge wie die Ecken
void worldNets() { // feste Netze der Welt an Module.mesh und Module.lights
	const World& w = g.world; const World::Hang& H = w.hang; const bool da = H.f != Fern::Kein; // der Ort hinter dem Portal kommt eigens, siehe fernNetze
	for (size_t i = 0; i < (da ? H.geos : w.geos.size()); ++i) fest(i);
	for (const auto& a : w.chunks) geo(a);
	for (const auto& a : hamletNets(w, [](V3) { return 2; })) geo(a); // Doerfer von fern; nahe Haeuser holt Web/bild/dorf.js
	for (size_t k = 0; k < (da ? H.protos : w.protos.size()); ++k) staude(k);
	for (const auto& a : w.sheets) mesh(a.id.c_str(), a.fall ? 100 : int(Mat::Water), a.m);
	mesh("wasser", int(Mat::Water), w.water);
	mesh("fall", 100, w.fall);
	mesh("wolkenmeer", int(Mat::Cloud), w.cloudSea);
	lights(w.lights);
}

// Ein Schritt. Was bei mehreren Schritten je Bild unterwegs entsteht (Funken, Formen, Klaenge, Stoesse), geht nicht verloren
void step(float dt, bool last, std::vector<Spark>& sp, std::vector<Shape>& bo, Kick& kick) {
	s.staged = !alt; S.frame(dt, in, W, H); klang::schritt(s); in.press.clear(); in.release.clear(); in.mouse = {}; in.typed.clear(); in.cursorMoved = in.lost = false; cues.insert(cues.end(), s.cues.begin(), s.cues.end());
	Stage& st = s.stg; Kick& k = st.kick; if (!last) { sp.insert(sp.end(), st.sparks.begin(), st.sparks.end()); bo.insert(bo.end(), st.born.begin(), st.born.end()); kick.stop = std::max(kick.stop, k.stop); kick.trauma = std::max(kick.trauma, k.trauma); if (k.flash > kick.flash) { kick.flash = k.flash; kick.flashC = k.flashC; } return; }
	if (!sp.empty()) st.sparks.insert(st.sparks.begin(), sp.begin(), sp.end()); if (!bo.empty()) st.born.insert(st.born.begin(), bo.begin(), bo.end()); k.stop = std::max(k.stop, kick.stop); if (kick.flash > k.flash) { k.flash = kick.flash; k.flashC = kick.flashC; }
}
void words(const char* t, std::vector<std::string>& to) { while (*t) { const char* e = t; while (*e && *e != ' ') ++e; if (e > t) to.emplace_back(t, e); t = *e ? e + 1 : e; } }
const char* keep(std::string t) { out = std::move(t); return out.c_str(); }
struct TafelBefehl { int first, count; uint32_t text; float x, y, size, c[4]; int align, bold; };
std::vector<TafelBefehl> tafel_; uint32_t tafelKopf[4]; float halt_ = 0, stoss_ = 0;
}

extern "C" {
// Beim Bau dieselbe Welt im selben WebAssembly-Modul mit voller Verdeckung erzeugen. Der Zeichner uebernimmt genau ein Alpha-Byte je Eckpunkt.
EMSCRIPTEN_KEEPALIVE void bakeLight() {
	g.init(true); std::vector<uint8_t> light; for (const auto& a : g.world.geos) for (const auto& m : a.m) for (const auto& v : m.v) light.push_back(byte(v.c.a));
	for (int f = 1; f < int(Fern::Count); ++f) if (fernTeile(Fern(f)) > 2) { World o; spiegelTal(&g.world); fernWelt(o, Fern(f), &g.world.terrain); std::vector<uint8_t> t; for (const auto& a : o.geos) for (const auto& m : a.m) for (const auto& v : m.v) t.push_back(byte(v.c.a)); const uint32_t n = uint32_t(t.size()); light.push_back(uint8_t(f)); for (int k = 0; k < 4; ++k) light.push_back(uint8_t(n >> (8 * k))); light.insert(light.end(), t.begin(), t.end()); } // die Orte hinter den Portalen danach: Nummer, Zahl, Bytes
	EM_ASM({ Module.light = HEAPU8.slice($0, $0 + $1); }, light.data(), light.size());
}

// Dateien: vor start alles Gespeicherte hereinreichen, danach meldet Module.sichern(name, text) jede Aenderung
EMSCRIPTEN_KEEPALIVE void datei(const char* name, const char* text) { files[name] = text; }
EMSCRIPTEN_KEEPALIVE const char* dateiText(const char* name) { const auto i = files.find(name); return i == files.end() ? "" : i->second.c_str(); }

// Vorrat: Tiere und grosse Gegner im Voraus bauen (Aether/Larder.h). Die Hueter bauen sich beim Annaehern, ihre Haeute bleiben deshalb liegen. Das Teuerste daran, die Haeute, rechnet Web/licht.mjs beim Bau und legt sie in vorrat.bin ab
EMSCRIPTEN_KEEPALIVE int vorratTeile() { return larderParts(); }
EMSCRIPTEN_KEEPALIVE void vorratTeil(int k) { peltOnce(true); larderPart(k); peltOnce(false); }
EMSCRIPTEN_KEEPALIVE const char* vorratName(int k) { return larderName(k); }
EMSCRIPTEN_KEEPALIVE const char* vorratHaut(int k) { return larderSkin(k); }
EMSCRIPTEN_KEEPALIVE int vorratOeffnen(const uint8_t* d, size_t n) { return peltOpen(d, n); } // vor dem ersten Teil
EMSCRIPTEN_KEEPALIVE void vorratPacken() { peltKeep(true); larderAll(); const std::string t = peltFile(); EM_ASM({ Module.vorrat = HEAPU8.slice($0, $0 + $1); }, t.data(), t.size()); }

// Der neue Koerper der Menschen (Aether/Body.h). Fehlt die Datei oder ist sie kaputt, bleibt die alte Figur
EMSCRIPTEN_KEEPALIVE int koerperOeffnen(const uint8_t* d, size_t n) { return loadBody(d, n); }

EMSCRIPTEN_KEEPALIVE int bauTeile() { return World::kParts; }
EMSCRIPTEN_KEEPALIVE void bauTeil(int k) { g.world.buildPart(k, false); } // vor start, der Reihe nach: dazwischen kommt der Browser zum Zeichnen
EMSCRIPTEN_KEEPALIVE int start(const uint8_t* light, size_t size) {
	Options::browser = true;
	g.init(!light);
	if (light) {
		size_t offset = 0; for (auto& a : g.world.geos) for (auto& m : a.m) for (auto& v : m.v) { if (offset >= size) return 0; v.c.a = light[offset++] / 255.f; }
		while (offset + 5 <= size) { const int f = light[offset]; uint32_t n = 0; for (int k = 0; k < 4; ++k) n |= uint32_t(light[offset + 1 + size_t(k)]) << (8 * k); offset += 5; if (f < 1 || f >= int(Fern::Count) || offset + n > size) return 0; fernLicht[f].assign(light + offset, light + offset + n); offset += n; }
		if (offset != size) return 0;
	}
	g.world.packen(); // ab hier braucht niemand mehr die vollen Ecken
	g.fern.ruhig = true; g.fern.verdeckung = [](Fern f, World& o) { const auto& L = fernLicht[size_t(f)]; size_t n = 0, i = 0; for (const auto& a : o.geos) for (const auto& m : a.m) n += m.v.size(); if (n != L.size()) return; for (auto& a : o.geos) for (auto& m : a.m) for (auto& v : m.v) v.c.a = L[i++] / 255.f; };
	S.files.read = [](const std::string& n, std::string& t) { const auto i = files.find(n); if (i == files.end() || i->second.empty()) return false; t = i->second; return true; };
	S.files.write = [](const std::string& n, const std::string& t) { files[n] = t; EM_ASM({ Module.sichern && Module.sichern(UTF8ToString($0), UTF8ToString($1)); }, n.c_str(), t.c_str()); return true; };
	s.staged = true; S.start(false, &g); epoch = S.epoch; bild::quelle(F, s.stg); klang::quelle(s, S.o); ui::quelle(S); STAND_NEU; worldNets(); return 1;
}
EMSCRIPTEN_KEEPALIVE int visible(const char* name) { return s.geoVisible(g, name); }

// Eingaben dieses Bildes, Tasten mit Unreal-Namen und Leerzeichen dazwischen
EMSCRIPTEN_KEEPALIVE void tasten(const char* press, const char* release) { words(press, in.press); words(release, in.release); }
EMSCRIPTEN_KEEPALIVE void tippen(const char* text) { in.typed += text; }
EMSCRIPTEN_KEEPALIVE void verloren() { in.lost = true; }
enum : int { Zeiger = 1, Finger = 2 };
// Ein gezeigtes Bild: hoechstens drei Schritte, was darueber liegt, verfaellt. Rueckgabe: Bits aus Stand
enum : int { WillZeiger = 1, WillText = 2, Haelt = 4, Titel = 8, Seite = 16, Baut = 32, Ziel = 64, Kampf = 128, Neu = 256, Haltet = 512, Redet = 1024, Wirt = 2048 };
EMSCRIPTEN_KEEPALIVE int schritt(float dt, float mx, float my, float cx, float cy, float lx, float ly, float rx, float ry, int flags) {
	in.mouse = in.mouse + V2{mx, my}; in.cursorMoved = flags & Zeiger; in.cursor = {cx, cy}; in.left = {lx, ly}; in.right = {rx, ry}; in.touch = flags & Finger;
	dt = clampf(dt, .001f, .1f); const int n = std::min(3, int(std::ceil(dt * 45))); const float d = std::min(dt / float(n), 1.f / 45); cues.clear();
	static std::vector<Spark> sp; static std::vector<Shape> bo; sp.clear(); bo.clear(); Kick kick; for (int i = 0; i < n; ++i) step(d, i + 1 == n, sp, bo, kick);
	halt_ = alt ? 0 : s.stg.kick.stop; stoss_ = std::max(kick.trauma, s.stg.kick.trauma);
	const bool neu = epoch != S.epoch; if (neu) { epoch = S.epoch; F.reset(); ++bild::Neu; klang::quelle(s, S.o); }
	const bool still = S.paused(); if (!alt) F.build(g, s, S.local, S.o, still ? 0.f : d * float(n), W, H, S.title, S.fade);
	const Player& P = g.players[size_t(S.local)]; return (S.wantsCursor() ? WillZeiger : 0) | (S.wantsText() ? WillText : 0) | (still ? Haelt : 0) | (S.title ? Titel : 0) | (S.hud.modal() ? Seite : 0) | (S.hud.build ? Baut : 0) | (!S.hud.useId.empty() ? Ziel : 0) | (g.armed(S.local) ? Kampf : 0) | (neu ? Neu : 0) | (P.lock.on() ? Haltet : 0) | (S.hud.lines() ? Redet : 0) | (S.hud.net.role == 1 ? Wirt : 0);
}
EMSCRIPTEN_KEEPALIVE float halt() { return halt_; }   // Sekunden, die das Bild nach einem Treffer innehaelt
EMSCRIPTEN_KEEPALIVE float stoss() { return stoss_; } // Wucht dieses Bildes, 0..1, fuer das Ruetteln
EMSCRIPTEN_KEEPALIVE void bildWelt() { worldNets(); } // noch einmal, wenn die Grafikkarte alles vergessen hat
EMSCRIPTEN_KEEPALIVE int fernStand() { return g.world.hang.f == Fern::Kein ? 0 : int(g.world.hang.stand); } // 0: kein Ort hinter den Portalen; aendert er sich, holt der Zeichner fernNetze neu
EMSCRIPTEN_KEEPALIVE void fernNetze() { const World& w = g.world; const World::Hang& H = w.hang; if (H.f == Fern::Kein) return; for (size_t i = H.geos; i < w.geos.size(); ++i) geo(w.geos[i]); for (size_t k = H.protos; k < w.protos.size(); ++k) staude(k); const size_t b = g.firstBuiltLight(); lights({w.lights.begin() + std::ptrdiff_t(b - H.lights), w.lights.begin() + std::ptrdiff_t(b)}); }
EMSCRIPTEN_KEEPALIVE int bildSichtbar(const float* kaesten, int n, uint8_t* aus) { return F.seen(g, s, kaesten, n, aus); } // je Kasten lo, hi: 0 ausser Sicht oder sicher verdeckt
EMSCRIPTEN_KEEPALIVE int bildSieht(float x0, float y0, float z0, float x1, float y1, float z1) { const float k[6] = {x0, y0, z0, x1, y1, z1}; uint8_t an = 1; F.seen(g, s, k, 1, &an); return an; } // dasselbe fuer einen beweglichen Kasten (Pflanzen, Figuren)
EMSCRIPTEN_KEEPALIVE void bildGroesse(float w, float h) { W = w; H = h; }

// Oberflaeche des Kerns: Dreiecke und Textzeilen (Aether/Ui.h). Kopf: Ecken, Zahl, Befehle, Zahl
EMSCRIPTEN_KEEPALIVE const uint32_t* tafel() {
	auto at = [](const void* p) { return uint32_t(reinterpret_cast<uintptr_t>(p)); }; const Ui& u = S.hud.ui; tafel_.clear(); for (const UiCmd& c : u.cmd) tafel_.push_back({c.first, c.count, at(c.text.c_str()), c.x, c.y, c.size, {c.c.r, c.c.g, c.c.b, c.c.a}, c.align, c.bold});
	tafelKopf[0] = at(u.v.data()); tafelKopf[1] = uint32_t(u.v.size()); tafelKopf[2] = at(tafel_.data()); tafelKopf[3] = uint32_t(tafel_.size()); return tafelKopf;
}

// Sitzung
EMSCRIPTEN_KEEPALIVE float option(const char* name) { for (const Options::Slider& q : Options::sliders()) if (std::string(name) == q.key) return S.o.*q.v; for (const Options::Toggle& q : Options::toggles()) if (std::string(name) == q.key) return S.o.*q.v ? 1.f : 0.f; return 0; }
EMSCRIPTEN_KEEPALIVE void masse(float schrift) { S.hud.scale = schrift; } // Zuschlag fuer kleine Bildschirme
EMSCRIPTEN_KEEPALIVE int sichern() { return !S.title && !g.intro && S.save("auto"); }                         // sofort, etwa wenn der Reiter verschwindet
EMSCRIPTEN_KEEPALIVE float seitSichern() { return S.sinceSave(); }
EMSCRIPTEN_KEEPALIVE void melde(const char* text) { S.hud.toast(text); }
EMSCRIPTEN_KEEPALIVE const char* wunsch() { if (S.sys.empty()) return ""; const HostReq q = S.sys.front(); S.sys.erase(S.sys.begin()); static const char* n[] = {"neu", "sichern", "laden", "gastgeber", "beitreten", "verlassen", "ende", "optionen", "titel"}; return keep(std::string(n[size_t(q.k)]) + " " + q.s); }

EMSCRIPTEN_KEEPALIVE void wunschNein(const char* text) { S.hud.net.busy = false; S.hud.net.status = text; S.hud.toast(text); }

// Klaenge dieses Bildes, je Zeile: Kennung x y z Lautstaerke Tonhoehe flach Zeit
EMSCRIPTEN_KEEPALIVE const char* klangliste() { std::string t; char b[160]; for (const Cue& c : cues) { std::snprintf(b, sizeof b, "%s %.2f %.2f %.2f %.3f %.3f %d %.3f\n", c.id.c_str(), c.p.x, c.p.y, c.p.z, c.vol, c.pitch, int(c.flat), c.at); t += b; } return keep(std::move(t)); }

// Lage der eigenen Figur, fuer Proben: x y z Gier Leben Haltung Stunde Merkerzahl
EMSCRIPTEN_KEEPALIVE const char* lage() { const Player& p = g.players[size_t(S.local)]; char b[200]; std::snprintf(b, sizeof b, "%.3f %.3f %.3f %.3f %.3f %d %.3f %d", p.m.p.x, p.m.p.y, p.m.p.z, p.m.yaw, p.fight.light, int(p.m.mode), g.hour, int(g.players.size())); return keep(b); }

// Alter Zeichner (?bild=alt): was er statt der Listen braucht
EMSCRIPTEN_KEEPALIVE void altesBild() { alt = true; }
EMSCRIPTEN_KEEPALIVE void draw() { actors(); }
EMSCRIPTEN_KEEPALIVE const float* sicht() {
	const auto& c = s.cam.out; const V3 t = c.p + rot(c.q, {8, 0, 0}), sun = g.sunDir(), pos = g.players[size_t(S.local)].m.p; const auto air = airAt(c.p, sun, g.hour, g.rain, g.cloud, g.eclipse(c.p)); static float view[32];
	const float data[] = {c.p.x, c.p.y, c.p.z, t.x, t.y, t.z, viewFov(c.fov, W, H), g.hour, g.rain, g.wet, air.over, float(g.time), s.exposure, s.under, sun.x, sun.y, sun.z, pos.x, pos.y, pos.z, air.heaven, air.abyss, air.veil, float(g.skyOpen()), s.sight.x, s.sight.y, s.sight.z, s.sightR, s.fx.push.x, s.fx.push.y, s.fx.push.z, s.fx.pushT};
	std::copy_n(data, 32, view); return view;
}

// Proben und Messseite: an einen Ort stellen, Merker setzen, Zustand lesen. Nur in einem Spiel benutzen, das nicht gespeichert wird
EMSCRIPTEN_KEEPALIVE void bildOrt(float x, float y, float z, float yaw, float pitch, float hour, float rain) {
	if (S.title) { S.newGame(); g.intro = false; S.hud.page = Page::None; }
	if (std::fabs(z + 999) < .5f) z = g.world.terrain.height(x, y) + .05f; // -999: auf dem Boden des Tals
	Mover& m = g.players[size_t(S.local)].m; m = {}; m.p = {x, y, z}; m.yaw = yaw; g.hour = hour; g.rain = g.wet = rain; g.weather = rain > .1f ? Weather::Rain : Weather::Clear; g.weatherT = 300;
	if (z > 200) for (const char* k : {"glocke.5", "himmel.offen", "garten.blueht"}) g.f.set(k, 1);
	s.cam.reset(m); s.cam.yaw = yaw; s.cam.pitch = pitch;
}
EMSCRIPTEN_KEEPALIVE void merke(const char* name, float wert) { g.f.set(name, wert); }
EMSCRIPTEN_KEEPALIVE float probeWert(const char* name) { return float(g.f.get(name)); }
EMSCRIPTEN_KEEPALIVE void probeNeu() { g.rebuild(); } // nach merke: Bauten aus den Merkern neu aufstellen
EMSCRIPTEN_KEEPALIVE int probeHueter(const char* id) { const Mover& m = g.players[size_t(S.local)].m; for (size_t i = 0; i < wardenDefs().size(); ++i) if (std::string(id) == wardenDefs()[i].id) return g.mod.hueter.start(g, int(i), 1, m.p + yawDir(m.yaw) * 9.f, 24) != nullptr; return 0; }
EMSCRIPTEN_KEEPALIVE int probeSchatz(int wacht) { Schaetze& Z = g.mod.schatz; for (int i = 0; i < 40; ++i) { const Schatzkarte k = Z.zeichne(g, 0, 3, false); if (!k.id || k.waechter() != (wacht != 0)) continue; Z.nimm(g, k, S.local); Player& p = g.players[size_t(S.local)]; p.m.teleport(k.p + V3{-1.6f, 0, .1f}, 0); return k.id; } return 0; } // eine Karte im Gepaeck und gleich am Kreuz, mit oder ohne Waechter. Gibt ihre Nummer
EMSCRIPTEN_KEEPALIVE int probeTurm(int nr) { if (nr > 0) { g.mod.turm.setze(g, nr); Player& p = g.players[size_t(S.local)]; if (dist(p.m.p, kTurmMid) > 60) { p.reise = kReiseTurm; p.reiseT = 0; } } return g.mod.turm.stock * 10 + int(g.mod.turm.lage); } // Stockwerk frisch beginnen, 0: nur fragen. Zehner: Lage (1 Ansage, 2 Lauf, 3 frei)
EMSCRIPTEN_KEEPALIVE int probeGesucht(int nr, float weit, int stufe) { const auto& G = gesuchte(); if (nr < 0 || nr >= int(G.size())) return 0; const Mover& m = g.players[size_t(S.local)].m; V3 p = m.p + yawDir(m.yaw) * weit; p.z = g.world.ground(p + V3{0, 0, 2}); Mob* b = g.spawnMob(G[size_t(nr)].kind, p); if (!b) return 0; b->mark = uint8_t(nr + 1); b->lvl = uint8_t(stufe); b->hp = b->full(); return 1; } // ein Gesuchter vor der Figur
EMSCRIPTEN_KEEPALIVE int probeWaffe(int art, int rar) { if (art < 0 || art >= int(Arm::Count)) return 0; g.f.set("p." + g.players[size_t(S.local)].id + ".klinge", 1); g.mod.rpg.grant(g, S.local, 30); Pack& p = g.mod.tasche.grant(g, S.local); Gear q; q.def = std::string("arm.") + armKey(Arm(art)); q.level = 30; q.plus = 3; q.rar = Rarity(rar); p.on[0] = g.mod.tasche.put(g, S.local, q); p.hand = 0; g.players[size_t(S.local)].fight.idle = 0; return 1; } // eine Waffe jeder Art in die Hand, die Figur steht auf Stufe 30
EMSCRIPTEN_KEEPALIVE int probeHeld(int volk, int wurf) { if (volk < 0 || volk >= int(Volk::Count)) return 0; heroKeep(g.f, g.players[size_t(S.local)].id, heroDice(uint32_t(wurf), volk, wurf % 2 ? 1.f : -1.f), HeroStart{}); return 1; } // eine gewuerfelte Figur dieses Volks
EMSCRIPTEN_KEEPALIVE float probeGlut() { auto& F = g.players[size_t(S.local)].fight; F.glow = 1; return F.glow; } // volle Glut, damit die Fertigkeiten sofort gehen
EMSCRIPTEN_KEEPALIVE int probeWesen(int art, float weit) { const Mover& m = g.players[size_t(S.local)].m; V3 p = m.p + yawDir(m.yaw) * weit; p.z = g.world.ground(p + V3{0, 0, 2}); return g.spawnMob(MobKind(art), p) != nullptr; }
static float stehtAuf(V3 q) { const RayHit h = g.world.col.ray(q, {0, 0, -1}, 3.f); const float e = g.world.terrain.height(q.x, q.y); return std::max(h.hit ? h.p.z : -1e9f, e < q.z ? e : -1e9f); } // Dielen oder Erde
static int neben(V3 p, float gier, int ab = 0) { static const float weit[] = {1.3f, 1.8f, .9f}; for (int k = ab; k < 48; ++k) { const float a = kTau * float(k % 16) / 16 + gier; const V3 q = p + yawDir(a) * weit[k / 16], z{q.x, q.y, stehtAuf(q + V3{0, 0, .5f})}; if (z.z > p.z + .5f || z.z < p.z - 1.6f || g.world.col.ray(z + V3{0, 0, 1.2f}, yawDir(a + kPi), .9f, true).hit) continue; const float h = g.hour; bildOrt(z.x, z.y, z.z + .05f, wrapPi(a + kPi), -.12f, h, 0); return k + 1; } return 0; } // freier Platz daneben ab Richtung ab, Blick darauf. Rueckgabe: naechste Richtung
EMSCRIPTEN_KEEPALIVE int probeZu(const char* name) { for (const Npc& n : g.npcs) if (n.name == name) return neben(n.m.p, n.m.yaw) > 0; return 0; }
EMSCRIPTEN_KEEPALIVE void probeRinne() { const ChutePath& P = chutePath(); const V3 d = norm(flat(P.dir(0))), q = P.at(0) - d * .5f; bildOrt(q.x, q.y, q.z + .25f, yawOf(d), -.12f, g.hour, 0); } // oberes Ende der Talrutsche, Blick hinab
EMSCRIPTEN_KEEPALIVE int probeStein(int i) { V3 p = threadStone(i); if (i == 1) p.z = g.world.terrain.height(p.x, p.y); return neben(p, 0); } // Fadenstein: 0 Himmel, 1 Tal, 2 Tiefe
EMSCRIPTEN_KEEPALIVE int probeGondel(int hinein) { if (hinein) { const V3 q = g.gondolaPose().at({0, 0, .05f}); bildOrt(q.x, q.y, q.z, 0, -.1f, g.hour, 0); } return Game::gondolaHolds(g.gondolaPose(), g.players[size_t(S.local)].m.p); }
EMSCRIPTEN_KEEPALIVE int probeFilm(const char* id, int was) { // 1: an den Ort der Szene, 2: den Film beginnen, sonst nur fragen. Rueckgabe: 0 kein Film, sonst 100 mal Zahl der Einstellungen plus laufende (1..)
	FilmRun& F = g.mod.film; if (was == 1) { const FilmDef d = filmOf(g, id); if (!d.gibt()) return 0; const V3 q{d.mitte.x, d.mitte.y, stehtAuf(d.mitte + V3{0, 0, 1.2f})}; bildOrt(q.x, q.y, (q.z > -1e8f ? q.z : d.mitte.z) + .05f, 0, -.05f, g.hour, 0); return 100 * int(d.shots.size()); }
	if (was == 2) { F.will = true; if (!F.an && !F.start(g, id, S.local)) return 0; } return F.an ? 100 * int(F.def.shots.size()) + F.shot + 1 : 0; }
EMSCRIPTEN_KEEPALIVE int probeSamen(int i, int was, int ab) { return i < 0 || i >= kSterne ? 0 : neben(was == 2 ? beetP(g.world, i) + V3{0, 0, .1f} : was ? tafelP(i) : samenP(i), 0, ab); } // neben Samen 0, Tafel 1, Beet 2
EMSCRIPTEN_KEEPALIVE void probeWal(float x, float y, float gier, float zeit) { // auf den Himmelswal, Ort und Blick in seiner Ruhelage (+x zum Kopf); zeit < 0: Uhr lassen
	if (zeit >= 0) g.time = double(zeit); g.f.set("himmel.offen", 1); g.mod.wal.stell(g); const V3 r{x, y, walOben(x, y)}, p = g.world.col.fahrt.aussen(r); const float gw = wrapPi(gier + yawOf(g.world.col.fahrt.jetzt.x.dir({1, 0, 0}))), h = g.hour; bildOrt(p.x, p.y, p.z, gw, -.1f, h, 0); Mover& m = g.players[size_t(S.local)].m; g.mod.wal.setz(g, m, r, gw); s.cam.reset(m); s.cam.yaw = gw; s.cam.pitch = -.1f;
}
EMSCRIPTEN_KEEPALIVE const char* walLageText() { const Fahrt& F = g.world.col.fahrt; const V3 a = F.jetzt.x.p, r = F.innen(g.players[size_t(S.local)].m.p); char b[160]; std::snprintf(b, sizeof b, "%.2f %.2f %.2f %.3f %.2f %.2f %.2f %d", a.x, a.y, a.z, yawOf(F.jetzt.x.dir({1, 0, 0})), r.x, r.y, r.z, int(g.players[size_t(S.local)].m.mit)); return keep(b); } // wo er ist, und die Figur in seiner Ruhelage
EMSCRIPTEN_KEEPALIVE int probeBitten() { int n = 0; for (size_t i = 0; i < errands().size(); ++i) n += errandState(g.f, int(i)) > 0; return n; } // angenommene Nebenaufgaben
EMSCRIPTEN_KEEPALIVE int probeLaden(int i, int ab) { const auto& t = tradePosts(); return i < 0 || i >= int(t.size()) ? -1 : neben(t[size_t(i)].p, 0, ab); }
EMSCRIPTEN_KEEPALIVE int probeBietet(const char* id) { std::vector<Interact> v; g.interacts(S.local, v); for (const Interact& i : v) if (i.id.rfind(id, 0) == 0) return i.enabled ? 2 : 1; return 0; } // 2: geht, 1: gesperrt
EMSCRIPTEN_KEEPALIVE int probeBlick(const char* id) { std::vector<Interact> v; g.interacts(S.local, v); for (const Interact& i : v) if (i.id.rfind(id, 0) == 0) { Mover& m = g.players[size_t(S.local)].m; const V3 d = i.p - m.p - V3{0, 0, 1.5f}; m.yaw = yawOf(d); s.cam.yaw = m.yaw; s.cam.pitch = std::clamp(std::atan2(d.z, std::sqrt(d.x * d.x + d.y * d.y)), -1.f, .6f); return 1; } return 0; } // dreht Figur und Kamera dorthin
EMSCRIPTEN_KEEPALIVE const char* probeBeste() { std::vector<Interact> v; const Interact* b = g.best(S.local, v); return keep(b ? b->id + (b->enabled ? "" : " (gesperrt)") : ""); } // was E jetzt taete
EMSCRIPTEN_KEEPALIVE int probeEndboss() { return int(g.nyx.st) + 100 * int(g.aur.st); }
EMSCRIPTEN_KEEPALIVE int probePlatz() { if (!S.hud.build) { const float x = layout::kPlot.x - 6, y = layout::kPlot.y - 8; Mover& m = g.players[size_t(S.local)].m; m.teleport({x, y, g.world.terrain.height(x, y) + .05f}, 1.2f); S.s.cam.reset(m); S.s.cam.yaw = 1.2f; } return S.hud.ghost.ok; } // stellt vor den Bauplatz; im Baumodus: liesse sich hier setzen
EMSCRIPTEN_KEEPALIVE int probeBauten() { return int(g.furn.size() + g.annexes.size()); }
EMSCRIPTEN_KEEPALIVE void frame(float dt, float, float, float dx, float dy, int, int, int, int, int) { schritt(dt, dx / .0021f, dy / .0021f, 0, 0, 0, 0, 0, 0, 0); } // Messseite
}
