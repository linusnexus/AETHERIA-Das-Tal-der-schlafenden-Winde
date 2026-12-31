// Bewegliches in den Doerfern: Aufzuege mit Gegengewicht und schwankende Haengebruecken. Alles folgt allein aus der Spielzeit, die im Koop bei allen dieselbe ist.
#include "Aether/Game.h"
#include "Aether/Berg.h"
#include "Aether/Hamlet.h"

namespace aether {
namespace zwerg { void lorenTick(Game& g, float dt); } // Lorenbahn von Hallgrund (ZwergLore.cpp)
float liftHoch(const HamletLift& l, double t) {
	const double P = 2.0 * double(l.halt + l.fahrt); float u = float(std::fmod(t + double(l.phase), P)); if (u < 0) u += float(P); if (u < l.halt) return 0; u -= l.halt; if (u < l.fahrt) return l.hub * smooth(0, 1, u / l.fahrt); u -= l.fahrt; if (u < l.halt) return l.hub; return l.hub * (1 - smooth(0, 1, (u - l.halt) / l.fahrt));
}
static Xf fuss(size_t h, const HamletLift& l) { return hamletPlan(h).at * Xf{l.at, qYaw(rad(l.deg))}; }
Xf liftLage(size_t h, size_t nr, double t) { const HamletLift& l = hamlets()[h].lifte[nr]; Xf X = fuss(h, l); X.p.z += liftHoch(l, t); return X; }
template <class F> static void alle(F&& f) { const auto& H = hamlets(); for (size_t h = 0; h < H.size(); ++h) for (size_t i = 0; i < H[h].lifte.size(); ++i) f(h, i, H[h].lifte[i]); }
static bool nah(const Game& g, const Xf& X) { for (const Player& p : g.players) if (p.used && distXY(p.m.p, X.p) < 24.f) return true; return false; }

void liftTick(Game& g, float dt) {
	zwerg::lorenTick(g, dt);
	alle([&](size_t h, size_t i, const HamletLift& l) {
		if (!nah(g, fuss(h, l))) return; const Xf a = liftLage(h, i, g.time - double(dt)), b = liftLage(h, i, g.time); g.touchBoxes(); if (a.p.z == b.p.z) return; const float z0 = fuss(h, l).p.z;
		for (const float s : {z0, z0 + l.hub}) { if (a.p.z == s) g.emit(EvKind::Sound, -1, b.p, "gondel.los"); if (b.p.z == s) g.emit(EvKind::Sound, -1, b.p, "gondel.halt"); }
		for (Player& p : g.players) if (p.used) { const V3 q = a.toLocal(p.m.p); if (std::fabs(q.x) < l.halb.x + .05f && std::fabs(q.y) < l.halb.y + .05f && q.z > -.3f && q.z < 2.2f) p.m.ride(a, b); }
	});
}
void liftBoxes(const Game& g, std::vector<DynBox>& B) {
	bergBoxen(g, B);
	alle([&](size_t h, size_t i, const HamletLift& l) {
		const Xf F = fuss(h, l), X = liftLage(h, i, g.time); const float z = X.p.z - F.p.z; const bool u = z < .06f, o = z > l.hub - .06f; const auto put = [&](const Xf& R, V3 c, V3 half) { DynBox x; x.c = R.at(c); x.h = half; x.q = R.q; x.mat = uint8_t(Mat::Floor); x.flags = kTriThin | kTriNoClimb | kTriMoving; B.push_back(x); };
		put(X, {0, 0, -.06f}, {l.halb.x, l.halb.y, .06f}); for (const float s : {-1.f, 1.f}) { put(X, {0, s * l.halb.y, .5f}, {l.halb.x, .04f, .5f}); if (!((u && l.unten == s) || (o && l.oben == s))) put(X, {s * l.halb.x, 0, .5f}, {.04f, l.halb.y, .5f}); }
		if (!u) put(F, {l.unten * (l.halb.x + .14f), 0, .55f}, {.05f, l.halb.y, .55f}); if (!o) put(F, {l.oben * (l.halb.x + .14f), 0, l.hub + .55f}, {.05f, l.halb.y, .55f}); // Schranken an den Halten: niemand tritt ins Leere
	});
}

struct Aufwind { const char *dorf, *id; V3 a, b; /* Rahmen des Dorfs */ float r, speed; }; static const Aufwind kAufwinde[] = {{"hochlaub", "hochlaub.kreis", {0, 0, 2}, {0, 0, 64}, 5.4f, 9.5f}}; // Saeulen, die nur Gleiter heben. Hochlaub: im Kreis der Lichtung bis ueber die Kronen
void hamletDrafts(std::vector<Updraft>& U) { for (const Aufwind& q : kAufwinde) for (size_t h = 0; h < hamlets().size(); ++h) if (std::string(hamlets()[h].id) == q.dorf) { Updraft u; u.id = q.id; u.a = hamletPlan(h).at.at(q.a); u.b = hamletPlan(h).at.at(q.b); u.r = q.r; u.speed = q.speed; u.who = 1; U.push_back(u); } }

// Was ein Dorf der Hauptgeschichte gibt, steht sichtbar auf seinem Sockel, bis es uebergeben ist (Fakt). Kennung «gabe.<nr>»
void hochlaubLicht(Kit& k); // ElfenBau.cpp
struct Sockelding { const char *dorf, *fakt; V3 p; /* Rahmen des Dorfs */ void (*bau)(Kit&); float takt; /* wiegt sich so schnell */ }; static const Sockelding kGaben[] = {{"hochlaub", "gabe.elfen", {-9.7f, 3.3f, 0}, hochlaubLicht, .6f}};
static const Sockelding* gabeVon(size_t h) { for (const Sockelding& q : kGaben) if (std::string(hamlets()[h].id) == q.dorf) return &q; return nullptr; }

void hamletMoves(World& w, size_t h) {
	const HamletDef& H = hamlets()[h]; const HamletPlan& P = hamletPlan(h); const auto add = [&](const std::string& id, const Xf& X, const std::function<void(Kit&)>& f) { Dyn d; d.id = id; d.rest = X; Kit k(d.geo, {}, uint32_t(w.dyn.size()) * 97u + 5u); k.collide = false; f(k); w.dyn.push_back(std::move(d)); };
	for (size_t i = 0; i < H.lifte.size(); ++i) { const HamletLift& l = H.lifte[i]; const Xf X = fuss(h, l); const std::string id = "lift." + std::to_string(h) + "." + std::to_string(i) + "."; if (l.korb) add(id + "korb", X, l.korb); if (l.gegen) add(id + "gegen", X * Xf{l.gegenAt, {}}, l.gegen); if (l.tor) { add(id + "unten", X * Xf{{l.unten * (l.halb.x + .14f), -l.halb.y - .1f, .9f}, {}}, l.tor); add(id + "oben", X * Xf{{l.oben * (l.halb.x + .14f), -l.halb.y - .1f, l.hub + .9f}, {}}, l.tor); } }
	if (H.id == std::string("hallgrund")) bergMoves(w, P.at);
	for (size_t i = 0; i < H.schwank.size(); ++i) if (const HamletSchwank& s = H.schwank[i]; s.bau) add("schwank." + std::to_string(h) + "." + std::to_string(i), P.at * Xf{s.a, qYaw(yawOf(s.b - s.a))}, [&](Kit& k) { s.bau(k, int(i)); });
	if (const Sockelding* q = gabeVon(h)) add("gabe." + std::to_string(h), P.at * Xf{q->p, qYaw(yawOf(flat(q->p) * -1.f))}, q->bau);
}
bool hamletLage(const Game& g, V3 auge, const std::string& id, Xf& l) {
	if (id.rfind("berg.", 0) == 0) return bergLage(g, auge, id, l);
	if (id.rfind("gabe.", 0) == 0) { const size_t h = size_t(std::strtoul(id.c_str() + 5, nullptr, 10)); const Sockelding* q = h < hamlets().size() ? gabeVon(h) : nullptr; if (!q || g.f.has(q->fakt) || dist(auge, hamletPlan(h).at.p) > 330.f) return false; const float t = float(std::fmod(g.time, 628.318530718)) * q->takt; l.p.z = .035f * std::sin(t); l.q = qYaw(.25f * std::sin(t * .5f)); return true; }
	const bool lift = id.rfind("lift.", 0) == 0; if (!lift && id.rfind("schwank.", 0) != 0) return true; const char* c = id.c_str() + (lift ? 5 : 8); char* e = nullptr; const size_t h = size_t(std::strtoul(c, &e, 10)), nr = size_t(std::strtoul(e + 1, &e, 10)); const Xf& P = hamletPlan(h).at; if (dist(auge, P.p) > 330.f) return false; // weiter weg steht die Fernstufe
	if (!lift) { const HamletSchwank& s = hamlets()[h].schwank[nr]; const V3 d = s.b - s.a; const float t = float(std::fmod(g.time, 628.318530718)) * s.takt, n = float(nr) * 1.7f; l.q = Quat::axis(norm(V3{len(flat(d)), 0, d.z}), s.winkel * (.35f + .65f * sat(g.wind.strength)) * (.7f * std::sin(t + n) + .3f * std::sin(t * 2.f + n * 2.3f))); return true; }
	const HamletLift& L = hamlets()[h].lifte[nr]; const float z = liftHoch(L, g.time), auf = 1.35f; const std::string teil = e + 1; if (teil == "korb") l.p.z = z; else if (teil == "gegen") l.p.z = L.hub - z; else l.q = Quat::axis({1, 0, 0}, auf * (teil == "unten" ? 1 - smooth(0, .5f, z) : smooth(L.hub - .5f, L.hub, z))); return true;
}
} // namespace aether
