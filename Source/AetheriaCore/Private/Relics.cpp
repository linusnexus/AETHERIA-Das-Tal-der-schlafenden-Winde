// Signaturen der Boss-Waffen: Wer eine fuehrt, loest mit der dritten Fertigkeit statt jener der Waffenart diesen Zug aus. Der Hieb der Art (Ausholen, Schlag, Kosten) bleibt, was danach entsteht, steht hier.
// Jede Signatur ist aus Feldern und Geschossen gebaut, die jeder Rechner selbst entstehen laesst (Arms.h). sig = Relik + 1 sagt der Buehne (RelicShow.cpp), wer zeichnet; part, welches Stueck es ist.
#include "Aether/Arms.h"
#include <algorithm>
#include "Aether/Game.h"
#include "Aether/Items.h"

namespace aether {
void Arms::signature(Game& g, int pl, Relik R, int step) {
	const Player& Q = g.players[size_t(pl)]; const FightState& F = Q.fight; const Arm A = armOf(F.cur); const Blow B = Blow::F3; const uint8_t S = uint8_t(int(R) + 1); const V3 up{0, 0, 1}, d = norm(flat(F.dir), yawDir(Q.m.yaw)), r = norm(V3{-d.y, d.x, 0}), foot = Q.m.p, hand = foot + V3{0, 0, 1.30f} + d * .55f; (void)r; (void)hand;
	uint8_t var = 0; if (R == Relik::Vharok && step <= 1) { for (auto it = cues.rbegin(); it != cues.rend(); ++it) if (it->sig == S && it->pl == pl && it->note == ArmNote::Fire && it->k <= 1.5f) { var = uint8_t((it->part + 1) % 3); break; } } // die Esse schmiedet reihum: die Ansage merkt sich, was zuletzt dran war
	note(ArmNote::Fire, pl, A, B, hand, d, float(step), S, var); if (step > (A >= Arm::Axe ? 0 : 1)) return; // mehrstufige Hiebe loesen nur einmal aus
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
	case Relik::Hortulan: { // Dreifacher Zehnt: drei Kornsaecke fliegen im Bogen und platzen im Dreieck um das Ziel
		const V3 c = spot(10), from = hand + up * .5f; for (int i = 0; i < 3; ++i) { const V3 to3 = floor(c + d * (i == 1 ? 1.5f : -.9f) + r * (i == 1 ? 0.f : i ? 1.5f : -1.5f)); const float T = .58f + .14f * float(i), G = 18; V3 v = (to3 - from) * (1 / T); v.z += .5f * G * T; ArmShot& s = sh(i, ShotKind::Rock, from, v, 3.0f); s.grav = G; s.blast = 2.7f; s.life = T + .4f; s.r = .45f; s.push = 7; } break; }
	case Relik::Strohkoenig: { // Kraehenmantel: der Mantel springt auf, sieben Kraehen suchen ihre Ziele; dann sammelt er sich als Halmwirbel um den Traeger und schlaegt zu
		std::vector<Foe> list; g.foes(list); std::vector<std::pair<float, uint32_t>> keys; for (const Foe& t : list) { const V3 q = t.mid() - hand; if (len(q) < 17 && dot(norm(flat(q), d), d) > .2f) keys.push_back({len(q), t.key()}); } std::sort(keys.begin(), keys.end()); if (keys.size() > 4) keys.resize(4);
		for (int i = 0; i < 7; ++i) { const float a = (float(i) - 3) * .36f; const V3 o = rot(qYaw(a), d); ArmShot& s = sh(i, ShotKind::Orb, hand + up * (.5f + .12f * float(i % 3)) + o * .5f, norm(o + up * (.25f + .1f * float(i % 2))) * (12.f + float(i % 3)), 2.1f); s.turn = 9.f; s.want = keys.empty() ? 0u : keys[size_t(i) % keys.size()].second; s.life = 1.7f; s.r = .45f; s.left = 1; s.push = 3; } ArmField& m = fld(7, foot, 3.3f, .08f, 9, 0); m.wait = 1.75f; m.last = 2.2f; m.push = 6; m.follow = true; break; } // danach sammelt sich der Mantel als Halmwirbel um den Traeger und schlaegt zu
	case Relik::Unk: { // Laternenteich: unter dem Ziel breitet sich ein Teich aus, haelt fest und zehrt, am Ende platzen seine Laternen
		ArmField& f = fld(0, spot(9), 1.6f, 2.3f, .29f, .40f); f.grow = 1.5f; f.push = -3; f.last = 2.5f; break; }
	case Relik::Hecke: { // Kahlschnitt: zwei Scherenblaetter schliessen sich vor der Figur, wo sie sich treffen, faellt der Schnitt
		const V3 c = floor(foot); const float y = yawOf(d), open = 1.25f, T = .34f; for (int i = 0; i < 2; ++i) { ArmField& f = fld(i, c, 8.f, T, 9, 3.6f); f.mode = 2; f.spokes = 1; f.ang = y + (i ? -open : open); f.spin = (i ? open + .2f : -open - .2f) / T; f.push = 4; } /* die Blaetter kreuzen sich knapp */ ArmField& e = fld(2, floor(foot + d * 4.6f), 3.0f, .08f, 9, 0); e.wait = T; e.last = 4.4f; e.push = 9; break; }
	case Relik::Ysra: { // Rosenkessel: unter jedem Gegner in der Naehe bricht eine Ranke auf, haelt ihn fest und blueht dann auf
		std::vector<Foe> list; g.foes(list); std::vector<std::pair<float, V3>> near; for (const Foe& t : list) { const V3 n = t.near(foot + up); const float l = len(flat(n - foot)); if (l < 11 && std::fabs(n.z - foot.z) < 5) near.push_back({l, n}); } std::sort(near.begin(), near.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
		std::vector<V3> at; for (const auto& e : near) { bool dup = false; for (V3 q : at) dup |= distXY(q, e.second) < 1.6f; if (!dup && at.size() < 5) at.push_back(e.second); } if (at.empty()) at.push_back(spot(7));
		for (size_t i = 0; i < at.size(); ++i) { ArmField& f = fld(i ? 1 : 0, floor(at[i]), 1.7f, 1.25f, .25f, .5f); f.wait = .07f * float(i); f.push = -4; f.last = 2.6f; } break; }
	case Relik::Trommler: { // Zwei kurz, einer lang: drei Schlaege laufen als Ringe von der Figur weg
		const V3 c = floor(foot); for (int i = 0; i < 3; ++i) { const bool lang = i == 2; ArmField& f = fld(i, c, 1.0f, lang ? .66f : .32f, 9, lang ? 4.4f : 2.1f); f.mode = 1; f.grow = lang ? 13.f : 12.f; f.band = 1.3f; f.push = lang ? 9.f : 4.f; f.wait = i == 0 ? 0.f : i == 1 ? .30f : .78f; } break; }
	case Relik::Siebenschnur: { // Drachensteigen: drei Papierdrachen fliegen gefaechert hinaus, schneiden durch und werden eingeholt (treffen auf dem Rueckweg nochmals)
		const V3 a0 = aim(18); for (int i = 0; i < 3; ++i) { const V3 o = rot(qYaw((float(i) - 1) * .30f), norm(flat(a0), d)); ArmShot& s = sh(i, ShotKind::Moon, hand + up * .3f, norm(o + up * .06f) * (12.2f + 1.2f * float(i % 2)), 2.1f); s.r = .7f; s.left = 9; s.life = 3.2f; s.push = 3; } break; }
	case Relik::Skerrin: { // Der zweite Schlag: ein Glaspfeil durchschlaegt die Reihe, einen Atemzug spaeter stuerzen am Zielpunkt die Scherben nach
		const V3 c = spot(16); ArmShot& s = sh(0, ShotKind::Arrow, hand + up * .3f, aim(16) * 46.f, 4.2f); s.left = 6; s.r = .45f; s.life = .6f; s.push = 5; ArmField& e = fld(1, c, 2.7f, .08f, 9, 0); e.wait = .85f; e.last = 6.4f; e.push = 8; break; }
	case Relik::Reif: { // Einer schlaegt, einer wartet: vorn bricht das Eis sofort auf; der Reif kriecht rundum heran und bricht erst nach einer langen Pause, wo der Traeger dann steht
		ArmField& a = fld(0, floor(foot + d * 2.6f), 3.1f, .08f, 9, 0); a.last = 5.0f; a.push = 7; ArmField& b = fld(1, foot, 4.6f, .08f, 9, 0); b.wait = 1.0f; b.last = 6.2f; b.push = 8; b.follow = true; break; }
	case Relik::Frostine: { // Fuenf Schritte auf Eis: fuenf Schnitte zeichnen einen Stern um das Ziel, in der Mitte endet der Tanz
		const V3 c = spot(8); const float y = yawOf(d); for (int i = 0; i < 5; ++i) { const float a = y + kTau * float(i * 2 % 5) / 5; ArmField& f = fld(i ? 1 : 0, floor(c + V3{std::cos(a), std::sin(a), 0} * 2.3f), 1.9f, .08f, 9, 0); f.wait = .13f * float(i); f.last = 1.5f; f.push = -4; f.ang = a; } ArmField& e = fld(2, c, 3.0f, .08f, 9, 0); e.wait = .82f; e.last = 3.6f; e.push = 8; break; }
	case Relik::Firnvater: { // Kalbung: ein Eisblock gleitet am Boden durch alles hindurch und zerspringt am Ende
		ArmShot& s = sh(0, ShotKind::Fissure, floor(foot + d * 1.4f), d * 9.5f, 5.f); s.r = 1.5f; s.left = 12; s.life = 1.25f; s.blast = 3.4f; s.push = 9; s.stagger = 1.4f; break; }
	case Relik::Schlacke: { // Abstich: der Schlag bricht den Boden auf, die Schlacke glueht dort weiter
		const V3 c = floor(foot + d * 2.2f); ArmField& a = fld(0, c, 3.3f, 3.4f, .42f, .5f); a.last = 1.7f; a.push = 2; ArmField& b = fld(1, c, 3.3f, .08f, 9, 0); b.last = 4.4f; b.push = 8; break; }
	case Relik::Aschenbraut: { // Brennender Schleier: ein Schleier zieht voraus und streift; wenn er verglueht, brennt auf, wen er gestreift hat, wo immer er steht
		ArmField& f = fld(0, floor(foot + d * 1.2f), 2.6f, 1.0f, 9, 3.5f); f.mode = 3; f.v = d * 9.f; f.push = 2; f.shardDmg = 8.5f; break; }
	case Relik::Vharok: { // Neu geschmiedet: reihum Hammer (faellt aufs Ziel), Klinge (Rundschlag um den Traeger), Lanze (durchstoesst die Reihe); gleich stark, anders geformt
		if (var == 0) { ArmField& f = fld(0, spot(6), 3.4f, .08f, 9, 0); f.wait = .34f; f.last = 9.f; f.push = 9; } else if (var == 1) { ArmField& f = fld(1, foot, 5.2f, .08f, 9, 0); f.wait = .30f; f.last = 9.f; f.push = 8; f.follow = true; }
		else { ArmShot& s = sh(2, ShotKind::Lance, hand + up * .2f, aim(18) * 44.f, 9.f); s.r = 1.1f; s.left = 12; s.life = .42f; s.push = 9; } break; }
	case Relik::Zeigerstich: { // Stunde um Stunde: der Stachel springt sechsmal weiter, immer zum naechsten Ziel, nie zweimal in Folge zum selben
		ArmField& f = fld(0, floor(foot + d * 3.2f), 7.5f, 1.2f, .16f, 1.6f); f.mode = 4; f.spokes = 6; f.push = 2; break; }
	case Relik::Sandmann: { // Sand in die Augen: dreimal weht Traumsand im Faecher voraus; wer getroffen ist, taumelt lange
		ArmField& f = fld(0, foot, 9.f, .75f, .28f, 1.6f); f.mode = 5; f.ang = yawOf(d); f.band = .5f; f.follow = true; f.push = 1; break; }
	case Relik::Orun: { // Noch einmal: der Schnitt haelt an, wen er trifft; dann holt die Zeit ihn zweimal nach und zieht zurueck an den Ort
		const V3 c = spot(7); ArmField& a = fld(0, c, 2.8f, .08f, 9, 0); a.last = 1.6f; a.band = 3.f; a.push = 0; for (int i = 0; i < 2; ++i) { ArmField& e = fld(1, c, 2.8f + .5f * float(i + 1), .08f, 9, 0); e.wait = .75f * float(i + 1); e.last = i ? .8f : 1.0f; e.band = 2.f; e.push = -5; } break; }
	case Relik::Saeumer: { // Laternenweg: sechs Laternen gehen entlang des Wegs an und bleiben haengen; wer eine beruehrt, wird getroffen und festgehalten
		for (int i = 0; i < 6; ++i) { ArmField& f = fld(0, floor(foot + d * (2.2f + 2.1f * float(i))), 1.25f, 5.f, 9, 0); f.mode = 6; f.wait = .07f * float(i); f.shardDmg = 2.4f; f.band = 2.5f; f.ang = float(i); } break; }
	case Relik::Heimweh: { // Heimkehr: ein Haus aus Licht faellt aufs Ziel, haelt fest, wer darin steht, zieht nach innen und schlaegt dann die Tuer zu
		const V3 c = spot(7); ArmField& a = fld(0, c, 3.2f, .08f, 9, 0); a.wait = .45f; a.last = 4.5f; a.band = 3.f; a.push = 0; ArmField& b = fld(1, c, 3.4f, 1.2f, .3f, .25f); b.wait = .55f; b.push = -6; ArmField& e = fld(2, c, 3.4f, .08f, 9, 0); e.wait = 1.8f; e.last = 3.5f; e.push = 9; break; }
	case Relik::Velune: { // Lichtraub: eine Schwinge aus Nacht zieht durch die Reihe; jedes gestohlene Licht kehrt als Glanz zurueck (Arms.cpp)
		ArmShot& s = sh(0, ShotKind::Arrow, hand + up * .3f, aim(18) * 28.f, 10.5f); s.r = 1.5f; s.left = 9; s.life = .62f; s.push = 4; break; }
	case Relik::Ormund: { // Ebbe und Flut: erst zieht ein Ring von weit draussen alles heran, dann schlaegt die Glocke und ein Ring wirft es hinaus
		ArmField& a = fld(0, foot, 9.f, .56f, 9, 3.0f); a.mode = 1; a.grow = -14.f; a.band = 1.4f; a.push = -9; a.follow = true; ArmField& b = fld(1, foot, .5f, .7f, 9, 6.0f); b.mode = 1; b.wait = .78f; b.grow = 13.f; b.band = 1.4f; b.push = 10; break; }
	case Relik::Eldorn: { // Drei Jahreszeiten: ein Hain waechst am Ziel. Faeulnis haelt mit Wurzeln fest, Brand zehrt, im Winter zerspringt alles
		const V3 c = spot(7); ArmField& a = fld(0, c, 3.6f, .8f, .2f, .5f); a.push = -4; ArmField& b = fld(1, c, 3.6f, .8f, .2f, .8f); b.wait = .8f; b.push = 1; ArmField& e = fld(2, c, 3.6f, .8f, .4f, .3f); e.wait = 1.6f; e.last = 4.7f; e.push = 9; break; }
	case Relik::Kaelis: { // Sturmritt: der Traeger reitet den Blitz sieben Schritt voraus; was im Weg steht, trifft es im Vorbeigehen, am Ziel schlaegt der Donner ein
		if (Q.ready) { Player& W = g.players[size_t(pl)]; W.m.drive = d * (7.f / .30f); W.m.driveT = .30f; W.fight.safe = std::max(W.fight.safe, .75f); } ArmField& f = fld(0, foot, 2.1f, .34f, .1f, .6f); f.follow = true; f.push = 3; f.last = 2.8f; break; }
	case Relik::Kantor: { // Generalpause: eine Kuppel aus Stille haelt fest, was darin steht; dann bricht der zurueckgehaltene Akkord los, um so lauter, je mehr Stimmen er hat (Arms.cpp, Chor)
		ArmField& f = fld(0, spot(7), 3.6f, 1.25f, .3f, .2f); f.mode = 7; f.push = 0; f.shardDmg = 4.1f; break; }
	case Relik::Astrolab: { // Sternbild: jeder Gegner in Sicht bekommt seinen Stern; von Stern zu Stern spannen sich Linien und schneiden, wen sie beruehren
		std::vector<Foe> list; g.foes(list); std::vector<std::pair<float, V3>> st; std::vector<uint32_t> seen; for (const Foe& t : list) { const V3 q = flat(t.mid() - foot); if (t.part != 0 || len(q) > 15 || dot(norm(q, d), d) < .1f) continue; bool was = false; for (uint32_t h : seen) was |= h == t.key(); if (was) continue; seen.push_back(t.key()); st.push_back({std::atan2(dot(q, r), dot(q, d)), floor(t.mid())}); }
		std::sort(st.begin(), st.end(), [](const std::pair<float, V3>& x, const std::pair<float, V3>& y) { return x.first < y.first; }); if (st.size() > 5) st.resize(5); if (st.empty()) st.push_back({0.f, spot(9)});
		for (size_t i = 0; i < st.size(); ++i) { ArmField& f = fld(0, st[i].second, 1.6f, .08f, 9, 0); f.wait = .55f + .09f * float(i); f.last = 9.4f; f.push = 4; f.ang = float(i); }
		for (size_t i = 0; i + 1 < st.size(); ++i) { const V3 q = flat(st[i + 1].second - st[i].second); if (len(q) < .5f) continue; ArmField& f = fld(1, st[i].second, .9f, .08f, 9, 1.8f); f.mode = 8; f.ang = yawOf(q); f.reach = len(q); f.wait = 1.2f; f.push = 2; } break; }
	case Relik::Prismahydra: { // Zwei fuer einen: ein Splitter fliegt voraus; wo er trifft, springen zwei kleinere ab, einer kehrt zum Getroffenen zurueck, einer sucht den Naechsten, und aus jedem noch einmal zwei (Arms.cpp)
		ArmShot& s = sh(0, ShotKind::Arrow, hand + up * .2f, aim(16) * 24.f, 5.2f); s.r = .5f; s.left = 0; s.life = .8f; s.push = 3; break; }
	case Relik::Koenig: { // Kroenung: die Krone sucht sich den Naechsten, faellt auf ihn und haelt ihn nieder; dann zahlt sein Hof: ein Ring laeuft von ihm aus und trifft alle ausser dem Gekroenten
		const V3 c = spot(12); ArmField& k = fld(0, c, 1.7f, .08f, 9, 0); k.want = who; k.wait = .7f; k.last = 9.5f; k.band = 3.f; k.push = 0; ArmField& h = fld(1, c, .6f, .42f, 9, 4.5f); h.mode = 1; h.grow = 10.f; h.band = 1.3f; h.want = who; h.wait = 1.35f; h.push = 7; if (who) h.had.push_back(who); break; }
	case Relik::Silber: { // Spiegelbild: der Schnitt trifft vorn; hinter dem Ziel steigt ein Spiegel auf, und aus ihm kommt derselbe Schnitt auf den Traeger zu zurueck
		const V3 c = spot(6); ArmField& a = fld(0, c, 2.6f, .08f, 9, 0); a.last = 1.3f; a.push = 3; const RayHit w = g.world.col.ray(c + up * 1.1f, d, 4.6f); /* der Spiegel steht vor der Wand, nicht dahinter */ ArmField& m = fld(1, floor(c + d * (w.hit ? std::max(1.2f, w.t - .7f) : 4.f)), .3f, .08f, 9, 0); m.wait = .5f; m.shards = 1; m.shardDmg = 1.7f; m.ang = yawOf(d); /* der eine Splitter fliegt in ang + pi: zurueck */ break; }
	case Relik::Doppel: { // Schattenfechten: eine zweite Klinge kreist drei Runden um den Traeger, beginnt ihm gegenueber und trifft, wen sie ueberstreicht
		ArmField& f = fld(0, foot, 3.4f, 3.0f, 9, .9f); f.mode = 2; f.spokes = 1; f.spin = kTau; f.ang = yawOf(d) + kPi; f.follow = true; f.push = 3; break; }
	case Relik::Eclipse: { // Kernschatten: die schwarze Sonne zieht alles unter sich zusammen; wenn sie ganz verfinstert ist, trifft es um so haerter, je naeher am Kern (Arms.cpp, Kern)
		ArmField& f = fld(0, spot(8), 5.f, 1.4f, .28f, .35f); f.mode = 9; f.push = -7; f.shardDmg = 11.f; break; }
	case Relik::Riss: { // Die Naht: ein Riss geht zwoelf Schritt weit durch die Welt, bleibt offen und haelt, wer darin steht; dann schliesst er sich und reisst alle an sich
		const float a = yawOf(d); const V3 o = floor(foot + d * .8f); ArmField& c = fld(0, o, 1.0f, .08f, 9, 1.0f); c.mode = 8; c.ang = a; c.reach = 12; c.push = 1; ArmField& t = fld(1, o, 1.3f, 1.3f, .45f, .15f); t.mode = 8; t.ang = a; t.reach = 12; t.wait = .15f; t.band = 2.f; t.push = 0; ArmField& z = fld(2, o, 3.6f, .08f, 9, 1.8f); z.mode = 8; z.ang = a; z.reach = 12; z.wait = 1.6f; z.push = -9; break; }
#include "Relikt/GerippeZug.inl"
#include "Relikt/ArchivZug.inl"
#include "Relikt/MondZug.inl"
	// ------------------------------------------------------------------ benannte Einzelwaffen (Werk.cpp)
	case Relik::Jahrring: { // Baum faellt: ein Baum aus Licht waechst links neben der Figur, kippt und liegt zehn Schritt weit; dann schlagen seine Aeste nach
		const float a = yawOf(d); const V3 o = floor(foot + d * .9f); ArmField& b = fld(0, o, .5f, .92f, 9, 0); b.ang = a; b.reach = 10.5f; ArmField& t = fld(1, o, 1.5f, .08f, 9, 4.9f); t.mode = 8; t.ang = a; t.reach = 10.5f; t.wait = .92f; t.band = 2.2f; t.push = 8;
		for (int i = 0; i < 4; ++i) { ArmField& e = fld(2, floor(o + d * (2.4f + 2.4f * float(i)) + r * (i % 2 ? 1.1f : -1.1f)), 1.9f, .08f, 9, 0); e.wait = 1.16f + .07f * float(i); e.last = 1.5f; e.push = 5; e.ang = a + (i % 2 ? .9f : -.9f); } break; }
	case Relik::Schwalben: { // Zugvoegel: zwei Schwaerme zu vier fliegen in Boegen zum Ziel, kreuzen sich dort und kehren zurueck
		const V3 q = aim(22); for (int i = 0; i < 8; ++i) { const float s = i % 2 ? 1.f : -1.f, a = .45f + .24f * float(i / 2); ArmShot& b = sh(i, ShotKind::Moon, hand + r * (s * .4f) + up * (.12f * float(i / 2)), norm(rot(qYaw(a * s), q) + up * (.05f + .06f * float(i / 2))) * (19.f + 1.2f * float(i / 2)), .85f); b.turn = 5.5f; b.want = who; b.r = .60f; b.left = 40; b.life = 3; b.push = 2; } break; }
	case Relik::Schicht: { // Zuendschnur: sieben Ladungen in einer Reihe, die Lunte laeuft von der Figur weg, eine nach der anderen geht hoch
		const V3 o = floor(foot + d * 1.8f); const float a = yawOf(d); ArmField& z = fld(0, o, .4f, 1.60f, 9, 0); z.ang = a; z.reach = 9.6f; for (int i = 0; i < 7; ++i) { ArmField& f = fld(1, floor(o + d * (1.6f * float(i)) + r * (i % 2 ? .35f : -.35f)), 2.1f, .06f, 9, 0); f.wait = .55f + .15f * float(i); f.last = i == 6 ? 4.6f : 3.3f; f.push = 6; f.n = i; } break; }
	case Relik::Katzengold: { // Neun Leben: neun Schatten springen der Reihe nach durch das Ziel und folgen ihm, solange sie warten
		const V3 c = spot(9); for (int i = 0; i < 9; ++i) { ArmField& f = fld(i, c, i == 8 ? 2.8f : 1.8f, .06f, 9, 0); f.wait = .12f + .11f * float(i) + (i == 8 ? .16f : 0.f); f.last = i == 8 ? 2.2f : .40f; f.push = 1; f.want = who; f.ang = yawOf(d) + (i % 2 ? 2.2f : -.9f) + .7f * float(i); } break; }
	case Relik::Anker: { // Vor Anker: der Anker schlaegt am Ziel ein, viermal ziehen die Ketten, dann wird er gelichtet
		const V3 c = spot(11); ArmField& f = fld(0, c, 2.6f, .08f, 9, 0); f.wait = .48f; f.last = 2.6f; f.push = 3; ArmField& z = fld(1, c, 5.4f, 1.30f, .30f, .45f); z.wait = .62f; z.push = -8; ArmField& e = fld(2, c, 3.0f, .08f, 9, 0); e.wait = 1.98f; e.last = 3.0f; e.push = 9; break; }
	case Relik::Burgfrieden: { // Tor zu: das Fallgitter schlaegt ein und deckt, wer dahinter steht (Arms::walled), dann marschiert es voran
		const float a = yawOf(d); ArmField& f = fld(0, floor(foot + d * 1.9f), 2.3f, .08f, 9, 0); f.wait = .16f; f.last = 4.4f; f.push = 7; f.ang = a; ArmField& w = fld(2, floor(foot), 2.6f, 1.5f, 99, 0); w.next = 99; w.wait = .02f; w.ang = a; ArmField& m = fld(1, floor(foot + d * 1.9f), 2.1f, 1.05f, .21f, 1.2f); m.wait = .70f; m.v = d * 8.5f; m.push = 7; m.last = 1.6f; m.ang = a; break; }
	// ------------------------------------------------------------------ Waffen der Hauptgeschichte
	case Relik::Morgenscherbe: { // Sonnenriss: der Schnitt trifft die ganze Linie, das Bild dahinter zerspringt; acht Scherben schlagen der Reihe nach ein, die letzte ist die groesste
		const float a = yawOf(d); const V3 o = floor(foot + d * .9f); ArmField& c = fld(0, o, 1.1f, .08f, 9, 2.0f); c.mode = 8; c.ang = a; c.reach = 11; c.band = 1.6f; c.push = 2;
		for (int i = 0; i < 8; ++i) { const bool gross = i == 7; ArmField& f = fld(gross ? 2 : 1, floor(o + d * (gross ? 4.6f : 1.1f + 1.35f * float(i)) + r * (gross ? 0.f : i % 2 ? .75f : -.75f)), gross ? 3.2f : 1.7f, .06f, 9, 0); f.wait = .46f + .085f * float(i) + (gross ? .16f : 0.f); f.last = gross ? 2.4f : 1.1f; f.push = gross ? 9.f : 2.f; f.ang = a + (i % 2 ? .5f : -.5f); f.n = i; } break; }
	case Relik::Nachtstab: { // Nur eine Stunde: ein Stueck Nacht steht ueber dem Ziel und haelt fast an, was darin steht; dann fallen zwoelf Sterne, zuletzt schlaegt die Stunde
		const V3 c = spot(9); ArmField& n = fld(0, c, 5.2f, 1.55f, .30f, .18f); n.band = .8f; n.push = 0; n.ang = yawOf(d);
		for (int i = 0; i < 12; ++i) { const float a = yawOf(d) + 2.39996f * float(i), q = 4.4f * std::sqrt((float(i) + .5f) / 12); ArmField& f = fld(1, floor(c + V3{std::cos(a), std::sin(a), 0} * q), 1.7f, .06f, 9, 0); f.wait = 1.30f + .055f * float(i); f.last = .62f; f.push = 1; f.n = i; } ArmField& e = fld(2, c, 5.4f, .08f, 9, 0); e.wait = 2.15f; e.last = 1.7f; e.push = 8; break; }
	case Relik::Dreistrang: { // Zu dritt haelt es: jeder Gegner vor der Figur (hoechstens sechs) bekommt eine Schlinge; dann zieht ein Ruck alle in die Mitte, und dort zieht sich der Knoten zu
		std::vector<Foe> list; g.foes(list); std::vector<std::pair<float, const Foe*>> near; for (const Foe& t : list) { const V3 q = flat(t.mid() - foot); if (t.part == 0 && len(q) < 13 && (len(q) < 2.5f || dot(norm(q, d), d) > .15f)) near.push_back({len(q), &t}); } std::sort(near.begin(), near.end(), [](const auto& a, const auto& b) { return a.first < b.first; }); if (near.size() > 6) near.resize(6);
		V3 m{}; for (const auto& e : near) m = m + e.second->mid() * (1 / float(near.size())); const V3 c = near.empty() ? spot(6) : floor(m); int i = 0;
		if (near.empty()) { ArmField& f = fld(0, c, 1.6f, 1.05f, 9, 1.4f); f.wait = .16f; f.band = 1.3f; f.push = 0; } for (const auto& e : near) { ArmField& f = fld(0, floor(e.second->mid()), std::max(1.2f, e.second->r + .6f), 1.05f - .05f * float(i), 9, 1.4f); f.wait = .16f + .05f * float(i); f.band = 1.3f; f.push = 0; f.want = e.second->key(); f.n = i++; }
		ArmField& z = fld(1, c, 9.5f, .30f, .15f, .35f); z.wait = .92f; z.push = -13; z.ang = yawOf(d); ArmField& e = fld(2, c, 3.6f, .08f, 9, 0); e.wait = 1.34f; e.last = 3.5f; e.push = 4; break; }
	case Relik::Himmelsnadel: { // Der erste Stich: die Figur springt auf, die Nadel geht durch jeden Gegner (hoechstens sechs, immer zum naechsten) und dazwischen durch den Himmel; dann zieht sich die Naht zu
		std::vector<Foe> list; g.foes(list); std::vector<const Foe*> da; for (const Foe& t : list) { const V3 q = flat(t.mid() - foot); if (t.part == 0 && len(q) < 15 && (len(q) < 2.5f || dot(norm(q, d), d) > .1f)) da.push_back(&t); } std::vector<std::pair<V3, uint32_t>> weg; V3 at = foot;
		while (!da.empty() && weg.size() < 6) { size_t b = 0; for (size_t i = 1; i < da.size(); ++i) if (len(flat(da[i]->mid() - at)) < len(flat(da[b]->mid() - at))) b = i; at = da[b]->mid(); weg.push_back({floor(at), da[b]->key()}); da.erase(da.begin() + long(b)); }
		for (int i = int(weg.size()); i < 3; ++i) { const V3 q = weg.empty() ? foot : weg.back().first; weg.push_back({floor(q + d * 2.6f + r * (i % 2 ? .9f : -.9f)), 0}); } V3 m{}; for (const auto& w : weg) m = m + w.first * (1 / float(weg.size()));
		if (Q.ready) { Player& W = g.players[size_t(pl)]; if (W.m.mode == Move::Ground) { W.m.mode = Move::Air; W.m.p.z += .06f; } W.m.v.z = std::max(W.m.v.z, 7.2f); W.m.drive = d * 4.2f + up * 5.5f; W.m.driveT = .22f; W.fight.safe = std::max(W.fight.safe, 1.1f); }
		const float takt = .13f; for (size_t i = 0; i < weg.size(); ++i) { ArmField& f = fld(0, weg[i].first, 1.7f, .06f, 9, 0); f.wait = .20f + takt * float(i); f.last = 1.9f; f.band = 1.2f; f.push = 0; f.want = weg[i].second; f.n = int(i); } // Stich fuer Stich
		const float zu = .20f + takt * float(weg.size()) + .42f; ArmField& z = fld(1, floor(m), 10.f, .10f, 9, 0); z.wait = zu; z.last = 2.9f; z.push = -11; z.band = 1.4f; z.ang = yawOf(d); z.n = int(weg.size()); break; } // die Naht zieht sich zu
	default: break;
	}
}
} // namespace aether
