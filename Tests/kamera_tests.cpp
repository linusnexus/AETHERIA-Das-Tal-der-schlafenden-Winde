// Kamera hinter der Figur, wenn dort eine Tuer ist
#include "spiel.h"
#include "desk.h"
#include "Aether/Layout.h"
using namespace aether; using namespace layout;

TEST(kamera_tuer, "Kamera: eine geschlossene Tür im Rücken füllt nie das Bild, eine offene lässt sie durch") {
	Game& g = fresh(); g.f.set("eingeladen", 1); int n = 0, durch = 0;
	for (size_t i = 0; i < g.world.doors.size(); ++i) { const Door& d = g.world.doors[i]; if (realmAt(d.center) != Realm::Valley || dist(d.center, kHome) > 60) continue;
		const V3 quer = d.half.x < d.half.y ? rot(qYaw(d.yaw), {1, 0, 0}) : rot(qYaw(d.yaw), {0, 1, 0}); for (float s : {-1.f, 1.f}) { const V3 weg = quer * s; const float boden = d.center.z - d.half.z;
			for (int offen = 0; offen < 2; ++offen) { g.doorOpen[i] = offen ? 1.f : 0.f; g.doorWant[i] = uint8_t(offen); g.touchBoxes(); Player& P = g.players[0]; P.used = true; P.m.teleport(V3{d.center.x, d.center.y, boden + .05f} + weg * .9f, yawOf(weg)); CamRig c; c.yaw = yawOf(weg); c.pitch = -.12f; for (int k = 0; k < 90; ++k) c.tick(1 / 60.f, g, 0, CamInput{}, Options{});
				const float seite = dot(c.out.p - d.center, weg); if (offen && seite < -.2f) ++durch; if (!offen) { ++n; CHECK(seite > .05f, "%s: Kamera hinter der geschlossenen Tür (%.2f)", d.id.c_str(), double(seite)); } } g.doorOpen[i] = 0; } }
	CHECK(n >= 6 && durch >= 6, "%d Türen geprüft, %d offene durchblickt", n, durch);
}

TEST(kamera_reise, "Kamera: nach Portal, Rastlicht und Turm schaut man in Richtung der Ankunft, die Reise anderer dreht nichts") {
	Game& g = fresh(); static Show s; s = Show{}; s.init(g); Options o; CamInput ci; Player& P = g.players[0]; P.used = true; const V3 hier = kHome + V3{6, 6, 0};
	const auto reise = [&](const char* wer, float gier) { P.m.teleport(hier, 2.5f); s.cam.reset(P.m); s.cam.yaw = 2.5f; s.cam.pitch = .5f; g.events.clear(); GameEvent e; e.kind = EvKind::Effect; e.a = "rast.reise"; e.b = wer; e.k = gier; e.p = hier + V3{40, 0, 2}; e.d = hier; g.events.push_back(e); if (std::string(wer) == "0") P.m.teleport(e.p, gier); s.tick(g, 0, 1 / 60.f, ci, o); g.events.clear(); };
	for (float gier : {0.f, -1.2f, 3.f}) { reise("0", gier); CHECK(std::fabs(wrapPi(s.cam.yaw - gier)) < .05f && std::fabs(s.cam.pitch) < .3f, "Ankunft mit Blick %.1f, Kamera %.2f/%.2f", double(gier), double(s.cam.yaw), double(s.cam.pitch)); }
	reise("1", 0.f); CHECK(std::fabs(wrapPi(s.cam.yaw - 2.5f)) < .05f, "fremde Reise dreht die Kamera auf %.2f", double(s.cam.yaw));
}
