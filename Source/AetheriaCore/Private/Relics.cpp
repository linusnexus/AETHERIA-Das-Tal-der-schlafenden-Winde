// Signaturen der Boss-Waffen: Wer eine fuehrt, loest mit der dritten Fertigkeit statt jener der Waffenart diesen Zug aus. Der Hieb der Art (Ausholen, Schlag, Kosten) bleibt, was danach entsteht, steht hier.
// Jede Signatur ist aus Feldern und Geschossen gebaut, die jeder Rechner selbst entstehen laesst (Arms.h). sig = Relik + 1 sagt der Buehne (RelicShow.cpp), wer zeichnet; part, welches Stueck es ist.
#include "Aether/Arms.h"
#include "Aether/Game.h"
#include "Aether/Items.h"

namespace aether {
void Arms::signature(Game& g, int pl, Relik R, int step) {
	const Player& Q = g.players[size_t(pl)]; const FightState& F = Q.fight; const Arm A = armOf(F.cur); const Blow B = Blow::F3; const uint8_t S = uint8_t(int(R) + 1); const V3 up{0, 0, 1}, d = norm(flat(F.dir), yawDir(Q.m.yaw)), r = norm(V3{-d.y, d.x, 0}), foot = Q.m.p, hand = foot + V3{0, 0, 1.30f} + d * .55f; (void)r; (void)hand;
	note(ArmNote::Fire, pl, A, B, hand, d, float(step), S); if (step > 1) return; // mehrstufige Hiebe loesen nur einmal aus
	uint32_t who = 0; V3 to; bool have = false; auto aim = [&](float range) { if (!have) { have = true; to = aimAt(g, pl, range, &who); } return norm(to - hand, d); };
	auto floor = [&](V3 p) { const RayHit h = g.world.col.ray(p + V3{0, 0, 2.5f}, {0, 0, -1}, 14); return h.hit ? h.p : V3{p.x, p.y, foot.z}; };
	auto spot = [&](float range) { aim(range); V3 p = to; const V3 q = flat(p - foot); if (len(q) > range) p = foot + norm(q) * range; return floor(p); }; (void)spot;
	auto fld = [&](int part, V3 p, float rad, float life, float every, float dmg) -> ArmField& { ArmField& f = field(pl, A, B, p, rad, life, every, dmg); f.sig = S; f.part = uint8_t(part); return f; };
	auto sh = [&](int part, ShotKind k, V3 p, V3 v, float dmg) -> ArmShot& { ArmShot& s = shot(k, pl, A, B, p, v, dmg); s.sig = S; s.part = uint8_t(part); return s; }; (void)sh;
	switch (R) {
	case Relik::Mahlgast: { // Mahlgang: ein Muehlstein rollt voraus und mahlt, was in seiner Spur steht; am Ende kippt er und schlaegt auf
		ArmField& f = fld(0, floor(foot + d * 1.6f), 1.7f, 1.45f, .16f, 2.0f); f.v = d * 7.5f; f.push = 5; ArmField& e = fld(1, floor(foot + d * 12.4f), 2.9f, .08f, 9, 0); e.wait = 1.45f; e.last = 4.5f; e.push = 9; break; }
	case Relik::Glimmrachen: { // Tiefenlicht: das Laternenlicht haengt als Koeder im Zielkreis und zieht heran, dann schnappt der Rachen zweimal zu
		const V3 c = spot(9); ArmField& f = fld(0, c, 4.6f, 1.25f, .25f, .6f); f.push = -5; f.last = 5.8f; ArmField& e = fld(1, c, 3.2f, .08f, 9, 0); e.wait = 1.55f; e.last = 2.8f; e.push = 8; break; }
	case Relik::Thalassa: { // Springflut: eine Welle laeuft hinaus und traegt mit, dann zieht die Ebbe alles zurueck vor die Fuesse
		ArmField& f = fld(0, floor(foot + d * 1.2f), 2.3f, 1.15f, .19f, 1.0f); f.v = d * 11.f; f.turn = .55f; f.push = 7; f.last = 1.5f; break; }
	case Relik::Halmar: { // Halmschneise: Halme aus Wind schiessen der Reihe nach aus dem Boden, am Ende der Bahn bricht die Boe
		for (int i = 0; i < 7; ++i) { ArmField& f = fld(i ? 1 : 0, floor(foot + d * (2.2f + 1.35f * float(i)) + r * (i % 2 ? .7f : -.7f)), 1.35f, .08f, 9, 0); f.wait = .06f * float(i); f.last = 1.6f; f.push = 6; } ArmField& e = fld(2, floor(foot + d * 11.6f), 2.6f, .08f, 9, 0); e.wait = .5f; e.last = 2.3f; e.push = 10; break; }
	case Relik::Nyxar: { // Kronensturz: ein Zackenkranz bricht ringsum aus dem Boden, zersplittert nach aussen und faellt zur Mitte zurueck
		const V3 c = floor(foot); ArmField& f = fld(0, c, 1.0f, .62f, 9, 4.6f); f.mode = 1; f.grow = 9.2f; f.band = 1.3f; f.push = 7; f.shards = 8; f.shardDmg = 1.1f; f.ang = yawOf(d);
		ArmField& b = fld(2, c, 6.7f, .55f, 9, 3.6f); b.mode = 1; b.grow = -9.5f; b.band = 1.3f; b.push = -7; b.wait = .95f; ArmField& e = fld(3, c, 2.6f, .08f, 9, 0); e.wait = 1.6f; e.last = 3.2f; e.push = 8; break; }
	case Relik::Aurelion: { // Sonnenwende: sechs Strahlen des Rades drehen sich einmal um die Figur und treffen, wen sie ueberstreichen
		ArmField& f = fld(0, floor(foot), 7.f, 1.15f, 9, .85f); f.mode = 2; f.spokes = 6; f.spin = 5.5f; f.ang = yawOf(d); f.push = 3; f.follow = true; break; }
	default: break;
	}
}
} // namespace aether
