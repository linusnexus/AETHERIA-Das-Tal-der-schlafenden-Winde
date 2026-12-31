// Seite «laden»: Marktstand, Werkbank und Rasthaus. Nur Anzeige, die Regeln stehen in Market.h. Preise, Gruende und Pfeile entstehen hier, die Seite rechnet nichts nach.
// Auftraege der Seite: «handel.kauf n», «handel.verkauf n», «handel.zurueck n», «handel.abgeben.<ware> n», «handel.aufwerten n», «handel.stimmen.<k> n», «handel.fassen.<element> n», «handel.nacht 7», «handel.essen n», «tasche.verstaerken n»
#include "Aether/Session.h"
#include "Aether/Heroes.h"
#include "ViewStueck.h"
#include <algorithm>

namespace aether {
static const char* const kElKey[] = {"", "licht", "glut", "frost", "sturm", "dorn", "flut"}; static const char* const kElName[] = {"", "Licht", "Glut", "Frost", "Sturm", "Dorn", "Flut"};
std::string percent(float k) { return "+" + std::to_string(std::max(1, int(std::lround(k * 100)))) + " %"; }
static const char* poor() { return "Dafür fehlen dir Funken."; }

// Ein Stueck mit allem, was auf seinem Anhaenger steht. b: 1 besser als das Getragene, -1 schwaecher, 0 gleich oder schon getragen
void piece(Json& j, const Pack& p, const Gear& q, int level) {
	const double v = worthOf(q); double worn = -1; const Gear* other = nullptr; for (int i = 0; i < kSlots; ++i) if (q.fits(GearSlot(i))) { const Gear* w = p.at(GearSlot(i)); const double k = w && w->id != q.id ? worthOf(*w) : 0; if (worn < 0 || k < worn) { worn = k; other = w; } }
	const int on = p.worn(q.id), d = worn > 0 ? int(std::lround((v / worn - 1) * 100)) : 0; j.put("n", q.name()).put("z", gearSign(q)).put("r", int(q.rar)).put("sel", rarityName(q.rar)).put("st", q.level).put("w", std::max(1.0, std::round(v * 100)));
	if (q.plus) j.put("plus", q.plus); if (on >= 0) j.put("an", true); else if (worn > 0) j.put("b", d > 1 ? 1 : d < -1 ? -1 : 0).put("um", d).put("statt", other ? other->name() : ""); else j.put("b", 1);
	if (q.elem != Elem::None) j.put("el", kElKey[size_t(q.elem)]).put("eln", kElName[size_t(q.elem)]); if (q.level > level + kWearAhead) j.put("schwer", "Erst ab Stufe " + std::to_string(q.level - kWearAhead) + ".");
	j.list("e", q.perks, [&](const Perk& k) { j.open('{').put("n", boonName(k.b)).put("w", percent(k.roll * boonBase(k.b))).put("k", double(k.roll), 2).close('}'); });
	if (const RelicDef* r = relicOf(q.def); r && r->sig) j.put("sig", r->sig).put("sigt", r->text); /* Signatur der Boss-Waffe */ if (const SetDef* s = setOf(q.def)) j.put("satz", s->name).put("satz2", std::string(boonName(s->two)) + " " + percent(s->twoK)).put("satz4", std::string(boonName(s->four)) + " " + percent(s->fourK)).put("satzn", p.pieces(s->id));
}
// Naechstes Haerten samt Kosten. field: fern der Werkbank geht es nur bis +3
void harden(Json& j, const Forge& f, const Pack& p, const Gear& q, double cash, bool field) {
	const auto have = [&](const std::string& m) { const auto it = p.mats.find(m); return it == p.mats.end() ? 0 : it->second; };
	j.key("haerten").open('{').put("p", f.funken).put("stoff", matName(f.mat)).put("m", f.n).put("da", have(f.mat)); if (f.rest) j.put("rest", f.rest).put("restda", have("rest"));
	if (const std::string no = q.plus >= kMaxPlus ? "Mehr geht nicht. Dieses Stück ist vollendet." : field && q.plus >= kFieldPlus ? "Ab +" + std::to_string(kFieldPlus + 1) + " braucht es eine Werkbank. Jedes Dorf hat eine." : f.n > have(f.mat) ? std::string("Dafür fehlt dir ") + matName(f.mat) + "." : f.rest > have("rest") ? "Dafür fehlt dir ein Hüterrest." : f.funken > cash ? poor() : ""; !no.empty()) j.put("nein", no); j.close('}');
}
static void meal(Json& j, const Dish& d) { j.put("n", d.name).put("t", d.line).put("wirkt", std::string(boonName(d.b)) + " " + percent(d.k)); }

bool viewHandel(Session& s, Json& j) {
	const Game& g = s.g; const int pl = s.local, at = tradePost(s.hud.post); if (at < 0 || pl < 0 || pl >= int(g.players.size())) return false; const Pack* pk = g.mod.tasche.pack(g, pl); if (!pk) return false;
	const Market& M = g.mod.handel; const TradePost& T = tradePosts()[size_t(at)]; const Pack& p = *pk; const int L = std::max(1, g.mod.rpg.level(g, pl)); const Stats* me = g.mod.rpg.stats(g, pl); const double cash = me ? me->funken : 0; const bool full = int(p.all.size()) >= kBagRoom;
	const auto have = [&](const std::string& m) { const auto it = p.mats.find(m); return it == p.mats.end() ? 0 : it->second; };
	const auto price = [&](double k, const char* why = nullptr) { j.put("p", k); const char* w = why ? why : k > cash ? poor() : nullptr; if (w) j.put("nein", w); };
	const auto work = [&](const char* key, const Rework& r) { j.key(key).open('{').put("st", r.level).put("p", r.funken).put("stoff", matName(r.mat)).put("m", r.n).put("da", have(r.mat)); const std::string lack = r.why ? r.why : r.n > have(r.mat) ? std::string("Dafür fehlt dir ") + matName(r.mat) + "." : r.funken > cash ? poor() : ""; if (!lack.empty()) j.put("nein", lack); j.close('}'); };
	std::vector<const Gear*> mine; for (const Gear& q : p.all) mine.push_back(&q); std::stable_sort(mine.begin(), mine.end(), [&](const Gear* a, const Gear* b) { const bool x = p.worn(a->id) >= 0, y = p.worn(b->id) >= 0; if (x != y) return x; if (a->rar != b->rar) return a->rar > b->rar; return worthOf(*a) > worthOf(*b); });

	j.open('{').put("art", T.kind == Trade::Shop ? "laden" : T.kind == Trade::Smith ? "schmiede" : "rast").put("id", T.id).put("name", T.name).put("gruss", M.hello(g, at)).put("funken", cash).put("st", L).put("voll", full);
	j.list("wirkt", M.tonics, [&](const Tonic& t) { if (t.who != g.players[size_t(pl)].id) return; j.open('{').put("n", t.name).put("w", std::string(boonName(t.b)) + " " + percent(t.k)).put("min", std::ceil(double(t.left) / 60)).close('}'); });
	if (T.kind == Trade::Shop) {
		const std::vector<Offer> W = M.wares(g, pl, at); const auto& D = dishes(T.village); int nr = 0;
		j.list("ware", W, [&](const Offer& w) {
			const int n = nr++; j.open('{').put("nr", n).put("rest", w.left); const char* out = w.left <= 0 ? "Das ist für heute ausverkauft." : nullptr;
			if (w.kind == Goods::Gear) { j.put("was", "stueck").put("fund", w.find); piece(j, p, w.gear, L); price(w.price, out ? out : full ? "Deine Tasche ist voll." : nullptr); }
			else if (w.kind == Goods::Mat) { j.put("was", "stoff").put("id", w.id).put("n", w.name).put("da", have(w.id)); price(w.price, out); }
			else if (w.kind == Goods::Fact) { j.put("was", "ware").put("id", w.id).put("n", w.name).put("da", g.f.get(w.id)); price(w.price, out); }
			else if (w.kind == Goods::Card) { j.put("was", "karte").put("id", w.id).put("n", w.name).put("da", g.mod.schatz.klein()); price(w.price, out ? out : g.mod.schatz.klein() >= kSchatzPlatz ? "Ihr tragt schon drei Schatzkarten." : nullptr); }
			else { j.put("was", "essen"); const size_t k = size_t(std::atoi(w.id.c_str())); if (k < D.size()) meal(j, D[k]); price(w.price, out); }
			j.close('}');
		});
		j.list("habe", mine, [&](const Gear* q) { if (p.worn(q->id) >= 0) return; j.open('{').put("nr", q->id); piece(j, p, *q, L); j.put("p", gearPays(*q)); if (q->keep) j.put("zu", true).put("nein", "Dieses Stück ist gesperrt."); j.close('}'); });
		int k = 0; j.list("zurueck", M.back(g, pl), [&](const Back* b) { j.open('{').put("nr", k++); piece(j, p, b->gear, L); price(b->price, full ? "Deine Tasche ist voll." : nullptr); j.close('}'); });
		j.list("sucht", M.wishes(g, pl, at), [&](const Wish& w) { j.open('{').put("id", w.id).put("n", w.name).put("da", w.have).put("rest", w.left).put("p", w.price).put("heute", w.dear); if (w.left <= 0) j.put("nein", "Davon haben sie für heute genug."); else if (w.have <= 0) j.put("nein", "Davon hat Lärchenfall gerade nichts übrig."); j.close('}'); });
	} else if (T.kind == Trade::Smith) {
		j.list("stoffe", p.mats, [&](const std::pair<const std::string, int>& m) { if (m.second > 0) j.open('{').put("id", m.first).put("n", matName(m.first)).put("m", m.second).close('}'); });
		j.list("habe", mine, [&](const Gear* q) {
			j.open('{').put("nr", q->id); piece(j, p, *q, L); work("heben", M.raise(g, pl, at, *q)); work("stimmen", M.tune(*q)); work("fassen", M.inlay(*q));
			harden(j, forgeFor(g, pl, *q), p, *q, cash, false); j.close('}');
		});
	} else {
		const auto& D = dishes(T.village); int k = 0; const double cost = M.meal(g, pl); j.list("essen", D, [&](const Dish& d) { j.open('{').put("nr", k++); meal(j, d); price(cost); j.close('}'); });
		const bool fight = !g.mod.hueter.fights.empty() || g.nyx.fighting() || g.aur.fighting(); j.key("bett").open('{').put("wirkt", std::string(boonName(Boon::Lore)) + " " + percent(kRestLore)); price(M.bed(g, pl), fight ? "Jetzt schläft niemand. Irgendwo wird gerade gekämpft." : nullptr); j.close('}');
		j.list("hoere", M.rumours(g, at), [&](const Rumour& r) { j.open('{').put("t", r.text).put("offen", r.open).close('}'); });
	}
	j.close('}'); return true;
}
} // namespace aether
