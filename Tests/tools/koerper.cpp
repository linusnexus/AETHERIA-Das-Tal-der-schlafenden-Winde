// Pruefbilder des Menschenkoerpers.
//   aether_koerper roh <koerper.bin> <ziel.bin> <szene>      ein Netz je Szene fuer schnelle Skizzen (nur zum Pruefen), STUFE=1|2 fuer die ferneren Stufen
//   aether_koerper zahlen <koerper.bin> - <szene>         Groessen, Zeiten, Zustand je Figur
//   aether_koerper bild <koerper.bin> <ordner> <szene> ...   je Szene <ordner>/k_<szene>.aef fuer den Zeichner im Browser:
//       node Tools/Preview/probe.mjs "bild/probe.html?platz=<ORT>&teil=alle&guete=mittel" bild.png '{"datei":"out/aef/k_<szene>.aef","w":1600,"h":900}'
#include "Aether/Body.h"
#include "Aether/Frame.h"
#include "shot.h"
#include <algorithm>
#include <chrono>
#include <functional>
#include <map>
#include <memory>
using namespace aether;

namespace {
struct Fig { BodyLook l; Stance st = Stance::Stand; Face face; V3 at; float yaw = 0; uint32_t hide = 0; };
struct Scene { std::vector<Fig> figs; V3 from{4, 0, 1.2f}, to{0, 0, 1}; float fov = 30; int w = 1600, h = 900; };
using S8 = Shape8;
BodyLook folk(int v, float sex, std::function<void(BodyLook&)> more = {}) { BodyLook l = volkLook(v, sex, uint32_t(7 + v * 3 + (sex > 0 ? 1 : 0))); l.crop = 1; if (more) more(l); return l; }
void row(Scene& s, std::vector<Fig> f, float step, float /*dist*/, float height = 1.0f, float fov = 30, float tall = 2.1f, float margin = .5f) { // nebeneinander entlang y, Blick nach +x zur Kamera; der Abstand ergibt sich aus Breite und Hoehe
	const float w = step * float(f.size() - 1); for (size_t k = 0; k < f.size(); ++k) { f[k].at += V3{0, -w * .5f + step * float(k), 0}; s.figs.push_back(f[k]); }
	const float t = std::tan(rad(fov) * .5f), dist = std::max((w * .5f + margin) / (t * float(s.w) / float(s.h)), tall * .5f / t); s.from = {dist, 0, height + dist * .03f}; s.to = {0, 0, height}; s.fov = fov;
}
Face mien(const char* n) {
	Face f; const std::string s = n;
	if (s == "laecheln") { f.smile = .8f; f.squint = .25f; } else if (s == "lachen") { f.smile = 1; f.open = .45f; f.squint = .5f; f.teeth = .5f; } else if (s == "zorn") { f.anger = 1; f.teeth = .35f; f.brow = -.4f; }
	else if (s == "staunen") { f.brow = 1; f.open = .55f; f.round = .2f; } else if (s == "sorge") { f.worry = 1; f.smile = -.6f; } else if (s == "blinzeln") { f.blinkL = f.blinkR = 1; f.smile = .2f; }
	else if (s == "reden") { f.open = .35f; f.round = .7f; } else if (s == "blick") { f.lookYaw = .45f; f.lookPitch = .25f; f.brow = .3f; } else if (s == "schmerz") { f.squint = 1; f.teeth = 1; f.anger = .5f; f.open = .2f; }
	return f;
}
std::map<std::string, std::function<Scene()>> scenes() {
	std::map<std::string, std::function<Scene()>> S;
	S["leib"] = [] { Scene s; std::vector<Fig> f; for (int m = 0; m < 2; ++m) for (float yaw : {0.f, 1.5708f, 3.1416f}) { Fig q; q.l = folk(0, m ? 1.f : -1.f); q.yaw = yaw; f.push_back(q); } row(s, f, .85f, 8.6f, .92f, 26); return s; };
	S["ruhe"] = [] { Scene s; std::vector<Fig> f; for (int m = 0; m < 2; ++m) for (float yaw : {0.f, 1.5708f, 3.1416f}) { Fig q; q.l = folk(0, m ? 1.f : -1.f); q.yaw = yaw; q.st = Stance::Ruhe; f.push_back(q); } row(s, f, 1.25f, 9.6f, .92f, 30); return s; };
	S["voelker"] = [] { Scene s; std::vector<Fig> f; for (int v = 0; v < 4; ++v) for (int m = 0; m < 2; ++m) { Fig q; q.l = folk(v, m ? 1.f : -1.f, [&](BodyLook& l) { if (v == 1) { l.paint = .8f; l.paintKind = 1; } if (v == 3 && m) l.stubble = .7f; }); q.yaw = m ? -.25f : .25f; f.push_back(q); } row(s, f, .8f, 9.4f, .95f, 30); return s; };
	auto builds = [](int part) { return [=] { Scene s; std::vector<Fig> f; auto add = [&](float sex, std::function<void(BodyLook&)> m) { Fig q; q.l = folk(0, sex, m); q.yaw = f.size() % 2 ? -.2f : .2f; f.push_back(q); };
		if (part == 0) { add(-1, {}); add(1, {}); add(-1, [](BodyLook& l) { l[S8::Alter] = 1; l.hair = hex(0xb9b6ae); }); add(1, [](BodyLook& l) { l[S8::Alter] = 1; l.hair = hex(0xb9b6ae); l.stubble = .6f; }); add(1, [](BodyLook& l) { l.kid = 1; }); }
		else { add(1, [](BodyLook& l) { l[S8::Muskeln] = 1; l[S8::Schultern] = .5f; }); add(-1, [](BodyLook& l) { l[S8::Muskeln] = .9f; }); add(1, [](BodyLook& l) { l[S8::Gewicht] = 1; l[S8::Bauch] = .5f; }); add(-1, [](BodyLook& l) { l[S8::Gewicht] = 1; }); add(-1, [](BodyLook& l) { l[S8::Gewicht] = -1; l[S8::Groesse] = .8f; }); }
		row(s, f, .86f, 0, .92f, 26); return s; }; };
	S["bau1"] = builds(0); S["bau2"] = builds(1);
	S["zufall"] = [] { Scene s; std::vector<Fig> f; for (int k = 0; k < 10; ++k) { Fig q; q.l = bodyDice(k % 4, uint32_t(100 + k * 13)); q.yaw = (k % 2 ? -.2f : .2f); f.push_back(q); } row(s, f, .8f, 11.0f, .95f, 30); return s; };
	auto stances = [](int a, int b) { return [=] { Scene s; std::vector<Fig> f; for (int k = a; k < b; ++k) { Fig q; q.l = folk(k % 2 ? 0 : 3, k % 2 ? -1.f : 1.f); q.st = Stance(k); q.yaw = .45f; if (Stance(k) == Stance::Hieb) q.face = mien("zorn"); if (Stance(k) == Stance::Lauf) q.face = mien("reden"); f.push_back(q); } row(s, f, 1.25f, 9.8f, .9f, 30); return s; }; };
	S["haltung1"] = stances(1, 7); S["haltung2"] = stances(7, 12);
	auto strip = [](Scene& s, std::vector<Fig> f) { // Koepfe nebeneinander wie auf einem Gruppenbild: abwechselnd vorn und hinten, Augen auf einer Hoehe, breites Bild
		s.w = 1600; s.h = 470; for (size_t k = 0; k < f.size(); ++k) f[k].at.x = k % 2 ? -.16f : .0f; row(s, f, .31f, 0, 1.58f, 14, .40f, .16f); for (Fig& q : s.figs) q.at.z = 1.6f - bodyFit(q.l)->eye[0].z; s.to.z = 1.585f; s.from.z = 1.61f; };
	auto heads = [strip](float yaw) { return [=] { Scene s; std::vector<Fig> f; for (int v = 0; v < 4; ++v) { Fig q; q.l = folk(v, v % 2 ? 1.f : -1.f, [&](BodyLook& l) { if (v == 1) { l.paint = .8f; l.paintKind = 2; } if (v == 0) l.freckle = .7f; if (v == 3) { l.stubble = .7f; l.scar = 1; } }); q.yaw = yaw; f.push_back(q); }
		for (int v = 0; v < 2; ++v) { Fig q; q.l = folk(v ? 2 : 0, v ? 1.f : -1.f, [&](BodyLook& l) { if (v) l.stubble = .4f; else { l[S8::Alter] = .9f; l.hair = hex(0xb9b6ae); l.paint = .7f; l.paintKind = 0; } }); q.yaw = yaw; f.push_back(q); } strip(s, f); return s; }; };
	S["gesicht"] = heads(0); S["gesicht2"] = heads(.7f); S["gesicht3"] = heads(1.5708f);
	auto miens = [strip](int part) { return [=] { Scene s; std::vector<Fig> f; const char* names[10] = {"ruhe", "laecheln", "lachen", "zorn", "staunen", "sorge", "blinzeln", "reden", "blick", "schmerz"}; for (int k = 0; k < 5; ++k) { Fig q; q.l = folk(part ? 3 : 0, part ? 1.f : -1.f, [&](BodyLook& l) { l.freckle = part ? 0 : .4f; l.stubble = part ? .5f : 0; }); q.face = mien(names[part * 5 + k]); q.yaw = k % 2 ? .25f : -.15f; f.push_back(q); }
		strip(s, f); return s; }; };
	S["mimik1"] = miens(0); S["mimik2"] = miens(1);
	auto pair = [](int which) { return [=] { Scene s; Fig q, m; if (which == 0) { q.l = folk(0, -1, [](BodyLook& l) { l.freckle = .5f; }); q.face = mien("laecheln"); m.l = folk(3, 1, [](BodyLook& l) { l.stubble = .8f; l.scar = 1; l[S8::Alter] = .5f; }); }
		else { q.l = folk(1, -1, [](BodyLook& l) { l.paint = .85f; l.paintKind = 1; }); m.l = folk(2, 1, [](BodyLook& l) { l.stubble = .3f; l.paint = .8f; l.paintKind = 3; }); m.face = mien("blick"); }
		q.yaw = .35f; q.at = {0, -.20f, 0}; m.at = {0, .20f, 0}; m.yaw = -.35f; s.figs = {q, m}; for (Fig& g : s.figs) g.at.z = 1.6f - bodyFit(g.l)->eye[0].z; s.from = {1.45f, 0, 1.60f}; s.to = {0, 0, 1.585f}; s.fov = 22; return s; }; };
	S["kopf"] = pair(0); S["kopf2"] = pair(1);
	S["hand"] = [] { Scene s; Fig q; q.l = folk(0, 1); q.st = Stance::Ruhe; s.figs.push_back(q); const auto f = bodyFit(q.l); const V3 h = f->bone(BodyBone::HandL).p; s.to = h + V3{0, -.05f, -.05f}; s.from = s.to + V3{.62f, -.25f, .3f}; s.fov = 24; return s; };
	auto neu = [](float yaw, float sexA, float sexB) { return [=] { Scene s; std::vector<Fig> f; for (int v = 4; v < int(Volk::Count); ++v) for (float sex : {sexA, sexB}) { Fig q; q.l = folk(v, sex, [&](BodyLook& l) { l.paint = sex < 0 ? .85f : 0; l.paintKind = uint8_t(v); if (v == 5 && sex > 0) { l.scar = 1; l.scarKind = 4; } }); q.yaw = yaw + (sex > 0 ? -.2f : .2f); f.push_back(q); } row(s, f, .92f, 0, 1.0f, 26); return s; }; };
	S["neu"] = neu(0, -1, 1); S["neu2"] = neu(1.5708f, -1, 1); S["neu3"] = neu(3.1416f, -.35f, .35f);
	auto kopf3 = [strip](float yaw, int a) { return [=] { Scene s; std::vector<Fig> f; for (int v = a; v < a + 3; ++v) for (float sex : {-1.f, 1.f}) { const int w = v % int(Volk::Count); Fig q; q.l = folk(w, sex, [&](BodyLook& l) { if (w >= 4) { l.paint = sex < 0 ? .9f : 0; l.paintKind = uint8_t(w); } if (w == 5 && sex > 0) { l.scar = 1; l.scarKind = 4; } }); q.yaw = yaw; if (yaw == 0 && sex > 0 && w == 5) q.face = mien("lachen"); f.push_back(q); } strip(s, f); return s; }; };
	S["neukopf"] = kopf3(0, 4); S["neukopf2"] = kopf3(.7f, 4); S["neukopf3"] = kopf3(1.5708f, 4); S["altkopf"] = kopf3(.7f, 0);
	S["gang"] = [] { Scene s; std::vector<Fig> f; for (int k = 0; k < 6; ++k) { Fig q; q.l = folk(0, -1); q.st = k % 2 ? Stance::Schritt : Stance::Stand; q.yaw = 1.2f; f.push_back(q); } row(s, f, 1.0f, 8.6f, .92f, 30); return s; };
	return S;
}
void place(const Fig& q, const Xf& world, std::shared_ptr<const SkinMesh>& mesh, std::vector<Xf>& pose, BodyFx& fx) {
	mesh = bodyMesh(q.l, q.hide); const auto f = bodyFit(q.l); pose = bodyStance(*f, q.st, q.face, world * Xf{q.at, qYaw(q.yaw)}); bodyFx(q.l, q.face, fx); // die Figuren schauen zur Kamera bei +x
}
bool load(const char* path) { std::vector<uint8_t> d; if (FILE* f = fopen(path, "rb")) { fseek(f, 0, SEEK_END); const long n = ftell(f); fseek(f, 0, SEEK_SET); d.resize(size_t(std::max(0l, n))); if (fread(d.data(), 1, d.size(), f) != d.size()) d.clear(); fclose(f); } return loadBody(d.data(), d.size()); }
} // namespace

int main(int argc, char** argv) {
	if (argc < 5) { printf("aether_koerper roh|bild <koerper.bin> <ziel> <szene> ...\n"); return 1; } const std::string mode = argv[1]; if (!load(argv[2])) { printf("Koerperdatei %s laesst sich nicht lesen\n", argv[2]); return 1; }
	auto S = scenes(); for (int i = 4; i < argc; ++i) if (!S.count(argv[i])) { printf("Unbekannt: %s. Szenen:", argv[i]); for (auto& e : S) printf(" %s", e.first.c_str()); printf("\n"); return 1; }
	if (mode == "karte") { // Gesichtskarte gegen die wahre Lage: Merkpunkte mit Karte (mm) und Abstand zum Auge (mm)
		const BodyLook l = volkLook(0, -1); const auto f = bodyFit(l); const auto m = bodyMesh(l); const SkinLod& L = m->lod[0]; const SkinPart& part = L.parts[0]; auto show = [&](const char* nm, V3 p) { uint32_t best = 0; float d = 1e9f; for (uint32_t k = part.first; k < part.first + part.count; ++k) { const float e = len2(L.v[L.i[k]].p - p); if (e < d) { d = e; best = L.i[k]; } }
			const SkinVertex& q = L.v[best]; printf("%-10s Karte %7.1f %7.1f   Lage vorn %6.1f seit %6.1f hoch %6.1f (zum linken Auge)\n", nm, double(q.u) * 1000, double(q.v) * 1000, double(q.p.x - f->eye[0].x) * 1000, double(q.p.y - f->eye[0].y) * 1000, double(q.p.z - f->eye[0].z) * 1000); };
		show("Lid oben", f->lidEdge[0][0]); show("Lid unten", f->lidEdge[0][1]); show("Brauen", f->brow); show("Nase", f->nose); show("Mund", f->mouth); show("Kinn", f->chin); show("Scheitel", f->crown); show("Ohr", f->ear[0]);
		for (float h : {.008f, .012f, .016f, .020f, .026f}) show("ueber Auge", f->eye[0] + V3{.02f, 0, h}); return 0; }
	if (mode == "dehnung") { // die am staerksten gedehnten Hautkanten je Figur der Szene: wo die Haut in einer Haltung reisst
		const Scene sc = S[argv[4]](); const BodySkin& K = bodySkin(); for (const Fig& q : sc.figs) { const auto f = bodyFit(q.l); const std::vector<SkinBone> rig = bodyRig(*f); const std::vector<Xf> pose = bodyStance(*f, q.st, q.face); std::vector<Xf> m(rig.size()); for (size_t b = 0; b < rig.size(); ++b) { const Quat qi = rig[b].rest.q.inv(); m[b] = pose[b] * Xf{rot(qi, -rig[b].rest.p), qi}; }
			std::vector<V3> s(f->p.size()); for (size_t k = 0; k < s.size(); ++k) { V3 p{}; for (size_t j = 0; j < 4; ++j) p += m[K.bone[k][j]].at(f->p[k]) * K.weight[k][j]; s[k] = p; }
			std::vector<std::pair<float, std::pair<uint32_t, uint32_t>>> e; for (size_t t = 0; t + 2 < K.tri.size(); t += 3) for (size_t c = 0; c < 3; ++c) { const uint32_t a = K.tri[t + c], b = K.tri[t + (c + 1) % 3]; const float r = dist(f->p[a], f->p[b]); if (r > .004f && a < b) e.push_back({dist(s[a], s[b]) / r, {a, b}}); } std::sort(e.rbegin(), e.rend());
			printf("%s: Schulter %.3f %.3f %.3f, Ellbogen %.3f %.3f %.3f (links)\n", stanceName(q.st), double(pose[size_t(BodyBone::UpperArmL)].p.x), double(pose[size_t(BodyBone::UpperArmL)].p.y), double(pose[size_t(BodyBone::UpperArmL)].p.z), double(pose[size_t(BodyBone::LowerArmL)].p.x), double(pose[size_t(BodyBone::LowerArmL)].p.y), double(pose[size_t(BodyBone::LowerArmL)].p.z)); for (size_t k = 0; k < 8 && k < e.size(); ++k) { const uint32_t a = e[k].second.first, b = e[k].second.second; printf("  %.1f-fach  Zone %d/%d  Ruhe (%.3f %.3f %.3f) %.1f mm  Knochen %s %.2f %s %.2f | %s %.2f %s %.2f\n", double(e[k].first), int(K.zone[a]), int(K.zone[b]), double(f->p[a].x), double(f->p[a].y), double(f->p[a].z), double(dist(f->p[a], f->p[b])) * 1000,
				bodyBoneName(K.bone[a][0]), double(K.weight[a][0]), bodyBoneName(K.bone[a][1]), double(K.weight[a][1]), bodyBoneName(K.bone[b][0]), double(K.weight[b][0]), bodyBoneName(K.bone[b][1]), double(K.weight[b][1])); } }
		return 0; }
	if (mode == "zahlen") { // Groessen, Zeiten und Zustand je Szene
		const Scene sc = S[argv[4]](); for (const Fig& q : sc.figs) { BodyLook l = q.l; l.seed += 977; const auto t0 = std::chrono::steady_clock::now(); const auto f = bodyFit(l); const auto t1 = std::chrono::steady_clock::now(); const auto m = bodyMesh(l, q.hide); const auto t2 = std::chrono::steady_clock::now();
			BodyFx fx; bodyFx(l, q.face, fx); size_t hair = 0, lip = 0, all = 0; for (const SkinPart& part : m->lod[0].parts) if (part.look == 0) for (uint32_t k = part.first; k < part.first + part.count; ++k) { const float a = m->lod[0].v[m->lod[0].i[k]].c.a; ++all; hair += a > .9f; lip += a < .1f; }
			printf("Groesse %.3f m, mischen %.2f ms, Netz %.2f ms, Ecken %zu/%zu/%zu, Dreiecke %zu/%zu/%zu, Haar %zu Lippe %zu von %zu, arg %.0f %.0f %.0f, Fehler: %s\n", double(f->height), std::chrono::duration<double, std::milli>(t1 - t0).count(), std::chrono::duration<double, std::milli>(t2 - t1).count(),
				m->lod[0].v.size(), m->lod[1].v.size(), m->lod[2].v.size(), m->triangles(0), m->triangles(1), m->triangles(2), hair, lip, all, double(fx.arg[0]), double(fx.arg[1]), double(fx.arg[2]), m->fault() ? m->fault() : "keiner"); }
		return 0; }
	if (mode == "roh") {
		const Scene sc = S[argv[4]](); Geo g; const int stage = std::getenv("STUFE") ? atoi(std::getenv("STUFE")) : 0; for (const Fig& q : sc.figs) { std::shared_ptr<const SkinMesh> m; std::vector<Xf> pose; BodyFx fx; place(q, {}, m, pose, fx); if (const char* e = m->fault()) printf("FEHLER im Netz: %s\n", e); skinTo(*m, pose, stage, {}, g); }
		FILE* f = fopen(argv[3], "wb"); if (!f) return 1; fwrite("ROH1", 1, 4, f); const float cam[7] = {sc.from.x, sc.from.y, sc.from.z, sc.to.x, sc.to.y, sc.to.z, sc.fov}; fwrite(cam, 4, 7, f);
		for (size_t m = 0; m < size_t(Mat::Count); ++m) { const Mesh& q = g.m[m]; if (q.empty()) continue; const uint32_t h[3] = {uint32_t(m), uint32_t(q.v.size()), uint32_t(q.i.size())}; fwrite(h, 4, 3, f); for (const Vertex& v : q.v) { const float d[10] = {v.p.x, v.p.y, v.p.z, v.n.x, v.n.y, v.n.z, v.c.r, v.c.g, v.c.b, v.c.a}; fwrite(d, 4, 10, f); } fwrite(q.i.data(), 4, q.i.size(), f); }
		fclose(f); printf("%s: %zu Figuren, %zu Dreiecke\n", argv[4], sc.figs.size(), g.triangles()); return 0;
	}
	auto g = std::make_unique<Game>(); auto s = std::make_unique<Show>(); Options o; g->init(false); g->addPlayer("a", "A"); s->init(*g); g->peaceful = true; g->hour = 15.2f; g->hoursPerSec = 0; g->wet = 0; g->weather = Weather::Clear; g->weatherT = 1e6f; g->rain = g->cloud = 0;
	float fx0 = -144, fy0 = -30; float turn = .55f; if (const char* e = std::getenv("ORT")) sscanf(e, "%f,%f,%f", &fx0, &fy0, &turn); if (const char* e = std::getenv("STUNDE")) g->hour = float(atof(e)); // ORT=x,y,Drehung zur Sonne
	const V3 c{fx0, fy0, g->world.terrain.height(fx0, fy0)}; const V3 sun = g->sunDir(); const float face = yawOf(sun) + turn; const Xf world{c, qYaw(face)}; // Gesichter ins Licht, die Sonne etwas von der Seite
	Mover& mv = g->players[0].m; mv.teleport(c + rot(world.q, V3{-38, 14, 0}) + V3{0, 0, .3f}, 0); const float dt = 1 / 60.f; for (int i = 0; i < 6; ++i) mv.tick(dt, {}, g->env()); mv.events.clear(); s->cam.reset(mv); CamInput ci;
	for (int i = 0; i < 40; ++i) { Player& P = g->players[0]; P.aim = s->cam.aimDir(); P.eye = s->cam.out.p; g->events.clear(); g->tick(dt); s->tick(*g, 0, dt, ci, o); }
	printf("ORT %.2f,%.2f,%.2f\n", double(c.x), double(c.y), double(c.z)); Frame f;
	for (int i = 4; i < argc; ++i) {
		const Scene sc = S[argv[i]](); CamState cam = s->cam.out; cam.p = world.at(sc.from); cam.q = lookQuat(world.at(sc.to) - cam.p); cam.fov = 2 * std::atan(std::tan(rad(sc.fov) * .5f) * 16 / 9) * 180 / kPi; // die Szenen nennen den Winkel in der Hoehe, die Kamera will ihn in der Breite eines Bildes 16:9, auch wenn das Bild breiter ist s->staged = true;
		for (int pass = 0; pass < 3; ++pass) { s->closeUp(*g, 0, cam.p); s->cam.out = cam; s->stageTick(*g, 0, 0, o); uint32_t key = 0x4b000000u;
			for (const Fig& q : sc.figs) { std::shared_ptr<const SkinMesh> m; std::vector<Xf> pose; BodyFx fx; Fig p = q; p.at.z += g->world.terrain.height(world.at(q.at).x, world.at(q.at).y) - c.z; place(p, world, m, pose, fx); s->stg.body(m, pose, fx, ++key); }
			f.build(*g, *s, 0, o, 0, float(sc.w), float(sc.h)); }
		std::vector<uint8_t> b; writeFrame(f, s->stg, std::string("{\"name\":\"k_") + argv[i] + "\"}", b); const std::string p = std::string(argv[3]) + "/k_" + argv[i] + ".aef"; if (FILE* q = fopen(p.c_str(), "wb")) { fwrite(b.data(), 1, b.size(), q); fclose(q); }
		printf("%s: %zu Figuren, %zu Bytes, %d x %d\n", p.c_str(), sc.figs.size(), b.size(), sc.w, sc.h);
	}
	return 0;
}
