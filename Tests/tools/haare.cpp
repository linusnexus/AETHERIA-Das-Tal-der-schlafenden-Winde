// Pruefbilder fuer Haar, Bart und Brauen auf dem Menschenkoerper.
//   aether_haare zahlen <koerper.bin> - <szene>              Dreiecke je Stufe, Bauzeit, Zustand
//   aether_haare roh <koerper.bin> <ziel.bin> <szene>        ein Netz je Szene fuer schnelle Skizzen (nur zum Pruefen)
//   aether_haare bild <koerper.bin> <ordner> <szene> ...     je Szene <ordner>/h_<szene>.aef fuer den Zeichner im Browser (wie aether_koerper)
// Szenen: f<Frisur>_a|b (eine Frisur vorn, seitlich, hinten; a Frau, b Mann), bart_a|b, bart2_a|b, bart3_a|b (je drei Baerte), bew<Frisur>_a|b (Ruhe, Gegenwind, Verbeugung, Lauf), alle_a|b (jede Frisur einmal)
#include "Aether/Frame.h"
#include "Aether/Hair.h"
#include "shot.h"
#include <algorithm>
#include <chrono>
#include <functional>
#include <map>
#include <memory>
using namespace aether;

namespace {
struct Fig { BodyLook l; Stance st = Stance::Stand; Face face; V3 at; float yaw = 0; int hair = 0, beard = 0, brow = 1; HairColor col; int sim = 0 /* Schritte zu 1/60 s vor dem Bild */; V3 wind, move /* m/s: die Figur kommt mit diesem Tempo an */; };
struct Scene { std::vector<Fig> figs; V3 from{4, 0, 1.2f}, to{0, 0, 1}; float fov = 14; int w = 1440, h = 640; };
HairColor tone(const char* id) { for (const HairTone& t : hairTones()) if (std::string(id) == t.id) return t.c; return {}; }
Fig head(int which) { Fig q; q.l = volkLook(which ? (which == 2 ? 3 : 0) : 0, which ? 1.f : -1.f, uint32_t(7 + which)); q.col = tone(which == 0 ? "braun" : which == 1 ? "blond" : "dunkelbraun"); return q; }
void frame(Scene& s, float step, float tall, float up = .075f) { // Figuren nebeneinander entlang y, Blick zur Kamera bei +x; oben der Scheitel mit etwas Luft, nach unten tall Meter
	s.fov = 6; const float w = step * float(s.figs.size()); float top = 0; for (size_t k = 0; k < s.figs.size(); ++k) { s.figs[k].at += V3{0, -w * .5f + step * (float(k) + .5f), 0}; top = std::max(top, bodyFit(s.figs[k].l)->height); } // lange Brennweite: jede Figur steht gleich zur Kamera
	s.h = int(float(s.w) * tall / w + .5f) & ~1; const float mid = top + up - tall * .5f, dist = tall * .5f / std::tan(rad(s.fov) * .5f); s.from = {dist, 0, mid + dist * .02f}; s.to = {0, 0, mid};
}
Scene scene(const std::string& name) {
	Scene s; const int who = name.size() > 2 && name[name.size() - 2] == '_' ? name.back() - 'a' : 0;
	if (name[0] == 'f') { const int id = atoi(name.c_str() + 1); const bool lang = hairDefs()[size_t(std::clamp(id, 0, int(hairDefs().size()) - 1))].len >= 3; for (float yaw : {0.f, 1.5708f, 3.1416f}) { Fig q = head(who); q.hair = id; q.yaw = yaw; s.figs.push_back(q); } frame(s, .48f, lang ? .74f : .50f); return s; }
	if (name.rfind("bart", 0) == 0) { const int set = atoi(name.c_str() + 4); for (int b : set == 2 ? std::vector<int>{3, 5, 6} : set == 3 ? std::vector<int>{7, 8, 0} : std::vector<int>{1, 2, 4}) for (float yaw : {0.f, 1.1f}) { Fig q = head(who ? 2 : 1); q.hair = 2; q.beard = b; q.yaw = yaw; s.figs.push_back(q); } frame(s, .30f, .36f, .05f); return s; }
	if (name.rfind("bew", 0) == 0) { const int id = atoi(name.c_str() + 3); for (int k = 0; k < 4; ++k) { Fig q = head(who); q.hair = id; q.yaw = 1.5708f; if (k == 1) { q.sim = 130; q.wind = {0, -9, 0}; } if (k == 2) { q.sim = 150; q.st = Stance::Verbeugen; } if (k == 3) { q.sim = 130; q.st = Stance::Lauf; q.move = {0, 6, 0}; } s.figs.push_back(q); } frame(s, .62f, .78f, .10f); return s; } // Ruhe, Gegenwind, Verbeugung, Lauf
	if (name.rfind("braue", 0) == 0) { for (int b : {1, 2, 3, 4, 5, 6}) { Fig q = head(who); q.hair = 2; q.brow = b; q.yaw = b % 2 ? 0.f : .6f; s.figs.push_back(q); } frame(s, .24f, .21f, .02f); return s; } // alle Brauen nah
	if (name.rfind("alle", 0) == 0) { for (int id : {2, 3, 6, 8, 10, 13}) { Fig q = head(who); q.hair = id; q.yaw = .5f; s.figs.push_back(q); } frame(s, .46f, .70f); return s; }
	s.figs.clear(); return s;
}
void place(const Fig& q, const Xf& world, std::vector<std::pair<std::shared_ptr<const SkinMesh>, std::pair<std::vector<Xf>, BodyFx>>>& out) {
	BodyLook l = q.l; hairSkin(q.hair, q.beard, q.brow, q.col, l); const auto f = bodyFit(l); std::vector<Xf> pose = bodyStance(*f, q.st, q.face, world * Xf{q.at, qYaw(q.yaw)}); BodyFx fx; bodyFx(l, q.face, fx); out.push_back({bodyMesh(l), {pose, fx}});
	if (const auto m = hairMesh(q.hair, q.beard, q.brow, *f, uint32_t(l.key()))) { std::vector<Xf> hp; hairRest(*m, pose, hp);
		if (q.sim > 0) { HairSim hs; HairAir air; air.wind = world.dir(q.wind); for (int k = 0; k <= q.sim; ++k) { const std::vector<Xf> at = bodyStance(*f, q.st, q.face, world * Xf{q.at - q.move * (float(q.sim - k) / 60), qYaw(q.yaw)}); hs.tick(*m, at, 1 / 60.f, air, hp); } }
		out.push_back({m, {hp, hairFx(q.col)}}); }
}
bool load(const char* path) { std::vector<uint8_t> d; if (FILE* f = fopen(path, "rb")) { fseek(f, 0, SEEK_END); const long n = ftell(f); fseek(f, 0, SEEK_SET); d.resize(size_t(std::max(0l, n))); if (fread(d.data(), 1, d.size(), f) != d.size()) d.clear(); fclose(f); } return loadBody(d.data(), d.size()); }
} // namespace

int main(int argc, char** argv) {
	if (argc < 5) { printf("aether_haare zahlen|roh|bild <koerper.bin> <ziel> <szene> ...\n"); return 1; } const std::string mode = argv[1]; if (!load(argv[2])) { printf("Koerperdatei %s laesst sich nicht lesen\n", argv[2]); return 1; }
	for (int i = 4; i < argc; ++i) if (scene(argv[i]).figs.empty()) { printf("Unbekannt: %s. Szenen: f<Frisur>_a|b, bart_a|b, alle_a|b\n", argv[i]); return 1; }
	if (mode == "zahlen") {
		for (int i = 4; i < argc; ++i) { const Scene sc = scene(argv[i]); std::map<int, bool> seen; for (const Fig& q : sc.figs) { if (seen[q.hair * 100 + q.beard]) continue; seen[q.hair * 100 + q.beard] = true; BodyLook l = q.l; l.seed += 4711; const auto f = bodyFit(l); const auto t0 = std::chrono::steady_clock::now(); const auto m = hairMesh(q.hair, q.beard, q.brow, *f, uint32_t(l.key())); const auto t1 = std::chrono::steady_clock::now();
			if (!m) { printf("%s Frisur %d Bart %d: kein Netz\n", argv[i], q.hair, q.beard); continue; } printf("%s Frisur %d (%s) Bart %d: Dreiecke %zu/%zu/%zu, Ecken %zu, Teile %zu, Knochen %zu, Bau %.1f ms, Fehler: %s\n", argv[i], q.hair, hairDefs()[size_t(q.hair)].id, q.beard, m->triangles(0), m->triangles(1), m->triangles(2), m->lod[0].v.size(), m->lod[0].parts.size(), m->bones.size(), std::chrono::duration<double, std::milli>(t1 - t0).count(), m->fault() ? m->fault() : "keiner"); } }
		return 0; }
	if (mode == "roh") {
		const Scene sc = scene(argv[4]); Geo g; for (const Fig& q : sc.figs) { std::vector<std::pair<std::shared_ptr<const SkinMesh>, std::pair<std::vector<Xf>, BodyFx>>> parts; place(q, {}, parts); for (size_t k = 0; k < parts.size(); ++k) { if (const char* e = parts[k].first->fault()) printf("FEHLER im Netz: %s\n", e); if (k == 0) skinTo(*parts[k].first, parts[k].second.first, 0, {}, g); else hairGeo(*parts[k].first, parts[k].second.first, q.col, std::getenv("STUFE") ? atoi(std::getenv("STUFE")) : 0, {}, g); } }
		FILE* f = fopen(argv[3], "wb"); if (!f) return 1; fwrite("ROH1", 1, 4, f); const float cam[7] = {sc.from.x, sc.from.y, sc.from.z, sc.to.x, sc.to.y, sc.to.z, sc.fov}; fwrite(cam, 4, 7, f);
		for (size_t m = 0; m < size_t(Mat::Count); ++m) { const Mesh& q = g.m[m]; if (q.empty()) continue; const uint32_t h[3] = {uint32_t(m), uint32_t(q.v.size()), uint32_t(q.i.size())}; fwrite(h, 4, 3, f); for (const Vertex& v : q.v) { const float d[10] = {v.p.x, v.p.y, v.p.z, v.n.x, v.n.y, v.n.z, v.c.r, v.c.g, v.c.b, v.c.a}; fwrite(d, 4, 10, f); } fwrite(q.i.data(), 4, q.i.size(), f); }
		fclose(f); printf("%s: %zu Figuren, %zu Dreiecke, %d x %d\n", argv[4], sc.figs.size(), g.triangles(), sc.w, sc.h); return 0;
	}
	auto g = std::make_unique<Game>(); auto s = std::make_unique<Show>(); Options o; g->init(false); g->addPlayer("a", "A"); s->init(*g); g->peaceful = true; g->hour = 15.2f; g->hoursPerSec = 0; g->wet = 0; g->weather = Weather::Clear; g->weatherT = 1e6f; g->rain = g->cloud = 0;
	float fx0 = -144, fy0 = -30; float turn = .55f; if (const char* e = std::getenv("ORT")) sscanf(e, "%f,%f,%f", &fx0, &fy0, &turn); if (const char* e = std::getenv("STUNDE")) g->hour = float(atof(e)); // ORT=x,y,Drehung zur Sonne
	const V3 c{fx0, fy0, g->world.terrain.height(fx0, fy0)}; const V3 sun = g->sunDir(); const float face = yawOf(sun) + turn; const Xf world{c, qYaw(face)}; // Gesichter ins Licht, die Sonne etwas von der Seite
	Mover& mv = g->players[0].m; mv.teleport(c + rot(world.q, V3{-38, 14, 0}) + V3{0, 0, .3f}, 0); const float dt = 1 / 60.f; for (int i = 0; i < 6; ++i) mv.tick(dt, {}, g->env()); mv.events.clear(); s->cam.reset(mv); CamInput ci;
	for (int i = 0; i < 40; ++i) { Player& P = g->players[0]; P.aim = s->cam.aimDir(); P.eye = s->cam.out.p; g->events.clear(); g->tick(dt); s->tick(*g, 0, dt, ci, o); }
	printf("ORT %.2f,%.2f,%.2f\n", double(c.x), double(c.y), double(c.z)); Frame f;
	for (int i = 4; i < argc; ++i) {
		const Scene sc = scene(argv[i]); CamState cam = s->cam.out; cam.p = world.at(sc.from); cam.q = lookQuat(world.at(sc.to) - cam.p); cam.fov = 2 * std::atan(std::tan(rad(sc.fov) * .5f) * 16 / 9) * 180 / kPi; // die Szenen nennen den Winkel in der Hoehe, die Kamera will ihn in der Breite eines Bildes 16:9
		for (int pass = 0; pass < 3; ++pass) { s->closeUp(*g, 0, cam.p); s->cam.out = cam; s->stageTick(*g, 0, 0, o); uint32_t key = 0x4c000000u;
			for (const Fig& q : sc.figs) { Fig p = q; p.at.z += g->world.terrain.height(world.at(q.at).x, world.at(q.at).y) - c.z; std::vector<std::pair<std::shared_ptr<const SkinMesh>, std::pair<std::vector<Xf>, BodyFx>>> parts; place(p, world, parts); for (auto& e : parts) s->stg.body(e.first, e.second.first, e.second.second, ++key); }
			f.build(*g, *s, 0, o, 0, float(sc.w), float(sc.h)); }
		std::vector<uint8_t> b; writeFrame(f, s->stg, std::string("{\"name\":\"h_") + argv[i] + "\"}", b); const std::string p = std::string(argv[3]) + "/h_" + argv[i] + ".aef"; if (FILE* q = fopen(p.c_str(), "wb")) { fwrite(b.data(), 1, b.size(), q); fclose(q); }
		printf("%s: %zu Figuren, %zu Bytes, %d x %d\n", p.c_str(), sc.figs.size(), b.size(), sc.w, sc.h);
	}
	return 0;
}
