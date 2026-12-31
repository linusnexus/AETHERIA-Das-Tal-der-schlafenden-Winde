// Menschenkoerper: Datei laden, Formen mischen, Knochen, Mimik, Haltungen, Netz in drei Stufen, Orte auf der Haut.
#include "Aether/Body.h"
#include "test.h"
#include <cmath>
#include <map>
#include <set>

using namespace aether;
namespace {
const std::vector<uint8_t>& file() {
	static std::vector<uint8_t> b; if (b.empty()) { const std::string p = std::string(kRootDir) + "/Source/AetheriaCore/Data/koerper.bin"; if (FILE* f = fopen(p.c_str(), "rb")) { fseek(f, 0, SEEK_END); const long n = ftell(f); fseek(f, 0, SEEK_SET); b.resize(size_t(std::max(0l, n))); if (fread(b.data(), 1, b.size(), f) != b.size()) b.clear(); fclose(f); } }
	return b;
}
bool ready() { if (!bodyReady()) loadBody(file().data(), file().size()); return bodyReady(); }
bool fin(V3 p) { return std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z); }
Xf inv(const Xf& x) { const Quat q = x.q.inv(); return {rot(q, -x.p), q}; }
float qdot(Quat a, Quat b) { return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w; }
// Haut in einer Haltung: dieselbe Rechnung wie im Zeichner
std::vector<V3> skinned(const BodyFit& f, const std::vector<Xf>& pose) {
	const BodySkin& S = bodySkin(); const std::vector<SkinBone> rig = bodyRig(f); std::vector<Xf> m(rig.size()); for (size_t b = 0; b < rig.size(); ++b) m[b] = pose[b] * inv(rig[b].rest);
	std::vector<V3> o(f.p.size()); for (size_t k = 0; k < o.size(); ++k) { V3 p{}; for (int j = 0; j < 4; ++j) if (S.weight[k][size_t(j)] > 0) p += m[S.bone[k][size_t(j)]].at(f.p[k]) * S.weight[k][size_t(j)]; o[k] = p; } return o;
}
uint32_t nearest(const BodyFit& f, V3 p) { uint32_t best = 0; float d = 1e9f; for (uint32_t k = 0; k < f.p.size(); ++k) { const float e = len2(f.p[k] - p); if (e < d) { d = e; best = k; } } return best; }
float spread(const BodyFit& a, const BodyFit& b) { float m = 0; for (size_t k = 0; k < a.p.size(); ++k) m = std::max(m, dist(a.p[k], b.p[k])); return m; }
size_t partTris(const SkinMesh& m, int stage, SkinLook look) { size_t n = 0; for (const SkinPart& p : m.lod[size_t(stage)].parts) if (p.look == uint8_t(look)) n += p.count / 3; return n; }
}

TEST(bd_load, "Koerper: die Datei laedt, kaputte Daten werden abgelehnt und lassen den geladenen Koerper stehen") {
	CHECK(!file().empty(), "Source/AetheriaCore/Data/koerper.bin fehlt"); CHECK(ready(), "die Koerperdatei laedt nicht"); if (!ready()) return;
	const BodyLook l = volkLook(0, -1); const std::vector<V3> before = bodyFit(l)->p; const std::vector<uint8_t>& F = file();
	CHECK(!loadBody(nullptr, 0), "leere Daten angenommen"); for (size_t n : {size_t(0), size_t(3), size_t(8), size_t(100), F.size() / 3, F.size() / 2, F.size() - 5}) CHECK(!loadBody(F.data(), n), "abgeschnitten bei %zu angenommen", n);
	{ std::vector<uint8_t> b = F; b[0] ^= 0x20; CHECK(!loadBody(b.data(), b.size()), "falsches Kennzeichen angenommen"); }
	{ std::vector<uint8_t> b = F; b[8] = b[9] = b[10] = 0xff; b[11] = 0x7f; CHECK(!loadBody(b.data(), b.size()), "Abschnitt laenger als die Datei angenommen"); }
	CHECK(bodyReady(), "ein abgelehnter Versuch hat den geladenen Koerper verworfen"); if (!ready()) return; const std::vector<V3> after = bodyFit(l)->p; CHECK(after.size() == before.size(), "andere Punktzahl"); float d = 0; for (size_t k = 0; k < before.size() && k < after.size(); ++k) d = std::max(d, dist(before[k], after[k])); CHECK(d == 0, "der Koerper ist danach ein anderer (%.5f)", double(d));
	// einzelne verdorbene Zahlen im Kopf der Datei: annehmen oder ablehnen, aber nie abstuerzen und nie Unsinn zeichnen
	int taken = 0; for (size_t at = 12; at < 140; at += 3) { std::vector<uint8_t> b = F; b[at] = uint8_t(b[at] * 7 + 0x5b); if (loadBody(b.data(), b.size())) { ++taken; const auto f = bodyFit(l); const auto m = bodyMesh(l); CHECK(f && m, "geladen, aber kein Koerper (Stelle %zu)", at); if (m) { const char* e = m->fault(); CHECK(!e, "Stelle %zu: %s", at, e ? e : ""); } } }
	CHECK(loadBody(F.data(), F.size()), "die heile Datei laedt danach nicht mehr"); (void)taken;
}

TEST(bd_mesh, "Koerper: jedes Volk in jeder Stufe und unter jeder Kleidung ein heiles Netz, die Stufen werden kleiner") {
	if (!ready()) { CHECK(false, "keine Koerperdatei"); return; }
	for (int v = 0; v < int(Volk::Count); ++v) for (float sex : {-1.f, 1.f}) {
		const BodyLook l = volkLook(v, sex); const auto m = bodyMesh(l); CHECK(m != nullptr, "kein Netz"); if (!m) continue; const char* e = m->fault(); CHECK(!e, "Volk %d: %s", v, e ? e : ""); CHECK(m->skin == "figur" && m->bones.size() == size_t(kRigBones) && m->lod.size() == 3, "Kopf des Netzes stimmt nicht");
		CHECK(m->triangles(0) > m->triangles(1) * 2 && m->triangles(1) > m->triangles(2) * 2, "Stufen %zu / %zu / %zu", m->triangles(0), m->triangles(1), m->triangles(2));
		CHECK(m->lod[0].v.size() <= 16500 && m->lod[1].v.size() <= 6600 && m->lod[2].v.size() <= 1650, "Ecken %zu / %zu / %zu", m->lod[0].v.size(), m->lod[1].v.size(), m->lod[2].v.size()); CHECK(m->lod[0].upTo < m->lod[1].upTo && m->lod[1].upTo < m->lod[2].upTo, "Reichweiten der Stufen");
		for (int st = 0; st < 3; ++st) { int bad = 0; for (const SkinVertex& q : m->lod[size_t(st)].v) bad += !fin(q.p) || !fin(q.n) || std::fabs(len(q.n) - 1) > .02f || !std::isfinite(q.u) || !std::isfinite(q.v) || q.c.a < 0 || q.c.a > 1; CHECK(bad == 0, "Volk %d Stufe %d: %d krumme Ecken", v, st, bad); CHECK(partTris(*m, st, SkinLook::Haut) > 0 && partTris(*m, st, SkinLook::Auge) > 0, "Stufe %d ohne Haut oder Augen", st); }
		CHECK(partTris(*m, 0, SkinLook::Mund) > 100 && partTris(*m, 0, SkinLook::Wimper) > 100 && partTris(*m, 0, SkinLook::Nagel) > 50, "Mund, Wimpern oder Naegel fehlen"); CHECK(partTris(*m, 0, SkinLook::Unterkleid) > 300 && partTris(*m, 2, SkinLook::Unterkleid) > 10, "kein Unterkleid");
		const auto bare = bodyMesh(l, kNoUnder); CHECK(bare && !bare->fault() && partTris(*bare, 0, SkinLook::Unterkleid) == 0 && partTris(*bare, 2, SkinLook::Unterkleid) == 0, "kNoUnder laesst das Unterkleid stehen"); if (bare) CHECK(partTris(*bare, 0, SkinLook::Haut) > partTris(*m, 0, SkinLook::Haut), "unter dem Unterkleid fehlt keine Haut");
		for (int z = 0; z < int(Zone::Count); ++z) { const auto h = bodyMesh(l, 1u << uint32_t(z)); const char* eh = h ? h->fault() : "kein Netz"; CHECK(!eh, "Zone %d verdeckt: %s", z, eh ? eh : ""); const auto hb = bodyMesh(l, (1u << uint32_t(z)) | kNoUnder); if (hb && bare) CHECK(partTris(*hb, 0, SkinLook::Haut) < partTris(*bare, 0, SkinLook::Haut) && !hb->fault(), "Zone %d verdeckt, aber keine Haut fehlt", z); }
		const auto none = bodyMesh(l, kAllZones | kNoUnder); CHECK(none && !none->fault(), "alles verdeckt: %s", none && none->fault() ? none->fault() : ""); if (none) CHECK(none->triangles(0) * 20 < m->triangles(0), "alles verdeckt und doch %zu Dreiecke", none->triangles(0));
		const auto head = bodyMesh(l, kAllZones & ~zoneBit(Zone::Kopf) & ~zoneBit(Zone::Hals)); if (head) CHECK(partTris(*head, 0, SkinLook::Unterkleid) == 0 && partTris(*head, 0, SkinLook::Auge) > 0, "nur der Kopf frei: Unterkleid oder Augen falsch");
	}
	const auto w = bodyMesh(volkLook(0, -1)), man = bodyMesh(volkLook(0, 1)); CHECK(partTris(*w, 0, SkinLook::Unterkleid) > partTris(*man, 0, SkinLook::Unterkleid) + 200, "die Frau traegt kein Brustband");
	CHECK(bodyMesh(volkLook(0, -1)).get() == w.get(), "derselbe Koerper wird neu gebaut");
}

TEST(bd_shape, "Koerper: jeder Regler bewegt die Haut an beiden Enden, die Figur bleibt spiegelgleich und steht auf dem Boden") {
	if (!ready()) { CHECK(false, "keine Koerperdatei"); return; } const BodySkin& S = bodySkin(); const BodyLook base = volkLook(0, 0); const auto f0 = bodyFit(base); CHECK(shapeDefs().size() == size_t(Shape8::Count), "Reglerliste unvollstaendig");
	std::set<std::string> keys; for (const ShapeDef& d : shapeDefs()) {
		CHECK(d.key && d.name && d.lo && d.hi && d.key[0] && d.name[0] && keys.insert(d.key).second, "Regler %d ohne Namen oder doppelt", int(d.id)); CHECK(d.group <= 5 && d.min < d.max, "Regler %s: Gruppe oder Grenzen", d.key);
		for (float end : {d.min, d.max}) { if (end == 0) continue; BodyLook l = base; l[d.id] = end; const auto f = bodyFit(l); const float m = spread(*f0, *f); CHECK(m > .0008f, "Regler %s bei %.0f bewegt nur %.2f mm", d.key, double(end), double(m) * 1000);
			float lo = 1e9f, sym = 0; int bad = 0; for (size_t k = 0; k < f->p.size(); ++k) { bad += !fin(f->p[k]) || !fin(f->n[k]); lo = std::min(lo, f->p[k].z); const V3 o = f->p[S.mirror[k]]; sym = std::max(sym, len(V3{o.x, -o.y, o.z} - f->p[k])); }
			CHECK(bad == 0, "Regler %s: %d Punkte nicht endlich", d.key, bad); CHECK(std::fabs(lo) < .003f, "Regler %s: Sohle auf %.4f m", d.key, double(lo)); CHECK(sym < 2e-4f, "Regler %s: links und rechts weichen %.2f mm ab", d.key, double(sym) * 1000); CHECK(f->height > 1.25f && f->height < 2.3f, "Regler %s: %.2f m gross", d.key, double(f->height)); }
	}
	BodyLook a = base, b = base; a[Shape8::Groesse] = 1; b[Shape8::Groesse] = -1; CHECK(bodyFit(a)->height > bodyFit(b)->height + .12f, "Groesse wirkt nicht"); a = base; b = base; a[Shape8::Gewicht] = 1; b[Shape8::Gewicht] = -1;
	auto girth = [&](const BodyLook& l) { const auto f = bodyFit(l); const V3 c = f->bone(BodyBone::Spine1).p; float r = 0; for (float w : {0.f, 1.57f, 3.14f, 4.71f}) { const SkinSpot s = skinRay(*f, c, V3{std::cos(w), std::sin(w), 0}, .6f, kAllZones, true); r += s.ok() ? s.d : 0; } return r; }; CHECK(girth(a) > girth(b) * 1.15f, "Gewicht macht den Bauch nicht dicker: %.3f gegen %.3f", double(girth(a)), double(girth(b)));
	BodyLook kid = base; kid.kid = 1; const auto fk = bodyFit(kid); CHECK(fk->height < 1.45f && fk->height > 1.05f, "Kind %.2f m", double(fk->height)); CHECK(fk->headR / fk->height > f0->headR / f0->height * 1.15f, "das Kind hat keinen groesseren Kopf im Verhaeltnis");
	const auto again = bodyFit(base); CHECK(bodyFit(base).get() == again.get(), "derselbe Koerper wird neu gemischt"); BodyLook c = base; c.skin = hex(0x334455); c.freckle = 1; CHECK(bodyFit(c).get() == again.get() && c.key() != base.key(), "Farbe mischt die Form neu oder aendert den Schluessel nicht");
}

TEST(bd_folk, "Koerper: die vier Voelker sind zu unterscheiden, der Zufall ist wiederholbar und bleibt in den Grenzen") {
	if (!ready()) { CHECK(false, "keine Koerperdatei"); return; } const BodySkin& S = bodySkin();
	auto fit = [](Volk v, float sex) { return bodyFit(volkLook(int(v), sex)); }; auto wide = [](const BodyFit& f) { return dist(f.bone(BodyBone::UpperArmL).p, f.bone(BodyBone::UpperArmR).p) / f.height; };
	auto earTop = [&](const BodyFit& f) { float far = 0; for (size_t k = 0; k < f.p.size(); ++k) if (S.zone[k] == Zone::Kopf && f.p[k].y < f.ear[0].y + .004f) far = std::max(far, dist(f.p[k], f.ear[0])); return far / f.headR; }; // wie weit die Ohrmuschel von ihrer Mitte reicht
	for (float sex : {-1.f, 1.f}) { const auto t = fit(Volk::Talleute, sex), h = fit(Volk::Himmelsgeborene, sex), d = fit(Volk::Tiefenvolk, sex), s = fit(Volk::Saeumer, sex);
		CHECK(h->height > t->height + .04f && t->height > d->height + .06f, "Groessen Himmel %.2f Tal %.2f Tiefe %.2f", double(h->height), double(t->height), double(d->height)); CHECK(earTop(*h) > earTop(*t) * 1.15f, "Himmelsgeborene ohne lange Ohren: %.2f gegen %.2f", double(earTop(*h)), double(earTop(*t)));
		CHECK(wide(*s) > wide(*t) * 1.03f && wide(*h) < wide(*t), "Schultern Saeumer %.3f Tal %.3f Himmel %.3f", double(wide(*s)), double(wide(*t)), double(wide(*h))); CHECK(d->eyeR / d->headR > t->eyeR / t->headR * 1.04f || dist(d->lidEdge[0][0], d->lidEdge[0][1]) / d->headR > dist(t->lidEdge[0][0], t->lidEdge[0][1]) / t->headR * 1.08f, "Tiefenvolk ohne grosse Augen");
		for (const auto& a : {t, h, d, s}) for (const auto& b : {t, h, d, s}) if (a != b) CHECK(spread(*a, *b) > .01f, "zwei Voelker sind derselbe Koerper"); }
	const auto w = fit(Volk::Talleute, -1), m = fit(Volk::Talleute, 1); CHECK(m->height > w->height + .05f && wide(*m) > wide(*w), "Frau und Mann unterscheiden sich nicht");
	for (int v = 0; v < int(Volk::Count); ++v) { const VolkDef& d = volkDef(v); CHECK(d.id && d.name && d.text && d.skin.size() >= 5 && d.lip.size() == d.skin.size() && d.eye.size() >= 4 && d.paint.size() >= 4, "Volk %d: Farbfamilien", v);
		std::set<uint64_t> seen; for (uint32_t seed = 1; seed <= 40; ++seed) { const BodyLook a = bodyDice(v, seed), b = bodyDice(v, seed); CHECK(a.key() == b.key(), "Zufall nicht wiederholbar"); seen.insert(a.key()); BodyLook c = a; clampBody(c); CHECK(c.key() == a.key(), "Zufall ausserhalb der Grenzen (Volk %d Saat %u)", v, seed); CHECK(a.folk == v, "falsches Volk");
			if (seed <= 6) { const auto f = bodyFit(a); const auto me = bodyMesh(a); CHECK(f->height > 1.3f && f->height < 2.25f, "Zufall %.2f m gross", double(f->height)); CHECK(me && !me->fault(), "Zufallsfigur mit kaputtem Netz"); } }
		CHECK(seen.size() >= 39, "Volk %d: nur %zu verschiedene Figuren aus 40 Saaten", v, seen.size()); }
	BodyLook bad; for (float& k : bad.k) k = 1e9f; bad[Shape8::Alter] = std::nanf(""); bad[Shape8::Kinn] = -std::numeric_limits<float>::infinity(); bad.folk = 200; bad.skin = {std::nanf(""), 4, -2, 1}; bad.kid = 7; bad.freckle = -3; bad.scarKind = 77; bad.paintKind = 9; bad.crop = std::nanf(""); bad.seed = 0; clampBody(bad);
	for (const ShapeDef& d : shapeDefs()) CHECK(std::isfinite(bad[d.id]) && bad[d.id] >= d.min && bad[d.id] <= d.max, "Regler %s nach dem Begrenzen %.2f", d.key, double(bad[d.id])); CHECK(bad.folk == 0 && bad.kid == 1 && bad.freckle == 0 && bad.scarKind == 0 && bad.paintKind == 0 && std::isfinite(bad.crop) && bad.seed != 0 && std::isfinite(bad.skin.r) && bad.skin.g <= 1 && bad.skin.b >= 0, "Begrenzen laesst Unsinn stehen");
	const auto fb = bodyFit(bad); const auto mb = bodyMesh(bad); CHECK(fb && mb && !mb->fault(), "begrenzte Unsinnswerte ergeben keinen Koerper");
}

TEST(bd_time, "Koerper: einen neuen Koerper mischen dauert unter 6 ms") {
	if (!ready()) { CHECK(false, "keine Koerperdatei"); return; } bodyFit(volkLook(0, 0)); const int n = 24; std::vector<BodyLook> l; for (int k = 0; k < n; ++k) { BodyLook a = bodyDice(k % 4, uint32_t(9000 + k)); a[Shape8::NaseLaenge] = -1 + float(k) / float(n); l.push_back(a); }
	const double t0 = cpuSeconds(); float sum = 0; for (const BodyLook& a : l) sum += bodyFit(a)->height; const double ms = (cpuSeconds() - t0) * 1000 / n; CHECK(sum > 0 && ms < 6 * kSlow, "Mischen dauert %.2f ms je Koerper", ms);
	const double t1 = cpuSeconds(); size_t tri = 0; for (const BodyLook& a : l) tri += bodyMesh(a)->triangles(0); const double mesh = (cpuSeconds() - t1) * 1000 / n; CHECK(tri > 0 && mesh < 25 * kSlow, "das Netz bauen dauert %.2f ms je Koerper", mesh);
}

TEST(bd_face, "Koerper: Blinzeln schliesst das Lid, der Kiefer oeffnet den Mund, der Blick dreht nur die Augen, Ruhe aendert nichts") {
	if (!ready()) { CHECK(false, "keine Koerperdatei"); return; }
	for (int v = 0; v < int(Volk::Count); ++v) { const BodyLook l = volkLook(v, v % 2 ? 1.f : -1.f); const auto f = bodyFit(l); const std::vector<V3> rest = skinned(*f, bodyStance(*f, Stance::Ruhe)); float off = 0; for (size_t k = 0; k < rest.size(); ++k) off = std::max(off, dist(rest[k], f->p[k])); CHECK(off < 2e-4f, "Volk %d: die Bindelage verschiebt die Haut um %.2f mm", v, double(off) * 1000);
		const uint32_t up = nearest(*f, f->lidEdge[0][0]), lo = nearest(*f, f->lidEdge[0][1]), chin = nearest(*f, f->chin), brow = nearest(*f, f->brow), crown = nearest(*f, f->crown), upR = nearest(*f, f->lidEdge[1][0]), loR = nearest(*f, f->lidEdge[1][1]); const float open = dist(f->p[up], f->p[lo]); CHECK(open > .004f && open < .02f, "Volk %d: Lidspalt %.1f mm", v, double(open) * 1000);
		Face a; a.blinkL = 1; std::vector<V3> s = skinned(*f, bodyStance(*f, Stance::Ruhe, a)); CHECK(dist(s[up], s[lo]) < open * .30f, "Volk %d: nach dem Blinzeln bleibt das Lid %.1f von %.1f mm offen", v, double(dist(s[up], s[lo])) * 1000, double(open) * 1000); CHECK(dist(s[upR], s[loR]) > open * .9f, "Volk %d: das andere Auge blinzelt mit", v); CHECK(dist(s[chin], f->p[chin]) < 3e-4f, "Blinzeln bewegt das Kinn");
		Face b; b.open = 1; s = skinned(*f, bodyStance(*f, Stance::Ruhe, b)); CHECK(f->p[chin].z - s[chin].z > .012f, "Volk %d: der Kiefer senkt das Kinn nur um %.1f mm", v, double(f->p[chin].z - s[chin].z) * 1000); CHECK(dist(s[brow], f->p[brow]) < 5e-4f && dist(s[crown], f->p[crown]) < 1e-5f, "der offene Mund bewegt Stirn oder Scheitel");
		Face c; c.lookYaw = .5f; c.lookPitch = .3f; s = skinned(*f, bodyStance(*f, Stance::Ruhe, c)); float mv = 0; for (size_t k = 0; k < s.size(); ++k) mv = std::max(mv, dist(s[k], f->p[k])); CHECK(mv < .004f, "Volk %d: der Blick verschiebt die Haut um %.1f mm", v, double(mv) * 1000);
		const std::vector<Xf> p0 = bodyStance(*f, Stance::Ruhe), p1 = bodyStance(*f, Stance::Ruhe, c); const int eyeL = kBodyBones + kHelpBones + 1; CHECK(std::fabs(qdot(p0[size_t(eyeL)].q, p1[size_t(eyeL)].q)) < .995f, "Volk %d: das Auge dreht sich nicht mit dem Blick", v);
		for (int ch = 0; ch < 6; ++ch) { Face m; (ch == 0 ? m.smile : ch == 1 ? m.anger : ch == 2 ? m.brow : ch == 3 ? m.squint : ch == 4 ? m.round : m.worry) = 1; s = skinned(*f, bodyStance(*f, Stance::Ruhe, m)); float most = 0; int bad = 0; for (size_t k = 0; k < s.size(); ++k) { bad += !fin(s[k]); most = std::max(most, dist(s[k], f->p[k])); } CHECK(bad == 0 && most > .0015f && most < .03f, "Volk %d Miene %d: bewegt %.1f mm", v, ch, double(most) * 1000); }
		Face neg; neg.smile = -1; neg.brow = -1; s = skinned(*f, bodyStance(*f, Stance::Ruhe, neg)); float most = 0; for (size_t k = 0; k < s.size(); ++k) most = std::max(most, dist(s[k], f->p[k])); CHECK(most > .0015f && most < .03f, "Volk %d: Mundwinkel und Brauen hinunter bewegen %.1f mm", v, double(most) * 1000);
	}
}

TEST(bd_stance, "Koerper: in jeder Haltung stehen die Fuesse am Boden, die Haut reisst nicht und die Knochen behalten ihre Laenge") {
	if (!ready()) { CHECK(false, "keine Koerperdatei"); return; } const BodySkin& S = bodySkin();
	for (int who = 0; who < 3; ++who) { BodyLook l = volkLook(who == 2 ? 3 : who, who == 1 ? 1.f : -1.f); if (who == 2) { l[Shape8::Gewicht] = 1; l[Shape8::Muskeln] = .8f; } const auto f = bodyFit(l); const std::vector<SkinBone> rig = bodyRig(*f); CHECK(rig.size() == size_t(kRigBones), "%zu Knochen", rig.size());
		for (size_t b = 0; b < rig.size(); ++b) { CHECK(rig[b].parent < int(b) && !rig[b].name.empty() && rig[b].name == bodyBoneName(int(b)), "Knochen %zu: Eltern oder Name", b); if (b < size_t(kBodyBones)) CHECK(dist(rig[b].rest.p, f->rest[b].p) < 1e-5f, "Knochen %zu liegt nicht in seiner Ruhelage", b); }
		std::array<Quat, kBodyBones> none; const std::vector<Xf> chain = bodyChain(*f, none); CHECK(chain.size() == size_t(kBodyBones), "Kette mit %zu Lagen", chain.size()); for (size_t b = 0; b < chain.size(); ++b) CHECK(dist(chain[b].p, f->rest[b].p) < 1e-4f && std::fabs(qdot(chain[b].q, f->rest[b].q)) > .9999f, "ungedrehte Kette verlaesst die Ruhelage bei Knochen %zu", b);
		for (int st = 0; st < int(Stance::Count); ++st) { const char* nm = stanceName(Stance(st)); CHECK(nm && nm[0], "Haltung %d ohne Namen", st); const std::vector<Xf> pose = bodyStance(*f, Stance(st)); CHECK(pose.size() == size_t(kRigBones), "Haltung %s: %zu Lagen", nm, pose.size()); if (pose.size() != size_t(kRigBones)) continue;
			int bad = 0; for (const Xf& x : pose) bad += !fin(x.p) || !std::isfinite(x.q.w) || std::fabs(qdot(x.q, x.q) - 1) > 1e-3f; CHECK(bad == 0, "Haltung %s: %d krumme Lagen", nm, bad);
			for (BodyBone b : {BodyBone::UpperArmL, BodyBone::LowerArmR, BodyBone::ThighL, BodyBone::CalfR, BodyBone::Spine2}) { const int child = int(b) + 1; const float r0 = dist(f->rest[size_t(b)].p, f->rest[size_t(child)].p), r1 = dist(pose[size_t(b)].p, pose[size_t(child)].p); CHECK(std::fabs(r0 - r1) < 2e-3f, "Haltung %s: Knochen %s ist %.1f mm laenger", nm, bodyBoneName(int(b)), double(r1 - r0) * 1000); }
			const std::vector<V3> s = skinned(*f, pose); float lo = 1e9f; for (const V3& p : s) { bad += !fin(p); lo = std::min(lo, p.z); } CHECK(bad == 0, "Haltung %s: Haut nicht endlich", nm); if (Stance(st) != Stance::Sitz && Stance(st) != Stance::Klettern) CHECK(lo > -.012f && lo < .02f, "Haltung %s (%d): tiefster Punkt %.3f m", nm, who, double(lo));
			float worst = 0; for (size_t t = 0; t + 2 < S.tri.size(); t += 3) for (int e = 0; e < 3; ++e) { const uint32_t a = S.tri[t + size_t(e)], b = S.tri[t + size_t((e + 1) % 3)]; const float r = dist(f->p[a], f->p[b]); if (r > .004f) worst = std::max(worst, dist(s[a], s[b]) / r); } CHECK(worst < (who == 2 ? 9.f : 6.f), "Haltung %s (%d): eine Kante dehnt sich auf das %.1f-fache", nm, who, double(worst)); }
		const Xf at{{5, -3, 2}, qYaw(1.1f)}; const std::vector<Xf> a = bodyStance(*f, Stance::Schritt), b = bodyStance(*f, Stance::Schritt, {}, at); float d = 0; for (size_t k = 0; k < a.size(); ++k) d = std::max(d, dist(at.at(a[k].p), b[k].p)); CHECK(d < 1e-3f, "der Ort der Figur verschiebt die Haltung um %.4f m", double(d));
	}
}

TEST(bd_spot, "Koerper: Strahl, naechster Punkt und Ring um den Knochen finden die Haut, Gewichte der Stelle ergeben 1") {
	if (!ready()) { CHECK(false, "keine Koerperdatei"); return; } const BodySkin& S = bodySkin();
	for (int v = 0; v < 2; ++v) { const auto f = bodyFit(volkLook(v * 3, v ? 1.f : -1.f)); const V3 c = f->bone(BodyBone::Spine3).p;
		const SkinSpot hit = skinRay(*f, c + V3{1, 0, 0}, {-1, 0, 0}, 2); CHECK(hit.ok() && hit.d > .75f && hit.d < .98f && hit.n.x > .5f, "Strahl von vorn auf die Brust: d %.3f n.x %.2f", double(hit.d), double(hit.n.x)); CHECK(std::fabs(hit.u + hit.v + hit.w - 1) < 1e-3f && hit.a < f->p.size() && hit.b < f->p.size() && hit.c < f->p.size(), "Anteile oder Ecken der Stelle");
		if (hit.ok()) { const V3 q = f->p[hit.a] * hit.u + f->p[hit.b] * hit.v + f->p[hit.c] * hit.w; CHECK(dist(q, hit.p) < 1e-3f, "die Stelle liegt nicht in ihrem Dreieck (%.4f)", double(dist(q, hit.p))); SkinVertex sv; spotWeights(hit, sv); float w = 0; for (int j = 0; j < 4; ++j) { w += sv.w[j]; CHECK(sv.b[j] < kRigBones, "Knochen ausserhalb"); } CHECK(std::fabs(w - 1) < 1e-3f, "Gewichte der Stelle ergeben %.3f", double(w)); }
		const SkinSpot back = skinRay(*f, c + V3{1, 0, 0}, {-1, 0, 0}, 2, kAllZones, true); CHECK(back.ok() && back.d > hit.d + .08f && back.n.x < -.3f, "letzter Treffer liegt nicht am Ruecken: %.3f nach %.3f", double(back.d), double(hit.d));
		CHECK(!skinRay(*f, c + V3{1, 0, 0}, {-1, 0, 0}, 2, zoneBit(Zone::Kopf)).ok(), "nur der Kopf gefragt, die Brust getroffen"); CHECK(!skinRay(*f, c + V3{1, 0, 0}, {-1, 0, 0}, .3f).ok(), "Treffer jenseits der Reichweite"); CHECK(!skinRay(*f, c + V3{1, 0, 3}, {-1, 0, 0}, 2).ok(), "Treffer ueber dem Kopf");
		const SkinSpot inside = skinRay(*f, c, {0, 0, 1}, 1, kAllZones, true); CHECK(inside.ok(), "von innen nach oben kein Treffer");
		for (uint32_t k = 0; k < f->p.size(); k += 487) { const V3 p = f->p[k] + f->n[k] * .03f; const SkinSpot n = skinNear(*f, p); CHECK(n.ok() && n.d < .0305f, "naechster Punkt zu %u: %.4f", k, double(n.d)); if (n.ok()) CHECK(std::fabs(dist(n.p, p) - n.d) < 1e-3f, "Abstand passt nicht zum Ort"); }
		const SkinSpot hand = skinNear(*f, f->bone(BodyBone::HandL).p + V3{0, -.3f, 0}, zoneBit(Zone::Kopf)); CHECK(hand.ok() && (S.zone[hand.a] == Zone::Kopf || S.zone[hand.b] == Zone::Kopf || S.zone[hand.c] == Zone::Kopf), "naechster Punkt ausserhalb der gefragten Zone");
		for (BodyBone b : {BodyBone::UpperArmL, BodyBone::LowerArmR, BodyBone::ThighR, BodyBone::CalfL, BodyBone::Spine2, BodyBone::Neck}) for (int k = 0; k < 8; ++k) { const SkinSpot r = skinRound(*f, b, .5f, float(k) * .785f); const V3 a = f->rest[size_t(b)].p, e = f->end[size_t(b)], m = (a + e) * .5f; CHECK(r.ok(), "Ring um %s bei %d findet nichts", bodyBoneName(int(b)), k); if (r.ok()) { const float d = dist(r.p, m); CHECK(d > .015f && d < .22f, "Ring um %s: %.3f m von der Knochenmitte", bodyBoneName(int(b)), double(d)); } }
		const SkinSpot front = skinRound(*f, BodyBone::Spine2, .5f, 0), right = skinRound(*f, BodyBone::Spine2, .5f, 1.5708f); if (front.ok() && right.ok()) CHECK(front.n.x > .4f && right.n.y > .4f, "Winkel des Rings: vorn %.2f, rechts %.2f", double(front.n.x), double(right.n.y));
	}
}

TEST(bd_carry, "Koerper: Traeger fuer Kleider, Haar und Brauen sind vollstaendig, der Zustand fuer die Hautdatei bleibt ganzzahlig") {
	if (!ready()) { CHECK(false, "keine Koerperdatei"); return; } const BodySkin& S = bodySkin(); const auto f = bodyFit(volkLook(1, -1)); const size_t n = f->p.size();
	CHECK(n > 10000 && f->n.size() == n && S.mirror.size() == n && S.bone.size() == n && S.weight.size() == n && S.zone.size() == n && S.uv.size() == n && S.scalp.size() == n && S.beard.size() == n && S.brow.size() == n && S.lip.size() == n && S.lid.size() == n, "Traeger der Haut unvollstaendig"); CHECK(S.tri.size() % 3 == 0 && S.tri.size() > 60000, "%zu Hautecken", S.tri.size());
	int bad = 0; for (uint32_t t : S.tri) bad += t >= n; for (size_t k = 0; k < n; ++k) { bad += S.mirror[k] >= n || S.mirror[S.mirror[k]] != k || uint8_t(S.zone[k]) >= uint8_t(Zone::Count); float w = 0; for (int j = 0; j < 4; ++j) { w += S.weight[k][size_t(j)]; bad += S.bone[k][size_t(j)] >= kRigBones; } bad += std::fabs(w - 1) > 2e-3f; bad += !std::isfinite(S.uv[k].x) || !std::isfinite(S.uv[k].y); } CHECK(bad == 0, "%d Fehler in den Traegern", bad);
	std::set<Zone> zones(S.zone.begin(), S.zone.end()); CHECK(zones.size() == size_t(Zone::Count), "nur %zu Zonen belegt", zones.size());
	auto range = [&](const std::vector<float>& m, const char* nm, size_t least) { size_t on = 0; float lo = 9, hi = -9; for (float x : m) { on += x > .5f; lo = std::min(lo, x); hi = std::max(hi, x); } CHECK(lo >= 0 && hi <= 1 && hi > .9f && on >= least && on < n / 3, "Maske %s: %.2f..%.2f, %zu Punkte", nm, double(lo), double(hi), on); }; range(S.scalp, "Kopfhaut", 150); range(S.beard, "Bart", 150); range(S.lip, "Lippe", 100); range(S.lid, "Lid", 40);
	for (size_t k = 0; k < n; ++k) if (S.scalp[k] > .5f || S.beard[k] > .5f || S.lip[k] > .5f || S.lid[k] > .5f) bad += S.zone[k] != Zone::Kopf && S.zone[k] != Zone::Hals; CHECK(bad == 0, "%d Maskenpunkte ausserhalb von Kopf und Hals", bad);
	auto helper = [&](const std::vector<V3>& p, const std::vector<uint32_t>& tri, const char* nm) { int e = 0; for (uint32_t t : tri) e += t >= p.size(); for (const V3& q : p) e += !fin(q); CHECK(!p.empty() && !tri.empty() && tri.size() % 3 == 0 && e == 0, "Hilfsflaeche %s: %zu Punkte, %zu Ecken, %d Fehler", nm, p.size(), tri.size(), e); }; helper(f->tights, S.tightsTri, "Huelle"); helper(f->skirt, S.skirtTri, "Rock"); helper(f->cap, S.capTri, "Haarkappe");
	CHECK(S.tightsBone.size() == f->tights.size() && S.tightsWeight.size() == f->tights.size() && S.skirtBone.size() == f->skirt.size() && S.skirtWeight.size() == f->skirt.size(), "Gewichte der Hilfsflaechen");
	float off = 0; for (size_t k = 0; k < f->tights.size(); k += 7) { const SkinSpot s = skinNear(*f, f->tights[k]); if (s.ok()) off = std::max(off, s.d); } CHECK(off < .03f, "die Huelle liegt bis %.3f m von der Haut", double(off)); float capOff = 0, capNear = 9; for (const V3& q : f->cap) { capOff = std::max(capOff, dist(q, f->crown)); capNear = std::min(capNear, dist(q, f->crown)); } CHECK(capOff < .8f && capNear < .03f, "die Haarkappe liegt nicht am Kopf: %.3f bis %.3f m vom Scheitel", double(capNear), double(capOff));
	CHECK(f->eye[0].y < 0 && f->eye[1].y > 0 && std::fabs(f->eye[0].y + f->eye[1].y) < 1e-3f && f->crown.z > f->eye[0].z && f->chin.z < f->mouth.z && f->mouth.z < f->nose.z && f->nose.z < f->eye[0].z && f->nape.x < f->brow.x && f->ear[0].y < f->eye[0].y, "Merkpunkte des Kopfes liegen falsch"); CHECK(std::fabs(f->crown.z - f->height) < .02f, "Scheitel %.3f, Groesse %.3f", double(f->crown.z), double(f->height));
	for (int b = 0; b < kBodyBones; ++b) CHECK(fin(f->end[size_t(b)]) && fin(f->rest[size_t(b)].p), "Knochen %d ohne Ende", b); CHECK(f->bone(BodyBone::HandL).p.y < 0 && f->bone(BodyBone::HandR).p.y > 0 && f->bone(BodyBone::FootL).p.y < 0, "links ist nicht -Y");
	for (int v = 0; v < int(Volk::Count); ++v) for (uint32_t seed = 1; seed < 30; ++seed) { BodyLook l = bodyDice(v, seed); l.paint = float(seed % 5) / 4; l.paintKind = uint8_t(seed % uint32_t(kPaintKinds)); l.scar = float(seed % 3) / 2; l.scarKind = uint8_t(seed % uint32_t(kScarKinds)); l.freckle = float(seed % 7) / 6; BodyFx fx; bodyFx(l, {}, fx);
		for (int k = 0; k < 4; ++k) CHECK(fx.arg[k] >= 0 && fx.arg[k] < 16777216.f && fx.arg[k] == std::floor(fx.arg[k]), "arg[%d] = %.1f passt nicht in eine Gleitzahl", k, double(fx.arg[k]));
		const uint32_t a = uint32_t(fx.arg[3]), y = uint32_t(fx.arg[1]); CHECK((a & 15) == l.paintKind && ((a >> 4) & 15) == l.scarKind && (a >> 8) == l.folk, "Bemalung, Narbe oder Volk kommen falsch an"); CHECK((y & 15) == uint32_t(std::lround(l.paint * 15)) && ((y >> 4) & 15) == uint32_t(std::lround(l.scar * 15)) && ((y >> 8) & 15) == uint32_t(std::lround(l.freckle * 15)), "Staerken kommen falsch an"); }
}
