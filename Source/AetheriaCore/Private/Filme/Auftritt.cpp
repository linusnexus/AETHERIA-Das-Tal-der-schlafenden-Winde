// Auftritt der Hueter: Wer einem zum ersten Mal gegenuebersteht, sieht ihn in vier Einstellungen aufwachen. Laeuft einmal je Spielstand («film.auftritt.<Kennung>»), laesst sich ueberspringen,
// und der Kampf beginnt erst danach (Warden.cpp haelt den Hueter so lange im Aufwachen).
#include "Aether/Game.h"
#include "Regie.h"

namespace aether {
FilmDef filmAuftritt(const Game& g, const std::string& boss) {
	FilmDef d; const int i = wardenIndex(boss); if (i < 0 || !wardenKit(i)) return d; const WKit& k = *wardenKit(i); const WardenFight* w = g.mod.hueter.find(i); const WardenSpot o = wardenSpot(g, i); if (!w && !o.ok) return d;
	const V3 H = w ? w->home : o.p; const float R = w ? w->R : o.r, h = std::clamp(k.h, 2.2f, 26.f), hoch = std::max(0.f, k.hover); const Player* P = nullptr; for (const Player& q : g.players) if (q.used && (!P || dist(q.m.p, H) < dist(P->m.p, H))) P = &q; if (!P || dist(P->m.p, H) > R + 12) return d;
	const V3 u = norm(flat(P->m.p - H), {1, 0, 0}); const float a = yawOf(u); auto auge = [&](float w0, float weit, float ueber, float boden) { // im Kreis um den Hueter, nie im Fels und nie im Boden
		const float l = std::min(weit, std::max(4.f, R - 1.2f)); V3 p = H + yawDir(a + w0) * l; const float z = g.world.ground(p + V3{0, 0, 2.5f}); p.z = std::max(H.z + ueber, (std::fabs(z - H.z) < 6 ? z : H.z) + boden); return p; };
	const V3 mitte = H + V3{0, 0, hoch + h * .50f}, kopf = H + V3{0, 0, hoch + h * .80f}; std::vector<FilmWort> W; if (g.f.has("faden.ende")) for (const DialogLine& l : wardenSpeech(g.f, i)) W.push_back({l.who, l.text});
	auto weit = [&](V3 von, V3 bis, V3 ziel, float fov, float dauer) { FilmShot s; s.von = von; s.bis = bis; s.ziel = ziel; s.fov = fov; s.dauer = dauer; d.shots.push_back(s); };
	const float fern = std::max(distXY(P->m.p, H) + 3.4f, h * 1.15f + k.r + 3); d.mitte = H;
	weit(auge(.16f, fern + 1.5f, 1.2f, 1.1f), auge(.06f, fern - 1.6f, 1.8f, 1.6f), mitte, 60, 3.2f);                                                      // hinter der eigenen Figur, er steht auf
	weit(auge(.85f, k.r * 1.1f + h * .62f + 1.6f, hoch + h * .66f, 1.2f), auge(.34f, k.r + h * .50f + 1.4f, hoch + h * .74f, 1.2f), kopf, 46, 2.8f);        // dicht am Gesicht vorbei
	{ FilmShot s; s.art = Shot::Nah; s.a = "held"; s.dauer = 1.5f; d.shots.push_back(s); }                                                               // was die eigene Figur dazu sagt: nichts
	weit(auge(-.62f, k.r + h * .72f + 2.2f, .4f, .55f), auge(-.40f, k.r + h * .60f + 1.8f, .4f, .45f), H + V3{0, 0, hoch + h * .62f}, 66, 2.8f);            // vom Boden hinauf
	size_t n = 0; for (FilmWort& q : W) { d.shots[n == 0 ? 0 : n == 1 ? 1 : 3].worte.push_back(std::move(q)); ++n; } return d;
}
} // namespace aether
