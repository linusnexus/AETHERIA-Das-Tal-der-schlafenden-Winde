// Hueter auf der Buehne: reicht Kaempfe und Ereignisse an ihre Gestalt weiter und zeichnet die Bodenzeichen, fuer alle gleich.
#include "BauFx.h"
#include "Gestalt.h"
#include "Aether/Arena.h"
#include "Aether/Region.h"
#include <chrono>
#include <map>
#include <mutex>
#include "TurmHueter.h"

namespace aether {
// ------------------------------------------------------------------ Netze (Netzbau.h)
namespace {
struct Netzlager { struct Stelle { std::weak_ptr<const SkinMesh> netz; std::shared_ptr<const SkinMesh> neu; /* im Vorbau fertig geworden, noch haelt es niemand */ Netzbau bau; }; std::recursive_mutex sperre; std::map<std::string, Stelle> alle; int amStueck = 0; };
Netzlager& lager() { static Netzlager l; return l; }
thread_local int haeppchen = -1; // Vorbau: so viele sind noch frei, -1: am Stueck bauen
}
std::shared_ptr<const SkinMesh> netzWeiter(const char* name, Netzbau (*neu)(const void*), const void* angaben) {
	Netzlager& l = lager(); std::lock_guard<std::recursive_mutex> g(l.sperre); Netzlager::Stelle& s = l.alle[name]; if (auto da = s.netz.lock()) return da; if (!s.bau.laeuft()) { if (!haeppchen) return nullptr; s.bau = neu(angaben); } if (haeppchen < 0) ++l.amStueck;
	for (;;) { if (!haeppchen) return nullptr; if (haeppchen > 0) --haeppchen; if (auto m = s.bau.weiter()) { s.bau = Netzbau(); s.netz = m; if (haeppchen >= 0) s.neu = m; return m; } }
}
Netzstand netzstand() { Netzlager& l = lager(); std::lock_guard<std::recursive_mutex> g(l.sperre); Netzstand o; o.amStueck = l.amStueck; for (const auto& [n, s] : l.alle) if (const auto m = s.netz.lock()) { ++o.da; for (const SkinLod& k : m->lod) o.bytes += k.v.capacity() * sizeof(SkinVertex) + k.i.capacity() * sizeof(uint32_t); } return o; }
void wardenVerwerfen() { Netzlager& l = lager(); std::lock_guard<std::recursive_mutex> g(l.sperre); for (auto& [n, s] : l.alle) { s.neu.reset(); s.bau = Netzbau(); } }
std::unique_ptr<WardenLook> wardenVorbau(int i) {
	haeppchen = 1; auto L = wardenLook(i); const bool fertig = L && L->netz(); haeppchen = -1; if (!fertig) return nullptr;
	Netzlager& l = lager(); std::lock_guard<std::recursive_mutex> g(l.sperre); for (auto& [n, s] : l.alle) s.neu.reset(); return L;
}
std::unique_ptr<WardenLook> wardenLook(int i) { if (i < 0 || !wardenKit(i)) return nullptr; const std::string id = wardenKit(i)->id;
#define HUETER_X(n) if (id == #n) return n##Look(i);
	HUETER(HUETER_X) TURMHUETER(HUETER_X)
#undef HUETER_X
	return nullptr; }
bool hatGestalt(int i) { if (i < 0 || !wardenKit(i)) return false; const std::string id = wardenKit(i)->id;
#define HUETER_X(n) if (id == #n) return true;
	HUETER(HUETER_X) TURMHUETER(HUETER_X)
#undef HUETER_X
	return false; }
const char* wardenSkin(int i) { if (!hatGestalt(i)) return ""; const std::string id = wardenKit(i)->id; for (const char* q : {"mahlgast", "saeumer", "eldorn", "velune", "heimweh", "ormund"}) if (id == q) return q; return "baukasten"; }
namespace {
struct WardenActor : StageActor {
	struct Schlaf { std::unique_ptr<WardenLook> L; WardenFight w; float sink = 0; /* so lange braucht er noch, bis er liegt */ };
	std::map<int, std::unique_ptr<WardenLook>> looks; std::map<int, Schlaf> schlaf; std::map<int, float> rand; std::map<int, bool> fort; // rand: Windring um den Kampfplatz, fort: nach dem Sieg bleibt der Platz leer, bis man weggegangen ist
	// Wer auf einen Hueterplatz zugeht oder durch ein Portal reist, dessen Hueter entsteht schon vorher, je Bild ein paar Haeppchen, der naechste zuerst. Wer weit genug weg ist, wird wieder vergessen: alle 35 zugleich waeren 420 MB.
	static constexpr float kSichtbar = 130, kVorbau = 220, kVergessen = 260; std::map<int, std::unique_ptr<WardenLook>> bereit; /* haelt nur das Netz, gezeichnet wird mit looks und schlaf */ bool baut = false;
	void vorbau(StageCtx& c) {
		V3 ort[2] = {c.eye, c.eye}; if (c.local >= 0 && c.local < int(c.g.players.size())) if (const int r = c.g.players[size_t(c.local)].reise; r >= 0 && size_t(r % 100) < portals().size()) ort[1] = r < 100 ? portals()[size_t(r)].to : portals()[size_t(r - 100)].p;
		int wer = -1; float nah = kVorbau; for (int i = 0; i < int(wardenDefs().size()); ++i) { const ArenaDef* a = arenaOf(wardenDefs()[size_t(i)].id); if (!a || !wardenKit(i)) continue; const V3 p{a->p.x, a->p.y, a->z}; const float d = std::min(dist(p, ort[0]), dist(p, ort[1])); if (d > kVergessen) bereit.erase(i); else if (d < nah && !bereit.count(i) && hatGestalt(i)) { nah = d; wer = i; } }
		{ const int st = c.g.mod.turm.stock, n = int(wardenDefs().size()), kommt = c.g.mod.riss.da() && c.g.mod.riss.raum >= c.g.mod.riss.plan().schritte() - 2 && !c.g.mod.riss.frei() ? n + c.g.mod.riss.plan().waechter : st > 0 && st % 10 >= 7 ? n + st / 10 : st > 0 && st % 10 == 0 ? n + st / 10 - 1 : -1; /* der Waechter des Turms entsteht drei Stockwerke vorher */ std::erase_if(bereit, [&](const auto& q) { return q.first >= n && q.first != kommt; }); if (kommt >= 0 && !bereit.count(kommt) && wer < 0) { wer = kommt; nah = kSichtbar; } }
		if (wer >= 0) { // je Bild 6 ms, kurz vor der Sichtweite bis 16; mindestens ein Haeppchen
			baut = true; const auto t0 = std::chrono::steady_clock::now(); const auto frist = std::chrono::microseconds(int(6000 + 10000 * sat((kVorbau - nah) / (kVorbau - kSichtbar)))); std::unique_ptr<WardenLook> L; do L = wardenVorbau(wer); while (!L && std::chrono::steady_clock::now() - t0 < frist); if (L) bereit[wer] = std::move(L); } else if (baut) { baut = false; wardenVerwerfen(); }
	}
	void reset() override { looks.clear(); schlaf.clear(); rand.clear(); huelle.clear(); stoss.clear(); fort.clear(); }
	WardenLook* look(int i) { auto it = looks.find(i); if (it == looks.end()) it = looks.emplace(i, wardenLook(i)).first; return it->second.get(); }
	void event(StageCtx& c, const GameEvent& e) override {
		if (e.kind != EvKind::Effect || e.a.rfind("hueter.", 0) != 0) return; const std::string was = e.a.substr(7); std::array<std::string, 3> s; { const size_t p = e.b.find('.'), l = was == "zeichen" || was == "trifft" || was == "splittert" ? e.b.rfind('.') : std::string::npos; s[0] = e.b.substr(0, p); if (p != std::string::npos) { const bool nr = l != std::string::npos && l > p; s[1] = e.b.substr(p + 1, nr ? l - p - 1 : std::string::npos); if (nr) s[2] = e.b.substr(l + 1); } } /* der Zug darf selbst einen Punkt tragen: «hammer.2» */ const int i = wardenIndex(s[0]); const WardenFight* w = i < 0 ? nullptr : c.g.mod.hueter.find(i); if (!w || dist(w->p, c.eye) > 220) return; if (WardenLook* L = look(i); L && schutz(c, *w, *L, was, e)) return;
		if (was == "wach") { looks.erase(i); fort.erase(i); } else if (was == "faellt") fort[i] = true; WardenLook* L = look(i); if (!L) return; c.fx.pack = L->satz; L->ereignis(c, *w, was, s[1], s[2].empty() ? 0 : std::atoi(s[2].c_str()), e); c.fx.pack = 0;
	}
	// Wer nicht kaempft, liegt an seinem Platz: das erste Bild des Auftritts, ohne Regung. Gibt einer auf, sinkt er dorthin zurueck.
	void ruhend(StageCtx& c) {
		for (int i = 0; i < int(wardenDefs().size()); ++i) { const ArenaDef* a = arenaOf(wardenDefs()[size_t(i)].id); if (!a || !wardenKit(i)) continue; const WardenSpot s = wardenSpot(c.g, i); const float d = dist(s.p, c.eye); if (!s.ok || c.g.mod.hueter.find(i) || d > kSichtbar) { schlaf.erase(i); continue; } if (auto f = fort.find(i); f != fort.end()) { if (d < 70) continue; fort.erase(f); }
			if (Options::browser && !bereit.count(i) && !schlaf.count(i)) continue; /* mitten hierher versetzt (Rastreise, Laden): er kommt aus dem Vorbau, ein paar Bilder spaeter, statt das Spiel anzuhalten. Proben und Vorschau wollen ihn im ersten Bild */ Schlaf& q = schlaf[i]; if (!q.L) { q.L = wardenLook(i); if (!q.L) { schlaf.erase(i); continue; } q.w = WardenFight{}; q.w.who = i; q.w.st = WSt::Wake; q.w.home = q.w.p = q.w.np = s.p; q.w.R = s.r; q.w.yaw = q.w.nyaw = a->yaw; if (auto l = looks.find(i); l != looks.end() && l->second) { q.w.p = l->second->vorP; q.sink = wardenKit(i)->wake * .62f; } }
			q.sink = std::max(0.f, q.sink - c.dt * 1.15f); q.w.t = q.sink; q.w.p = damp(q.w.p, s.p, 1.6f, c.dt); q.w.p.z = wardenBoden(c.g, s, q.w.p); q.L->zeit += c.dt; q.L->tempo = {}; c.fx.pack = q.L->satz; q.L->bild(c, q.w); c.fx.pack = 0; q.L->neu = false; }
	}
	// Der Rand des Kampfplatzes: tiefer Wind im Kreis. Wer ihn verlaesst, gibt den Kampf auf
	void ring(StageCtx& c, const WardenFight& w, const WardenLook& L) {
		if (fernInnen(fernAt(w.home))) return; // dort ist der Raum selbst der Rand
		float& k = rand[w.who]; k = damp(k, w.st == WSt::Down ? 0.f : smooth(.4f, 2.f, w.st == WSt::Wake ? w.t : 9.f), 3, c.dt); if (k < .02f) return; const float innen = len(flat(c.eye - w.home)), nah = smooth(w.R * .35f, w.R * .95f, innen) * .55f + .45f; const V3 g = c.fx.onGround(w.home, .02f);
		const Col h = mix(L.pal.hot, Col{1, 1, 1, 1}, .25f); Shape& v = c.fx.hold(Form::Wall, int(Paint::Veil), 0, g, w.R + .6f, .3f, {h.r, h.g, h.b, .46f * k * nah}, 1.3f); v.w = 2.1f; v.spin = c.g.time * .05f; Shape& d = c.fx.hold(Form::Wall, int(Paint::DustWall), 0, g, w.R + .9f, .3f, {L.pal.main.r, L.pal.main.g, L.pal.main.b, .30f * k * nah}, .5f); d.w = .75f; d.spin = c.g.time * -.03f; if (c.local >= 0 && c.local < int(c.g.players.size()) && len(flat(c.g.players[size_t(c.local)].m.p - w.home)) < w.R + .6f) { v.flags |= kInside; d.flags |= kInside; } /* wer darin steht, sieht den Rand nur gegenueber, nie zwischen Kamera und Figur */
		Shape& r = c.fx.hold(Form::Ring, int(Paint::RingInk), 0, g + V3{0, 0, .05f}, w.R + .4f, .3f, {h.r, h.g, h.b, .5f * k * nah}, 1.6f); r.d = {0, 0, 1}; r.w = .16f;
	}
	void tick(StageCtx& c) override {
		vorbau(c); ruhend(c); for (auto it = rand.begin(); it != rand.end();) if (!c.g.mod.hueter.find(it->first)) { huelle.erase(it->first); it = rand.erase(it); } else ++it;
		for (auto it = looks.begin(); it != looks.end();) if (!c.g.mod.hueter.find(it->first)) it = looks.erase(it); else ++it;
		for (const WardenFight& w : c.g.mod.hueter.fights) { if (dist(w.p, c.eye) > 220) continue; if (WardenLook* L = look(w.who)) { L->zeit += c.dt; L->blitz = w.flash; if (L->neu) L->vorP = w.p; if (c.dt > 1e-4f) L->tempo = damp(L->tempo, (w.p - L->vorP) * (1 / c.dt), 12, c.dt); L->vorP = w.p; c.fx.pack = L->satz; L->bild(c, w); for (const WAide& a : w.aides) L->diener(c, w, a); c.fx.pack = 0; L->neu = false; ring(c, w, *L); schild(c, w, *L); } signs(c, w); }
	}
	// Diener und Schutz, fuer alle Hueter gleich zu lesen: Kuppel um den Hueter, ein Faden zu jedem Diener. Wer die Faeden sieht, weiss, wen er zuerst treffen muss
	std::map<int, float> huelle; std::map<int, std::pair<V3, double>> stoss; const int satz = fxPack("schutz"); // wie dicht der Schutz ist, wo und wann er zuletzt getroffen wurde
	static float kuppel(const WKit& k) { return std::max(k.h * .66f, k.r * 1.7f); }
	std::map<int, WSeal> letzte; // Form des Schutzes, auch waehrend er zerfaellt
	void schild(StageCtx& c, const WardenFight& w, WardenLook& L) {
		float& d = huelle[w.who]; d = damp(d, w.warded() ? 1.f : 0.f, w.warded() ? 3.f : 14.f, c.dt); if (w.warded()) letzte[w.who] = w.art(); if (d < .02f) return; const WSeal art = letzte[w.who]; const V3 m = w.at({0, 0, w.kit().h * .46f}), boden = c.fx.onGround(w.p, .06f), vorn = yawDir(w.yaw); const float r = kuppel(w.kit()) * (.9f + .1f * d), zt = float(c.g.time); const Col h = mix(L.pal.cold, Col{1, 1, 1, 1}, .25f), v = L.pal.main; const uint32_t dunkel = rgba(mix(v, Col{.02f, .05f, .12f, 1}, .55f));
		const WGuard* G = w.guard(); const float riss = G && G->n > 0 && G->aide < 0 ? 1 - float(w.need) / float(G->n) : 0.f; auto stossart = [&](Shape& q) { if (auto z = stoss.find(w.who); z != stoss.end()) { q.arg[0] = float(std::min(9., c.g.time - z->second.second)); q.arg[1] = z->second.first.x; q.arg[2] = z->second.first.y; q.arg[3] = z->second.first.z; } else q.arg[0] = 9; };
		c.fx.pack = L.satz; const bool selbst = L.huelle(c, w, d); c.fx.pack = 0; c.fx.lamp(m, h, r * 3.2f, 1.6f * d, 3);
		if (!selbst) { const int bild = art == WSeal::Back ? 3 : art == WSeal::Parry ? 4 : art == WSeal::Gap ? 5 : art == WSeal::Lure ? 6 : 0; const bool offen = art == WSeal::Gap && w.gap(); Shape& q = c.fx.hold(Form::Ball, bild, satz, m, bild == 4 ? r * .92f : r, .35f, {h.r, h.g, h.b, d * (offen ? .18f : 1.f)}, 2.4f); q.c1 = dunkel; stossart(q); if (bild == 3) { q.arg[1] = vorn.x; q.arg[2] = vorn.y; q.arg[3] = 0; } if (bild >= 3 && bild <= 5) q.arg[0] = std::min(q.arg[0], 8.9f) + 10.f * std::floor(riss * 9.99f); }
		if (art == WSeal::Back) { const V3 g = c.fx.onGround(w.p - vorn * (w.kit().r + 1.5f), .07f); Shape& z = c.fx.hold(Form::Decal, 8, satz, g, 1.9f, .5f, {.36f, .95f, .86f, d}, 2.6f); z.u = vorn; } // hier hinten ist er offen
		if (art < WSeal::Lure) { Shape& u = c.fx.hold(Form::Ring, int(Paint::Runes), 0, boden, r * 1.12f, .3f, {h.r, h.g, h.b, .8f * d}, 2.2f); u.d = {0, 0, 1}; u.w = r * .16f; u.spin = zt * -.35f; }
		for (const WAide& a : w.aides) if (a.st != WSt::Down && a.t > .3f) { const float ah = w.kit().aides[a.kind].h, ar = w.kit().aides[a.kind].r; const bool dran = w.open(a); const V3 e = a.p + V3{0, 0, ah * .62f}, n = norm(e - m, {1, 0, 0}), an = m + n * (r * .96f), gz = c.fx.onGround(a.p, .06f);
			const Col f = art == WSeal::Order && dran ? hex(0xffd98a) : art == WSeal::Lure ? L.pal.hot : h; const float stark = art == WSeal::Order ? (dran ? 1.f : .28f) : 1.f; std::vector<V3> mid; const float len_ = dist(an, e); const V3 side = norm(cross(n, kUp), {0, 1, 0}); for (int i = 0; i <= 14; ++i) { const float x = float(i) / 14, b = std::sin(kPi * x); mid.push_back(mix(e, an, x) + side * (b * .28f * std::sin(zt * 3.1f + x * 9 + float(a.id))) + V3{0, 0, b * (.35f + .05f * len_) + .12f * b * std::sin(zt * 4.3f + x * 7)}); }
			c.fx.band(mid, .15f + .07f * (stark > .9f && art == WSeal::Order ? 1.f : 0.f), {f.r, f.g, f.b, d * stark}, {h.r, h.g, h.b, d * stark}, 3.2f, Paint(1), satz); if (c.fx.rng.f() < c.dt * 9 * stark) { Burst b; b.look = Mote::Star; b.c0 = {f.r, f.g, f.b, 1}; b.c1 = {v.r, v.g, v.b, 0}; b.glow = 4; b.size = .07f; b.v0 = 1; b.v1 = 3; b.cone = .3f; b.life = .6f; c.fx.burst(mid[size_t(c.fx.rng.next() % 14)], n * -1.f, 2, b); }
			if (art == WSeal::Order && dran) { c.fx.hold(Form::Beam, int(Paint::BeamHot), 0, a.p + V3{0, 0, ah + .3f}, .16f, .3f, {f.r, f.g, f.b, .7f * d}, 2.6f).d = a.p + V3{0, 0, ah + 9}; Shape& z = c.fx.hold(Form::Decal, 7, satz, gz, ar + 1.3f, 1, {f.r, f.g, f.b, d}, 2.6f); z.arg[0] = 1; c.fx.lamp(e, f, 6, 1.8f * d, 2); } // der ist dran
			if (art == WSeal::Stand) { Shape& z = c.fx.hold(Form::Decal, 7, satz, gz, ar + .9f, .5f, {.36f, .95f, .86f, d}, 2.2f + 2 * a.steh); z.arg[0] = a.steh; c.fx.hold(Form::Beam, int(Paint::BeamHot), 0, gz, .10f + .3f * a.steh, .3f, {.45f, 1, .9f, (.25f + .6f * a.steh) * d}, 2).d = gz + V3{0, 0, 3 + 7 * a.steh}; c.fx.lamp(gz + V3{0, 0, .6f}, {.45f, 1, .9f, 1}, 5, (.6f + 2 * a.steh) * d, 2); if (a.steh > .02f && c.fx.rng.f() < c.dt * 50) { Burst b; b.look = Mote::Rune; b.c0 = {.6f, 1, .92f, 1}; b.c1 = {.3f, .8f, .8f, 0}; b.glow = 3; b.size = .12f; b.life = .8f; b.v0 = 1.5f; b.v1 = 4; b.cone = .1f; b.radius = ar; c.fx.burst(gz, kUp, 1, b); } }
			if (art == WSeal::Decoy && a.id == w.echt && c.fx.rng.f() < c.dt * 1.6f) { Burst b; b.look = Mote::Drop; b.c0 = {.7f, .95f, 1, 1}; b.c1 = {.4f, .7f, .9f, 0}; b.glow = 2; b.size = .05f; b.life = .9f; b.v0 = .2f; b.v1 = .6f; b.grav = 6; c.fx.burst(e, kUp, 3, b); } } // nur der echte wirft Tropfen: wer hinschaut, erkennt ihn
	}
	bool schutz(StageCtx& c, const WardenFight& w, WardenLook& L, const std::string& was, const GameEvent& e) {
		FxKit& f = c.fx; const Col h = L.pal.hot, k = mix(L.pal.cold, Col{1, 1, 1, 1}, .3f), v = L.pal.main; Burst b; b.c0 = {k.r, k.g, k.b, 1}; b.c1 = {v.r, v.g, v.b, 0}; b.glow = 3.4f; const V3 m = w.at({0, 0, w.kit().h * .46f}); const float r = kuppel(w.kit());
		if (was == "schutz") { const V3 n = norm(e.p - m, e.d * -1.f), p = m + n * r; f.ring(p, n, .15f, 1.5f, .16f, .34f, k, 3.2f); f.shape(Form::Plane, 2, satz, p + n * .05f, 1.2f, 2.6f, .6f, {k.r, k.g, k.b, 1}, mix(v, Col{.02f, .05f, .12f, 1}, .5f), 2.6f).d = n; stoss[w.who] = {n, c.g.time}; f.flare(p, 1.1f, .16f, k, 3); b.look = Mote::Shard; b.size = .06f; b.v0 = 3; b.v1 = 8; b.cone = 1.1f; b.grav = 6; b.life = .5f; f.burst(p, n, 16, b); f.play("hueter.prallt", p, .45f, 1.7f); return true; }
		if (was == "ruft") { f.warp(m, .5f, r * 2.2f, .7f, 1.1f); f.ring(f.onGround(w.p, .1f), kUp, 1, w.R * .8f, 1.1f, 1.1f, k, 2.6f, Paint::RingTear); f.wall(f.onGround(w.p), 1.2f, w.R * .7f, 2.2f, 1.2f, v, 1.2f); f.column(f.onGround(w.p), w.kit().h * 2.2f, w.kit().r * 1.4f, 1.1f, k, 2.4f); b.look = Mote::Star; b.size = .1f; b.life = .9f; f.pull(m, w.R * .55f, 70, .9f, b); f.push(w.p, w.R, 1.4f); f.kick(.5f, {}, 4); f.play("hueter.ruf", w.p, 1, .8f); return true; }
		if (was == "diener") { const V3 g0 = f.onGround(e.p); f.column(g0, 5.5f, .9f, .8f, k, 3); f.ring(g0 + V3{0, 0, .05f}, kUp, .2f, 2.6f, .34f, .6f, k, 2.6f); f.cracks(g0, 1.8f, 2.4f, k); f.smoke(g0 + V3{0, 0, .4f}, 9, .9f, 1.3f, .9f, 1.4f, {v.r, v.g, v.b, .6f}); f.debris(g0, kUp, 7, 5, .16f, v * .5f, FxKit::Rock, k, .6f); f.blink(g0 + V3{0, 0, 1}, k, 9, 3, .7f); b.look = Mote::Streak; b.v0 = 3; b.v1 = 9; b.cone = .5f; b.size = .05f; f.burst(g0, kUp, 34, b); f.play("hueter.stoss", g0, .7f, 1.35f); return true; }
		if (was == "dienerfaellt") { const V3 p = e.p; f.flare(p, 2.6f, .22f, k, 4); f.ring(p, kUp, .3f, 3.4f, .3f, .45f, k, 2.6f, Paint::RingTear); f.shards(p, e.d, 16, 7, .13f, k, 1.2f); f.warp(p, .3f, 3.2f, .4f, .9f); b.look = Mote::Star; b.size = .09f; b.v0 = 2; b.v1 = 9; b.life = 1; f.burst(p, kUp, 60, b); f.beam(p, m, .5f, .34f, k, 4).arg[0] = .12f; f.blink(p, k, 11, 4, .5f); f.kick(.25f, e.d, 1); f.stop(.05f); f.play("hueter.platzt", p, .8f, 1.3f); return true; }
		if (was == "riss") { const V3 n = norm(e.p - m, e.d * -1.f), p = m + n * r; stoss[w.who] = {n, c.g.time}; f.flare(p, 2.2f, .2f, h, 4.5f); f.ring(p, n, .2f, 3.2f, .24f, .42f, k, 3.4f, Paint::RingTear); f.shape(Form::Plane, 2, satz, p + n * .05f, 2, 4.6f, .9f, {k.r, k.g, k.b, 1}, mix(v, Col{.02f, .05f, .12f, 1}, .5f), 3.4f).d = n; f.shards(p, n, 22, 10, .17f, k, 1.5f); b.look = Mote::Shard; b.size = .09f; b.v0 = 4; b.v1 = 13; b.cone = .9f; b.grav = 7; b.life = .9f; f.burst(p, n, 40, b); f.warp(p, .3f, 3, .35f, 1.1f); f.blink(p, k, 10, 4.5f, .4f); f.kick(.4f, e.d, 2); f.stop(.08f); f.play("hueter.bricht", p, .8f, 1.7f - .12f * std::min(4.f, e.k)); return true; } // je weniger fehlen, desto hoeher klingt es
		if (was == "trug") { const V3 p = e.p; f.warp(p, .4f, 4.5f, .5f, 1.4f); f.ring(p, kUp, .2f, 4.6f, .4f, .5f, v, 2.4f, Paint::RingInk); f.smoke(p, 16, 1.2f, 2.2f, 1, 2.4f, {v.r * .4f, v.g * .4f, v.b * .4f, .8f}); b.look = Mote::Ink; b.c0 = {.03f, .03f, .06f, 1}; b.c1 = {v.r, v.g, v.b, 0}; b.glow = .4f; b.size = .16f; b.v0 = 3; b.v1 = 11; b.life = .8f; f.burst(p, kUp, 60, b); f.kick(.3f, e.d, 2); f.play("hueter.platzt", p, .9f, .7f); return true; }
		if (was == "steht") { const V3 g0 = f.onGround(e.p); f.column(g0, 5, .8f, .7f, h, 2.6f); f.ring(g0, kUp, 3.4f, .3f, .3f, .5f, h, 2.8f); b.look = Mote::Star; b.size = .08f; b.life = .7f; f.pull(g0 + V3{0, 0, .8f}, 3.5f, 50, .6f, b); f.play("hueter.ruf", g0, .6f, 1.6f); return true; }
		if (was == "schutzbricht") { f.dome(m, r * .95f, r * 1.7f, .55f, k, 3); f.shards(m, kUp, 64, 13, .26f, k, 1.8f); f.ring(m, kUp, r * .5f, r * 4.5f, .7f, .7f, h, 3, Paint::Shockwave); f.ring(f.onGround(w.p, .1f), kUp, r, w.R * .7f, .8f, .9f, k, 2.4f); f.warp(m, .6f, r * 3.5f, .6f, 1.5f); f.flare(m, r * 2.2f, .3f, {1, 1, 1, 1}, 4.5f); f.rays(m, r * 2, .9f, k, 1.8f); b.look = Mote::Shard; b.size = .12f; b.v0 = 5; b.v1 = 17; b.grav = 7; b.life = 1.3f; f.burst(m, kUp, 130, b); f.blink(m, k, r * 6, 6, .9f); f.kick(.8f, {}, 6); f.stop(.14f); f.push(w.p, w.R, 1.6f); f.play("hueter.bricht", m, 1, 1.25f); return true; }
		return false;
	}
	static void signs(StageCtx& c, const WardenFight& w) { // Bernstein: laesst sich abwehren. Beere: nur ausweichen. Tuerkiser Kreis: hier ist es sicher
		const WKit& k = w.kit(); for (const WardenZone& z : w.zones) { const WHit& h = k.moves[z.mv].hits[z.hit]; if (h.form == WArea::Shot || z.back) continue; if (h.bite <= 0 && h.form != WArea::Strip) continue; if ((h.flags & kWOnBody) && k.moves[z.mv].rush > 0 && h.form == WArea::Disc) continue; // die Bahn sagt schon alles
			SignDraw s; s.p = z.p; s.yaw = z.yaw; s.r0 = h.r0; s.r1 = h.r1; s.half = h.half; s.len = h.len; const bool heavy = (h.flags & (kWNoBlock | kWNoDodge)) || h.bite >= 1.4f; const float warn = std::max(.05f, h.warn), t = z.t; s.fill = sat(1 + t / warn); s.fade = sat((t + warn) / .12f); if (t > 0) { const float rest = h.form == WArea::Wave ? (h.r1 - h.r0) / std::max(.1f, h.speed) : h.dur; s.fade = 1 - smooth(rest, rest + .12f, t); if (h.form != WArea::Wave && h.dur > .4f) s.fade *= .55f; }
			switch (h.form) { case WArea::Disc: s.form = uint8_t(SignForm::Disc); break; case WArea::Ring: s.form = uint8_t(SignForm::Ring); break; case WArea::Sector: s.form = uint8_t(SignForm::Sector); break; case WArea::Strip: s.form = uint8_t(SignForm::Strip); break; case WArea::Safe: s.form = uint8_t(SignForm::Safe); break; default: s.form = uint8_t(SignForm::Wave); s.half = .9f; s.fill = t <= 0 ? 0.f : sat((h.r0 + h.speed * t - h.r0) / std::max(.1f, h.r1 - h.r0)); }
			s.heavy = heavy; s.c = rgba(h.flags & kWNoBlock ? /* bei Safe faerbt das Zeichen den sicheren Kreis selbst tuerkis, die Farbe gilt der Gefahr ringsum */ hex(0xd8408c) : hex(0xffb040)); if (const bau::Werk eigen = bau::werk(k.id); eigen.muster) { const Col q = hex(eigen.warn); s.c = rgba(h.flags & kWNoBlock ? q : mix(q, Col{1, .97f, .80f, 1}, .10f)); s.muster = eigen.muster; } /* Baukasten: Farbe und Muster des Hueters, blass laesst sich abwehren */ if (s.fade > .01f) c.st.signs.push_back(s); }
	}
};
}
std::unique_ptr<StageActor> wardenActor() { return std::make_unique<WardenActor>(); }
} // namespace aether
