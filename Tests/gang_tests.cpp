// Gang und Klettern am sichtbaren Koerper gemessen: der Standfuss steht, nichts springt, Knie und Ellbogen beugen sich richtig herum, am Fels greifen Haende und Fuesse
#include "Aether/Folk.h"
#include "Aether/HeroStage.h"
#include "Aether/Layout.h"
#include "Aether/Show.h"
#include "spiel.h"
#include "test.h"
#include <algorithm>
#include <cmath>
#include <memory>
using namespace aether; using namespace aether::layout;
namespace {
using B = BodyBone;
bool ready() {
	if (!bodyReady()) { std::vector<uint8_t> b; const std::string p = std::string(kRootDir) + "/Source/AetheriaCore/Data/koerper.bin"; if (FILE* f = fopen(p.c_str(), "rb")) { fseek(f, 0, SEEK_END); b.resize(size_t(std::max(0l, ftell(f)))); fseek(f, 0, SEEK_SET); if (fread(b.data(), 1, b.size(), f) != b.size()) b.clear(); fclose(f); } loadBody(b.data(), b.size()); }
	return bodyReady();
}
std::vector<std::pair<std::string, HeroLook>> leute() { // der Held, dazu die Raender der drei Voelker
	std::vector<std::pair<std::string, HeroLook>> r{{"Held", heroDefs()[1].look}}; auto rand_ = [&](const char* n, Volk v, float g) { HeroLook l = heroDefs()[8].look; l.body = volkLook(int(v), g); l.body[Shape8::Groesse] = g; r.push_back({n, l}); }; rand_("kleinste Zwergin", Volk::Zwerge, -1); rand_("groesster Elf", Volk::Elfen, 1); rand_("groesster Ork", Volk::Orks, 1); for (auto& [n, l] : r) clampHero(l); return r; }
struct Bare { Bare() { heroBare(true); } ~Bare() { heroBare(false); } };
constexpr B kLauf[] = {B::Pelvis, B::Spine3, B::Head, B::HandL, B::HandR, B::LowerArmL, B::LowerArmR, B::FootL, B::FootR, B::CalfL, B::CalfR};
const char* const kName[] = {"Becken", "Brust", "Kopf", "Hand links", "Hand rechts", "Ellbogen links", "Ellbogen rechts", "Fuss links", "Fuss rechts", "Knie links", "Knie rechts"};
struct Gang {
	std::unique_ptr<Game> g = std::make_unique<Game>(); std::unique_ptr<Show> s = std::make_unique<Show>(); Options o; CamInput ci; MoveInput in; const float dt = 1 / 60.f; std::shared_ptr<const BodyFit> fit; std::vector<Xf> P; bool nan = false, kampf = false;
	V3 sole[2][2], anker[2][2]; bool steht[2][2] = {}; float rutsch = 0; int boden = 0, bilder = 0; V3 lage[11][2]; int gemerkt = 0; float ruck = 0, leib = 0; std::string ruckBei, wo; float knie = 9, elle = -9;
	explicit Gang(const HeroLook& l) { *g = protoGame(); g->addPlayer("a", "A"); g->hoursPerSec = 0; g->hour = 10; g->peaceful = true; s->init(*g); s->staged = true; HeroStart st; heroKeep(g->f, "a", l, st); fit = bodyFit(l.body); }
	Mover& m() { return g->players[0].m; } const Figure& f() const { return s->pl[0]; }
	V3 ground(float x, float y) const { return {x, y, g->world.terrain.height(x, y) + .02f}; }
	void to(V3 p, float yaw) { m().teleport(p, yaw); for (int i = 0; i < 8; ++i) m().tick(dt, {}, g->env()); m().events.clear(); s->cam.reset(m()); s->cam.yaw = yaw; in = {}; step(20); neu(); }
	void neu() { rutsch = ruck = leib = 0; boden = bilder = gemerkt = 0; knie = 9; elle = -9; for (auto& a : steht) for (bool& b : a) b = false; }
	void step(int n = 1) { for (int i = 0; i < n; ++i) { Player& q = g->players[0]; q.aim = s->cam.aimDir(); q.eye = s->cam.out.p; MoveInput e = in; e.look = q.aim; q.in = e; q.m.events.clear(); g->events.clear(); q.m.stamina = 1; if (kampf) q.m.eile = 1; g->tick(dt); in.jump = in.glide = in.drop = false; s->tick(*g, 0, dt, ci, o); miss(); } }
	void miss() {
		Face face; heroPose(f(), *fit, P, face, nullptr); if (P.size() != size_t(kRigBones)) { nan = true; return; } for (int i = 0; i < kBodyBones; ++i) nan |= !std::isfinite(P[size_t(i)].p.x + P[size_t(i)].p.y + P[size_t(i)].p.z + P[size_t(i)].q.w); ++bilder; const float S = fit->height / 1.8f; bool auf = false;
		if (f().grounded()) for (int i = 0; i < 2; ++i) { const B Ft = onSide(B::FootL, i), Bl = onSide(B::BallL, i); const V3 r = fit->bone(Ft).p, b = fit->bone(Bl).p; const Xf& F = P[size_t(Ft)]; const Quat q = (F.q * fit->rest[size_t(Ft)].q.inv()).normalized(); sole[i][0] = F.p + rot(q, {b.x - r.x, b.y - r.y, -r.z}); sole[i][1] = F.p + rot(q, {-.045f * S, 0, -r.z});
			for (int k = 0; k < 2; ++k) { const RayHit h = g->world.col.ray(sole[i][k] + V3{0, 0, .3f}, {0, 0, -1}, .8f); const bool an = h.hit && sole[i][k].z - h.p.z < .006f; if (an) { auf = true; if (!steht[i][k]) anker[i][k] = sole[i][k]; else if (const float d = distXY(anker[i][k], sole[i][k]); d > rutsch) { rutsch = d; wo = std::string(i ? "rechts" : "links") + (k ? ", Ferse" : ", Ballen"); } } steht[i][k] = an; } }
		boden += auf; for (size_t i = 0; i < std::size(kLauf); ++i) { const V3 x = P[size_t(kLauf[i])].p; /* in der Welt: gleichmaessige Fahrt zaehlt nicht */ if (gemerkt >= 2) { const float d = len(x - lage[i][1] * 2 + lage[i][0]); if (i < 3) leib = std::max(leib, d); /* Kopf, Brust, Becken */ if (d > ruck) { ruck = d; ruckBei = std::string(kName[i]) + ", Bild " + std::to_string(bilder) + " bei x " + std::to_string(int(f().origin.x * 10)) + ", z " + std::to_string(int(f().origin.z * 100)); } } lage[i][0] = lage[i][1]; lage[i][1] = x; } ++gemerkt;
		const Quat br = (P[size_t(B::Spine3)].q * fit->rest[size_t(B::Spine3)].q.inv()).normalized(); for (int i = 0; i < 2; ++i) { // Knie vor der Linie Huefte-Knoechel, in Richtung des Schenkels; Ellbogen nie vor der Linie Schulter-Hand und zugleich darueber
			auto aus = [&](B a, B c, B e) { const V3 x = P[size_t(onSide(a, i))].p, z = P[size_t(onSide(e, i))].p, d = norm(z - x), y = P[size_t(onSide(c, i))].p - x; return y - d * dot(y, d); }; const V3 kn = aus(B::ThighL, B::CalfL, B::FootL), el = aus(B::UpperArmL, B::LowerArmL, B::HandL); const V3 vor = rot((P[size_t(B::Pelvis)].q * fit->rest[size_t(B::Pelvis)].q.inv()).normalized(), {1, 0, 0}), auf2 = rot((P[size_t(B::Pelvis)].q * fit->rest[size_t(B::Pelvis)].q.inv()).normalized(), {0, 0, 1}); knie = std::min(knie, dot(kn, norm(vor + auf2 * .6f))); elle = std::max(elle, dot(el, rot(br, norm(V3{.8f, 0, .6f})))); }
	}
};
}
TEST(gang_fuss, "Gang: beim Gehen, Laufen und Sprinten rutscht der Standfuss höchstens 2 cm, Knie und Ellbogen beugen sich nie falsch") {
	CHECK(ready()); if (!ready()) return; const Bare bare; for (const auto& [n, l] : leute()) { Gang t(l); t.to(t.ground(46, -13), .1f); t.in.wish = yawDir(.1f); t.in.stick = {0, 1};
		for (int art = 0; art < 5; ++art) { t.in.walk = art == 0; t.in.sprint = art == 2 || art == 4; t.kampf = art > 2; if (art == 3) { t.to(t.ground(46, -13), .1f); t.in.wish = yawDir(.1f); t.in.stick = {0, 1}; } // wieder auf der Ebene
			 t.step(50); t.neu(); t.step(art == 0 ? 120 : 70); const char* a = art == 0 ? "gehen" : art == 1 ? "laufen" : art == 2 ? "sprinten" : art == 3 ? "laufen im Kampf" : "sprinten im Kampf"; printf("    %s, %s: Standfuss %.1f mm (%s), am Boden %d von %d Bildern, groesster Ruck %.1f mm (%s), Knie %.0f mm, Ellbogen %.0f mm\n", n.c_str(), a, double(t.rutsch) * 1000, t.wo.c_str(), t.boden, t.bilder, double(t.ruck) * 1000, t.ruckBei.c_str(), double(t.knie) * 1000, double(t.elle) * 1000);
			CHECK(t.rutsch < .02f, "%s, %s: der Standfuss rutscht %.1f mm (%s)", n.c_str(), a, double(t.rutsch) * 1000, t.wo.c_str()); CHECK(t.boden * 100 > t.bilder * (art == 0 ? 90 : art == 1 ? 55 : 35), "%s, %s: nur %d von %d Bildern mit einem Fuss am Boden", n.c_str(), a, t.boden, t.bilder); CHECK(t.knie > -.012f && t.elle < .03f, "%s, %s: Knie %.0f mm, Ellbogen %.0f mm verkehrt", n.c_str(), a, double(t.knie) * 1000, double(t.elle) * 1000); CHECK(!t.nan); } }
}
TEST(gang_ruck, "Gang: Anlaufen, Tempowechsel, Wenden und Anhalten ohne Sprung in irgendeinem Gelenk") {
	CHECK(ready()); if (!ready()) return; const Bare bare; for (const auto& [n, l] : leute()) { Gang t(l); t.to(t.ground(46, -13), .1f); auto teil = [&](const char* a, int k) { t.neu(); t.step(k); printf("    %s, %s: groesster Ruck %.1f mm (%s)\n", n.c_str(), a, double(t.ruck) * 1000, t.ruckBei.c_str()); CHECK(t.ruck < .075f, "%s, %s: %s springt %.1f mm", n.c_str(), a, t.ruckBei.c_str(), double(t.ruck) * 1000); };
		t.in.wish = yawDir(.1f); t.in.stick = {0, 1}; t.in.walk = true; teil("losgehen", 40); t.in.walk = false; teil("in den Lauf", 40); t.in.sprint = true; teil("in den Sprint", 40); t.in = {}; teil("anhalten", 60); t.in.wish = yawDir(.1f + kPi); teil("anlaufen", 40); t.in.wish = yawDir(.1f); teil("wenden", 50); t.in = {}; teil("stehen", 50); CHECK(!t.nan); }
}
TEST(gang_fels, "Klettern: Hände und Füsse greifen den Fels, bleiben bis zum nächsten Zug dort, und immer halten drei Punkte") {
	CHECK(ready()); if (!ready()) return; const Bare bare; for (const auto& [n, l] : leute()) { Gang t(l); t.to(t.ground(91.5f, 14), 0); t.in.wish = {1, 0, 0}; t.in.stick = {0, 1}; for (int i = 0; i < 400 && t.m().mode != Move::Climb; ++i) { if (i % 40 == 20) t.in.jump = true; t.step(); } CHECK(t.m().mode == Move::Climb, "%s kommt nicht an die Wand", n.c_str()); if (t.m().mode != Move::Climb) continue;
		for (int art = 0; art < 4; ++art) { static const char* const name[] = {"hinauf", "seitwaerts", "hinab", "haengen"}; const V2 st[] = {{0, 1}, {1, 0}, {0, -1}, {0, 0}}; t.in.stick = st[art]; t.in.wish = {}; t.step(30); t.neu(); float handAb = 0, fussAb = 0, wander = 0; int frei = 0, zuege = 0, bild = 0; std::string schlimm; V3 fest[4]; bool war[4] = {};
			for (int i = 0; i < 70 && t.m().mode == Move::Climb; ++i) { t.step(); if (t.m().mode != Move::Climb) break; ++bild; int los = 0; for (int q = 0; q < 4; ++q) { V3 at, nn; bool weg = false; CHECK(t.f().wallHold(q, at, nn, &weg) > .99f); los += weg; if (weg) { if (war[q]) ++zuege; war[q] = false; continue; } const int s = q & 1; V3 x; // Handflaeche und Zehenspitze am sichtbaren Koerper, dazu der kuerzeste Weg zum Fels
					if (q < 2) { const Xf& H = t.P[size_t(onSide(B::HandL, s))]; x = H.at(heroPalm(*t.fit, s)); } else { const Xf& F = t.P[size_t(onSide(B::FootL, s))]; const V3 r = t.fit->bone(onSide(B::FootL, s)).p, b = t.fit->bone(onSide(B::BallL, s)).p; x = F.p + rot((F.q * t.fit->rest[size_t(onSide(B::FootL, s))].q.inv()).normalized(), {(b.x - r.x) * 1.42f, 0, -r.z * .6f}); }
					const RayHit h = t.g->world.col.ray(x + nn * .4f, -nn, 1.2f); const float d = h.hit ? std::fabs(.4f - h.t) : 9.f; if (q < 2 && d > handAb) schlimm = "Griff " + std::to_string(q) + " Bild " + std::to_string(bild) + " Abstand " + std::to_string(int(dist(x, at) * 1000)) + " Arm " + std::to_string(int(dist(at, t.f().j.shoulder[s]) * 1000)); (q < 2 ? handAb : fussAb) = std::max(q < 2 ? handAb : fussAb, d); if (war[q]) wander = std::max(wander, dist(x, fest[q])); else fest[q] = x; war[q] = true; }
				frei = std::max(frei, los); }
			printf("    %s, %s: Hand %.0f mm, Fuss %.0f mm neben dem Fels, wandert %.0f mm, %d Zuege, hoechstens %d unterwegs, Ruck %.0f mm (%s), am Leib %.0f mm, Knie %.0f, Ellbogen %.0f, %d Bilder; %s\n", n.c_str(), name[art], double(handAb) * 1000, double(fussAb) * 1000, double(wander) * 1000, zuege, frei, double(t.ruck) * 1000, t.ruckBei.c_str(), double(t.leib) * 1000, double(t.knie) * 1000, double(t.elle) * 1000, bild, schlimm.c_str());
			CHECK(handAb < .04f && fussAb < .04f, "%s, %s: Hand %.0f mm, Fuss %.0f mm neben dem Fels", n.c_str(), name[art], double(handAb) * 1000, double(fussAb) * 1000); CHECK(wander < .02f, "%s, %s: ein Griff wandert %.0f mm", n.c_str(), name[art], double(wander) * 1000); CHECK(frei <= 1, "%s, %s: %d Glieder zugleich unterwegs", n.c_str(), name[art], frei); CHECK(art == 3 || bild < 50 || zuege >= 4, "%s, %s: nur %d Zuege", n.c_str(), name[art], zuege); CHECK(t.leib < .09f && t.ruck < .19f, "%s, %s: der Leib ruckt %.0f mm, %s %.0f mm", n.c_str(), name[art], double(t.leib) * 1000, t.ruckBei.c_str(), double(t.ruck) * 1000); CHECK(t.knie > -.012f && !t.nan, "%s, %s: Knie %.0f mm", n.c_str(), name[art], double(t.knie) * 1000); } }
}
