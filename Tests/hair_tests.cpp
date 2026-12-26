// Haar, Bart und Brauen auf dem Menschenkoerper: Auswahl, Netz in drei Stufen, Sitz auf der Kopfhaut, Farben, Ruhelage.
#include "Aether/Hair.h"
#include "test.h"
#include <cmath>
#include <set>

using namespace aether;
namespace {
const std::vector<uint8_t>& file() {
	static std::vector<uint8_t> b; if (b.empty()) { const std::string p = std::string(kRootDir) + "/Source/AetheriaCore/Data/koerper.bin"; if (FILE* f = fopen(p.c_str(), "rb")) { fseek(f, 0, SEEK_END); const long n = ftell(f); fseek(f, 0, SEEK_SET); b.resize(size_t(std::max(0l, n))); if (fread(b.data(), 1, b.size(), f) != b.size()) b.clear(); fclose(f); } }
	return b;
}
bool ready() { if (!bodyReady()) loadBody(file().data(), file().size()); return bodyReady(); }
BodyLook someone(int k) { return k == 0 ? volkLook(0, -1) : k == 1 ? volkLook(0, 1) : k == 2 ? volkLook(2, 1) : bodyDice(k % 4, uint32_t(40 + k)); }
float along(const SkinVertex& v) { return (v.v - std::floor(v.v)) / .98f; }
float signedGap(const BodyFit& f, V3 p, SkinSpot* at = nullptr) { const SkinSpot s = skinNear(f, p, zoneBit(Zone::Kopf) | zoneBit(Zone::Hals) | zoneBit(Zone::Brust)); if (at) *at = s; if (!s.ok()) return 1; return dot(p - s.p, s.n) < 0 ? -s.d : s.d; }
}

TEST(hr_defs, "Haar: mindestens 16 Frisuren und 8 Baerte mit eindeutigen Kennungen, Farbtoene fuer jedes Volk") {
	CHECK(hairDefs().size() >= 17 && beardDefs().size() >= 9 && browDefs().size() >= 2, "%zu Frisuren, %zu Baerte, %zu Brauen", hairDefs().size(), beardDefs().size(), browDefs().size());
	for (const auto* d : {&hairDefs(), &beardDefs(), &browDefs()}) { std::set<std::string> ids; for (const HairDef& h : *d) { CHECK(h.id && h.name && *h.id && *h.name, "Eintrag ohne Namen"); CHECK(ids.insert(h.id).second, "Kennung %s doppelt", h.id); CHECK(hairIndex(*d, h.id) >= 0, "%s nicht gefunden", h.id); } CHECK(hairIndex(*d, "gibtsnicht") == -1, "erfundene Kennung gefunden"); }
	CHECK(std::string(hairDefs()[0].id) == "kahl" && std::string(beardDefs()[0].id) == "ohne", "0 ist nicht kahl");
	for (int v = 0; v < 4; ++v) { int n = 0; for (const HairTone& t : hairTones()) n += (t.folk >> v) & 1; CHECK(n >= 6, "Volk %d hat nur %d Farbtoene", v, n); }
}
TEST(hr_mesh, "Haar: jede Frisur und jeder Bart ergibt ein heiles Netz in drei Stufen, nah 6000 bis 14000 Dreiecke, die Stufen werden kleiner") {
	CHECK(ready(), "die Koerperdatei laedt nicht"); if (!ready()) return;
	for (int who = 0; who < 2; ++who) { const BodyLook l = someone(who); const auto f = bodyFit(l);
		CHECK(!hairMesh(0, 0, 0, *f, uint32_t(l.key())), "kahl ohne Bart und Brauen hat ein Netz");
		for (int s = 2; s < int(hairDefs().size()); ++s) { const auto m = hairMesh(s, 0, 0, *f, uint32_t(l.key())); CHECK(m != nullptr, "Frisur %s fehlt", hairDefs()[size_t(s)].id); if (!m) continue;
			CHECK(!m->fault(), "Frisur %s: %s", hairDefs()[size_t(s)].id, m->fault()); CHECK(m->skin == "haar" && m->lod.size() == 3 && m->body == kRigBones && int(m->bones.size()) >= kRigBones, "Frisur %s: Aufbau", hairDefs()[size_t(s)].id);
			CHECK(m->triangles(0) >= 6000 && m->triangles(0) <= 14000, "Frisur %s: %zu Dreiecke nah", hairDefs()[size_t(s)].id, m->triangles(0)); CHECK(m->triangles(1) * 10 <= m->triangles(0) * 6 && m->triangles(2) <= 2600 && m->triangles(2) > 100, "Frisur %s: Stufen %zu, %zu, %zu", hairDefs()[size_t(s)].id, m->triangles(0), m->triangles(1), m->triangles(2)); }
		for (int b = 2; b < int(beardDefs().size()); ++b) { const auto m = hairMesh(0, b, 0, *f, uint32_t(l.key())); CHECK(m != nullptr, "Bart %s fehlt", beardDefs()[size_t(b)].id); if (!m) continue; CHECK(!m->fault(), "Bart %s: %s", beardDefs()[size_t(b)].id, m->fault()); CHECK(m->triangles(0) >= 300 && m->triangles(0) <= 7000 && m->triangles(2) < m->triangles(0), "Bart %s: %zu Dreiecke", beardDefs()[size_t(b)].id, m->triangles(0)); }
	}
}
TEST(hr_root, "Haar: jede Straehne setzt hoechstens 6 mm von der Kopfhaut an, nichts dringt ins Gesicht") {
	CHECK(ready(), "die Koerperdatei laedt nicht"); if (!ready()) return; const BodySkin& S = bodySkin();
	for (int who = 0; who < 3; ++who) { const BodyLook l = someone(who); const auto f = bodyFit(l);
		for (int s = 2; s < int(hairDefs().size()); ++s) { const auto m = hairMesh(s, 0, 0, *f, uint32_t(l.key())); if (!m) continue; const SkinLod& L = m->lod[0]; float far = 0, deep = 0; int roots = 0, off = 0;
			for (const SkinPart& part : L.parts) { if (part.look != 0) continue; std::set<uint32_t> seen; for (uint32_t i = part.first; i < part.first + part.count; ++i) { const uint32_t id = L.i[i]; if (!seen.insert(id).second) continue; const SkinVertex& v = L.v[id]; SkinSpot at; const float g = signedGap(*f, v.p, &at);
				if (v.b[0] == uint8_t(BodyBone::Head) && v.w[0] > .999f && along(v) < .001f && std::fabs(v.u - std::floor(v.u) - .5f) < .1f) { ++roots; far = std::max(far, std::fabs(g)); if (at.ok() && S.scalp[at.a] * at.u + S.scalp[at.b] * at.v + S.scalp[at.c] * at.w < .2f) ++off; } // Mitte des Ansatzes
				if (at.ok() && S.zone[at.a] == Zone::Kopf && at.p.x > f->eye[0].x - .02f && at.p.z < f->brow.z + .02f && at.p.z > f->chin.z) deep = std::min(deep, g); } }
			CHECK(roots > 20, "Frisur %s: nur %d Ansaetze", hairDefs()[size_t(s)].id, roots); CHECK(far < .006f, "Frisur %s auf Kopf %d: Ansatz %.1f mm von der Haut", hairDefs()[size_t(s)].id, who, double(far) * 1000); CHECK(off * 20 <= roots, "Frisur %s auf Kopf %d: %d von %d Ansaetzen neben der Kopfhaut", hairDefs()[size_t(s)].id, who, off, roots);
			CHECK(deep > -.0025f, "Frisur %s auf Kopf %d: %.1f mm tief im Gesicht", hairDefs()[size_t(s)].id, who, double(-deep) * 1000); }
		for (int b = 2; b < int(beardDefs().size()); ++b) { const auto m = hairMesh(0, b, 0, *f, uint32_t(l.key())); if (!m) continue; const SkinLod& L = m->lod[0]; float far = 0, deep = 0; int roots = 0;
			for (const SkinPart& part : L.parts) { if (part.look != 0) continue; for (uint32_t i = part.first; i < part.first + part.count; ++i) { const SkinVertex& v = L.v[L.i[i]]; const float g = signedGap(*f, v.p); deep = std::min(deep, g); if (along(v) < .001f && std::fabs(v.u - std::floor(v.u) - .5f) < .1f) { ++roots; far = std::max(far, std::fabs(g)); } } }
			CHECK(roots > 10 && far < .004f, "Bart %s: %d Ansaetze, %.1f mm von der Haut", beardDefs()[size_t(b)].id, roots, double(far) * 1000); CHECK(deep > -.003f, "Bart %s: %.1f mm tief in der Haut", beardDefs()[size_t(b)].id, double(-deep) * 1000); }
	}
}
TEST(hr_rest, "Haar: in Ruhelage liegt das Netz, wo es gebaut wurde, in jeder Haltung bleibt es heil und am Kopf") {
	CHECK(ready(), "die Koerperdatei laedt nicht"); if (!ready()) return; const BodyLook l = someone(0); const auto f = bodyFit(l);
	for (int s : {2, 10, 13}) { const auto m = hairMesh(s, 4, 1, *f, uint32_t(l.key())); CHECK(m != nullptr, "Frisur %d fehlt", s); if (!m) continue;
		std::vector<Xf> body, pose; bodyPose(*f, {}, body); CHECK(body.size() == size_t(kRigBones), "bodyPose liefert %zu Lagen", body.size()); const std::vector<SkinBone> rig = bodyRig(*f); for (size_t b = 0; b < body.size() && b < rig.size(); ++b) body[b] = rig[b].rest;
		hairRest(*m, body, pose); CHECK(pose.size() == m->bones.size(), "hairRest: %zu Lagen fuer %zu Knochen", pose.size(), m->bones.size());
		Geo g; skinTo(*m, pose, 0, {}, g); size_t n = 0; float worst = 0; for (const Mesh& q : g.m) n += q.v.size(); CHECK(n == m->lod[0].v.size(), "skinTo: %zu von %zu Ecken", n, m->lod[0].v.size());
		{ V3 ca, cb, lo{9, 9, 9}, hi{-9, -9, -9}, lo2 = lo, hi2 = hi; for (const Mesh& q : g.m) for (const Vertex& v : q.v) { ca += v.p; lo = vmin(lo, v.p); hi = vmax(hi, v.p); } for (const SkinVertex& v : m->lod[0].v) { cb += v.p; lo2 = vmin(lo2, v.p); hi2 = vmax(hi2, v.p); }
			CHECK(n > 0 && dist(ca * (1 / float(n)), cb * (1 / float(n))) < 1e-4f && dist(lo, lo2) < 1e-4f && dist(hi, hi2) < 1e-4f, "Frisur %d: in Ruhelage verschoben", s); }
		for (Stance st : {Stance::Stand, Stance::Lauf, Stance::Hocke, Stance::Verbeugen}) { const std::vector<Xf> at = bodyStance(*f, st); hairRest(*m, at, pose); Geo h; hairGeo(*m, pose, {}, 0, {}, h); const V3 head = at[size_t(BodyBone::Head)].p; for (const Mesh& q : h.m) for (const Vertex& v : q.v) { CHECK(std::isfinite(v.p.x + v.p.y + v.p.z), "keine Zahl in Haltung %s", stanceName(st)); worst = std::max(worst, dist(v.p, head)); } }
		CHECK(worst < (s == 2 ? .30f : .85f), "Frisur %d: Haar %.2f m vom Kopf entfernt", s, double(worst)); }
}
TEST(hr_keep, "Haar: gleiche Wahl gibt dasselbe Netz, ein anderer Koerper ein anderes, Farbe und Hautmalerei passen zur Wahl") {
	CHECK(ready(), "die Koerperdatei laedt nicht"); if (!ready()) return; const BodyLook a = someone(0), b = someone(1); const auto fa = bodyFit(a), fb = bodyFit(b);
	const auto m1 = hairMesh(3, 2, 1, *fa, 11), m2 = hairMesh(3, 2, 1, *fa, 11), m3 = hairMesh(3, 2, 1, *fb, 12), m4 = hairMesh(6, 2, 1, *fa, 11); CHECK(m1 && m1 == m2, "gleiche Wahl, anderes Netz"); CHECK(m3 && m3 != m1 && m4 && m4 != m1, "andere Wahl, gleiches Netz");
	if (m1 && m3) { float d = 0; const size_t n = std::min(m1->lod[0].v.size(), m3->lod[0].v.size()); for (size_t k = 0; k < n; k += 97) d = std::max(d, dist(m1->lod[0].v[k].p, m3->lod[0].v[k].p)); CHECK(d > .01f, "Frau und Mann tragen dasselbe Netz"); }
	const HairColor c = hairTones()[2].c; const BodyFx fx = hairFx(c); for (float x : fx.arg) CHECK(x >= 0 && x < 16777216.f && x == std::floor(x), "Zustand %.1f ist keine ganze Zahl unter 2^24", double(x));
	auto un = [](float q, int sh) { const float v = float((uint32_t(q) >> sh) & 255) / 255; return v * v; }; CHECK(std::fabs(un(fx.arg[0], 16) - c.root.r) < .01f && std::fabs(un(fx.arg[1], 8) - c.tip.g) < .01f && std::fabs(un(fx.arg[2], 0) - c.streak.b) < .01f, "Farben kommen nicht heil an");
	BodyFx hit; hit.flash = .7f; hit.wet = .4f; const BodyFx fy = hairFx(c, hit); CHECK(fy.flash == .7f && fy.wet == .4f, "Zustand des Koerpers geht verloren");
	BodyLook l = a; hairSkin(0, 0, 0, c, l); CHECK(l.crop == 0 && l.stubble == 0 && l.browInk == 0, "kahl malt Haar"); hairSkin(1, 1, 1, c, l); CHECK(l.crop > .5f && l.stubble > .5f && l.browInk == 1, "Stoppeln fehlen"); hairSkin(13, 2, 1, c, l); CHECK(l.crop == 1 && l.stubble == 0, "unter der Frisur fehlt das geschorene Haar, oder der Schnauz malt Bartschatten");
	CHECK(std::fabs(l.hair.r - c.root.r) < .01f, "Haarfarbe der Haut passt nicht zum Ansatz");
}
TEST(hr_time, "Haar: eine Frisur bauen dauert unter 60 ms") {
	CHECK(ready(), "die Koerperdatei laedt nicht"); if (!ready()) return; BodyLook l = someone(5); const auto f = bodyFit(l); double worst = 0;
	for (int s : {2, 6, 10, 13}) { const double t0 = cpuSeconds(); const auto m = hairMesh(s, 4, 1, *f, 900u + uint32_t(s)); const double t = cpuSeconds() - t0; worst = std::max(worst, t); CHECK(m != nullptr, "Frisur %d fehlt", s); }
	CHECK(worst < .060 * kSlow, "%.1f ms", worst * 1000);
}
