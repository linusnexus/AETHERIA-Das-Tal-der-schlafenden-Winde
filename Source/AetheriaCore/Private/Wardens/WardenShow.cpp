// Hueter auf der Buehne: reicht Kaempfe und Ereignisse an ihre Gestalt weiter und zeichnet die Bodenzeichen, fuer alle gleich.
#include "Gestalt.h"
#include <map>

namespace aether {
std::unique_ptr<WardenLook> wardenLook(int i) { if (i < 0 || !wardenKit(i)) return nullptr; const std::string id = wardenKit(i)->id; if (id == "mahlgast") return mahlgastLook(i); if (id == "eldorn") return eldornLook(i); return nullptr; }
namespace {
struct WardenActor : StageActor {
	std::map<int, std::unique_ptr<WardenLook>> looks;
	void reset() override { looks.clear(); }
	WardenLook* look(int i) { auto it = looks.find(i); if (it == looks.end()) it = looks.emplace(i, wardenLook(i)).first; return it->second.get(); }
	void event(StageCtx& c, const GameEvent& e) override {
		if (e.kind != EvKind::Effect || e.a.rfind("hueter.", 0) != 0) return; const std::string was = e.a.substr(7); std::array<std::string, 3> s; size_t n = 0; for (char q : e.b) { if (q == '.' && n < 2) ++n; else s[n] += q; } const int i = wardenIndex(s[0]); const WardenFight* w = i < 0 ? nullptr : c.g.mod.hueter.find(i); if (!w || dist(w->p, c.eye) > 220) return;
		if (was == "wach") looks.erase(i); WardenLook* L = look(i); if (!L) return; c.fx.pack = L->satz; L->ereignis(c, *w, was, s[1], s[2].empty() ? 0 : std::atoi(s[2].c_str()), e); c.fx.pack = 0;
	}
	void tick(StageCtx& c) override {
		for (auto it = looks.begin(); it != looks.end();) if (!c.g.mod.hueter.find(it->first)) it = looks.erase(it); else ++it;
		for (const WardenFight& w : c.g.mod.hueter.fights) { if (dist(w.p, c.eye) > 220) continue; if (WardenLook* L = look(w.who)) { L->zeit += c.dt; L->blitz = w.flash; if (L->neu) L->vorP = w.p; if (c.dt > 1e-4f) L->tempo = damp(L->tempo, (w.p - L->vorP) * (1 / c.dt), 12, c.dt); L->vorP = w.p; c.fx.pack = L->satz; L->bild(c, w); c.fx.pack = 0; L->neu = false; } signs(c, w); }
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
