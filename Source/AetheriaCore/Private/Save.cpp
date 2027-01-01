#include "SaveText.h"
#include "Zeile.h"
#include "Aether/Hamlet.h"

namespace aether {

uint32_t saveSum(const std::string& s, size_t n) { uint32_t h = 2166136261u; for (size_t i = 0; i < n; ++i) { h ^= uint8_t(s[i]); h *= 16777619u; } return h; }
using W = LineOut;
static std::string esc(const std::string& s) { return lineEsc(s); }

void Game::serialize(std::string& o, bool withPlayers) const {
	W w{o}; w.s("AETHERIA 1").e(); for (const auto& kv : f.v) w.s("f " + esc(kv.first)).n(kv.second).e();
	w.s("c").n(time).n(day).n(hour).n(rain).n(wet).n(cloud).n(int(weather)).n(weatherT).n(seed).n(nextId).n(prodT).e(); w.s("w").n(water.omega).n(water.wheel).n(water.loom).n(water.floatS).n(double(water.lvl.size())); for (float l : water.lvl) w.n(l); w.e(); w.s("g").n(gondola).n(gondolaDir).n(gondolaWait).n(kiteT).n(bellT[0]).n(bellT[1]).n(bellT[2]).e(); if (bandRoute() >= 0) w.s("x").n(band.t).n(band.scene).n(band.who).n(band.gone).n(band.sled).n(band.wait).n(band.dir).n(band.route).e(); if (parcelThere()) w.s("y").v(parcel.p).v(parcel.v).n(withPlayers ? -1 : parcel.who).n(withPlayers ? 0.f : parcel.t).n(parcel.loose || (withPlayers && parcel.who >= 0)).e();
	for (size_t i = 0; i < world.doors.size(); ++i) w.s("d " + world.doors[i].id).n(doorWant[i]).n(doorOpen[i]).e();
	for (const Annex& a : annexes) w.s("a").n(a.id).n(a.variant).v(a.p).n(a.yaw).n(std::min(a.t, 1e3f)).n(a.color).n(a.via), [&] { for (V3 q : a.way) w.v(q); }(), w.e(); for (const Furn& q : furn) w.s("m").n(q.id).s(" " + q.kind).v(q.p).n(q.yaw).e();
	for (const Root& r : roots) w.s("r").v(r.a).v(r.b).v(r.n).n(std::min(r.t, 100.f)).e(); for (const StoneUp& s : stones) w.s("s").v(s.p).n(s.yaw).n(s.h).n(s.top).n(std::min(s.t, 100.f)).e(); for (const Moths& q : moths) if (q.player < 0 || !withPlayers) w.s("l").v(q.home).n(q.player).n(q.t).s(" " + esc(q.lamp)).e(); for (const Ice& i : ice) w.s("i").v(i.p).n(i.q.x).n(i.q.y).n(i.q.z).n(i.q.w).n(i.r).n(i.life).n(i.age).e(); for (const Wet& q : wets) w.s("n").v(q.p).n(q.r).n(q.k).e(); for (const Echo& e : echoes) w.s("e").v(e.p).n(e.t).e();
	for (const Npc& n : npcs) if (n.folk() < 0 && !n.mirror()) w.s("b " + n.name).v(n.m.p).n(n.m.yaw).n(int(n.act)).n(n.arrived).n(n.hasSeat).e();
	mod.each([&](const auto& m) { ModLines l; m.save(l, withPlayers); for (std::string& q : l) { for (char& c : q) if (c == '\n' || c == '\r') c = ' '; w.s("z ").s(m.key).n(m.version).s(" " + q).e(); } }); for (const auto& kv : mod.spare) for (const std::string& q : kv.second) w.s("z " + kv.first + " " + q).e();
	if (withPlayers) for (const Player& p : players) w.s("p " + esc(p.id) + " " + esc(p.name)).v(p.m.grounded() && !p.m.mit ? p.m.p : p.m.lastSafe).n(p.m.yaw).n(int(p.cast.sel)).n(p.m.stamina).e();
	if (withPlayers) for (const std::string& l : later) w.s(l).e();
}
std::string Game::save() const { std::string o; serialize(o, true); const uint32_t h = saveSum(o, o.size()); o += "h " + std::to_string(h) + "\n"; return o; }
std::string Game::snapshot() const { std::string o; serialize(o, false); return o; }

bool SaveText::read(const std::string& s) {
	using R = SaveLine; size_t i = 0; int line = 0; std::map<std::string, int> count; // so viele Zeilen einer Art hat kein ehrlicher Stand, eine gebastelte Datei soll das Spiel nicht lahmlegen
	while (i < s.size()) { size_t e = s.find('\n', i); if (e == std::string::npos) e = s.size(); const std::string l = s.substr(i, e - i); i = e + 1; if (l.empty()) continue; if (line++ == 0) { if (l != "AETHERIA 1") return false; continue; } R r{l}; const std::string k = r.word(); if (++count[k] > (k == "f" ? 20000 : k == "a" ? 1000 : k == "p" ? 64 : 6000)) return false;
		if (k == "f") { const std::string q = r.word(); nf.v[q] = r.f(); } else if (k == "c") { for (double& x : c) x = r.n(); hc = r.ok; } else if (k == "w") { wa.omega = r.f(); wa.wheel = r.f(); wa.loom = r.f(); wa.floatS = r.f(); const int n = r.i32(); if (n < 1 || n > 4096) return false; wa.lvl.assign(size_t(n), 0.f); for (float& x : wa.lvl) x = r.f(); } else if (k == "g") { for (int j = 0; j < 7 && (j < 5 || r.i < l.size()); ++j) g[j] = r.f(); } // aeltere Staende kennen nur eine Glocke
		else if (k == "x") { nb2.t = r.f(); nb2.scene = r.n() > 0; nb2.who = r.i32(); nb2.gone = r.f(); nb2.sled = r.f(); nb2.wait = r.f(); nb2.dir = r.n() < 0 ? -1 : 1; nb2.route = std::clamp(r.i32(), -1, 2); }
		else if (k == "y") { npk.p = r.v(); npk.v = r.v(); npk.who = std::clamp(r.i32(), -1, 63); npk.t = r.f(); npk.loose = r.n() > 0; }
		else if (k == "d") { const std::string q = r.word(); const float a = r.f(); nd[q] = {a, r.f()}; } else if (k == "a") { Annex a; a.id = r.i32(); a.variant = std::clamp(r.i32(), 0, kAnnexKinds - 1); a.p = r.v(); a.yaw = r.f(); a.t = r.f(); a.color = r.i32(); a.via = r.i32(); while (r.ok && r.i < l.size() && a.way.size() < 64) a.way.push_back(r.v()); na.push_back(a); } else if (k == "m") { Furn q; q.id = r.i32(); q.kind = r.word(); q.p = r.v(); q.yaw = r.f(); nm.push_back(q); }
		else if (k == "r") { Root q; q.a = r.v(); q.b = r.v(); q.n = r.v(); q.t = r.f(); nr.push_back(q); } else if (k == "s") { StoneUp q; q.p = r.v(); q.yaw = r.f(); q.h = r.f(); q.top = r.f(); q.t = r.f(); ns.push_back(q); } else if (k == "l") { Moths q; q.home = r.v(); q.player = r.i32(); q.t = r.f(); q.lamp = r.word(); if (q.lamp == "_") q.lamp.clear(); nl.push_back(q); } else if (k == "i") { Ice q; q.p = r.v(); q.q.x = r.f(); q.q.y = r.f(); q.q.z = r.f(); q.q.w = r.f(); q.r = r.f(); q.life = r.f(); q.age = r.f(); q.cracked = q.life < 3; ni.push_back(q); } else if (k == "n") { Wet q; q.p = r.v(); q.r = r.f(); q.k = r.f(); nw.push_back(q); } else if (k == "e") { Echo q; q.p = r.v(); q.t = r.f(); ne.push_back(q); }
		else if (k == "b") { PB q; q.n = r.word(); q.p = r.v(); q.yaw = r.f(); q.act = r.i32(); q.arr = r.n() > 0; q.seat = r.n() > 0; nb.push_back(q); } else if (k == "p") { PP q; q.id = r.word(); q.name = r.word(); q.p = r.v(); q.yaw = r.f(); q.sel = r.i32(); q.st = r.f(); np.push_back(q); } else if (k == "z") { const std::string q = r.word(); if (r.ok) nz[q].push_back(l.substr(std::min(r.i + 1, l.size()))); } else if (k == "h") continue; else later.push_back(l); if (!r.ok) return false; }
	const auto in = [&](int j, double lo, double hi) { return c[j] >= lo && c[j] <= hi; }; return hc && in(0, 0, 1e12) && in(1, 0, 1e7) && in(6, 0, 1e3) && in(8, 0, 4294967295.) && in(9, 0, 2e9);
}
bool SaveText::modules(Module& nq) const { // ein Modul liest alles oder nichts; Zeilen unbekannter Module bleiben in spare
	auto z = nz; bool good = true; nq.each([&](auto& m) { const auto it = z.find(m.key); ModLines q; int ver = m.version; if (it != z.end()) { ver = 0; for (const std::string& t : it->second) { LineIn v{t}; ver = std::max(ver, v.whole(1, 1 << 20)); good = good && v.ok; q.push_back(t.substr(std::min(v.i + 1, t.size()))); } z.erase(it); } good = good && ver <= m.version && m.read(q, ver); }); nq.spare = std::move(z); return good;
}
bool openSave(const std::string& s, SaveText& t, std::string* err) {
	const char* no = nullptr; const size_t h = s.rfind("\nh "); if (s.rfind("AETHERIA ", 0) != 0) no = "Das ist kein Spielstand von AETHERIA."; else if (s.rfind("AETHERIA 1\n", 0) != 0) no = "Spielstand aus einer neueren Fassung des Spiels."; else if (h == std::string::npos) no = "Spielstand unvollständig."; else if (std::strtoul(s.c_str() + h + 3, nullptr, 10) != saveSum(s, h + 1)) no = "Spielstand beschädigt."; else if (Module m; !t.read(s.substr(0, h + 1)) || !t.modules(m)) no = "Spielstand unlesbar.";
	if (no && err) *err = no; return !no;
}

bool Game::parse(const std::string& s, bool withPlayers) { SaveText t; return t.read(s) && adopt(t, withPlayers); } // Erst vollstaendig lesen, dann uebernehmen: eine kaputte Datei veraendert nichts.
bool Game::adopt(SaveText& T, bool withPlayers) {
	Module nq; if (!T.modules(nq)) return false;
	using PB = SaveText::PB; using PP = SaveText::PP; Facts& nf = T.nf; auto& na = T.na; auto& nm = T.nm; auto& nr = T.nr; auto& ns = T.ns; auto& nl = T.nl; auto& ni = T.ni; auto& nw = T.nw; auto& ne = T.ne; auto& nd = T.nd; auto& nb = T.nb; auto& np = T.np; auto& wa = T.wa; auto& nb2 = T.nb2; auto& npk = T.npk; const auto& c = T.c; const auto& g = T.g;
	if (wa.lvl.size() != water.lvl.size()) { std::vector<float> q(water.lvl.size()); for (size_t j = 0; j < q.size(); ++j) q[j] = wa.lvl.empty() ? 0.f : wa.lvl[j * wa.lvl.size() / q.size()]; wa.lvl = std::move(q); } // Rinne anders geteilt als in der Datei
	if (withPlayers) later = std::move(T.later);
	auto sameA = [&] { if (na.size() != annexes.size()) return false; for (size_t q = 0; q < na.size(); ++q) if (na[q].id != annexes[q].id || (na[q].t < kPhaseBase) != (annexes[q].t < kPhaseBase) || (na[q].t < kPhaseFrame) != (annexes[q].t < kPhaseFrame)) return false; return true; }; const bool need = withPlayers || !sameA() || nm.size() != furn.size(); // Ausbauten und Lager vergleicht refresh()
	if (!authority && !withPlayers) { // Gast: eben selbst Geschaffenes bleibt stehen, bis der Gastgeber es bestaetigt hat
		auto keep = [](auto& neu, const auto& alt, auto fresh, auto same) { for (const auto& q : alt) if (fresh(q)) { bool there = false; for (const auto& n : neu) there |= same(n, q); if (!there) neu.push_back(q); } };
		keep(ni, ice, [](const Ice& q) { return q.age < .8f; }, [](const Ice& x, const Ice& y) { return dist(x.p, y.p) < .6f; }); keep(nr, roots, [](const Root& q) { return q.t < .8f; }, [](const Root& x, const Root& y) { return dist(x.b, y.b) < 2.f; }); keep(ns, stones, [](const StoneUp& q) { return q.t < .8f; }, [](const StoneUp& x, const StoneUp& y) { return dist(x.p, y.p) < 1.4f; }); keep(nl, moths, [](const Moths& q) { return q.t < .8f; }, [](const Moths& x, const Moths& y) { return x.player == y.player && x.lamp == y.lamp; });
	}
	const double t0 = time; f = std::move(nf); time = c[0]; if (!authority && !withPlayers && std::fabs(time - t0) < .5) time = t0; day = float(c[1]); hour = clampf(float(c[2]), 0, 23.999f); rain = sat(float(c[3])); wet = sat(float(c[4])); cloud = sat(float(c[5])); weather = Weather(std::clamp(int(c[6]), 0, 2)); weatherT = float(c[7]); seed = uint32_t(c[8]); nextId = int(c[9]); prodT = float(c[10]); water.lvl = wa.lvl; water.omega = wa.omega; water.wheel = wa.wheel; water.loom = wa.loom; water.floatS = wa.floatS; gondola = sat(g[0]); gondolaDir = g[1] < 0 ? -1 : 1; gondolaWait = g[2]; kiteT = g[3]; for (int b = 0; b < 3; ++b) if (authority || withPlayers || std::fabs(bellT[b] - g[4 + b]) > .6f) { bellT[b] = std::max(0.f, g[4 + b]); bellSwing[b] = std::exp(-.16f * bellT[b]); }
	if (withPlayers) { nb2.who = -1; if (nb2.t < bandTimes(nb2.scene).end) { nb2.t = 1e3f; if (f.has("band")) f.set("himmelsband", 1); } band = nb2; } else if (!authority) { const BandState o = band; band = nb2; if (o.route == nb2.route && o.dir == nb2.dir && std::fabs(o.sled - nb2.sled) < 2.5f) band.sled = o.sled; if (std::fabs(o.t - nb2.t) < .5f) band.t = o.t; } else band = nb2;
	{ const ParcelState o = parcel; const bool mine = !authority && !withPlayers && o.who >= 0 && o.t < .9f && npk.who < 0; if (withPlayers) { npk.who = -1; gateCold = flash = 0; } if (!mine) { parcel = npk; if (!authority && !withPlayers && o.who == npk.who && dist(o.p, npk.p) < 4) { parcel.p = mix(o.p, npk.p, .2f); parcel.v = o.v; parcel.t = o.t; } } } // Gast: der eigene Wurf gilt, bis der Gastgeber ihn kennt
	if (band.route >= 0) band.sled = clampf(band.sled, kSledStop, bandPath(band.route).L - kSledStop);
	mod.take(nq, withPlayers); annexes = std::move(na); furn = std::move(nm); if (nr.size() != roots.size()) ++buildRev; roots = std::move(nr); stones = std::move(ns); moths = std::move(nl); ice = std::move(ni); wets = std::move(nw); echoes = std::move(ne); if (need) rebuild(); else refresh();
	for (size_t q = 0; q < world.doors.size(); ++q) { const auto it = nd.find(world.doors[q].id); if (it != nd.end()) { doorWant[q] = it->second.first > 0; if (withPlayers) doorOpen[q] = sat(it->second.second); } }
	if (withPlayers) { nyx = NyxState{}; aur = AurState{}; hexBusy = false; } // ein angefangener Kampf gehoert nicht zum Spielstand
	if (withPlayers) { undoStack.clear(); for (const PB& b : nb) { const int n = npcIndex(b.n); if (n < 0) continue; Npc& N = npcs[size_t(n)]; N.m.teleport(b.p + V3{0, 0, .02f}, b.yaw); N.spot = -1; N.act = Act::Stand; N.arrived = N.hasSeat = N.seated = N.leaving = false; N.w.start({}); } for (Npc& n : npcs) if (n.folk() >= 0 && npcHere(n)) npcPlace(n); // Leute mit erzeugtem Tagesplan stehen dort, wo die Uhr sie hinschickt
		for (const PP& q : np) { const int p = addPlayer(q.id, q.name); Player& P = players[size_t(p)]; P.m.teleport(q.p + V3{0, 0, .05f}, q.yaw); P.m.stamina = sat(q.st); P.cast = CastState{}; P.cast.sel = Power(std::clamp(q.sel, 0, int(Power::Count) - 1)); } }
	boxesDirty = true; syncBoxes(); syncUpdrafts(); lastStep = questStep(f).id; return true;
}
// Auf den Dorfplaetzen kamen Oefen, Masten und Brunnen dazu. Wer an so einer Stelle gespeichert hat, kaeme nicht mehr weg: dann auf die naechste freie Stelle daneben
void platzFrei(const Game& g, Mover& m);
void platzFrei(const Game& g, Mover& m) {
	const MoveEnv e = g.env(); auto weg = [&](V3 p) { for (int r = 0; r < 8; ++r) { Mover q; q.teleport(p, 0); for (int i = 0; i < 30 * 4; ++i) { MoveInput in; in.wish = yawDir(kTau * float(r) / 8); in.jump = i % 20 == 10; in.jumpHeld = i % 20 >= 10 && i % 20 < 16; q.tick(1 / 30.f, in, e); if (distXY(q.p, p) > 3) return true; } } return false; };
	for (size_t h = 0; h < hamlets().size(); ++h) { const V3 c = hamletPlan(h).at.p; if (distXY(m.p, c) > 10 || std::fabs(m.p.z - c.z) > 4) continue; if (weg(m.p)) return; for (int k = 1; k <= 8; ++k) for (int r = 0; r < 12; ++r) { V3 p = m.p + yawDir(kTau * float(r) / 12) * (.8f * float(k)); p.z = g.world.terrain.height(p.x, p.y) + .05f; if (weg(p)) { m.teleport(p, m.yaw); return; } } }
}
bool Game::load(const std::string& s, std::string* err) {
	SaveText t; if (!openSave(s, t, err)) return false; if (!adopt(t, true)) return false; for (const char* k : {"himmel", "umbrael"}) if (!f.has(std::string(k) + ".offen") && f.has(std::string(k) + ".betreten")) f.set(std::string(k) + ".betreten", 0); /* bis Januar 2027 galten Turm, Mond, Gerippe und Archiv beim Betreten als Elysara oder Umbrael */ mobs.clear(); loot.clear(); crescents.clear(); pots.clear(); pools.clear(); range = RangeState{}; tale = TaleState{}; mobT = 6; f.set("lockfeuer", 0); for (Player& p : players) { p.fight = FightState{}; p.toss = TossState{}; } bornFauna(); mod.each([&](auto& m) { m.loaded(*this, true); }); syncBoxes(); for (Player& p : players) platzFrei(*this, p.m); return true;
}
bool Game::applySnapshot(const std::string& s) { if (!parse(s, false)) return false; mod.each([&](auto& m) { m.loaded(*this, false); }); return true; }

} // namespace aether
