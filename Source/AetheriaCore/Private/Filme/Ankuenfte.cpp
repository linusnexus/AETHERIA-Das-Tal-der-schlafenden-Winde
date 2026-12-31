// Ankunft: Wer eine der fernen Welten oder das Dorf eines Volks zum ersten Mal betritt, sieht zuerst, wo er ist. Die Kamera steigt hinter der Figur auf, dann ihr Gesicht, dann der Ort von weiter vorn.
// Keine festen Kamerapunkte: Jede Fahrt probiert ein paar Dutzend Bahnen und nimmt die mit der freisten Sicht. «ankunft.<Portal>» und «ankunft.<Dorf>», je einmal.
#include "Aether/Arena.h"
#include "Aether/Folk.h"
#include "Aether/Game.h"
#include "Aether/Region.h"
#include "Regie.h"
#include <cstring>

namespace aether {
namespace {
struct Ort { V3 mitte, ziel; float nah; bool ok = false; std::vector<FilmWort> worte; };
struct Dorf { const char *id, *dorf /* so heisst es in villages() */; float hoch, nah; std::vector<FilmWort> worte; };
const std::vector<Dorf>& doerfer() {
	static const std::vector<Dorf> v = {
		{"dorf.elfen", "hochlaub", 24, 60, {{"", "Du hörst es, bevor du es siehst: Holz, das sich im Wind unterhält. Dann hebst du den Kopf."}, {"", "Dort oben hängen Brücken zwischen den Kronen, und auf einer trägt jemand Suppe hinüber. Hochlaub."}}},
		{"dorf.orks", "glutzahn", 9, 60, {{"", "Rauch, Hammerschläge und jemand, der sehr laut lacht. Die Hauer über dem Tor sind länger als du."}, {"", "Glutzahn. Neben dem Eingang steht eine Bank für Leute, die sich erst Mut holen müssen."}}},
		{"dorf.zwerge", "hallgrund", 7, 20, {{"", "Der Berg ist innen warm. Unter dir gehen Lichter hin und her, und jedes weiss, wohin."}, {"", "Hallgrund. Irgendwo tropft es, und jemand zählt mit."}}}};
	return v;
}
Ort ortVon(const Game& g, const std::string& id, V3 wer) {
	Ort o; for (const PortalDef& d : portals()) if (id == d.id) { o.mitte = d.to; o.ziel = d.to + yawDir(d.toYaw) * 40.f + V3{0, 0, 4}; o.nah = 16; o.ok = true; float w = 1e9f; for (const SagaMoment& m : sagaMoments()) if (id == m.portal) { if (const ArenaDef* a = *m.at && *m.at != '*' ? arenaOf(m.at) : nullptr) { const V3 z{a->p.x, a->p.y, a->z + 7}; if (dist(z, d.to) < w) { w = dist(z, d.to); o.ziel = z; } } else if (!*m.at) for (const SagaLine& l : m.lines) if (sagaHolds(g.f, l.when)) o.worte.push_back({l.who, l.text}); } return o; }
	const auto& V = villages(); for (const Dorf& d : doerfer()) if (id == d.id) for (size_t i = 0; i < V.size(); ++i) if (!std::strcmp(d.dorf, V[i].id)) { const V3 m = villageMid(i); o.mitte = dist(wer, m) < d.nah ? wer : m; o.ziel = m + V3{0, 0, d.hoch}; o.nah = d.nah; o.worte = d.worte; o.ok = true; } return o;
}
float frei(const Game& g, V3 a, V3 b) { const V3 v = b - a; const float l = len(v); if (l < .05f) return 1; const RayHit h = g.world.col.ray(a, v * (1 / l), l, true); return h.hit ? h.t / l : 1.f; }
// Fahrt von einem Punkt nahe der Figur nach oben oder nach vorn: beide Enden vom Kopf aus frei erreichbar, dazwischen kein Hindernis, und so viel Weite wie moeglich
bool bahn(const Game& g, V3 kopf, V3 ziel, const float (*wahl)[4], size_t n, V3& von, V3& bis) {
	const float a = yawOf(flat(ziel - kopf)); float best = 0; for (size_t i = 0; i < n; ++i) for (int s = -2; s <= 2; ++s) { const float* w = wahl[i]; const float dreh = float(s) * .32f; const V3 p = kopf + yawDir(a + kPi + dreh) * w[0] + V3{0, 0, w[1]}, q = kopf + yawDir(a + kPi + dreh * 1.3f) * w[2] + V3{0, 0, w[3]};
		if (frei(g, kopf, p) < 1 || frei(g, p, q) < 1) continue; if (p.z - g.world.ground(p) < .5f || q.z - g.world.ground(q) < .5f) continue; const V3 u = norm(ziel - q), seit{-u.y, u.x, 0}; float weite = 0; for (float x : {-.45f, -.2f, 0.f, .2f, .45f}) for (float y : {-.08f, .16f}) weite += frei(g, q, q + norm(u + seit * x + V3{0, 0, y}) * 60.f); weite = weite * (1 - .05f * float(std::abs(s))) * (1 - .06f * float(i)) * (frei(g, p, p + norm(ziel - p) * 4.f) < 1 ? .4f : 1.f);
		if (weite > best) { best = weite; von = p; bis = q; } } return best > 1.2f; }
}
FilmDef filmAnkunft(const Game& g, const std::string& id) {
	const Player* P = nullptr; for (const Player& p : g.players) if (p.used && !P) P = &p; if (!P) return {}; Ort o = ortVon(g, id, P->m.p); if (!o.ok) return {}; for (const Player& p : g.players) if (p.used && dist(p.m.p, o.mitte) < dist(P->m.p, o.mitte)) P = &p; if (dist(P->m.p, o.mitte) > kFilmNah * .8f) return {};
	FilmDef d; d.mitte = P->m.p; const V3 kopf = P->m.p + V3{0, 0, 1.55f}; const auto weit = [&](V3 von, V3 bis, V3 ziel, V3 zug, float fov, float dauer) { FilmShot s; s.von = von; s.bis = bis; s.ziel = ziel; s.zug = zug; s.fov = fov; s.dauer = dauer; d.shots.push_back(std::move(s)); };
	static constexpr float auf[][4] = {{3.2f, .4f, 9, 8}, {2.8f, .3f, 6.5f, 5}, {2.4f, .2f, 4.4f, 2.8f}, {2.f, .2f, 3, 1.2f}}, vor[][4] = {{-7, 9, -20, 15}, {-5, 5, -14, 9}, {-3.5f, 3, -10, 5}, {-2.4f, 1.6f, -6, 2.6f}, {-1.6f, .5f, -4, .8f}}; V3 a, b;
	if (bahn(g, kopf, o.ziel, auf, 4, a, b)) weit(a, b, mix(kopf, o.ziel, .35f), (o.ziel - kopf) * .25f, 58, 5.2f); { FilmShot s; s.art = Shot::Nah; s.a = "held"; s.dauer = 2.2f; d.shots.push_back(s); }
	if (bahn(g, kopf, o.ziel, vor, 5, a, b)) weit(a, b, o.ziel, {}, 52, 5.6f); size_t n = 0; for (FilmWort& w : o.worte) { d.shots[n == 0 ? 0 : d.shots.size() - 1].worte.push_back(std::move(w)); ++n; } return d;
}
const char* filmAnkunftHier(const Game& g, V3 p) { // welches Dorf eines Volks hier zum ersten Mal betreten wird, leer: keines
	const auto& V = villages(); for (const Dorf& d : doerfer()) if (!g.f.has(std::string("film.ankunft.") + d.id)) for (size_t i = 0; i < V.size(); ++i) if (!std::strcmp(d.dorf, V[i].id) && dist(p, villageMid(i)) < d.nah) return d.id; return "";
}
} // namespace aether
