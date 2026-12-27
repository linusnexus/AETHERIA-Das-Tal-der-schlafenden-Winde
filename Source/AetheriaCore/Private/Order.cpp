#include "Aether/Errand.h"
#include "Aether/Game.h"
#include "Aether/Layout.h"
#include <cstdlib>

namespace aether {
using namespace layout;

std::string packOrder(const Order& o) { char b[160]; std::snprintf(b, sizeof b, "%d %d %.3f %.3f %.3f %.4f ", int(o.k), o.n, double(o.p.x), double(o.p.y), double(o.p.z), double(o.yaw)); return b + o.s; }
bool readOrder(const std::string& t, Order& o) { // Netzdaten: alles pruefen, nichts glauben
	if (t.size() > 256) return false; const char* c = t.c_str(); char* e = nullptr; const long k = std::strtol(c, &e, 10); if (e == c || k < 0 || k >= long(Ord::Count)) return false; c = e; const long n = std::strtol(c, &e, 10); if (e == c || n < -1 || n > 1000000) return false; float v[4]; for (float& x : v) { c = e; x = std::strtof(c, &e); if (e == c || !std::isfinite(x) || std::fabs(x) > 2000) return false; } if (*e != ' ') return false;
	o.k = Ord(k); o.n = int(n); o.p = {v[0], v[1], v[2]}; o.yaw = v[3]; o.s = e + 1; for (char q : o.s) if (!((q >= 'a' && q <= 'z') || (q >= 'A' && q <= 'Z') || (q >= '0' && q <= '9') || q == '.' || q == '_')) return false; return true;
}
bool Game::order(int pl, const Order& o) {
	if (pl < 0 || pl >= int(players.size()) || !players[size_t(pl)].used) return false; Player& P = players[size_t(pl)]; auto no = [&](const std::string& w) { emit(EvKind::Toast, pl, P.m.p, w); return false; };
	switch (o.k) {
	case Ord::Use: if (o.s == "marke" || o.s == "marke.weg") return mapUse(pl, o.s, o.n, o.p); return use(pl, o.s, o.n);
	case Ord::Release: P.holdUse = false; P.holdId.clear(); return true;
	case Ord::Select: if (o.n < 0 || o.n >= int(Power::Count)) return false; if (P.cast.st == Cast::Idle || P.cast.st == Cast::Recover) { P.cast.sel = Power(o.n); return true; } return false;
	case Ord::Buy: if (dist(P.m.p, kCarp + V3{2.6f, .4f, 0}) > 5.f) return no("Geh dafür zu den Ausbauplänen in der Zimmerei."); return buy(pl, o.s);
	case Ord::Annex: { if (dist(P.m.p, o.p) > 130) return no("Zu weit weg. Geh näher heran."); BuildProblem w; if (!placeAnnex(pl, o.n & 15, o.p, o.yaw, &w, o.n >> 4)) return no(w.text); return true; }
	case Ord::Furn: { if (dist(P.m.p, o.p) > 9) return no("Zu weit weg. Geh näher heran."); std::string w; if (!placeFurn(pl, o.s, o.p, o.yaw, &w)) return no(w.empty() ? "Das geht hier nicht." : w); return true; }
	case Ord::Drop: return o.s == "anbau" ? removeAnnex(pl, o.n) : removeFurn(pl, o.n);
	case Ord::Undo: return undo(pl);
	case Ord::Skip: return introSkip();
	case Ord::Follow: { if (o.n < 0 || o.n >= int(errands().size())) return false; const int s = errandState(f, o.n); if (s < 1 || s == kErrandDone) return false; f.set("bitte.folgen", int(f.get("bitte.folgen")) == o.n + 1 ? 0.f : float(o.n + 1)); return true; }
	case Ord::Toss: return toss(pl, o.p);
	case Ord::Mod: { const size_t k = o.s.find('.'); if (k == std::string::npos) return false; const std::string who = o.s.substr(0, k), what = o.s.substr(k + 1); bool ok = false; mod.each([&](auto& m) { if (who == m.key) ok = m.order(*this, pl, what, o.n, o.p, o.yaw); }); return ok; }
	default: return false;
	}
}

} // namespace aether
