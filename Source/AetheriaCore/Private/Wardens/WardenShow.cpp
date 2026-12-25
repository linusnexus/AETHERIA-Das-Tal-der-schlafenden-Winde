// Hueter auf der Buehne: reicht Kaempfe und Ereignisse an ihre Gestalt weiter und zeichnet die Bodenzeichen, fuer alle gleich.
#include "Gestalt.h"
#include "Aether/Arena.h"
#include <map>

namespace aether {
std::unique_ptr<WardenLook> wardenLook(int i) { if (i < 0 || !wardenKit(i)) return nullptr; const std::string id = wardenKit(i)->id; if (id == "mahlgast") return mahlgastLook(i); if (id == "eldorn") return eldornLook(i); return nullptr; }
namespace {
struct WardenActor : StageActor {
	struct Schlaf { std::unique_ptr<WardenLook> L; WardenFight w; float sink = 0; /* so lange braucht er noch, bis er liegt */ };
	std::map<int, std::unique_ptr<WardenLook>> looks; std::map<int, Schlaf> schlaf; std::map<int, float> rand; std::map<int, bool> fort; // rand: Windring um den Kampfplatz, fort: nach dem Sieg bleibt der Platz leer, bis man weggegangen ist
	void reset() override { looks.clear(); schlaf.clear(); rand.clear(); fort.clear(); }
	WardenLook* look(int i) { auto it = looks.find(i); if (it == looks.end()) it = looks.emplace(i, wardenLook(i)).first; return it->second.get(); }
	void event(StageCtx& c, const GameEvent& e) override {
		if (e.kind != EvKind::Effect || e.a.rfind("hueter.", 0) != 0) return; const std::string was = e.a.substr(7); std::array<std::string, 3> s; size_t n = 0; for (char q : e.b) { if (q == '.' && n < 2) ++n; else s[n] += q; } const int i = wardenIndex(s[0]); const WardenFight* w = i < 0 ? nullptr : c.g.mod.hueter.find(i); if (!w || dist(w->p, c.eye) > 220) return;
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
		ruhend(c); for (auto it = rand.begin(); it != rand.end();) if (!c.g.mod.hueter.find(it->first)) it = rand.erase(it); else ++it;
		for (auto it = looks.begin(); it != looks.end();) if (!c.g.mod.hueter.find(it->first)) it = looks.erase(it); else ++it;
		for (const WardenFight& w : c.g.mod.hueter.fights) { if (dist(w.p, c.eye) > 220) continue; if (WardenLook* L = look(w.who)) { L->zeit += c.dt; L->blitz = w.flash; if (L->neu) L->vorP = w.p; if (c.dt > 1e-4f) L->tempo = damp(L->tempo, (w.p - L->vorP) * (1 / c.dt), 12, c.dt); L->vorP = w.p; c.fx.pack = L->satz; L->bild(c, w); c.fx.pack = 0; L->neu = false; ring(c, w, *L); } signs(c, w); }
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
