// Hueter auf der Buehne: reicht Kaempfe und Ereignisse an ihre Gestalt weiter und zeichnet die Bodenzeichen, fuer alle gleich.
#include "Gestalt.h"
#include "Aether/Arena.h"
#include <map>

namespace aether {
std::unique_ptr<WardenLook> wardenLook(int i) { if (i < 0 || !wardenKit(i)) return nullptr; const std::string id = wardenKit(i)->id;
#define HUETER_X(n) if (id == #n) return n##Look(i);
	HUETER(HUETER_X)
#undef HUETER_X
	return nullptr; }
namespace {
struct WardenActor : StageActor {
	struct Schlaf { std::unique_ptr<WardenLook> L; WardenFight w; float sink = 0; /* so lange braucht er noch, bis er liegt */ };
	std::map<int, std::unique_ptr<WardenLook>> looks; std::map<int, Schlaf> schlaf; std::map<int, float> rand; std::map<int, bool> fort; // rand: Windring um den Kampfplatz, fort: nach dem Sieg bleibt der Platz leer, bis man weggegangen ist
	void reset() override { looks.clear(); schlaf.clear(); rand.clear(); huelle.clear(); stoss.clear(); fort.clear(); }
	WardenLook* look(int i) { auto it = looks.find(i); if (it == looks.end()) it = looks.emplace(i, wardenLook(i)).first; return it->second.get(); }
	void event(StageCtx& c, const GameEvent& e) override {
		if (e.kind != EvKind::Effect || e.a.rfind("hueter.", 0) != 0) return; const std::string was = e.a.substr(7); std::array<std::string, 3> s; size_t n = 0; for (char q : e.b) { if (q == '.' && n < 2) ++n; else s[n] += q; } const int i = wardenIndex(s[0]); const WardenFight* w = i < 0 ? nullptr : c.g.mod.hueter.find(i); if (!w || dist(w->p, c.eye) > 220) return; if (WardenLook* L = look(i); L && schutz(c, *w, *L, was, e)) return;
		if (was == "wach") { looks.erase(i); fort.erase(i); } else if (was == "faellt") fort[i] = true; WardenLook* L = look(i); if (!L) return; c.fx.pack = L->satz; L->ereignis(c, *w, was, s[1], s[2].empty() ? 0 : std::atoi(s[2].c_str()), e); c.fx.pack = 0;
	}
	// Wer nicht kaempft, liegt an seinem Platz: das erste Bild des Auftritts, ohne Regung. Gibt einer auf, sinkt er dorthin zurueck.
	void ruhend(StageCtx& c) {
		for (int i = 0; i < int(wardenDefs().size()); ++i) { const ArenaDef* a = arenaOf(wardenDefs()[size_t(i)].id); if (!a || !wardenKit(i)) continue; const WardenSpot s = wardenSpot(c.g, i); const float d = dist(s.p, c.eye); if (!s.ok || c.g.mod.hueter.find(i) || d > 130) { schlaf.erase(i); continue; } if (auto f = fort.find(i); f != fort.end()) { if (d < 70) continue; fort.erase(f); }
			Schlaf& q = schlaf[i]; if (!q.L) { q.L = wardenLook(i); if (!q.L) { schlaf.erase(i); continue; } q.w = WardenFight{}; q.w.who = i; q.w.st = WSt::Wake; q.w.home = q.w.p = q.w.np = s.p; q.w.R = s.r; q.w.yaw = q.w.nyaw = a->yaw; if (auto l = looks.find(i); l != looks.end() && l->second) { q.w.p = l->second->vorP; q.sink = wardenKit(i)->wake * .62f; } }
			q.sink = std::max(0.f, q.sink - c.dt * 1.15f); q.w.t = q.sink; q.w.p = damp(q.w.p, s.p, 1.6f, c.dt); q.w.p.z = c.g.world.ground(q.w.p + V3{0, 0, 2}); q.L->zeit += c.dt; q.L->tempo = {}; c.fx.pack = q.L->satz; q.L->bild(c, q.w); c.fx.pack = 0; q.L->neu = false; }
	}
	// Der Rand des Kampfplatzes: tiefer Wind im Kreis. Wer ihn verlaesst, gibt den Kampf auf
	void ring(StageCtx& c, const WardenFight& w, const WardenLook& L) {
		float& k = rand[w.who]; k = damp(k, w.st == WSt::Down ? 0.f : smooth(.4f, 2.f, w.st == WSt::Wake ? w.t : 9.f), 3, c.dt); if (k < .02f) return; const float innen = len(flat(c.eye - w.home)), nah = smooth(w.R * .35f, w.R * .95f, innen) * .55f + .45f; const V3 g = c.fx.onGround(w.home, .02f);
		const Col h = mix(L.pal.hot, Col{1, 1, 1, 1}, .25f); Shape& v = c.fx.hold(Form::Wall, int(Paint::Veil), 0, g, w.R + .6f, .3f, {h.r, h.g, h.b, .46f * k * nah}, 1.3f); v.w = 2.1f; v.spin = c.g.time * .05f; Shape& d = c.fx.hold(Form::Wall, int(Paint::DustWall), 0, g, w.R + .9f, .3f, {L.pal.main.r, L.pal.main.g, L.pal.main.b, .30f * k * nah}, .5f); d.w = .75f; d.spin = c.g.time * -.03f;
		Shape& r = c.fx.hold(Form::Ring, int(Paint::RingInk), 0, g + V3{0, 0, .05f}, w.R + .4f, .3f, {h.r, h.g, h.b, .5f * k * nah}, 1.6f); r.d = {0, 0, 1}; r.w = .16f;
	}
	void tick(StageCtx& c) override {
		ruhend(c); for (auto it = rand.begin(); it != rand.end();) if (!c.g.mod.hueter.find(it->first)) { huelle.erase(it->first); it = rand.erase(it); } else ++it;
		for (auto it = looks.begin(); it != looks.end();) if (!c.g.mod.hueter.find(it->first)) it = looks.erase(it); else ++it;
		for (const WardenFight& w : c.g.mod.hueter.fights) { if (dist(w.p, c.eye) > 220) continue; if (WardenLook* L = look(w.who)) { L->zeit += c.dt; L->blitz = w.flash; if (L->neu) L->vorP = w.p; if (c.dt > 1e-4f) L->tempo = damp(L->tempo, (w.p - L->vorP) * (1 / c.dt), 12, c.dt); L->vorP = w.p; c.fx.pack = L->satz; L->bild(c, w); for (const WAide& a : w.aides) L->diener(c, w, a); c.fx.pack = 0; L->neu = false; ring(c, w, *L); schild(c, w, *L); } signs(c, w); }
	}
	// Diener und Schutz, fuer alle Hueter gleich zu lesen: Kuppel um den Hueter, ein Faden zu jedem Diener. Wer die Faeden sieht, weiss, wen er zuerst treffen muss
	std::map<int, float> huelle; std::map<int, std::pair<V3, double>> stoss; const int satz = fxPack("schutz"); // wie dicht der Schutz ist, wo und wann er zuletzt getroffen wurde
	static float kuppel(const WKit& k) { return std::max(k.h * .66f, k.r * 1.7f); }
	void schild(StageCtx& c, const WardenFight& w, const WardenLook& L) {
		float& d = huelle[w.who]; d = damp(d, w.warded() ? 1.f : 0.f, w.warded() ? 3.f : 14.f, c.dt); if (d < .02f) return; const V3 m = w.at({0, 0, w.kit().h * .46f}); const float r = kuppel(w.kit()) * (.9f + .1f * d); const Col h = mix(L.pal.cold, Col{1, 1, 1, 1}, .25f), v = L.pal.main;
		Shape& q = c.fx.hold(Form::Ball, 0, satz, m, r, .35f, {h.r, h.g, h.b, d}, 2.4f); q.c1 = rgba(mix(v, Col{.02f, .05f, .12f, 1}, .55f)); if (auto z = stoss.find(w.who); z != stoss.end()) { q.arg[0] = float(std::min(9., c.g.time - z->second.second)); q.arg[1] = z->second.first.x; q.arg[2] = z->second.first.y; q.arg[3] = z->second.first.z; } else q.arg[0] = 9; Shape& u = c.fx.hold(Form::Ring, int(Paint::Runes), 0, c.fx.onGround(w.p, .06f), r * 1.12f, .3f, {h.r, h.g, h.b, .8f * d}, 2.2f); u.d = {0, 0, 1}; u.w = r * .16f; u.spin = c.g.time * -.35f; c.fx.lamp(m, h, r * 3.2f, 1.6f * d, 3);
		for (const WAide& a : w.aides) if (a.st != WSt::Down && a.t > .3f) { const V3 e = a.p + V3{0, 0, w.kit().aides[a.kind].h * .62f}, n = norm(e - m, {1, 0, 0}), s = m + n * (r * .96f); std::vector<V3> mid; const float len_ = dist(s, e); const V3 side = norm(cross(n, kUp), {0, 1, 0}); for (int i = 0; i <= 14; ++i) { const float x = float(i) / 14, b = std::sin(kPi * x); mid.push_back(mix(e, s, x) + side * (b * .28f * std::sin(float(c.g.time) * 3.1f + x * 9 + float(a.id))) + V3{0, 0, b * (.35f + .05f * len_) + .12f * b * std::sin(float(c.g.time) * 4.3f + x * 7)}); }
			c.fx.band(mid, .26f, {h.r, h.g, h.b, d}, {h.r, h.g, h.b, d}, 3.2f, Paint(1), satz); if (c.fx.rng.f() < c.dt * 9) { Burst b; b.look = Mote::Star; b.c0 = {h.r, h.g, h.b, 1}; b.c1 = {v.r, v.g, v.b, 0}; b.glow = 4; b.size = .07f; b.v0 = 1; b.v1 = 3; b.cone = .3f; b.life = .6f; c.fx.burst(mid[size_t(c.fx.rng.next() % 14)], n * -1.f, 2, b); } }
	}
	bool schutz(StageCtx& c, const WardenFight& w, WardenLook& L, const std::string& was, const GameEvent& e) {
		FxKit& f = c.fx; const Col h = L.pal.hot, k = mix(L.pal.cold, Col{1, 1, 1, 1}, .3f), v = L.pal.main; Burst b; b.c0 = {k.r, k.g, k.b, 1}; b.c1 = {v.r, v.g, v.b, 0}; b.glow = 3.4f; const V3 m = w.at({0, 0, w.kit().h * .46f}); const float r = kuppel(w.kit());
		if (was == "schutz") { const V3 n = norm(e.p - m, e.d * -1.f), p = m + n * r; f.ring(p, n, .15f, 1.5f, .16f, .34f, k, 3.2f); f.shape(Form::Plane, 2, satz, p + n * .05f, 1.2f, 2.6f, .6f, {k.r, k.g, k.b, 1}, mix(v, Col{.02f, .05f, .12f, 1}, .5f), 2.6f).d = n; stoss[w.who] = {n, c.g.time}; f.flare(p, 1.1f, .16f, k, 3); b.look = Mote::Shard; b.size = .06f; b.v0 = 3; b.v1 = 8; b.cone = 1.1f; b.grav = 6; b.life = .5f; f.burst(p, n, 16, b); f.play("hueter.prallt", p, .45f, 1.7f); return true; }
		if (was == "ruft") { f.warp(m, .5f, r * 2.2f, .7f, 1.1f); f.ring(f.onGround(w.p, .1f), kUp, 1, w.R * .8f, 1.1f, 1.1f, k, 2.6f, Paint::RingTear); f.wall(f.onGround(w.p), 1.2f, w.R * .7f, 2.2f, 1.2f, v, 1.2f); f.column(f.onGround(w.p), w.kit().h * 2.2f, w.kit().r * 1.4f, 1.1f, k, 2.4f); b.look = Mote::Star; b.size = .1f; b.life = .9f; f.pull(m, w.R * .55f, 70, .9f, b); f.push(w.p, w.R, 1.4f); f.kick(.5f, {}, 4); f.play("hueter.ruf", w.p, 1, .8f); return true; }
		if (was == "diener") { const V3 g0 = f.onGround(e.p); f.column(g0, 5.5f, .9f, .8f, k, 3); f.ring(g0 + V3{0, 0, .05f}, kUp, .2f, 2.6f, .34f, .6f, k, 2.6f); f.cracks(g0, 1.8f, 2.4f, k); f.smoke(g0 + V3{0, 0, .4f}, 9, .9f, 1.3f, .9f, 1.4f, {v.r, v.g, v.b, .6f}); f.debris(g0, kUp, 7, 5, .16f, v * .5f, FxKit::Rock, k, .6f); f.blink(g0 + V3{0, 0, 1}, k, 9, 3, .7f); b.look = Mote::Streak; b.v0 = 3; b.v1 = 9; b.cone = .5f; b.size = .05f; f.burst(g0, kUp, 34, b); f.play("hueter.stoss", g0, .7f, 1.35f); return true; }
		if (was == "dienerfaellt") { const V3 p = e.p; f.flare(p, 2.6f, .22f, k, 4); f.ring(p, kUp, .3f, 3.4f, .3f, .45f, k, 2.6f, Paint::RingTear); f.shards(p, e.d, 16, 7, .13f, k, 1.2f); f.warp(p, .3f, 3.2f, .4f, .9f); b.look = Mote::Star; b.size = .09f; b.v0 = 2; b.v1 = 9; b.life = 1; f.burst(p, kUp, 60, b); f.beam(p, m, .5f, .34f, k, 4).arg[0] = .12f; f.blink(p, k, 11, 4, .5f); f.kick(.25f, e.d, 1); f.stop(.05f); f.play("hueter.platzt", p, .8f, 1.3f); return true; }
		if (was == "schutzbricht") { f.dome(m, r * .95f, r * 1.7f, .55f, k, 3); f.shards(m, kUp, 64, 13, .26f, k, 1.8f); f.ring(m, kUp, r * .5f, r * 4.5f, .7f, .7f, h, 3, Paint::Shockwave); f.ring(f.onGround(w.p, .1f), kUp, r, w.R * .7f, .8f, .9f, k, 2.4f); f.warp(m, .6f, r * 3.5f, .6f, 1.5f); f.flare(m, r * 2.2f, .3f, {1, 1, 1, 1}, 4.5f); f.rays(m, r * 2, .9f, k, 1.8f); b.look = Mote::Shard; b.size = .12f; b.v0 = 5; b.v1 = 17; b.grav = 7; b.life = 1.3f; f.burst(m, kUp, 130, b); f.blink(m, k, r * 6, 6, .9f); f.kick(.8f, {}, 6); f.stop(.14f); f.push(w.p, w.R, 1.6f); f.play("hueter.bricht", m, 1, 1.25f); return true; }
		return false;
	}
	static void signs(StageCtx& c, const WardenFight& w) { // Bernstein: laesst sich abwehren. Beere: nur ausweichen. Tuerkiser Kreis: hier ist es sicher
		const WKit& k = w.kit(); for (const WardenZone& z : w.zones) { const WHit& h = k.moves[z.mv].hits[z.hit]; if (h.form == WArea::Shot || z.back) continue; if (h.bite <= 0 && h.form != WArea::Strip) continue; if ((h.flags & kWOnBody) && k.moves[z.mv].rush > 0 && h.form == WArea::Disc) continue; // die Bahn sagt schon alles
			SignDraw s; s.p = z.p; s.yaw = z.yaw; s.r0 = h.r0; s.r1 = h.r1; s.half = h.half; s.len = h.len; const bool heavy = (h.flags & (kWNoBlock | kWNoDodge)) || h.bite >= 1.4f; const float warn = std::max(.05f, h.warn), t = z.t; s.fill = sat(1 + t / warn); s.fade = sat((t + warn) / .12f); if (t > 0) { const float rest = h.form == WArea::Wave ? (h.r1 - h.r0) / std::max(.1f, h.speed) : h.dur; s.fade = 1 - smooth(rest, rest + .12f, t); if (h.form != WArea::Wave && h.dur > .4f) s.fade *= .55f; }
			switch (h.form) { case WArea::Disc: s.form = uint8_t(SignForm::Disc); break; case WArea::Ring: s.form = uint8_t(SignForm::Ring); break; case WArea::Sector: s.form = uint8_t(SignForm::Sector); break; case WArea::Strip: s.form = uint8_t(SignForm::Strip); break; case WArea::Safe: s.form = uint8_t(SignForm::Safe); break; default: s.form = uint8_t(SignForm::Wave); s.half = .9f; s.fill = t <= 0 ? 0.f : sat((h.r0 + h.speed * t - h.r0) / std::max(.1f, h.r1 - h.r0)); }
			s.heavy = heavy; s.c = rgba(h.flags & kWNoBlock ? /* bei Safe faerbt das Zeichen den sicheren Kreis selbst tuerkis, die Farbe gilt der Gefahr ringsum */ hex(0xd8408c) : hex(0xffb040)); if (s.fade > .01f) c.st.signs.push_back(s); }
	}
};
}
std::unique_ptr<StageActor> wardenActor() { return std::make_unique<WardenActor>(); }
} // namespace aether
