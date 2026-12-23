// Vier getrennte Spielinstanzen an einem Netz mit Verzoegerung, Schwankung und Verlust
#pragma once
#include "Aether/Layout.h"
#include "desk.h"
#include "test.h"
#include <algorithm>
#include <cmath>
using namespace aether::layout;
struct Lan {
	struct Pkt { double at; int from, to; std::string b; uint64_t n; }; std::vector<std::unique_ptr<Desk>> d; std::vector<Pkt> q; double t = 0; float lag = .045f, jitter = .03f, loss = .12f; uint32_t r = 4711; uint64_t n = 0; std::map<std::pair<int, int>, double> last; bool cut[6] = {}; std::vector<std::string> first; size_t bytes = 0;
	float rnd() { r = r * 1664525u + 1013904223u; return float(r >> 8) / 16777216.f; }
	void push(int from, int to, const std::string& b, bool safe) { bytes += b.size() + 40; if (first.size() < 40 && safe) first.push_back(b); if (b.size() > (safe ? kNetReliable : kNetFast)) CHECK(false, "Paket zu gross: %zu Bytes, gesichert %d", b.size(), int(safe)); double at = t + double(lag + jitter * rnd()); if (safe) { double& l = last[{from, to}]; if (rnd() < loss) at += .15; at = std::max(at, l + 1e-6); l = at; } else { if (rnd() < loss) return; if (rnd() < .03f) q.push_back({at + .05, from, to, b, ++n}); } q.push_back({at, from, to, b, ++n}); }
	explicit Lan(int guests, V3 p = kSquare) { for (int i = 0; i <= guests; ++i) { d.push_back(std::make_unique<Desk>()); d.back()->S->o.name = i == 0 ? "Gastgeber" : std::string("Gast ") + char('0' + i); } d[0]->play(p); d[0]->S->net.send = [this](int to, const std::string& b, bool s) { push(0, to, b, s); }; for (int i = 1; i <= guests; ++i) d[size_t(i)]->S->net.send = [this, i](int, const std::string& b, bool s) { push(i, 0, b, s); }; d[0]->S->net.host(*d[0]->S); }
	void join(int i) { d[size_t(i)]->S->net.join(*d[size_t(i)]->S); }
	void step(int k = 1) { for (int f = 0; f < k; ++f) { t += 1. / 60; std::vector<Pkt> due; for (size_t i = 0; i < q.size();) if (q[i].at <= t) { due.push_back(std::move(q[i])); q[i] = std::move(q.back()); q.pop_back(); } else ++i; std::sort(due.begin(), due.end(), [](const Pkt& a, const Pkt& b) { return a.at != b.at ? a.at < b.at : a.n < b.n; }); for (const Pkt& p : due) if (p.to < int(d.size()) && !cut[p.to] && !cut[p.from]) d[size_t(p.to)]->S->net.receive(*d[size_t(p.to)]->S, p.from, p.b); for (size_t i = 0; i < d.size(); ++i) if (!cut[i]) d[i]->step(); } }
	Session& s(int i) { return *d[size_t(i)]->S; } Game& g(int i) { return d[size_t(i)]->S->g; } int me(int i) { return s(i).local; } Mover& mv(int seer, int who) { return g(seer).players[size_t(me(who))].m; }
	bool all() { for (size_t i = 1; i < d.size(); ++i) if (!s(int(i)).net.ready) return false; return true; }
	void joinAll() { for (size_t i = 1; i < d.size(); ++i) join(int(i)); for (int k = 0; k < 600 && !all(); ++k) step(); step(60); }
	void hold(int i, const std::string& k) { d[size_t(i)]->in.press.push_back(k); } void let(int i, const std::string& k) { d[size_t(i)]->in.release.push_back(k); } void tap(int i, const std::string& k) { hold(i, k); step(); let(i, k); step(); }
	void to(int i, V3 p, float yaw) { Mover& m = d[size_t(i)]->m(); m.teleport(p + V3{0, 0, .05f}, yaw); s(i).s.cam.reset(m); s(i).s.cam.yaw = yaw; step(20); }
	bool look(int i, const std::string& id) { for (int k = 0; k < 8 && s(i).hud.useId != id; ++k) { s(i).s.cam.yaw += .8f; d[size_t(i)]->m().yaw = s(i).s.cam.yaw; step(4); } return s(i).hud.useId == id; }
};
