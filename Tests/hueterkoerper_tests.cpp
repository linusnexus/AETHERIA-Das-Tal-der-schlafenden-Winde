// Das Muster aus Docs/Web-Aufbau.md, Abschnitt 5: uebersetzt, hat drei Stufen und haengt an den richtigen Knochen
#include "Aether/PeltSkin.h"
#include "test.h"
using namespace aether;

namespace {
std::shared_ptr<const SkinMesh> wurzelriese() {                     // einmal gebaut, danach nur noch Lagen
	static const auto M = [] {
		SkinMaker W("wurzelriese", "wurzelriese");                 // Kennung, Hautdatei haut/wurzelriese.glsl
		const int leib = W.bone("leib", -1, {{0, 0, 2}, {}}), arm = W.bone("arm.r", leib, {{0, 1, 3}, {}}), herz = W.bone("herz", leib, {{.7f, 0, 2.6f}, {}});
		for (int st = 0; st < 3; ++st) {                           // nah, mittel, fern
			W.stage(st == 0 ? 30.f : st == 1 ? 90.f : 1e9f); const int seg = st == 0 ? 40 : st == 1 ? 18 : 8;
			Geo g; { Kit k(g, {}, 7); k.collide = false; k.sphere(Mat::Bark, {0, 0, 2}, {.9f, .8f, 1.6f}, seg); }
			W.add(g, 1, [=](size_t, const Vertex&) { return onBone(leib); });
			Geo a; { Kit k(a, {}, 7); k.collide = false; k.path(Mat::Bark, {{0, .6f, 3}, {0, 1.1f, 3}, {.1f, 1.8f, 2.4f}, {.2f, 2.2f, 1.2f}}, .28f, seg / 2, {}, .16f); }
			W.add(a, 1, [=](size_t, const Vertex& q) { return twoBones(leib, arm, smooth(.7f, 1.3f, q.p.y)); }); // Schulter: weicher Uebergang
			Geo h; { Kit k(h, {}, 7); k.collide = false; k.sphere(Mat::Glow, {.7f, 0, 2.6f}, {.22f, .22f, .22f}, seg / 2); }
			W.add(h, 2, [=](size_t, const Vertex&) { return onBone(herz); });
		}
		return W.done(); }();
	return M;
}
void wurzelrieseZeichnen(Xf ort, float heben, float puls, float treffer, uint32_t key, Handed& out) { // je Bild
	BodyCall c; c.mesh = wurzelriese(); c.key = key; const Xf leib{ort.at({0, 0, 2}), ort.q};
	c.pose = {leib, {leib.at({0, 1, 1}), (leib.q * qRoll(heben)).normalized()}, {leib.at({.7f, 0, .6f}), leib.q}}; const float g = 1 + .1f * puls; c.scale = {{1, 1, 1}, {1, 1, 1}, {g, g, g}};
	c.f.arg[0] = puls; c.f.flash = treffer; c.f.rim = .5f; c.f.rimC = {.4f, .9f, .5f, 1}; out.body.push_back(std::move(c));
}
} // namespace

TEST(hueter_muster, "Hüter: Muster für einen neuen Körper ist heil und folgt seinen Knochen") {
	const auto M = wurzelriese(); CHECK(M->fault() == nullptr, "%s", M->fault() ? M->fault() : ""); CHECK(M->lod.size() == 3 && M->triangles(0) > M->triangles(1) && M->triangles(1) > M->triangles(2) && M->triangles(2) > 60, "Stufen"); CHECK(M->skin == "wurzelriese", "Haut");
	Handed h; wurzelrieseZeichnen({}, 0, 0, 0, 1, h); wurzelrieseZeichnen({{10, 0, 0}, {}}, -1.2f, 1, 0, 2, h); CHECK(h.body.size() == 2 && h.body[0].pose.size() == M->bones.size() && h.body[0].scale.size() == M->bones.size(), "Zahl der Lagen");
	const auto r = M->restPose(); for (size_t k = 0; k < r.size(); ++k) CHECK(dist(r[k].p, h.body[0].pose[k].p) < 1e-4f, "Knochen %zu", k); // Grundlage: Ort 0 ist die Ruhelage
	std::vector<Vertex> a, b; skinDual(*M, h.body[0].pose, 0, &h.body[0].scale, a); skinDual(*M, h.body[1].pose, 0, &h.body[1].scale, b); float arm = 0, leib = 0; for (size_t k = 0; k < a.size(); ++k) { const float d = dist(a[k].p + V3{10, 0, 0}, b[k].p); const SkinVertex& v = M->lod[0].v[k]; if (v.b[0] == 1 && v.w[0] > .99f) arm = std::max(arm, d); if (v.b[0] == 0 && v.w[0] > .99f) leib = std::max(leib, d); } CHECK(arm > 1.f, "Arm %.3f", double(arm)); CHECK(leib < 1e-3f, "Leib %.4f", double(leib));
}
