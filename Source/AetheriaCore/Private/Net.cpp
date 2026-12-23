#include "Aether/Net.h"
#include "Aether/Session.h"
#include <cstring>
#include <type_traits>

namespace aether {

namespace {
enum Msg : uint8_t { Hello = 1, Welcome, Refuse, Roster, Snap, OrderMsg, News, Move8, State, Bye };
struct Out {
	std::string b; template <class T> Out& raw(T v) { char t[sizeof(T)]; std::memcpy(t, &v, sizeof(T)); b.append(t, sizeof(T)); return *this; }
	Out& u8(int v) { return raw(uint8_t(v)); } Out& u16(int v) { return raw(uint16_t(v)); } Out& f(float v) { return raw(v); } Out& d(double v) { return raw(v); } Out& v(V3 p) { return f(p.x).f(p.y).f(p.z); }
	Out& q(float v, float range) { return raw(int16_t(std::lround(clampf(v / range, -1, 1) * 32767.f))); } Out& qv(V3 p, float range) { return q(p.x, range).q(p.y, range).q(p.z, range); }
	Out& s(const std::string& t) { const size_t n = std::min<size_t>(t.size(), 4000); u16(int(n)); b.append(t, 0, n); return *this; }
};
struct In { // liest nie ueber das Ende hinaus und laesst nur endliche Zahlen durch
	const std::string& b; size_t i = 0; bool ok = true; template <class T> T raw() { T v{}; if (!ok || i + sizeof(T) > b.size()) { ok = false; return v; } std::memcpy(&v, b.data() + i, sizeof(T)); i += sizeof(T); return v; }
	int u8() { return raw<uint8_t>(); } int u16() { return raw<uint16_t>(); } float f() { const float v = raw<float>(); if (!std::isfinite(v)) { ok = false; return 0; } return v; } double d() { const double v = raw<double>(); if (!std::isfinite(v)) { ok = false; return 0; } return v; } V3 v() { const float x = f(), y = f(), z = f(); return {x, y, z}; }
	float q(float range) { return float(raw<int16_t>()) / 32767.f * range; } V3 qv(float r) { const float x = q(r), y = q(r), z = q(r); return {x, y, z}; } std::string s() { const size_t n = size_t(u16()); if (!ok || i + n > b.size()) { ok = false; return {}; } i += n; return b.substr(i - n, n); }
	bool end() const { return ok && i == b.size(); }
};
bool inWorld(V3 p) { return std::fabs(p.x) < 900 && std::fabs(p.y) < 900 && p.z > -200 && p.z < 700; }
std::string label(const std::string& t, size_t n) { std::string o; for (char c : t) if (uint8_t(c) >= 32 && c != 127 && o.size() < n) o += c; while (!o.empty() && (uint8_t(o.back()) & 0xC0) == 0x80 && o.size() == n) o.pop_back(); return o; }

// Sichtbarer Zustand einer Figur
void putMover(Out& o, const Mover& m) {
	const int fl = (m.onLadder ? 1 : 0) | (m.kickUsed ? 2 : 0) | (m.waterZ > -1e8f ? 4 : 0) | (m.mode == Move::Swing ? 8 : 0) | (m.mode == Move::Mantle ? 16 : 0) | (m.kickT < 2 ? 32 : 0);
	o.v(m.p).qv(m.v, 90).q(m.yaw, kPi).u8(int(m.mode)).u8(fl).u8(m.groundMat).u8(int(sat(m.stamina) * 255)).u8(int(sat(m.breath) * 255)).qv(m.wallN, 1).q(m.bank, 4).q(m.pitch, 4).q(m.updraftK, 4).q(m.climbVel.x, 20).q(m.climbVel.y, 20);
	if (fl & 4) o.f(m.waterZ); if (fl & 8) o.v(m.swingAnchor).f(m.swingRope); if (fl & 16) o.v(m.mantleFrom).v(m.mantleTo); if (fl & 32) o.q(m.kickT, 4).qv(m.kickDir, 1);
}
bool getMover(In& r, Mover& m, Ghosted& g) {
	const V3 p = r.v(), v = r.qv(90); const float yaw = r.q(kPi); const int mode = r.u8(), fl = r.u8(), mat = r.u8(); const float st = float(r.u8()) / 255.f, br = float(r.u8()) / 255.f; const V3 wn = r.qv(1); const float bank = r.q(4), pitch = r.q(4), up = r.q(4), cx = r.q(20), cy = r.q(20); const float wz = fl & 4 ? r.f() : -1e9f; const V3 an = fl & 8 ? r.v() : V3{}; const float rope = fl & 8 ? r.f() : 0; const V3 mf = fl & 16 ? r.v() : V3{}, mt = fl & 16 ? r.v() : V3{}; const float kt = fl & 32 ? r.q(4) : 10.f; const V3 kd = fl & 32 ? r.qv(1) : V3{};
	if (!r.ok || !inWorld(p) || mode > int(Move::Swing) || mat >= int(Mat::Count) || ((fl & 8) && !inWorld(an)) || ((fl & 16) && (!inWorld(mf) || !inWorld(mt)))) { r.ok = false; return false; }
	g.p = p; g.v = v; g.yaw = yaw; g.age = 0; g.fresh = true; if (m.mode != Move(mode)) { m.mode = Move(mode); m.modeTime = 0; if (mode != int(Move::Air)) m.airTime = 0; } m.onLadder = fl & 1; m.kickUsed = fl & 2; m.groundMat = uint8_t(mat); m.stamina = st; m.breath = br; m.wallN = wn; m.bank = bank; m.pitch = pitch; m.updraftK = up; m.climbVel = {cx, cy}; m.waterZ = wz; if (fl & 8) { m.swingAnchor = an; m.swingRope = rope; } if (fl & 16) { m.mantleFrom = mf; m.mantleTo = mt; } m.kickT = kt; if (fl & 32) m.kickDir = kd; return true;
}
}

// ------------------------------------------------------------------ Hilfen
Net::Peer* Net::peer(int id) { for (Peer& p : peers) if (p.id == id) return &p; return nullptr; }
void Net::reset() { peers.clear(); figs.clear(); folk.clear(); evSeen.clear(); inbox.clear(); kept.clear(); evOut.clear(); news.clear(); fastT = snapT = quiet = 0; sig = 0; seq = heardSeq = 0; heard = ready = false; casts = 0; }
void Net::safe(int to, uint8_t type, const std::string& body) { // gesichert und in Reihenfolge; grosse Nachrichten in Stuecken
	size_t i = 0; do { const size_t n = std::min(kNetReliable - 2, body.size() - i); const bool last = i + n == body.size(); std::string p; p += char(type); p += char(last ? 1 : 0); p.append(body, i, n); i += n; sentSafe += p.size(); if (send) send(to, p, true); } while (i < body.size());
}
void Net::stamp(Ghosted& q, double sent, const Ghosted& old) { // Netzschwankung herausrechnen: wie alt ist die Meldung gegenueber dem Mittel?
	const double raw = clock - sent; q.off = old.age > 900 || std::fabs(raw - old.off) > .5 ? raw : old.off + (raw - old.off) * .06; q.age = clampf(float(raw - q.off), -.1f, .25f); q.sv = old.age > 900 ? q.v : old.sv;
}
void Net::follow(const World& w, Mover& m, Ghosted& q, float dt) { // dem gemeldeten Lauf folgen: kritisch gedaempfte Feder mit Vorsteuerung, ohne Knick in der Geschwindigkeit
	if (q.age > 900) return; q.age += dt; const float ahead = std::min(q.age, .3f); const V3 tv = q.age < .3f ? q.v : V3{}; V3 t = q.p + q.v * ahead; if (m.mode == Move::Air) t.z -= .5f * Mover::kGravity * std::max(0.f, ahead) * ahead; if ((m.mode == Move::Air || m.mode == Move::Glide) && q.v.z < 0) { const RayHit h = w.col.ray(q.p + V3{0, 0, .9f}, {0, 0, -1}, 3.f); if (h.hit) t.z = std::max(t.z, h.p.z); }
	const V3 x = m.p - t; if (len(x) > 5) { m.p = t; q.sv = q.v; m.yaw = q.yaw; } else { const float k = 16; const V3 a = (q.sv - tv + x * k) * dt; const float e = std::exp(-k * dt); m.p = t + (x + a) * e; q.sv = tv + (q.sv - tv - a * k) * e; m.yaw = wrapPi(m.yaw + wrapPi(q.yaw - m.yaw) * (1 - std::exp(-15 * dt))); }
	m.v = damp(m.v, tv, 20, dt); m.modeTime += dt; if (m.mode == Move::Air) m.airTime += dt; m.kickT += dt; if (m.grounded()) m.groundZ = m.p.z;
}
uint64_t Net::signature(const Game& g) const { // aendert sich, sobald Gaeste sofort einen neuen Stand brauchen
	uint64_t h = 1469598103934665603ull; auto mixIn = [&](uint64_t v) { h ^= v; h *= 1099511628211ull; }; for (const auto& kv : g.f.v) { for (char c : kv.first) mixIn(uint8_t(c)); mixIn(uint64_t(int64_t(kv.first == "schuetz" || kv.first == "feld" ? kv.second * 8 : kv.second * 16))); } for (uint8_t d : g.doorWant) mixIn(d); mixIn(g.roots.size()); mixIn(g.ice.size()); mixIn(g.moths.size() * 7 + g.echoes.size()); mixIn(uint64_t(g.weather)); for (const StoneUp& s : g.stones) mixIn(uint64_t(s.top > 0) + 3); for (const Annex& a : g.annexes) mixIn(uint64_t(a.id)); for (const Furn& q : g.furn) mixIn(uint64_t(q.id) * 31); mixIn(g.kiteT >= 0); mixIn(uint64_t(g.parcel.who + 9)); return h;
}
void Net::keep(const Game& g) { // Bewegungsereignisse mehrfach mitschicken, damit ein verlorenes Paket keinen Sprungklang verschluckt
	kept.resize(g.players.size()); evOut.resize(g.players.size(), 0); for (size_t i = 0; i < g.players.size(); ++i) { std::vector<Kept>& k = kept[i]; for (const MoveEvent& e : g.players[i].m.events) k.push_back({e, ++evOut[i], clock}); k.erase(std::remove_if(k.begin(), k.end(), [&](const Kept& q) { return clock - q.t > .4; }), k.end()); if (k.size() > 5) k.erase(k.begin(), k.end() - 5); }
}
static void putEvents(Out& o, uint8_t last, const std::vector<MoveEvent>& e) { o.u8(last).u8(int(e.size())); for (const MoveEvent& q : e) o.u8(int(q.e)).v(q.p).qv(q.d, 40).q(q.k, 8).u8(q.mat); }
static bool getEvents(In& r, uint8_t& seen, bool first, std::vector<MoveEvent>& out) { // nur, was noch nicht gehoert wurde
	const uint8_t last = uint8_t(r.u8()); const int n = r.u8(); if (n > 8) r.ok = false; std::vector<MoveEvent> e; for (int i = 0; i < n && r.ok; ++i) { MoveEvent q; const int k = r.u8(); if (k > int(Ev::Release)) r.ok = false; q.e = Ev(k); q.p = r.v(); q.d = r.qv(40); q.k = r.q(8); q.mat = uint8_t(r.u8()); if (!inWorld(q.p) || q.mat >= uint8_t(Mat::Count)) r.ok = false; e.push_back(q); } if (!r.ok) return false;
	const int fresh = first ? 0 : std::min(n, int(uint8_t(last - seen))); seen = last; for (int i = n - fresh; i < n; ++i) out.push_back(e[size_t(i)]); return true;
}
static std::string packNews(const std::vector<const GameEvent*>& v) { Out o; o.u8(int(v.size())); for (const GameEvent* e : v) o.u8(int(e->kind)).u8(e->player < 0 ? 255 : e->player).v(e->p).s(e->a).s(e->b).f(e->k).v(e->d); return o.b; }

// ------------------------------------------------------------------ Beginn und Ende
void Net::host(Session& s) { reset(); role = Host; ready = true; if (!s.o.name.empty()) s.g.players[size_t(s.local)].name = s.o.name; s.hud.net.role = 1; s.hud.net.busy = false; s.hud.net.status.clear(); sig = signature(s.g); }
void Net::join(Session& s) { reset(); role = Guest; s.hud.net.busy = true; s.hud.net.status = "Verbunden. Das Tal wird geladen."; Out o; o.u16(kNetVersion).s(s.o.netId).s(s.o.name); safe(0, Hello, o.b); }
void Net::order(const Order& o) { safe(0, OrderMsg, Out{}.s(packOrder(o)).b); }
void Net::leave(Session& s, const std::string& why) {
	if (role == Host) { for (const Peer& p : peers) { safe(p.id, Bye, Out{}.s("Der Gastgeber hat sein Tal geschlossen.").b); if (p.pl >= 0) s.g.players[size_t(p.pl)].used = false; } reset(); role = Solo; s.hud.net = NetInfo{}; s.hud.net.status = why; s.sys.push_back({HostReq::Leave, ""}); return; }
	if (role == Guest) { if (why.empty()) safe(0, Bye, Out{}.s("").b); const bool in = ready; reset(); role = Solo; s.g.authority = true; if (in) s.toTitle(); s.hud.net = NetInfo{}; s.hud.net.status = why; if (!why.empty()) s.hud.toast(why); s.sys.push_back({HostReq::Leave, ""}); }
}
void Net::dropped(Session& s, int id) {
	if (role == Guest) { leave(s, "Die Verbindung ist abgerissen."); return; } for (size_t i = 0; i < peers.size(); ++i) if (peers[i].id == id) { const Peer p = peers[i]; peers.erase(peers.begin() + ptrdiff_t(i)); if (p.pl >= 0) { Player& q = s.g.players[size_t(p.pl)]; q.used = q.holdUse = false; q.cast = CastState{}; const std::string t = p.name + " ist gegangen."; s.g.emit(EvKind::Toast, -1, q.m.p, t); roster(s); } return; }
}
void Net::roster(Session& s) { Out o; o.u8(int(s.g.players.size())); for (const Player& p : s.g.players) o.u8(p.used ? 1 : 0).s(p.id).s(p.name).v(p.m.p).f(p.m.yaw); for (const Peer& q : peers) if (q.pl >= 0) safe(q.id, Roster, o.b); }
void Net::welcome(Session& s, Peer& p) {
	Game& g = s.g; int pl = -1; for (size_t i = 0; i < g.players.size(); ++i) if (g.players[i].id == p.key) pl = int(i); const bool fresh = pl < 0; if (pl < 0) for (size_t i = 0; i < g.players.size() && int(i) < kNetPlayers && int(g.players.size()) >= kNetPlayers; ++i) if (!g.players[i].used) { pl = int(i); g.players[i] = Player{}; g.players[i].id = p.key; break; } // ein freier Platz wird neu vergeben
	if (pl < 0) pl = g.addPlayer(p.key, p.name); Player& P = g.players[size_t(pl)]; P.used = true; P.ready = false; P.name = p.name; P.holdUse = false; P.cast = CastState{}; P.m.events.clear(); if (fresh) { const Player& H = g.players[size_t(s.local)]; const V3 at = H.m.lastSafe.x != 0 ? H.m.lastSafe : H.m.p; P.m.teleport(at + V3{0, 0, .05f}, H.m.yaw); } // Gaeste kommen neben dem Gastgeber an
	p.pl = pl; p.g = Ghosted{}; p.heard = false; Out o; o.u8(pl).d(g.time).v(P.m.p).f(P.m.yaw); safe(p.id, Welcome, o.b); roster(s); snapshot(s, &p); g.emit(EvKind::Toast, -1, P.m.p, p.name + " ist angekommen.");
}
void Net::snapshot(Session& s, Peer* only) { const std::string t = s.g.snapshot(); if (only) { safe(only->id, Snap, t); return; } for (const Peer& p : peers) if (p.pl >= 0) safe(p.id, Snap, t); snapT = 0; sig = signature(s.g); }
void Net::restarted(Session& s) { if (role != Host) return; news.clear(); kept.clear(); evOut.clear(); s.hud.net.role = 1; if (!s.o.name.empty()) s.g.players[size_t(s.local)].name = s.o.name; for (Peer& p : peers) if (p.pl >= 0) { p.pl = -1; } for (Peer& p : peers) welcome(s, p); }

// ------------------------------------------------------------------ Empfang
void Net::receive(Session& s, int id, const std::string& b) {
	if (b.size() < 2 || role == Solo) return; const uint8_t type = uint8_t(b[0]);
	if (type == Move8 && role == Host) { // Figur eines Gastes
		Peer* p = peer(id); if (!p || p->pl < 0) return; In r{b, 1}; const uint16_t n = uint16_t(r.u16()); if (p->heard && int16_t(uint16_t(n - p->seq)) <= 0) return; Player& P = s.g.players[size_t(p->pl)]; Mover m = P.m; m.events.clear(); Ghosted q = p->g; const double ts = r.d(); const int fl = r.u8(), c = r.u8(), sel = r.u8(); const V3 aim = r.qv(1), eye = r.v(); if (!getMover(r, m, q) || sel >= int(Power::Count) || !inWorld(eye) || len2(aim) < .2f) return; uint8_t seen = p->evs; std::vector<MoveEvent> e; if (!getEvents(r, seen, !p->heard, e) || !r.end()) return;
		p->evs = seen; std::vector<MoveEvent> old = std::move(P.m.events); P.m = m; P.m.events = std::move(old); P.m.events.insert(P.m.events.end(), e.begin(), e.end()); if (p->g.age > 900) { P.m.p = q.p; P.m.yaw = q.yaw; } stamp(q, ts, p->g); p->g = q; P.aim = norm(aim); P.eye = eye; if (!p->heard) p->casts = uint8_t(c); if (uint8_t(c) != p->casts) { p->casts = uint8_t(c); p->down = true; } p->held = fl & 1; if (!(fl & 2)) { P.holdUse = false; } if (P.cast.st == Cast::Idle || P.cast.st == Cast::Recover) P.cast.sel = Power(sel); p->seq = n; p->heard = true; p->quiet = 0; if (P.m.grounded()) P.m.lastSafe = P.m.p; return;
	}
	if (type == State && role == Guest) {
		if (!ready) return; In r{b, 1}; const uint16_t n = uint16_t(r.u16()); if (heard && int16_t(uint16_t(n - heardSeq)) <= 0) return; Game& g = s.g; const double t = r.d(), ts = r.d(); const float gon = r.f(); const int cnt = r.u8(); if (!r.ok || cnt > kNetPlayers) return; figs.resize(g.players.size()); evSeen.resize(g.players.size(), 0);
		for (int k = 0; k < cnt; ++k) { const int i = r.u8(); if (!r.ok || i >= int(g.players.size()) || i == s.local) return; Player& P = g.players[size_t(i)]; Mover m = P.m; m.events.clear(); Ghosted q = figs[size_t(i)]; const bool first = q.age > 900; if (!getMover(r, m, q)) return; const V3 aim = r.qv(1); CastState c = P.cast; const float em = r.q(2); const int cs = r.u8(), cc = r.u8(), sel = r.u8(), cf = r.u8(); if (cs > int(Cast::Recover) || cc >= int(Power::Count) || sel >= int(Power::Count)) return; if (c.st != Cast(cs)) c.t = 0; c.st = Cast(cs); c.cur = Power(cc); c.sel = Power(sel); c.swinging = cf & 1; c.streamOn = cf & 2; P.holdUse = cf & 4; if (P.holdUse) P.holdId = "schuetz"; if (c.st != Cast::Idle) { c.target = r.v(); c.source = r.v(); c.water = float(r.u8()) / 255.f; c.anchor = m.swingAnchor; } std::vector<MoveEvent> e; uint8_t seen = evSeen[size_t(i)]; if (!getEvents(r, seen, first, e)) return;
			evSeen[size_t(i)] = seen; std::vector<MoveEvent> old = std::move(P.m.events); P.m = m; P.m.events = std::move(old); P.m.events.insert(P.m.events.end(), e.begin(), e.end()); if (first) { P.m.p = q.p; P.m.yaw = q.yaw; } P.cast = c; P.emote = em; if (len2(aim) > .2f) P.aim = norm(aim); stamp(q, ts, figs[size_t(i)]); figs[size_t(i)] = q; }
		const int nn = r.u8(); if (!r.ok || nn > int(g.npcs.size())) return; folk.resize(g.npcs.size()); for (int i = 0; i < nn; ++i) { Npc& N = g.npcs[size_t(i)]; const V3 p = r.v(), v = r.qv(20); const float yaw = r.q(kPi); const int act = r.u8(), fl = r.u8(); const float talk = r.q(16), em = r.q(4); if (!r.ok || !inWorld(p) || act >= int(Act::Count)) return; Ghosted q; const bool first = folk[size_t(i)].age > 900; q.p = p; q.v = v; q.yaw = yaw; stamp(q, ts, folk[size_t(i)]); folk[size_t(i)] = q; if (first) { N.m.p = p; N.m.yaw = yaw; } N.act = Act(act); N.arrived = fl & 1; N.hasSeat = fl & 2; N.seated = fl & 4; N.leaving = fl & 8; const Move md = fl & 16 ? Move::Ground : Move::Air; if (N.m.mode != md) { N.m.mode = md; N.m.modeTime = 0; } N.talk = talk; N.emote = em; }
		heardSeq = n; heard = true; quiet = 0; const double dT = t - g.time; g.time = std::fabs(dT) > .5 ? t : g.time + dT * .1; g.gondola = std::fabs(gon - g.gondola) > .05f ? sat(gon) : g.gondola + (gon - g.gondola) * .2f; return;
	}
	if (type == Move8 || type == State) return;
	std::string* box = &inbox; Peer* p = nullptr; if (role == Host) { p = peer(id); if (!p) { if (type != Hello) return; if (int(peers.size()) >= 8) return; peers.push_back({}); p = &peers.back(); p->id = id; } } else p = nullptr;
	if (role == Host) { if (b.size() > 3000 || b[1] != 1) return; hostMessage(s, *p, type, b.substr(2)); return; } // Gaeste schicken nie geteilte Nachrichten
	if (box->size() + b.size() > (1u << 21)) { box->clear(); leave(s, "Der Gastgeber schickt unlesbare Daten."); return; } box->append(b, 2, std::string::npos); if (b[1] == 1) { std::string m; m.swap(*box); guestMessage(s, type, m); }
}
void Net::hostMessage(Session& s, Peer& p, uint8_t type, const std::string& b) {
	In r{b}; if (type == Hello) { if (p.pl >= 0) return; const int v = r.u16(); const std::string key = label(r.s(), 40), name = label(r.s(), 24); auto no = [&](const char* w) { const int id = p.id; safe(id, Refuse, Out{}.s(w).b); for (size_t i = 0; i < peers.size(); ++i) if (peers[i].id == id) { peers.erase(peers.begin() + ptrdiff_t(i)); break; } }; if (!r.ok || v != kNetVersion) { no("Deine Spielversion passt nicht zu der des Gastgebers."); return; }
		int used = 0; for (const Player& q : s.g.players) used += q.used; if (used >= kNetPlayers) { no("In diesem Tal sind schon vier unterwegs."); return; } p.key = "gast." + (key.empty() ? std::to_string(p.id) : key); for (bool again = true; again;) { again = false; for (const Peer& q : peers) if (&q != &p && q.key == p.key) { p.key += "+"; again = true; } } for (char& c : p.key) if (c == ' ') c = '_'; p.name = name.empty() ? "Gast" : name; welcome(s, p); return; }
	if (p.pl < 0) return; if (type == Bye) { dropped(s, p.id); return; }
	if (type == OrderMsg) { Order o; const std::string t = r.s(); if (!r.end() || p.budget < 1 || !readOrder(t, o) || o.k == Ord::Skip) return; p.budget -= 1; if (o.k == Ord::Annex) { if (p.build < 1) return; p.build -= 1; } s.g.order(p.pl, o); }
}
void Net::guestMessage(Session& s, uint8_t type, const std::string& b) {
	In r{b}; Game& g = s.g;
	if (type == Refuse || type == Bye) { const std::string w = label(r.s(), 200); leave(s, w.empty() ? "Der Gastgeber hat die Verbindung beendet." : w); return; }
	if (type == Welcome) { const int me = r.u8(); const double t = r.d(); const V3 at = r.v(); const float yaw = r.f(); if (!r.ok || me >= kNetPlayers || !inWorld(at)) { leave(s, "Der Gastgeber schickt unlesbare Daten."); return; } ready = false; figs.clear(); folk.clear(); evSeen.clear(); kept.clear(); evOut.clear(); heard = false; s.enterGuest(me, at, yaw); g.time = t; return; }
	if (type == Roster) { const int n = r.u8(); if (n > kNetPlayers) r.ok = false; struct Row { bool used; std::string id, name; V3 p; float yaw; }; std::vector<Row> v; for (int i = 0; i < n && r.ok; ++i) { Row q; q.used = r.u8() != 0; q.id = label(r.s(), 60); q.name = label(r.s(), 24); q.p = r.v(); q.yaw = r.f(); if (!inWorld(q.p)) r.ok = false; v.push_back(q); } if (!r.ok || s.local >= n) return;
		while (int(g.players.size()) < n) { Player p; p.used = p.ready = false; g.players.push_back(std::move(p)); } figs.resize(g.players.size()); evSeen.resize(g.players.size(), 0); for (int i = 0; i < n; ++i) { Player& P = g.players[size_t(i)]; P.id = v[size_t(i)].id; P.name = v[size_t(i)].name; if (i == s.local) continue; if (v[size_t(i)].used && !P.used) { P.m.teleport(v[size_t(i)].p, v[size_t(i)].yaw); figs[size_t(i)] = Ghosted{}; } P.used = v[size_t(i)].used; P.ready = false; } return; }
	if (type == Snap) { const bool first = !ready; if (!g.applySnapshot(b)) { if (first) leave(s, "Das Tal des Gastgebers ist nicht lesbar."); return; } if (first) { ready = true; s.hud.net.busy = false; s.hud.net.role = 2; s.hud.net.status.clear(); s.welcomed(); } return; }
	if (type == News && ready) { const int n = r.u8(); for (int i = 0; i < n && r.ok; ++i) { GameEvent e; const int k = r.u8(), pl = r.u8(); e.p = r.v(); e.a = r.s(); e.b = r.s(); e.k = r.f(); e.d = r.v(); if (!r.ok || k > int(EvKind::Remove)) return; e.kind = EvKind(k); e.player = pl == 255 ? -1 : pl; news.push_back(std::move(e)); } }
}

// ------------------------------------------------------------------ je Bild
void Net::before(Session& s, float dt) {
	if (role == Solo) return; Game& g = s.g; clock += dt;
	if (role == Host) { for (size_t i = 0; i < peers.size();) { Peer& p = peers[i]; p.quiet += dt; p.budget = std::min(20.f, p.budget + 15 * dt); p.build = std::min(3.f, p.build + dt); if (p.quiet > 20) { const int id = p.id; dropped(s, id); continue; } if (p.pl >= 0) { Player& P = g.players[size_t(p.pl)]; follow(g.world, P.m, p.g, dt); const size_t n0 = g.events.size(); const Mover m0 = P.m; if (p.down || p.held || P.cast.st != Cast::Idle || P.cast.swinging) g.castInput(p.pl, p.down, p.held, dt); P.m = m0; /* die Figur gehoert dem Gast */ if (P.m.mode == Move::Swing) { P.cast.swinging = true; P.cast.anchor = P.m.swingAnchor; } p.down = false; for (size_t k = n0; k < g.events.size(); ++k) g.events[k].skip = p.pl; } ++i; } return; }
	quiet += dt; if (quiet > 20) { leave(s, "Der Gastgeber antwortet nicht mehr."); return; } if (!ready) return; for (size_t i = 0; i < figs.size() && i < g.players.size(); ++i) if (int(i) != s.local && g.players[i].used) { Player& P = g.players[i]; follow(g.world, P.m, figs[i], dt); P.cast.t += dt; if (P.cast.streamOn) waterStream(P.cast, P.m, true); } for (size_t i = 0; i < folk.size() && i < g.npcs.size(); ++i) follow(g.world, g.npcs[i].m, folk[i], dt); for (GameEvent& e : news) g.events.push_back(std::move(e)); news.clear();
}
void Net::after(Session& s, float dt) {
	if (role == Solo) return; Game& g = s.g; keep(g); fastT += dt; auto evs = [&](size_t i) { std::vector<MoveEvent> v; for (const Kept& k : kept[i]) v.push_back(k.e); return v; };
	if (role == Guest) { for (Player& q : g.players) if (!q.ready) q.m.events.clear(); if (!ready) return; const Player& P = g.players[size_t(s.local)]; if (s.castPress) ++casts; if (fastT < 1.f / 30.f) return; fastT = std::fmod(fastT, 1.f / 30.f); Out o; o.u8(Move8).u16(++seq).d(clock).u8((s.castHeld ? 1 : 0) | (P.holdUse ? 2 : 0)).u8(casts).u8(int(P.cast.sel)).qv(norm(P.aim), 1).v(P.eye); putMover(o, P.m); putEvents(o, evOut[size_t(s.local)], evs(size_t(s.local))); sentFast += o.b.size(); if (send) send(0, o.b, false); return; }
	// Gastgeber: Ereignisse gesichert, Zustand schnell, ganzer Stand bei Aenderung und alle zwei Sekunden
	for (const Peer& p : peers) if (p.pl >= 0) { std::vector<const GameEvent*> v; for (const GameEvent& e : g.events) if ((e.player < 0 || e.player == p.pl) && e.skip != p.pl) { v.push_back(&e); if (v.size() == 200) break; } if (!v.empty()) safe(p.id, News, packNews(v)); }
	snapT += dt; if (!peers.empty() && (snapT > 2 || (snapT > .12f && signature(g) != sig))) snapshot(s, nullptr); for (Player& P : g.players) if (!P.ready) P.m.events.clear(); if (fastT < 1.f / 20.f) return; fastT = std::fmod(fastT, 1.f / 20.f); ++seq;
	for (const Peer& p : peers) if (p.pl >= 0) { Out o; int n = 0; for (size_t i = 0; i < g.players.size(); ++i) n += g.players[i].used && int(i) != p.pl; o.u8(State).u16(seq).d(g.time).d(clock).f(g.gondola).u8(n); for (size_t i = 0; i < g.players.size(); ++i) { const Player& P = g.players[i]; if (!P.used || int(i) == p.pl) continue; o.u8(int(i)); const Mover* mv = &P.m; Mover raw; for (const Peer& q : peers) if (q.pl == int(i) && q.g.age < .3f) { raw = P.m; raw.p = q.g.p + q.g.v * std::max(0.f, q.g.age); raw.v = q.g.v; raw.yaw = q.g.yaw; mv = &raw; } putMover(o, *mv); /* Meldung weitergeben, nicht die schon geglaettete Lage */ o.qv(norm(P.aim), 1).q(P.emote, 2).u8(int(P.cast.st)).u8(int(P.cast.cur)).u8(int(P.cast.sel)).u8((P.cast.swinging ? 1 : 0) | (P.cast.streamOn ? 2 : 0) | (P.holdUse ? 4 : 0)); if (P.cast.st != Cast::Idle) o.v(P.cast.target).v(P.cast.source).u8(int(sat(P.cast.water) * 255)); putEvents(o, evOut[i], evs(i)); }
		o.u8(int(g.npcs.size())); for (const Npc& N : g.npcs) o.v(N.m.p).qv(N.m.v, 20).q(N.m.yaw, kPi).u8(int(N.act)).u8((N.arrived ? 1 : 0) | (N.hasSeat ? 2 : 0) | (N.seated ? 4 : 0) | (N.leaving ? 8 : 0) | (N.m.grounded() ? 16 : 0)).q(N.talk, 16).q(N.emote, 4); sentFast += o.b.size(); if (send) send(p.id, o.b, false); }
}

} // namespace aether
