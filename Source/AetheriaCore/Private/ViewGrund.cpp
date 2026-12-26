// Seite «grund»: Grundstuecke. Am Schild geoeffnet steht das eine vorn und laesst sich kaufen und ausbauen, aus dem Tagebuch ist es die Liste aller vierzehn. Nur Anzeige, die Regeln stehen in Grund.h.
// Auftraege der Seite: «grund.kauf n», «grund.ausbau n», «grund.leeren n»
#include "Aether/Session.h"
#include "ViewJson.h"
#include <algorithm>

namespace aether {
static const char* const kLotSign[] = {"feld", "wald", "bruch", "kristall", "ufer"};
static const char* heading(V2 d) { static const char* const n[] = {"Osten", "Nordosten", "Norden", "Nordwesten", "Westen", "Südwesten", "Süden", "Südosten"}; return n[size_t(int(std::lround(std::atan2(d.y, d.x) / (kPi * .25f))) + 8) % 8]; }
static void gain(Json& j, const char* k, const LotDef& l, double fu, double raw, double ware) { j.key(k).open('{').put("fu", std::floor(fu + 1e-6)).put("roh", std::floor(raw + 1e-6)); if (*l.ware) j.put("ware", std::floor(ware + 1e-6)); j.close('}'); }

bool viewGrund(Session& s, Json& j) {
	const Game& g = s.g; const int pl = s.local; if (pl < 0 || pl >= int(g.players.size())) return false; const Grund& G = g.mod.grund; const Stats* me = g.mod.rpg.stats(g, pl); const Pack* pk = g.mod.tasche.pack(g, pl); const V3 p = g.players[size_t(pl)].m.p; const auto& L = lots();
	const auto have = [&](const std::string& m) { if (!pk) return 0; const auto it = pk->mats.find(m); return it == pk->mats.end() ? 0 : it->second; };
	j.open('{').put("funken", me ? me->funken : 0).put("hier", s.hud.lot); double day = 0; int own = 0; for (size_t i = 0; i < L.size(); ++i) if (const Holding* h = G.of(int(i))) { ++own; day += lotYield(L[i], h->stage).funken; } j.put("eigen", own).put("tag", day); int nr = 0;
	j.list("land", L, [&](const LotDef& l) {
		const int i = nr++; const Holding* h = G.of(i); const Yield y = lotYield(l, h ? h->stage : 0); const V3 sign = lotSign(g.world, l); const bool same = realmAt(p) == l.realm, near = same && dist(p, sign) < kLotReach, box = same && dist(p, lotChest(g.world, l)) < kLotReach; const std::string why = G.why(g, pl, i), mat = matFor(l.level);
		j.open('{').put("nr", i).put("id", l.id).put("n", l.name).put("art", kLotSign[size_t(l.kind)]).put("artn", lotKindName(l.kind)).put("t", l.line).put("wo", l.where).put("roh", matName(mat)).put("rohid", mat).put("mass", std::to_string(int(l.hx * 2)) + " × " + std::to_string(int(l.hy * 2)) + " m").put("frei", G.open(g.f, i)).put("da", near).put("kiste", box);
		if (*l.ware) j.put("ware", itemName(l.ware)).put("wareid", l.ware); if (same) { const V2 d{sign.x - p.x, sign.y - p.y}; j.put("weit", double(len(d))).put("wohin", heading(d)); } if (*l.warden && wardenIndex(l.warden) >= 0) j.put("hueter", wardenDefs()[size_t(wardenIndex(l.warden))].name);
		gain(j, "tag", l, y.funken, y.raw, y.ware); if (h) { j.put("mein", true).put("stufe", h->stage).put("wer", [&] { std::string n = h->who; for (char& c : n) if (c == '_') c = ' '; return n; }()).put("voll", double(G.full(i)), 2).put("bereit", G.ready(i)); gain(j, "drin", l, h->funken, h->raw, h->ware); } else { j.put("p", lotPrice(l)); if (!why.empty()) j.put("nein", why); }
		int k = 0; j.key("bau").open('['); for (int e = 1; e <= kLotStages; ++e) { const LotWork w = lotWork(l, e); const LotCost c = lotCost(l, e); const Yield q = lotYield(l, e); j.open('{').put("n", w.name).put("t", w.line); gain(j, "tag", l, q.funken, q.raw, q.ware); if (h && h->stage >= e) j.put("steht", true); else { j.put("p", c.funken); j.key("braucht").open('['); j.open('{').put("n", matName(c.mat)).put("id", c.mat).put("m", c.n).put("da", have(c.mat)).close('}'); std::string o = c.goods; while (!o.empty()) { const size_t z = o.find(','), t = o.find(':'); const std::string it = o.substr(0, t); j.open('{').put("n", itemName(it)).put("id", it).put("m", std::atoi(o.c_str() + t + 1)).put("da", g.f.get(it)).put("dorf", true).close('}'); o = z == std::string::npos ? "" : o.substr(z + 1); } j.close(']'); if (h && h->stage + 1 == e) { j.put("dran", true); if (!why.empty()) j.put("nein", why); } } j.close('}'); ++k; } j.close(']').close('}');
	});
	j.close('}'); return true;
}
} // namespace aether
