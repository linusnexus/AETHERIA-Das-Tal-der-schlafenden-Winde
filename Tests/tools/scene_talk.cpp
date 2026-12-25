// Bilder und Daten fuer Gespraech, Sprechfahnen, Bauen und grosse Momente: spielt mit echter Eingabe ueber Session, legt Spielbilder und dazu das JSON der Oberflaeche ab.
// Aufruf: aether_scene_talk <ausgabeordner> <szene> ...   danach node Tools/Preview/shoot.mjs <bilder> sz_<szene>_<n>, dann Tools/ui_probe.mjs
#include "../desk.h"
#include "shot.h"
#include <fstream>
#include <functional>
using namespace aether::layout;

struct Play : Desk {
	std::string out, name; int n = 0;
	int who(const std::string& w) { return g().npcIndex(w); }
	void snap(const std::string& note = "") { const std::string id = "sz_" + name + "_" + std::to_string(n++); writeShot(g(), S->s, 0, out, id, nullptr, nullptr, 0); std::ofstream f(out + "/" + id + ".ui.json"); f << "{\"gespraech\":" << talkJson(hud().talk) << ",\"fahnen\":" << barksJson(hud().barks, S->s, W, H) << ",\"notiz\":\"" << note << "\"}"; }
	bool front(const std::string& w, float d = 1.55f) { // vor eine Person treten, dorthin, wo sie hinschaut und Platz ist
		const int i = who(w); if (i < 0) return false; const Npc& q = g().npcs[size_t(i)]; for (const float a : {0.f, .5f, -.5f, 1.f, -1.f, 1.6f, -1.6f, 2.4f, -2.4f, 3.1f}) { const V3 e = q.m.p + yawDir(q.m.yaw + a) * d; const RayHit h = g().world.col.ray(e + V3{0, 0, 1.2f}, {0, 0, -1}, 2.4f, true), b = g().world.col.ray(q.m.p + V3{0, 0, 1.3f}, yawDir(q.m.yaw + a), d + .7f, true); if (!h.hit || b.hit || std::fabs(h.p.z - q.m.p.z) > .5f) continue; m().teleport(h.p + V3{0, 0, .03f}, wrapPi(q.m.yaw + a + kPi)); S->s.cam.reset(m()); step(4); return true; } return false; }
	bool talkTo(const std::string& w) { const int i = who(w); step(50); const V3 v = g().npcs[size_t(i)].m.p - m().p; S->s.cam.yaw = yawOf(v); S->s.cam.pitch = -.05f; for (int k = 0; k < 90 && hud().useId != "reden." + w; ++k) step(); if (hud().useId != "reden." + w) { std::printf("%s: keine Handlung, statt dessen «%s»\n", w.c_str(), hud().useId.c_str()); g().order(0, {Ord::Use, "reden." + w, 0, {}, 0}); step(); return hud().talk.on(); } tap("E"); return hud().talk.on(); }
};

int main(int argc, char** argv) {
	std::map<std::string, std::function<void(Play&)>> S;
	auto rede = [](const char* w, float hour) { return [w, hour](Play& p) { p.play(kHome, 0, hour); p.hud().talk.film = true; for (int i = 0; i < 600; ++i) p.step(); if (!p.front(w)) { std::printf("%s: kein Platz davor\n", w); return; } if (!p.talkTo(w)) { std::printf("%s: schweigt\n", w); return; } p.step(75); p.snap("ueber die Schulter"); p.step(60); p.tap("E"); p.step(90); p.snap("nah"); const V3 at = p.m().p; offer(p.g(), 0, at, {"Ich gehe hinauf und sehe nach.", "Yuna verlässt sich darauf.", "", {}}); offer(p.g(), 0, at, {"Lass ihn hängen. Er fliegt ja.", "", "", {}}); offer(p.g(), 0, at, {"Was kostet neue Bespannung?", "", "Dafür fehlt dir rotes Garn.", {}}); p.step(4); for (int i = 0; i < 12 && !p.hud().talk.asks(); ++i) { p.tap("E"); p.step(20); } p.step(80); p.snap("Gegenschuss mit Antworten"); p.tap("E"); p.step(20); p.snap("eigene Antwort"); }; };
	S["yuna"] = rede("Yuna", 10); S["mira"] = rede("Mira", 13); S["aurel"] = rede("Aurel", 9); S["ragna"] = rede("Ragna", 10); S["selma"] = rede("Selma", 11); S["vesna"] = rede("Vesna", 12); S["caelia"] = rede("Caelia", 15); S["corvin"] = rede("Corvin", 17);
	if (argc < 3) { for (const auto& q : S) std::printf("%s ", q.first.c_str()); std::printf("\n"); return 1; }
	for (int i = 2; i < argc; ++i) { const auto q = S.find(argv[i]); if (q == S.end()) { std::printf("Szene %s gibt es nicht\n", argv[i]); return 1; } Play p; p.out = argv[1]; p.name = q->first; q->second(p); std::printf("%s: %d Bilder\n", argv[i], p.n); }
}
