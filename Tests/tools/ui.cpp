// Oberflaeche in echten Spielsituationen: schreibt Zeichenbefehle und die zugehoerige Szene.
// Aufruf: aether_ui <ausgabeordner> [-n] <bild> ...      -n: ohne Szene (nur Oberflaeche)
#include "Aether/Session.h"
#include "shot.h"
#include <map>
#include <memory>
using namespace aether; using namespace aether::layout;

static std::string esc(const std::string& s) { std::string o; for (char c : s) { if (c == '"' || c == '\\') o += '\\'; o += c; } return o; }
struct Ui1 {
	std::unique_ptr<Session> S = std::make_unique<Session>(); std::map<std::string, std::string> disk; std::string out, name; bool scene = true; float W = 1920, H = 1080; InputState in; int n = 0;
	void boot() { S->files.read = [this](const std::string& k, std::string& t) { const auto i = disk.find(k); if (i == disk.end()) return false; t = i->second; return true; }; S->files.write = [this](const std::string& k, const std::string& t) { disk[k] = t; return true; }; S->start(false); }
	void step(int k = 1) { for (int i = 0; i < k; ++i) { S->frame(1.f / 60.f, in, W, H); in.press.clear(); in.release.clear(); in.mouse = {}; in.cursorMoved = false; } }
	void tap(const std::string& k) { in.press.push_back(k); step(2); in.release.push_back(k); step(2); }
	void hold(const std::string& k) { in.press.push_back(k); step(1); } void let(const std::string& k) { in.release.push_back(k); step(1); }
	void play(V3 p, float yaw, float hour = 10) { S->newGame(); S->g.introT = 6; S->g.intro = false; S->g.hour = hour; S->g.hoursPerSec = 0; S->g.wet = 0; Mover& m = S->g.players[0].m; m.teleport(p, yaw); S->s.cam.reset(m); S->s.cam.yaw = yaw; step(20); }
	void look(V3 t) { const V3 d = t - S->s.cam.out.p; S->s.cam.yaw = yawOf(d); S->s.cam.pitch = std::atan2(d.z, len(flat(d))); step(3); const V3 e = t - S->s.cam.out.p; S->s.cam.yaw = yawOf(e); S->s.cam.pitch = std::atan2(e.z, len(flat(e))); step(2); }
	void shot() {
		const std::string id = name + "_" + std::to_string(n++); const Ui& u = S->hud.ui; std::string o = "{\"w\":" + std::to_string(int(W)) + ",\"h\":" + std::to_string(int(H)) + ",\"v\":["; char b[128]; for (size_t i = 0; i < u.v.size(); ++i) { snprintf(b, sizeof b, "%s%.1f,%.1f,%.3f,%.3f,%.3f,%.3f", i ? "," : "", u.v[i].x, u.v[i].y, u.v[i].c.r, u.v[i].c.g, u.v[i].c.b, u.v[i].c.a); o += b; } o += "],\"cmd\":["; for (size_t i = 0; i < u.cmd.size(); ++i) { const UiCmd& c = u.cmd[i]; snprintf(b, sizeof b, "%s[%d,%d,%.1f,%.1f,%.2f,%.3f,%.3f,%.3f,%.3f,%d,%d,\"", i ? "," : "", c.first, c.count, c.x, c.y, c.size, c.c.r, c.c.g, c.c.b, c.c.a, c.align, int(c.bold)); o += b + esc(c.text) + "\"]"; } o += "]}";
		if (FILE* f = fopen((out + "/ui_" + id + ".json").c_str(), "wb")) { fwrite(o.data(), 1, o.size(), f); fclose(f); } if (scene) writeShot(S->g, S->s, S->local, out, "sz_ui_" + id); printf("ui_%s: %zu Dreiecke, %zu Befehle\n", id.c_str(), u.v.size() / 3, u.cmd.size());
	}
	Facts& f() { return S->g.f; }
};
int main(int argc, char** argv) {
	std::map<std::string, std::function<void(Ui1&)>> M;
	M["titel"] = [](Ui1& r) { r.disk["auto"] = ""; r.S->newGame(); r.S->save("auto"); r.S->toTitle(); r.step(90); r.shot(); };
	M["spiel"] = [](Ui1& r) { r.play(kStore + V3{-3.f, -2.1f, .05f}, 2.9f); r.step(90); r.shot(); r.tap("E"); r.tap("K"); r.step(30); r.shot(); };
	M["reden"] = [](Ui1& r) { r.play(kMill + V3{-.9f, -5.1f, kMillF2 + .02f}, 1.4f, 9); r.S->newGame(); r.step(330); r.S->s.cam.yaw = 1.5f; r.S->s.cam.pitch = -.1f; r.step(40); r.shot(); };
	M["menue"] = [](Ui1& r) { r.play(kMill + V3{-.9f, -5.1f, kMillF2 + .02f}, -.12f); r.step(60); r.tap("Escape"); r.step(20); r.tap("S"); r.tap("S"); r.step(20); r.shot(); r.tap("Enter"); r.step(20); r.shot(); r.tap("Escape"); r.tap("Escape"); r.tap("J"); r.step(20); r.shot(); };
	M["tagebuchvoll"] = [](Ui1& r) { r.play({105.4f, -14.6f, kAdZ + .05f}, .1f); for (const char* k : {"drachen.geloest", "rad.lief", "bespannung.gewebt", "drachen.repariert", "drachen.gestiegen", "turm.betreten", "zugband.repariert", "glocke.1", "gebaut", "segel.erstes", "a.gondel", "nord.betreten", "glocke2.kloeppel", "glocke.2", "sued.betreten", "klang", "glocke.3", "himmelsband", "ofen.lief", "ofen.geleert", "vorrat.erster", "fest.zahl", "stollen.auf"}) r.f().set(k, 1); r.step(30); r.shot(); r.tap("J"); r.step(20); r.shot(); };
	M["tagebuch"] = [](Ui1& r) { for (const char* k : {"drachen.geloest", "rad.lief", "bespannung.gewebt", "schuetz"}) (void)k; r.play(kCarp + V3{2.0f, -.4f, .05f}, .9f); for (const char* k : {"drachen.geloest", "rad.lief", "bespannung.gewebt", "drachen.repariert", "schuetz"}) r.f().set(k, 1); r.f().set("bretter", 7); r.f().set("garn", 3); r.f().set("flachs", 5); r.f().set("segeltuch", 1); r.f().set("drachen", 1); r.f().set("a.regal1", 1); r.step(10); r.tap("J"); r.step(20); r.shot(); r.tap("Q"); r.step(20); r.shot(); r.tap("Q"); r.step(10); r.tap("S"); r.tap("S"); r.tap("S"); r.step(10); r.shot(); r.tap("Q"); r.step(20); r.shot(); };
	M["handwerk"] = [](Ui1& r) { r.play(kCarp + V3{2.0f, -.4f, .05f}, .9f); for (const char* k : {"drachen.geloest", "rad.lief", "bespannung.gewebt", "drachen.repariert", "schuetz", "ilda.da", "ofen.lief", "ofen.geleert", "a.bank", "a.regal1", "vorrat.erster", "fest.zahl", "drachen.gestiegen", "turm.betreten", "zugband.repariert", "glocke.1"}) r.f().set(k, 1); r.f().set("bretter", 9); r.f().set("krug", 6); r.f().set("ziegel", 7); r.f().set("ton", 5); r.f().set("gemuese", 4); r.f().set("vorrat", 2); r.f().set("seil", 1); r.S->g.refresh(); r.S->hud.open(Page::Journal); r.step(20); r.shot(); r.tap("Q"); r.step(12); r.shot(); r.tap("Q"); r.step(12); r.shot(); for (int i = 0; i < 12; ++i) r.tap("S"); r.step(20); r.shot(); const Facts keep = r.f(); r.play(kThrow + V3{0, -1.5f, .05f}, 1.57f); r.f() = keep; r.f().set("ton", 2); r.S->g.refresh(); r.step(60); r.shot(); };
	M["einst"] = [](Ui1& r) { r.play(kMill + V3{-.9f, -5.1f, kMillF2 + .02f}, -.12f); r.tap("Escape"); for (int i = 0; i < 5; ++i) r.tap("S"); r.tap("Enter"); r.step(20); for (int i = 0; i < 3; ++i) r.tap("S"); r.step(8); r.shot(); r.tap("Escape"); r.tap("Escape"); for (int i = 0; i < 6; ++i) r.tap("S"); r.tap("Enter"); r.step(20); for (int i = 0; i < 4; ++i) r.tap("S"); r.tap("Enter"); r.step(8); r.shot(); };
	M["muster"] = [](Ui1& r) { r.play(kMill + V3{.4f, -1.4f, kMillF2 + .02f}, .9f); r.f().set("schuetz", 1); r.f().set("garn.rot", 1); for (float& l : r.S->g.water.lvl) l = 1; r.S->g.water.omega = .9f; r.S->hud.open(Page::Pattern); r.step(20); r.tap("D"); r.step(20); r.shot(); };
	M["augenhoehe"] = [](Ui1& r) { r.play({kPlot.x - 4, kPlot.y - 9, r.S->g.world.terrain.height(kPlot.x - 4, kPlot.y - 9) + .05f}, 1.3f, 16); r.f().set("bretter", 14); r.tap("B"); r.S->s.cam.zoom = .32f; for (int i = 0; i < 400 && !r.S->hud.ghost.ok; ++i) { r.hold(i % 80 < 50 ? "W" : "A"); r.step(4); r.let("W"); r.let("A"); if (i % 50 == 49) r.tap("R"); } r.tap("K"); r.step(60); r.shot(); r.tap("K"); r.step(60); r.shot(); };
	M["baumodus"] = [](Ui1& r) { r.play({kPlot.x - 4, kPlot.y - 9, r.S->g.world.terrain.height(kPlot.x - 4, kPlot.y - 9) + .05f}, 1.3f, 15); r.f().set("bretter", 14); r.f().set("garn", 2); r.tap("B"); r.S->s.cam.zoom = .32f; r.in.mouse = {0, -90}; r.hold("W"); r.step(26); r.let("W"); r.step(50); r.shot(); r.hold("D"); r.step(70); r.let("D"); r.step(40); r.shot(); };
	M["moebel"] = [](Ui1& r) { r.play(kHome + V3{0.6f, .2f, .05f}, 2.6f, 11); r.f().set("bretter", 14); r.S->hud.pick = 5; r.tap("B"); r.in.mouse = {0, -160}; r.step(40); r.shot(); };
	M["fernrohr"] = [](Ui1& r) { r.play(kTower + V3{-3.1f, 2.9f, 12.1f}, 2.4f, 16); r.S->hud.telescope = true; r.S->s.cam.zoom = .5f; r.step(30); r.shot(); };
	M["kraft"] = [](Ui1& r) { r.play({76, -3.5f, r.S->g.world.terrain.height(76, -3.5f) + .05f}, .3f, 10.5f); r.tap("Q"); r.tap("Q"); r.look({86, -8, 24}); r.hold("LeftMouseButton"); r.step(70); r.shot(); };
	M["koop"] = [](Ui1& r) { r.play(kMill + V3{-.9f, -5.1f, kMillF2 + .02f}, -.12f); r.tap("Escape"); for (int i = 0; i < 4; ++i) r.tap("S"); r.tap("Enter"); r.step(20); r.shot(); };
	std::string out = argc > 1 ? argv[1] : "out/preview"; std::vector<std::string> want; bool scene = true; float W = 1920, H = 1080, text = 1; for (int i = 2; i < argc; ++i) { const std::string a = argv[i]; if (a == "-n") scene = false; else if (a.rfind("-g", 0) == 0) { std::sscanf(a.c_str() + 2, "%fx%f", &W, &H); } else if (a.rfind("-t", 0) == 0) text = std::strtof(a.c_str() + 2, nullptr); else want.push_back(a); }
	for (auto& e : M) { if (!want.empty() && std::find(want.begin(), want.end(), e.first) == want.end()) continue; Ui1 r; r.out = out; r.name = e.first; r.scene = scene; r.W = W; r.H = H; r.boot(); r.S->o.text = text; e.second(r); }
	return 0;
}
