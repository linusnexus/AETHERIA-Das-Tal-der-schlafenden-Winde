// Pruefbilder fuer die Kleidung auf dem Menschenkoerper, mit Haar.
//   aether_kleid zahlen <koerper.bin> -                     Dreiecke je Stufe, Bauzeit, Takt der Ketten
//   aether_kleid bild <koerper.bin> <ordner> <szene> ...    je Szene <ordner>/w_<szene>.aef fuer den Zeichner im Browser (wie aether_haare)
// Szenen: held, heldin, nah, nah2, volk, volk2, lauf, sprung, wind, stuecke1, stuecke2, tracht1 bis tracht4 (je zwei Gebiete)
#include "Aether/Frame.h"
#include "Aether/Hair.h"
#include "Aether/Wear.h"
#include "shot.h"
#include <algorithm>
#include <chrono>
#include <functional>
#include <memory>
using namespace aether;

namespace {
struct Fig { BodyLook l; std::vector<Wearing> wear; Stance st = Stance::Stand; int hair = 3, beard = 0; HairColor col; V3 at; float yaw = 0; int gang = 0 /* 1 Lauf, 2 Sprung */; float zeit = 0 /* s im Gang */; V3 wind; };
struct Scene { std::vector<Fig> figs; V3 from{4, 0, 1.2f}, to{0, 0, 1}; float fov = 14; int w = 1440, h = 760; };
struct Stueck { std::shared_ptr<const SkinMesh> m; std::vector<Xf> pose; BodyFx fx; };
HairColor tone(const char* id) { for (const HairTone& t : hairTones()) if (std::string(id) == t.id) return t.c; return {}; }
void frame(Scene& s, float step, float tall, float low = -.06f) { s.fov = 6; const float w = step * float(s.figs.size()); for (size_t k = 0; k < s.figs.size(); ++k) s.figs[k].at += V3{0, -w * .5f + step * (float(k) + .5f), 0}; s.h = int(float(s.w) * tall / w + .5f) & ~1; const float mid = low + tall * .5f, dist = tall * .5f / std::tan(rad(s.fov) * .5f); s.from = {dist, 0, mid + dist * .05f}; s.to = {0, 0, mid}; }
Fig held(float yaw, bool mann = true) { Fig q; q.l = volkLook(0, mann ? 1.f : -1.f, 7); q.wear = playerWear(0); q.hair = mann ? 3 : 8; q.col = tone("dunkelbraun"); q.yaw = yaw; return q; }
Wearing an(const char* id, uint32_t main = 0, uint32_t second = 0, Motif m = Motif::Count, uint8_t cut = 0) { Wearing w; w.id = id; w.a = wearDef(id)->base; if (main) w.a.main = hex(main); if (second) w.a.second = hex(second); w.a.motif = m; w.a.cut = cut; w.a.seed = 5; return w; }
Fig person(int k) {
	Fig q; auto body = [&](int volk, float sex, uint32_t seed, int hair, const char* col) { q.l = volkLook(volk, sex, seed); q.hair = hair; q.col = tone(col); }; using S8 = Shape8;
	switch (k) {
	case 0: body(0, -1, 21, 10, "braun"); q.wear = npcWear(1); break;                                                                  // Wirtin im Rock mit Schuerze
	case 1: body(0, 1, 33, 2, "grau"); q.l[S8::Gewicht] = .75f; q.l[S8::Bauch] = .5f; q.l[S8::Alter] = .7f; q.beard = 4; q.wear = {an("kittel", 0x6f7a58, 0xe6d9b8), an("pluderhose", 0x5a5148), an("wickelschuhe"), an("guertel"), an("strohhut")}; break; // Bauer
	case 2: body(1, -1, 9, 13, "blond"); q.wear = {an("hemd", 0xe8e2d2), an("hose", 0x4b4a5a), an("stiefel"), an("robe", 0x48557a, 0xcdb37a), an("schaerpe", 0xb98a45)}; break; // Heldin: Kundige
	case 3: body(2, 1, 14, 6, "schwarz"); q.l[S8::Muskeln] = .7f; q.beard = 2; q.wear = {an("hemd", 0xd8cdb4), an("hose", 0x4a433e), an("stiefel"), an("wams", 0x6b4a34, 0x3c2c22, Motif::Count, 1), an("guertel", 0, 0, Motif::Count, 1), an("umhang.lang", 0x4f5d52, 0xcdbb92), an("handschuhe")}; break; // Held: Krieger
	case 4: body(3, -1, 17, 4, "rot"); q.l[S8::Groesse] = -.5f; q.wear = {an("pullover", 0x5a6d84, 0xe9dfc6), an("hose", 0x5b4a3c), an("stiefel"), an("guertel"), an("tasche"), an("wollmuetze")}; break; // Heldin: Spaeherin
	default: body(0, 1, 41, 5, "blond"); q.l[S8::Groesse] = .5f; q.l[S8::Gewicht] = -.5f; q.wear = {an("hemd", 0xcfd3c4), an("hose", 0x5a5a4a), an("wickelschuhe"), an("wams", 0x7c6a3e, 0x54412c), an("schaerpe", 0x7d3f2c), an("schal", 0x4f7d78)}; break; }
	return q;
}
Scene scene(const std::string& n) {
	Scene s; if (n == "held") { for (float yaw : {.35f, 1.5708f, 2.75f, 3.9f}) s.figs.push_back(held(yaw)); frame(s, .98f, 2.02f); }
	if (n == "heldin") { for (float yaw : {.0f, .8f, 3.1416f}) s.figs.push_back(held(yaw, false)); frame(s, .98f, 1.95f); }
	if (n == "nah") { s.figs = {held(.45f), held(3.6f)}; frame(s, .80f, .92f, .92f); }
	if (n == "nah2") { s.figs = {held(.5f), person(2), person(3)}; s.figs[1].yaw = .4f; s.figs[2].yaw = -.4f; frame(s, .72f, .95f, -.03f); }
	if (n == "volk") { for (int k = 0; k < 4; ++k) { s.figs.push_back(person(k)); s.figs.back().yaw = k % 2 ? -.35f : .35f; } frame(s, 1.0f, 2.08f); }
	if (n == "volk2") { for (int k : {4, 5, 0, 3}) { s.figs.push_back(person(k)); s.figs.back().yaw = s.figs.size() > 2 ? 2.7f : .4f; } frame(s, 1.0f, 2.08f); }
	if (n == "lauf") { for (int k = 0; k < 6; ++k) { Fig q = held(1.5708f); q.gang = 1; q.zeit = 1.4f + float(k) * .11f; s.figs.push_back(q); } s.w = 1800; frame(s, 1.45f, 2.05f); }
	if (n == "sprung") { for (int k = 0; k < 6; ++k) { Fig q = held(1.2f); q.gang = 2; q.zeit = std::array<float, 6>{.32f, .52f, .74f, 1.f, 1.24f, 1.47f}[size_t(k)]; s.figs.push_back(q); } s.w = 1800; frame(s, 1.25f, 2.95f); }
	if (n.rfind("tracht", 0) == 0 && n.size() == 7) { const int ab = (n[6] - '1') * 2; for (int k = 0; k < 4 && ab >= 0 && ab < 8; ++k) { Fig q = person(k % 2 ? 5 : 0); const int volk = std::array<int, 8>{1, 0, 2, 3, 1, 0, 2, 3}[size_t(ab + k / 2)]; q.l = volkLook(volk, k % 2 ? 1.f : -1.f, uint32_t(50 + ab * 3 + k)); q.beard = k % 2 ? ab / 2 + 1 : 0; q.wear = regionWear(ab + k / 2, k % 2, uint32_t(3 + ab + k)); q.yaw = k % 2 ? -.3f : .3f; s.figs.push_back(q); } frame(s, 1.0f, 2.08f); } // je zwei Gebiete, Rock und Hose
	if (n.rfind("stuecke", 0) == 0 && n.size() == 8) { static const std::vector<std::vector<std::vector<Wearing>>> G{
		{{an("bluse"), an("rock.kurz"), an("fellstiefel"), an("stirnband"), an("pelzkragen")}, {an("hemd"), an("koller"), an("hose"), an("bergstiefel"), an("armriemen"), an("guertel.breit")}, {an("bluse", 0, 0, Motif::Count, 1), an("rock.lang", 0x5e6f52), an("weste", 0, 0, Motif::Count, 2), an("fellstiefel")}, {an("hemd"), an("mantel"), an("hose"), an("stiefel"), an("fingerlinge")}},
		{{an("hemd"), an("weste"), an("hose"), an("sandalen"), an("umhang.kurz")}, {an("pullover"), an("fischerjacke"), an("hose"), an("stiefel"), an("wollmuetze")}, {an("hemd"), an("hose"), an("robe"), an("sandalen"), an("schaerpe"), an("schulterumhang")}, {an("hemd"), an("hose"), an("weste", 0, 0, Motif::Count, 1), an("koller", 0, 0, Motif::Count, 2), an("bergstiefel")}}}; const size_t g = size_t(n[7] - '1'); if (g < G.size()) { for (int k = 0; k < 4; ++k) { Fig q = person(k); q.wear = G[g][size_t(k)]; q.yaw = std::array<float, 4>{.35f, -.35f, 2.7f, .1f}[size_t(k)]; if (g == 1) q.yaw = std::array<float, 4>{2.6f, .3f, -.3f, .4f}[size_t(k)]; s.figs.push_back(q); } frame(s, 1.0f, 2.08f); } }
	if (n == "wind") { for (int k : {2, 3, 0}) { s.figs.push_back(person(k)); s.figs.back().yaw = 1.9f; s.figs.back().wind = {0, -8, 0}; } s.figs.push_back(held(2.2f)); s.figs.back().wind = {0, -8, 0}; frame(s, 1.2f, 2.05f); }
	return s;
}
// ------------------------------------------------------------------ Gang nur fuer die Bilder: zwischen Haltungen gemischt
struct Glied { std::array<Quat, kBodyBones> q; V3 p; };
Glied glied(const BodyFit& f, const std::vector<SkinBone>& rig, Stance st, bool spiegel) {
	const std::vector<Xf> w = bodyStance(f, st); std::array<Quat, kBodyBones> d; for (size_t b = 0; b < size_t(kBodyBones); ++b) d[b] = (w[b].q * rig[b].rest.q.inv()).normalized();
	if (spiegel) { std::array<Quat, kBodyBones> o = d; for (size_t b = 0; b < size_t(kBodyBones); ++b) { size_t m = b; std::string n = rig[b].name; const size_t k = n.rfind("_l"), r = n.rfind("_r"); if (k != std::string::npos && k + 2 == n.size()) n.back() = 'r'; else if (r != std::string::npos && r + 2 == n.size()) n.back() = 'l'; for (size_t e = 0; e < size_t(kBodyBones); ++e) if (n == rig[e].name) m = e; const Quat q = o[m]; d[b].x = -q.x; d[b].y = q.y; d[b].z = -q.z; d[b].w = q.w; } }
	Glied g; for (size_t b = 0; b < size_t(kBodyBones); ++b) { const int p = rig[b].parent; g.q[b] = p < 0 ? d[b] : (d[size_t(p)].inv() * d[b]).normalized(); } g.p = w[0].p; if (spiegel) g.p.y = -g.p.y; return g;
}
std::vector<Xf> stelle(const std::vector<SkinBone>& rig, const Glied& a, const Glied& b, float t, const Xf& at) {
	std::vector<Xf> w(static_cast<size_t>(kBodyBones)); std::array<Quat, kBodyBones> d; for (size_t k = 0; k < w.size(); ++k) { const int p = rig[k].parent; const Quat l = slerp(a.q[k], b.q[k], t); d[k] = p < 0 ? l : (d[size_t(p)] * l).normalized(); const V3 o = p < 0 ? mix(a.p, b.p, t) : w[size_t(p)].p + rot(d[size_t(p)], rig[k].rest.p - rig[size_t(p)].rest.p); w[k] = {o, (d[k] * rig[k].rest.q).normalized()}; } for (Xf& e : w) e = at * e; return w;
}
std::vector<Xf> gang(const BodyFit& f, const std::vector<SkinBone>& rig, int art, float t, const Xf& at) {
	std::vector<Xf> w; if (art == 1) { static const float takt = .66f; const Glied a = glied(f, rig, Stance::Lauf, false), b = glied(f, rig, Stance::Lauf, true); const float ph = t / takt; w = stelle(rig, a, b, .5f - .5f * std::cos(ph * kTau), at * Xf{{t * 5.2f, 0, .05f * std::fabs(std::cos(ph * kTau))}, {}}); }
	else { const Glied s = glied(f, rig, Stance::Stand, false), h = glied(f, rig, Stance::Hocke, false), l = glied(f, rig, Stance::Lauf, false); const float a = t - .45f, dauer = .82f, z = a > 0 && a < dauer ? 4.03f * a - 4.905f * a * a : 0; // Hocke, Absprung, Flug, Landung
		const V3 weg{1.6f * clampf(a, 0, dauer), 0, z}; if (a < -.15f) w = stelle(rig, s, h, smooth(-.45f, -.15f, a) * .75f, at); else if (a < 0) w = stelle(rig, s, h, .75f * (1 - smooth(-.15f, 0, a)), at); else if (a < dauer) w = stelle(rig, s, l, smooth(0, .25f, a) * smooth(dauer, dauer - .2f, a) * .85f, at * Xf{weg, {}}); else w = stelle(rig, s, h, .8f * smooth(0, .20f, a - dauer) * smooth(.75f, .35f, a - dauer), at * Xf{weg, {}}); }
	if (art == 2) { float tief = 9, soll = 9; for (int e = 0; e < 2; ++e) for (BodyBone k : {BodyBone::FootL, BodyBone::BallL}) { const size_t i = size_t(onSide(k, e)); tief = std::min(tief, w[i].p.z - at.p.z - rig[i].rest.p.z); soll = 0; } const float a = t - .45f; if (a < 0 || a >= .82f || tief < soll) for (Xf& e : w) e.p.z -= tief; } // zwischen zwei Haltungen gemischt stimmt die Beinlaenge nicht: die Sohlen bestimmen die Hoehe
	return w;
}
void place(const Fig& q, const Xf& world, std::vector<Stueck>& out) {
	BodyLook l = q.l; bool hut = false; for (const Wearing& w : q.wear) hut = hut || w.id == "wollmuetze" || w.id == "strohhut"; HairColor hc = q.col; hairSkin(q.hair, q.beard, 1, hc, l); const auto f = bodyFit(l); const std::vector<SkinBone> rig = bodyRig(*f); const auto kleid = outfitMesh(q.wear, f); const auto haar = hairMesh(q.hair + (hut ? kUnderHelm : 0), q.beard, 1, *f, uint32_t(l.key()));
	Xf at = world * Xf{q.at, qYaw(q.yaw)}; if (q.gang) { const std::vector<Xf> e = gang(*f, rig, q.gang, q.zeit, {}); V3 d = e[0].p; d.z = 0; at = at * Xf{-d, {}}; } auto body = [&](float t) { std::vector<Xf> w = q.gang ? gang(*f, rig, q.gang, t, at) : bodyStance(*f, q.st, {}, at); if (kleid) wearClear(*kleid, w); bodyPose(*f, {}, w); return w; };
	std::vector<Xf> pose = body(q.zeit), kp, hp; WearSim ks; HairSim hs; HairAir air; air.wind = world.dir(q.wind); const int n = q.gang ? int(q.zeit * 60) : 110; const float floor = world.p.z + q.at.z; for (int k = 0; k <= n; ++k) { const std::vector<Xf> b = body(q.zeit - float(n - k) / 60); ks.tick(*kleid, b, air.wind, floor, k ? 1 / 60.f : 0, kp); if (haar) hs.tick(*haar, b, 1 / 60.f, air, hp); pose = b; }
	Stueck b; b.m = bodyMesh(l, kleid->hides); b.pose = pose; bodyFx(l, {}, b.fx); out.push_back(b); Stueck k; k.m = kleid; k.pose = kp; out.push_back(k); if (haar) { Stueck h; h.m = haar; h.pose = hp; h.fx = hairFx(hc); out.push_back(h); }
}
bool load(const char* path) { std::vector<uint8_t> d; if (FILE* f = fopen(path, "rb")) { fseek(f, 0, SEEK_END); const long n = ftell(f); fseek(f, 0, SEEK_SET); d.resize(size_t(std::max(0l, n))); if (fread(d.data(), 1, d.size(), f) != d.size()) d.clear(); fclose(f); } return loadBody(d.data(), d.size()); }
double ms(std::chrono::steady_clock::time_point a) { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count(); }
} // namespace

int main(int argc, char** argv) {
	if (argc < 4) { printf("aether_kleid zahlen|bild <koerper.bin> <ziel> <szene> ...\n"); return 1; } const std::string mode = argv[1]; if (!load(argv[2])) { printf("Koerperdatei %s laesst sich nicht lesen\n", argv[2]); return 1; }
	for (int i = 4; i < argc; ++i) if (scene(argv[i]).figs.empty()) { printf("Unbekannt: %s. Szenen: held, heldin, nah, nah2, volk, volk2, lauf, sprung, wind\n", argv[i]); return 1; }
	if (mode == "zahlen") {
		const auto f = bodyFit(volkLook(0, 1, 7)); wearMesh("guertel", wearDef("guertel")->base, f); for (const WearDef& d : wearDefs()) { const auto t = std::chrono::steady_clock::now(); const auto m = wearMesh(d.id, d.base, f); const double took = ms(t); if (m) printf("%-12s Dreiecke %5zu/%5zu/%5zu  Knochen %3zu  %5.1f ms  %s\n", d.id, m->triangles(0), m->triangles(1), m->triangles(2), m->bones.size(), took, m->fault() ? m->fault() : "gut"); else printf("%-12s allein nichts (braucht einen Rock)\n", d.id); }
		auto figur = [&](const char* n, const Fig& q) { BodyLook l = q.l; HairColor hc = q.col; hairSkin(q.hair, q.beard, 1, hc, l); const auto fit = bodyFit(l); bodyMesh(l, 0); std::vector<Wearing> w = q.wear; w[0].a.seed += 991; const auto t = std::chrono::steady_clock::now(); const auto m = outfitMesh(w, fit); const double took = ms(t); const auto b = bodyMesh(l, m->hides); const auto h = hairMesh(q.hair, q.beard, 1, *fit, uint32_t(l.key())); std::vector<Xf> kp; WearSim k; const std::vector<SkinBone> rig = bodyRig(*fit); std::vector<std::vector<Xf>> way; for (int i = 0; i < 240; ++i) way.push_back(gang(*fit, rig, 1, float(i) / 60, {})); const auto t2 = std::chrono::steady_clock::now(); for (const auto& p : way) k.tick(*m, p, {}, 0, 1 / 60.f, kp); const double takt = ms(t2) / 240;
			printf("%-10s nah: Haut %5zu + Kleid %5zu = %5zu, Haar %5zu   mittel: %5zu + %5zu, Haar %5zu   fern: %5zu + %4zu, Haar %4zu   Bau %5.1f ms, Ketten im Lauf %.3f ms\n", n, b->triangles(0), m->triangles(0), b->triangles(0) + m->triangles(0), h ? h->triangles(0) : 0, b->triangles(1), m->triangles(1), h ? h->triangles(1) : 0, b->triangles(2), m->triangles(2), h ? h->triangles(2) : 0, took, takt); };
		figur("Held", held(0)); figur("Heldin", held(0, false)); for (int k = 0; k < 6; ++k) { char n[16]; snprintf(n, sizeof n, "Person %d", k); figur(n, person(k)); } return 0;
	}
	auto g = std::make_unique<Game>(); auto s = std::make_unique<Show>(); Options o; g->init(false); g->addPlayer("a", "A"); s->init(*g); g->peaceful = true; g->hour = 15.2f; g->hoursPerSec = 0; g->wet = 0; g->weather = Weather::Clear; g->weatherT = 1e6f; g->rain = g->cloud = 0;
	float fx0 = -144, fy0 = -30; float turn = .55f; if (const char* e = std::getenv("ORT")) sscanf(e, "%f,%f,%f", &fx0, &fy0, &turn); else { float best = 9; const V2 um{fx0, fy0}; for (int i = -60; i <= 60; ++i) for (int j = -60; j <= 60; ++j) { const V2 o = um + V2{float(i), float(j)} * 3; float lo = 1e9f, hi = -1e9f; for (int a = -4; a <= 4; ++a) for (int d = -4; d <= 4; ++d) { const float z = g->world.terrain.height(o.x + float(a), o.y + float(d)); lo = std::min(lo, z); hi = std::max(hi, z); } if (lo > 4 && hi - lo > .001f && hi - lo < best) { /* nicht der leere Grund ausserhalb der Insel */ best = hi - lo; fx0 = o.x; fy0 = o.y; } } printf("Ebene %.2f m\n", double(best)); } // flacher Boden, sonst stecken Sohlen darin if (const char* e = std::getenv("STUNDE")) g->hour = float(atof(e)); // ORT=x,y,Drehung zur Sonne
	const V3 c{fx0, fy0, g->world.terrain.height(fx0, fy0)}; const V3 sun = g->sunDir(); const float face = yawOf(sun) + turn; const Xf world{c, qYaw(face)}; // Gesichter ins Licht, die Sonne etwas von der Seite
	Mover& mv = g->players[0].m; mv.teleport(c + rot(world.q, V3{-38, 14, 0}) + V3{0, 0, .3f}, 0); const float dt = 1 / 60.f; for (int i = 0; i < 6; ++i) mv.tick(dt, {}, g->env()); mv.events.clear(); s->cam.reset(mv); CamInput ci;
	for (int i = 0; i < 40; ++i) { Player& P = g->players[0]; P.aim = s->cam.aimDir(); P.eye = s->cam.out.p; g->events.clear(); g->tick(dt); s->tick(*g, 0, dt, ci, o); }
	printf("ORT %.2f,%.2f,%.2f\n", double(c.x), double(c.y), double(c.z)); Frame f;
	for (int i = 4; i < argc; ++i) {
		const Scene sc = scene(argv[i]); CamState cam = s->cam.out; cam.p = world.at(sc.from); cam.q = lookQuat(world.at(sc.to) - cam.p); cam.fov = 2 * std::atan(std::tan(rad(sc.fov) * .5f) * 16 / 9) * 180 / kPi; // die Szenen nennen den Winkel in der Hoehe, die Kamera will ihn in der Breite eines Bildes 16:9
		for (int pass = 0; pass < 3; ++pass) { s->closeUp(*g, 0, cam.p); s->cam.out = cam; s->stageTick(*g, 0, 0, o); uint32_t key = 0x4d000000u;
			for (const Fig& q : sc.figs) { Fig p = q; float boden = -1e9f; for (int a = -1; a <= 1; ++a) for (int d = -1; d <= 1; ++d) boden = std::max(boden, g->world.terrain.height(world.at(q.at).x + float(a) * .16f, world.at(q.at).y + float(d) * .16f)); p.at.z += boden - c.z; std::vector<Stueck> parts; place(p, world, parts); for (const Stueck& e : parts) s->stg.body(e.m, e.pose, e.fx, ++key); }
			f.build(*g, *s, 0, o, 0, float(sc.w), float(sc.h)); }
		std::vector<uint8_t> b; writeFrame(f, s->stg, std::string("{\"name\":\"w_") + argv[i] + "\"}", b); const std::string p = std::string(argv[3]) + "/w_" + argv[i] + ".aef"; if (FILE* q = fopen(p.c_str(), "wb")) { fwrite(b.data(), 1, b.size(), q); fclose(q); }
		printf("%s: %zu Figuren, %zu Bytes, %d x %d\n", p.c_str(), sc.figs.size(), b.size(), sc.w, sc.h);
	}
	return 0;
}
