// Auftritt der Hueter: Wer einem zum ersten Mal gegenuebersteht, sieht ihn in vier Einstellungen aufwachen. Laeuft einmal je Spielstand («film.auftritt.<Kennung>»), laesst sich ueberspringen,
// und der Kampf beginnt erst danach (Warden.cpp haelt den Hueter so lange im Aufwachen).
#include "Aether/Game.h"
#include "Regie.h"

namespace aether {
FilmDef filmAuftritt(const Game& g, const std::string& boss) {
	FilmDef d; const bool nyx = boss == "nyxar", aur = boss == "aurelion"; const int i = wardenIndex(boss); if (i < 0) return d; const WKit* K = wardenKit(i); V3 H; float R, h, r, hoch; // Mitte, Halbmesser des Platzes, Hoehe, Breite, so weit ueber dem Boden
	if (nyx) { H = kThrone + V3{0, 7.5f, 0}; R = 20; h = 12; r = kNyxR; hoch = 0; } else if (aur) { H = kCrown; R = 25; h = 8; r = 3; hoch = 2; }
	else { if (!K) return d; const WardenFight* w = g.mod.hueter.find(i); const WardenSpot o = wardenSpot(g, i); if (!w && !o.ok) return d; H = w ? w->home : o.p; R = w ? w->R : o.r; h = std::clamp(K->h, 2.2f, boss == "hungermond" ? 36.f : 26.f); r = K->r; hoch = std::max(0.f, K->hover); }
	const Player* P = nullptr; for (const Player& q : g.players) if (q.used && (!P || dist(q.m.p, H) < dist(P->m.p, H))) P = &q; if (!P || dist(P->m.p, H) > R + 12) return d;
	const V3 u = norm(flat(P->m.p - H), {1, 0, 0}); const float a = yawOf(u); auto auge = [&](float w0, float weit, float ueber, float boden) { // im Kreis um den Hueter, nie im Fels und nie im Boden
		const float l = std::min(weit, std::max(4.f, R - 1.2f)); V3 p = H + yawDir(a + w0) * l; const float z = g.world.ground(p + V3{0, 0, 2.5f}); p.z = std::max(H.z + ueber, (std::fabs(z - H.z) < 6 ? z : H.z) + boden); return p; };
	const V3 mitte = H + V3{0, 0, hoch + h * .50f}, kopf = H + V3{0, 0, hoch + h * .80f}; std::vector<FilmWort> W; if (g.f.has("faden.ende")) for (const DialogLine& l : wardenSpeech(g.f, i)) W.push_back({l.who, l.text});
	auto weit = [&](V3 von, V3 bis, V3 ziel, float fov, float dauer) { FilmShot s; s.von = von; s.bis = bis; s.ziel = ziel; s.fov = fov; s.dauer = dauer; d.shots.push_back(s); };
	const auto held = [&](float t) { FilmShot s; s.art = Shot::Nah; s.a = "held"; s.dauer = t; d.shots.push_back(s); }; d.mitte = H;
	if (aur) { // er faellt in weiten Kreisen aus der Sonne: die Kamera folgt derselben Bahn wie Aurelion.cpp
		const auto bahn = [&](float t) { const float x = smooth(0, 1, t / (kAurWake - 1.6f)), w = .45f + 5.2f * x; return kCrown + yawDir(w) * mix(51.f, 12.f, x) + V3{0, 0, mix(58.f, kAurHigh + 1.f, std::pow(x, .8f))}; };
		weit(auge(.30f, 21, 1.0f, .9f), auge(.12f, 19, 1.6f, 1.2f), bahn(.4f), 58, 3.1f); d.shots.back().zug = bahn(3.1f) - bahn(.4f); weit(auge(.9f, 7, .8f, .8f), auge(.5f, 5, .7f, .7f), bahn(3.1f), 66, 2.6f); d.shots.back().zug = bahn(5.7f) - bahn(3.1f);
		held(1.2f); const V3 am = bahn(kAurWake); const V3 v = norm(flat(P->m.p - am), {1, 0, 0}); weit(am + v * 11.f + V3{-v.y, v.x, 0} * 4.f - V3{0, 0, 1} * (kAurHigh - .2f), am + v * 8.5f + V3{-v.y, v.x, 0} * 2.f - V3{0, 0, 1} * (kAurHigh - .5f), am + V3{0, 0, 1} * .8f, 60, 3.4f); return d; }
	const bool mond = boss == "hungermond"; const float breit = boss == "gallrich" ? 1.45f : mond ? 1.42f : 1.f /* breiter als hoch: weiter weg, sonst steckt der Blick im Bauch */, drueber = mond ? 4.f : 0.f; // er liegt im Krater, die Kamera steigt ueber den Rand
	const float fern = std::max(distXY(P->m.p, H) + 3.4f, h * 1.15f + r + 3);
	weit(auge(.16f, fern + 1.5f, 1.2f + drueber, 1.1f), auge(.06f, fern - 1.6f, 1.8f + drueber, 1.6f), mitte, 60, 3.2f);                                                      // hinter der eigenen Figur, er steht auf
	if (mond) { d.shots.back().ziel = H + V3{0, 0, h * .20f}; d.shots.back().zug = V3{0, 0, h * .30f}; } // er steigt aus dem Krater, der Blick geht mit
	weit(auge(.85f, (r * 1.1f + h * .62f + 1.6f) * breit, hoch + h * .66f, 1.2f), auge(.34f, (r + h * .50f + 1.4f) * breit, hoch + h * .74f, 1.2f), kopf, 46, 2.8f);        // dicht am Gesicht vorbei
	held(1.5f);                                                             // was die eigene Figur dazu sagt: nichts
	weit(auge(-.62f, (r + h * .72f + 2.2f) * breit, .4f + drueber, .55f), auge(-.40f, (r + h * .60f + 1.8f) * breit, .4f + drueber, .45f), H + V3{0, 0, hoch + h * .62f}, 66, 2.8f);            // vom Boden hinauf
	size_t n = 0; for (FilmWort& q : W) { d.shots[n == 0 ? 0 : n == 1 ? 1 : 3].worte.push_back(std::move(q)); ++n; } return d;
}
} // namespace aether
