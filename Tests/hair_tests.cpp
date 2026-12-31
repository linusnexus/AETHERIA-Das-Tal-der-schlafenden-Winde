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
	for (int v = 0; v < int(Volk::Count); ++v) { int n = 0; for (const HairTone& t : hairTones()) n += (t.folk >> v) & 1; CHECK(n >= 6, "Volk %d hat nur %d Farbtoene", v, n); }
}
TEST(hr_mesh, "Haar: jede Frisur und jeder Bart ergibt ein heiles Netz in drei Stufen, nah 6000 bis 14000 Dreiecke, die Stufen werden kleiner") {
	CHECK(ready(), "die Koerperdatei laedt nicht"); if (!ready()) return;
	for (int who = 0; who < 2; ++who) { const BodyLook l = someone(who); const auto f = bodyFit(l);
		CHECK(!hairMesh(0, 0, 0, *f, uint32_t(l.key())), "kahl ohne Bart und Brauen hat ein Netz");
		for (int s = 2; s < int(hairDefs().size()); ++s) { const auto m = hairMesh(s, 0, 0, *f, uint32_t(l.key())); CHECK(m != nullptr, "Frisur %s fehlt", hairDefs()[size_t(s)].id); if (!m) continue;
			CHECK(!m->fault(), "Frisur %s: %s", hairDefs()[size_t(s)].id, m->fault()); CHECK(m->skin == "haar" && m->lod.size() == 3 && m->body == kRigBones && int(m->bones.size()) >= kRigBones, "Frisur %s: Aufbau", hairDefs()[size_t(s)].id);
			CHECK(m->triangles(0) >= 6000 && m->triangles(0) <= 14000, "Frisur %s: %zu Dreiecke nah", hairDefs()[size_t(s)].id, m->triangles(0)); CHECK(m->triangles(1) * 10 <= m->triangles(0) * 6 && m->triangles(2) <= 2600 && m->triangles(2) > 100, "Frisur %s: Stufen %zu, %zu, %zu", hairDefs()[size_t(s)].id, m->triangles(0), m->triangles(1), m->triangles(2)); }
		for (int b = 2; b < int(beardDefs().size()); ++b) { const auto m = hairMesh(0, b, 0, *f, uint32_t(l.key())); CHECK(m != nullptr, "Bart %s fehlt", beardDefs()[size_t(b)].id); if (!m) continue; CHECK(!m->fault(), "Bart %s: %s", beardDefs()[size_t(b)].id, m->fault()); CHECK(m->triangles(0) >= 300 && m->triangles(0) <= 9000 && m->triangles(2) < m->triangles(0), "Bart %s: %zu Dreiecke", beardDefs()[size_t(b)].id, m->triangles(0)); }
	}
}
TEST(hr_root, "Haar: jede Straehne setzt hoechstens 6 mm von der Kopfhaut an, nichts dringt ins Gesicht") {
	CHECK(ready(), "die Koerperdatei laedt nicht"); if (!ready()) return; const BodySkin& S = bodySkin();
	for (int who = 0; who < 3; ++who) { const BodyLook l = someone(who); const auto f = bodyFit(l);
		for (int s = 2; s < int(hairDefs().size()); ++s) { const auto m = hairMesh(s, 0, 0, *f, uint32_t(l.key())); if (!m) continue; const SkinLod& L = m->lod[0]; float far = 0, deep = 0; int roots = 0, off = 0, tubes = 0;
			for (const SkinPart& part : L.parts) { if (part.look == 6) { for (uint32_t i = part.first; i < part.first + part.count; ++i) tubes += along(L.v[L.i[i]]) < .001f; continue; } if (part.look != 0) continue; std::set<uint32_t> seen; for (uint32_t i = part.first; i < part.first + part.count; ++i) { const uint32_t id = L.i[i]; if (!seen.insert(id).second) continue; const SkinVertex& v = L.v[id]; SkinSpot at; const float g = signedGap(*f, v.p, &at);
				if (v.b[0] == uint8_t(BodyBone::Head) && v.w[0] > .999f && along(v) < .001f && std::fabs(v.u - std::floor(v.u) - .5f) < .1f) { ++roots; far = std::max(far, std::fabs(g)); if (at.ok() && S.scalp[at.a] * at.u + S.scalp[at.b] * at.v + S.scalp[at.c] * at.w < .2f) ++off; } // Mitte des Ansatzes
				if (at.ok() && S.zone[at.a] == Zone::Kopf && at.p.x > f->eye[0].x - .02f && at.p.z < f->brow.z + .02f && at.p.z > f->chin.z) deep = std::min(deep, g); } }
			CHECK(roots + tubes > 10, "Frisur %s: nur %d Ansaetze", hairDefs()[size_t(s)].id, roots + tubes); CHECK(far < .006f, "Frisur %s auf Kopf %d: Ansatz %.1f mm von der Haut", hairDefs()[size_t(s)].id, who, double(far) * 1000); CHECK(off * 20 <= roots, "Frisur %s auf Kopf %d: %d von %d Ansaetzen neben der Kopfhaut", hairDefs()[size_t(s)].id, who, off, roots);
			CHECK(deep > -.0025f, "Frisur %s auf Kopf %d: %.1f mm tief im Gesicht", hairDefs()[size_t(s)].id, who, double(-deep) * 1000); }
		for (int b = 2; b < int(beardDefs().size()); ++b) { const auto m = hairMesh(0, b, 0, *f, uint32_t(l.key())); if (!m) continue; const SkinLod& L = m->lod[0]; float far = 0, deep = 0; int roots = 0;
			for (const SkinPart& part : L.parts) { if (part.look != 0) continue; for (uint32_t i = part.first; i < part.first + part.count; ++i) { const SkinVertex& v = L.v[L.i[i]]; bool chained = false; for (int q = 0; q < 4; ++q) chained = chained || (v.w[q] > 0 && v.b[q] >= m->body); if (chained) continue; const float g = signedGap(*f, v.p); deep = std::min(deep, g); if (along(v) < .001f && std::fabs(v.u - std::floor(v.u) - .5f) < .1f) { ++roots; far = std::max(far, std::fabs(g)); } } }
			CHECK(roots > 10 && far < .004f, "Bart %s: %d Ansaetze, %.1f mm von der Haut", beardDefs()[size_t(b)].id, roots, double(far) * 1000); CHECK(deep > -.003f, "Bart %s: %.1f mm tief in der Haut", beardDefs()[size_t(b)].id, double(-deep) * 1000); }
	}
}
TEST(hr_brow, "Haar: jede Braue ist ein kleines heiles Netz dicht ueber der Haut zwischen Auge und Stirn, die Formen unterscheiden sich") {
	CHECK(ready(), "die Koerperdatei laedt nicht"); if (!ready()) return; std::set<size_t> sizes;
	for (int who = 0; who < 2; ++who) { const BodyLook l = someone(who); const auto f = bodyFit(l); for (int b = 1; b < int(browDefs().size()); ++b) { const auto m = hairMesh(0, 0, b, *f, uint32_t(l.key())); CHECK(m != nullptr, "Braue %s fehlt", browDefs()[size_t(b)].id); if (!m) continue;
		CHECK(!m->fault(), "Braue %s: %s", browDefs()[size_t(b)].id, m->fault()); CHECK(m->triangles(0) >= 80 && m->triangles(0) <= 3000, "Braue %s: %zu Dreiecke", browDefs()[size_t(b)].id, m->triangles(0)); if (who == 0) sizes.insert(m->triangles(0));
		float far = 0, deep = 0, lo = 9, hi = -9; int left = 0, right = 0; for (const SkinVertex& v : m->lod[0].v) { const float g = signedGap(*f, v.p); far = std::max(far, g); deep = std::min(deep, g); lo = std::min(lo, v.p.z); hi = std::max(hi, v.p.z); (v.p.y < 0 ? left : right)++; }
		CHECK(far < .008f && deep > -.002f, "Braue %s: %.1f mm ueber, %.1f mm unter der Haut", browDefs()[size_t(b)].id, double(far) * 1000, double(-deep) * 1000); CHECK(lo > f->eye[0].z - .004f && hi < f->brow.z + .035f, "Braue %s liegt nicht ueber dem Auge: %.3f bis %.3f", browDefs()[size_t(b)].id, double(lo), double(hi)); CHECK(left > 20 && right > 20, "Braue %s: nur eine Seite", browDefs()[size_t(b)].id); } }
	CHECK(sizes.size() >= 4, "nur %zu verschiedene Brauen", sizes.size());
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
TEST(hr_move, "Haar: Ketten haengen in Ruhe, wo sie gebaut wurden, weichen Kopf und Ruecken aus, folgen Wind und Lauf und bleiben gleich lang") {
	CHECK(ready(), "die Koerperdatei laedt nicht"); if (!ready()) return; const BodyLook l = someone(0); const auto f = bodyFit(l);
	for (int s : {10, 11, 12, 13, 14, 17, 18}) { const auto m = hairMesh(s, 0, 0, *f, uint32_t(l.key())); CHECK(m != nullptr, "Frisur %d fehlt", s); if (!m) continue; const char* id = hairDefs()[size_t(s)].id;
		CHECK(!m->chain.empty() && m->chain.size() <= 14 && m->bones.size() > size_t(m->body) && m->bones.size() <= 250, "Frisur %s: %zu Ketten, %zu Knochen", id, m->chain.size(), m->bones.size()); CHECK(!m->block.empty(), "Frisur %s ohne Hindernisse", id);
		size_t bound = 0; for (const SkinVertex& v : m->lod[0].v) for (int q = 0; q < 4; ++q) if (v.w[q] > .5f && v.b[q] >= m->body) { ++bound; break; } CHECK(bound * 20 > m->lod[0].v.size(), "Frisur %s: nur %zu von %zu Ecken haengen an Ketten", id, bound, m->lod[0].v.size());
		for (const HairChain& c : m->chain) { CHECK(c.count >= 1 && c.first >= m->body && size_t(c.first + c.count) <= m->bones.size() && c.bone >= 0 && c.bone < m->body, "Frisur %s: Kette ausserhalb", id); for (int j = 0; j < c.count; ++j) CHECK(m->bones[size_t(c.first + j)].parent == (j ? c.first + j - 1 : c.bone), "Frisur %s: Elternknochen", id); }
		auto lengths = [&](const HairSim& hs, float& worst) { size_t o = 0; for (const HairChain& c : m->chain) { for (int j = 1; j <= c.count; ++j) { const V3 a = j - 1 < c.count ? m->bones[size_t(c.first + j - 1)].rest.p : c.tip, b = j < c.count ? m->bones[size_t(c.first + j)].rest.p : c.tip; worst = std::max(worst, std::fabs(dist(hs.nodes()[o + size_t(j)], hs.nodes()[o + size_t(j) - 1]) - dist(a, b))); } o += size_t(c.count) + 1; } };
		std::vector<Xf> pose, rigid; const std::vector<Xf> stand = bodyStance(*f, Stance::Stand); HairSim hs; for (int k = 0; k < 240; ++k) hs.tick(*m, stand, 1 / 60.f, {}, pose); hairRest(*m, stand, rigid);
		float off = 0, stretch = 0; for (size_t b = size_t(m->body); b < m->bones.size(); ++b) { CHECK(std::isfinite(pose[b].p.x + pose[b].p.y + pose[b].p.z + pose[b].q.w), "Frisur %s: keine Zahl", id); off = std::max(off, dist(pose[b].p, rigid[b].p)); } lengths(hs, stretch);
		CHECK(off < .05f, "Frisur %s: in Ruhe %.1f cm neben der gebauten Lage", id, double(off) * 100); CHECK(stretch < .002f, "Frisur %s: Glied um %.1f mm gedehnt", id, double(stretch) * 1000);
		HairAir wind; wind.wind = {0, 9, 0}; HairSim hw; std::vector<Xf> blown; for (int k = 0; k < 150; ++k) hw.tick(*m, stand, 1 / 60.f, wind, blown); float drift = 0; for (size_t b = size_t(m->body); b < m->bones.size(); ++b) drift = std::max(drift, blown[b].p.y - pose[b].p.y); CHECK(drift > .02f, "Frisur %s: Wind bewegt das Haar nur %.1f cm", id, double(drift) * 100);
		HairSim hb; std::vector<Xf> bowed; const std::vector<Xf> bow = bodyStance(*f, Stance::Verbeugen); for (int k = 0; k < 200; ++k) hb.tick(*m, k < 20 ? stand : bow, 1 / 60.f, {}, bowed); float deep = 1, far = 0; stretch = 0; lengths(hb, stretch);
		for (const V3& p : hb.nodes()) { CHECK(std::isfinite(p.x + p.y + p.z), "Frisur %s: keine Zahl in der Verbeugung", id); far = std::max(far, dist(p, bow[size_t(BodyBone::Head)].p)); for (const HairBlock& k : m->block) { const SkinBone& r = m->bones[size_t(k.bone)]; const Xf& x = bow[size_t(k.bone)]; const Quat qi = r.rest.q.inv(); const V3 a = x.at(rot(qi, k.a - r.rest.p)), b = x.at(rot(qi, k.b - r.rest.p)), d = b - a; const float t = clampf(dot(p - a, d) / std::max(1e-9f, dot(d, d)), 0, 1); deep = std::min(deep, dist(p, a + d * t) - k.r); } }
		CHECK(deep > -.045f, "Frisur %s: Haar steckt in der Verbeugung %.1f cm im Koerper", id, double(-deep) * 100); CHECK(far < .9f && stretch < .004f, "Frisur %s: in der Verbeugung %.2f m vom Kopf, %.1f mm gedehnt", id, double(far), double(stretch) * 1000);
		HairSim hr; std::vector<Xf> a1, a2; hr.tick(*m, stand, 1 / 60.f, {}, a1); HairAir calm; calm.reduced = true; hr.tick(*m, bow, 1 / 60.f, calm, a2); hairRest(*m, bow, rigid); float dif = 0; for (size_t b = 0; b < rigid.size(); ++b) dif = std::max(dif, dist(a2[b].p, rigid[b].p)); CHECK(dif < 1e-5f, "Frisur %s: sparsam ist nicht starr", id);
	}
	const auto still = hairMesh(2, 0, 0, *f, uint32_t(l.key())); CHECK(still && still->chain.empty() && int(still->bones.size()) == still->body, "kurzes Haar hat Ketten");
}
TEST(hr_calm, "Haar: im Stand kommen die Ketten zur Ruhe und kosten nichts mehr, nichts zittert, bei Lauf, Sprung und Drehung dringt nichts in den Kopf") {
	CHECK(ready(), "die Koerperdatei laedt nicht"); if (!ready()) return; const BodyLook l = someone(0); const auto f = bodyFit(l); const size_t H = size_t(BodyBone::Head);
	for (int s : {10, 11, 12, 13, 14, 17, 18}) for (int b : {0, 5}) { if (b && s != 10) continue; const auto m = hairMesh(s, b, 0, *f, uint32_t(l.key())); CHECK(m != nullptr, "Frisur %d fehlt", s); if (!m) continue; const char* id = hairDefs()[size_t(s)].id;
		for (Stance st : {Stance::Stand, Stance::Verbeugen}) { HairSim hs; std::vector<Xf> pose; const std::vector<Xf> at = bodyStance(*f, st); std::vector<V3> was; float shake = 0; int slept = -1;
			for (int k = 0; k < 480; ++k) { if (k == 0) hs.tick(*m, bodyStance(*f, Stance::Stand), 1 / 60.f, {}, pose); hs.tick(*m, at, 1 / 60.f, {}, pose); if (slept < 0 && hs.asleep()) slept = k; if (k >= 300) for (size_t i = 0; i < hs.nodes().size(); ++i) shake = std::max(shake, dist(hs.nodes()[i], was[i])); was = hs.nodes(); }
			CHECK(shake < .00005f, "Frisur %s, %s: zittert %.3f mm je Bild", id, stanceName(st), double(shake) * 1000); CHECK(slept >= 0 && slept < 420, "Frisur %s, %s: kommt nicht zur Ruhe (%d)", id, stanceName(st), slept);
			if (st != Stance::Stand) continue; std::vector<Xf> breath = at; float hop = 0; was = hs.nodes(); for (int k = 0; k < 240; ++k) { const V3 up{0, 0, .0015f * std::sin(float(k) * .03f)}; for (size_t q = 0; q < at.size(); ++q) breath[q].p = at[q].p + up; hs.tick(*m, breath, 1 / 60.f, {}, pose); for (size_t i = 0; i < was.size(); ++i) hop = std::max(hop, dist(hs.nodes()[i], was[i])); was = hs.nodes(); }
			CHECK(hs.asleep() && hop < .0002f, "Frisur %s: das Atmen weckt das Haar (%.2f mm je Bild)", id, double(hop) * 1000); std::vector<Xf> gone = at; for (int k = 1; k <= 12; ++k) { for (size_t q = 0; q < at.size(); ++q) gone[q].p = at[q].p + V3{.05f * float(k), 0, 0}; hs.tick(*m, gone, 1 / 60.f, {}, pose); } CHECK(!hs.asleep(), "Frisur %s schlaeft im Gehen weiter", id); }
		for (int kind = 0; kind < 3; ++kind) { HairSim hs; std::vector<Xf> pose; float deep = 0, jerk = 0; std::vector<V3> a1, a2; V3 h1, h2; const SkinBone& r = m->bones[H]; // Lauf, Sprung, schnelle Drehung
			for (int k = 0; k < 150; ++k) { const float t = float(k) / 60; Xf w; if (kind == 0) w = Xf{V3{6 * t, 0, .03f * std::fabs(std::sin(t * 9))}, Quat{}}; if (kind == 1) { const float u = std::fmod(t, 1.f); w = Xf{V3{0, 0, u < .8f ? 4.f * u - 5 * u * u : 0.f}, Quat{}}; } if (kind == 2) w = Xf{V3{}, qYaw(3.1416f * std::sin(t * 4))};
				const std::vector<Xf> at = bodyStance(*f, kind == 0 ? Stance::Lauf : Stance::Stand, {}, w); hs.tick(*m, at, 1 / 60.f, {}, pose); const std::vector<V3>& p = hs.nodes(); if (k > 20 && a2.size() == p.size()) for (size_t i = 0; i < p.size(); ++i) jerk = std::max(jerk, len((p[i] - a1[i] * 2 + a2[i]) - (at[H].p - h1 * 2 + h2))); a2 = a1; a1 = p; h2 = h1; h1 = at[H].p; // Ruck gegen den Kopf gemessen
				if (k % 5 == 0) { size_t o = 0; for (const HairChain& c : m->chain) { for (int j = 1; j <= c.count; ++j) { const V3 q = r.rest.p + rot((r.rest.q * at[H].q.inv()).normalized(), p[o + size_t(j)] - at[H].p); SkinSpot sp; const float gap = signedGap(*f, q, &sp); if (sp.ok() && bodySkin().zone[sp.a] == Zone::Kopf && sp.p.z > f->chin.z + .01f) deep = std::max(deep, -gap); } o += size_t(c.count) + 1; } } }
			CHECK(deep < .002f, "Frisur %s, Bewegung %d: Kette %.1f mm im Kopf", id, kind, double(deep) * 1000); CHECK(jerk < (kind == 1 ? .115f : .06f), "Frisur %s, Bewegung %d: ruckt %.1f mm", id, kind, double(jerk) * 1000); }
	}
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
TEST(hr_time, "Haar: eine Frisur bauen dauert unter 120 ms, ein Schritt der Bewegung unter 0.2 ms") {
	CHECK(ready(), "die Koerperdatei laedt nicht"); if (!ready()) return; BodyLook l = someone(5); const auto f = bodyFit(l); double worst = 0;
	for (int s : {2, 6, 10, 13}) { const double t0 = cpuSeconds(); const auto m = hairMesh(s, 4, 1, *f, 900u + uint32_t(s)); const double t = cpuSeconds() - t0; worst = std::max(worst, t); CHECK(m != nullptr, "Frisur %d fehlt", s); }
	const auto m = hairMesh(13, 0, 0, *f, 913u); if (m) { const std::vector<Xf> stand = bodyStance(*f, Stance::Stand); HairSim hs; std::vector<Xf> pose; hs.tick(*m, stand, 1 / 60.f, {}, pose); const double t0 = cpuSeconds(); for (int k = 0; k < 300; ++k) hs.tick(*m, stand, 1 / 60.f, {}, pose); const double per = (cpuSeconds() - t0) / 300; CHECK(per < .0002 * kSlow, "ein Schritt %.3f ms", per * 1000); }
	CHECK(worst < .120 * kSlow, "%.1f ms", worst * 1000);
}

TEST(hr_snap, "Haar: wer in einem Bild umgedreht wird (Schnitt im Film), hat danach keine Straehne quer im Gesicht") {
	CHECK(ready(), "die Koerperdatei laedt nicht"); if (!ready()) return; const BodyLook l = someone(1); const auto f = bodyFit(l);
	for (size_t s = 0; s < hairDefs().size(); ++s) { const auto m = hairMesh(int(s), 0, 0, *f, uint32_t(l.key())); if (!m || m->chain.empty()) continue;
		for (float turn : {1.4f, 2.4f, kPi}) { HairSim a, b; std::vector<Xf> pa, pb; const std::vector<Xf> vor = bodyStance(*f, Stance::Stand), nach = bodyStance(*f, Stance::Stand, {}, Xf{V3{}, qYaw(turn)});
			for (int k = 0; k < 60; ++k) a.tick(*m, vor, 1 / 60.f, {}, pa); for (int k = 0; k < 120; ++k) { a.tick(*m, nach, 1 / 60.f, {}, pa); b.tick(*m, nach, 1 / 60.f, {}, pb); }
			float weg = 0; for (size_t i = 0; i < a.nodes().size(); ++i) weg = std::max(weg, dist(a.nodes()[i], b.nodes()[i])); CHECK(weg < .03f, "%s, um %.0f Grad gedreht: eine Straehne liegt %.0f mm daneben", hairDefs()[s].id, double(turn) * 57.3, double(weg) * 1000); } }
}
