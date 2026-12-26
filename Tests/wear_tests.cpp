// Kleidung: Verzeichnis, heile Netze in drei Stufen, Sitz ueber der Haut in jeder Haltung, Grenzen fuer Dreiecke und Bauzeit, Bewegung der Schoesse
#include "Aether/Wear.h"
#include "test.h"
#include <chrono>
#include <cmath>
#include <set>
#include <unordered_map>

using namespace aether;
namespace {
bool ready() { if (!bodyReady()) { std::vector<uint8_t> b; const std::string p = std::string(kRootDir) + "/Source/AetheriaCore/Data/koerper.bin"; if (FILE* f = fopen(p.c_str(), "rb")) { fseek(f, 0, SEEK_END); const long n = ftell(f); fseek(f, 0, SEEK_SET); b.resize(size_t(std::max(0l, n))); if (fread(b.data(), 1, b.size(), f) != b.size()) b.clear(); fclose(f); } loadBody(b.data(), b.size()); } return bodyReady(); }
BodyLook koerper(int k) { using S8 = Shape8; BodyLook l = volkLook(k % 4, k % 2 ? 1.f : -1.f, uint32_t(7 + k)); if (k == 2) { l[S8::Gewicht] = .8f; l[S8::Bauch] = .5f; } if (k == 3) { l[S8::Muskeln] = .8f; l[S8::Groesse] = .5f; } return l; }
std::vector<Wearing> an(std::initializer_list<const char*> ids) { std::vector<Wearing> w; for (const char* id : ids) { Wearing q; q.id = id; if (const WearDef* d = wearDef(id)) q.a = d->base; w.push_back(q); } return w; }
std::vector<std::vector<Wearing>> garderoben() { return {playerWear(0), an({"hemd", "rock.lang", "stiefel", "guertel"}), an({"kittel", "pluderhose", "wickelschuhe", "strohhut"}), an({"hemd", "hose", "stiefel", "robe", "schaerpe"}), an({"hemd", "hose", "stiefel", "wams", "umhang.lang", "handschuhe"}), an({"pullover", "hose", "stiefel", "wollmuetze"})}; }
struct Netz { // Gitter ueber die Hautpunkte einer Haltung
	std::unordered_map<uint64_t, std::vector<uint32_t>> cell; const std::vector<V3>& p; float kG = .03f; const std::vector<int>* teil = nullptr; // teil: Koerpergegend je Punkt, 0 zaehlt nicht mit
	static uint64_t key(int x, int y, int z) { return uint64_t(x + 4096) << 40 | uint64_t(y + 4096) << 20 | uint64_t(z + 4096); }
	explicit Netz(const std::vector<V3>& q, float weit = .03f) : p(q), kG(weit) { for (uint32_t i = 0; i < q.size(); ++i) cell[key(int(std::floor(q[i].x / kG)), int(std::floor(q[i].y / kG)), int(std::floor(q[i].z / kG)))].push_back(i); }
	int near(V3 a, V3 dir, const std::vector<V3>& n, int gegend = 0) const { int best = -1; float d = kG * kG; const int x = int(std::floor(a.x / kG)), y = int(std::floor(a.y / kG)), z = int(std::floor(a.z / kG)); for (int i = -1; i <= 1; ++i) for (int j = -1; j <= 1; ++j) for (int k = -1; k <= 1; ++k) { const auto it = cell.find(key(x + i, y + j, z + k)); if (it == cell.end()) continue; for (uint32_t e : it->second) { if ((len2(dir) > .5f && dot(n[e], dir) < .3f) || (teil && !((*teil)[e] & gegend))) continue; const float q = len2(p[e] - a); if (q < d) { d = q; best = int(e); } } } return best; }
};
int gegend(const SkinMesh& m, const WearMesh* kleid, const SkinVertex& v) { // 1 Rumpf, Hals, Kopf, 2 und 4 Arme, 8 und 16 Beine. Eine Hand am Hosenbein ist Haltung, kein Fehler im Schnitt
	int b = 0, r = 0; for (int e = 1; e < 4; ++e) if (v.w[e] > v.w[b]) b = e; if (kleid) for (const WearChain& c : kleid->chain) if (v.b[b] >= c.first && v.b[b] < c.first + c.n && c.kind == 1) return 1 | 8 | 16;
	for (int e = 0; e < 4; ++e) { if (v.w[e] < .15f) continue; int q = 1; for (int at = v.b[e]; at >= 0; at = m.bones[size_t(at)].parent) for (int s = 0; s < 2; ++s) { if (at == int(onSide(BodyBone::UpperArmL, s))) q = 2 << s; if (at == int(onSide(BodyBone::ThighL, s))) q = 8 << s; } r |= q; } return r;
}
void haut(const SkinMesh& m, const std::vector<Xf>& pose, std::vector<V3>& p, std::vector<V3>& n) { // Ecken der nahen Stufe in ihrer Haltung
	const SkinLod& L = m.lod[0]; std::vector<Xf> k(m.bones.size()); for (size_t b = 0; b < k.size(); ++b) { const Xf& r = m.bones[b].rest; const Quat q = (pose[b].q * r.q.inv()).normalized(); k[b] = {pose[b].p - rot(q, r.p), q}; } p.clear(); n.clear(); for (const SkinVertex& v : L.v) { V3 q, o; for (int e = 0; e < 4; ++e) if (v.w[e] > 0) { q += k[v.b[e]].at(v.p) * v.w[e]; o += k[v.b[e]].dir(v.n) * v.w[e]; } p.push_back(q); n.push_back(norm(o)); }
}
}

TEST(wr_defs, "Kleidung: Verzeichnis mit eindeutigen Kennungen, genug Stuecke fuer die erste Runde, nur Schnuere und Schals tragen Zinnober") {
	std::set<std::string> ids; int slots[size_t(WearSlot::Count)] = {}; const Col rot = hex(0xc63f26);
	for (const WearDef& d : wearDefs()) { CHECK(d.id && d.name && *d.id && *d.name && d.build, "Eintrag ohne Namen oder Schnitt"); CHECK(ids.insert(d.id).second, "Kennung %s doppelt", d.id); CHECK(wearDef(d.id) == &d, "%s nicht gefunden", d.id); ++slots[size_t(d.slot)]; CHECK(dist(V3{d.base.main.r, d.base.main.g, d.base.main.b}, V3{rot.r, rot.g, rot.b}) > .05f || std::string(d.id) == "schal", "%s ist ganz zinnoberrot", d.id); }
	for (const char* id : {"hemd", "wams", "kittel", "pullover", "robe", "hose", "rock.lang", "pluderhose", "stiefel", "windsohlen", "umhang.lang", "wollmuetze", "strohhut", "guertel", "handschuhe", "fliegerjacke", "schal", "tasche", "kartenrolle", "armband"}) CHECK(wearDef(id), "%s fehlt", id);
	CHECK(!wearDef("gibtsnicht"), "erfundene Kennung gefunden"); for (int k = 0; k < 4; ++k) for (const Wearing& w : playerWear(k)) CHECK(wearDef(w.id), "Held %d traegt unbekanntes %s", k, w.id.c_str()); for (int k = 1; k < 40; ++k) for (const Wearing& w : npcWear(k)) CHECK(wearDef(w.id), "Bewohner %d traegt unbekanntes %s", k, w.id.c_str());
}
TEST(wr_mesh, "Kleidung: jedes Stueck ergibt allein ein heiles Netz in drei Stufen, die kleiner werden") {
	CHECK(ready(), "die Koerperdatei laedt nicht"); if (!ready()) return;
	for (int who = 0; who < 2; ++who) { const auto f = bodyFit(koerper(who)); for (const WearDef& d : wearDefs()) { std::vector<Wearing> w = an({d.id}); if (std::string(d.id) == "schuerze") w = an({"rock.lang", "schuerze"}); const auto m = outfitMesh(w, f); CHECK(m != nullptr, "%s fehlt", d.id); if (!m) continue;
		CHECK(!m->fault(), "%s: %s", d.id, m->fault()); CHECK(m->skin == "kleid" && m->lod.size() == 3 && int(m->bones.size()) >= kWearBones && int(m->bones.size()) <= kSkinBones, "%s: Aufbau, %zu Stufen, %zu Knochen", d.id, m->lod.size(), m->bones.size()); if (m->lod.size() == 3) CHECK(m->triangles(0) >= m->triangles(1) && m->triangles(1) >= m->triangles(2) && m->triangles(2) > 0, "%s: %zu, %zu, %zu Dreiecke", d.id, m->triangles(0), m->triangles(1), m->triangles(2));
		for (const SkinLod& L : m->lod) for (const SkinVertex& v : L.v) { const float s = v.w[0] + v.w[1] + v.w[2] + v.w[3]; if (std::fabs(s - 1) > .01f || !std::isfinite(v.p.x + v.p.y + v.p.z + v.u + v.v) || std::fabs(len(v.n) - 1) > .02f) { CHECK(false, "%s: schlechte Ecke, Gewicht %.3f, Normale %.3f", d.id, double(s), double(len(v.n))); break; } } } }
}
TEST(wr_budget, "Kleidung: angezogen hat jede Figur nah hoechstens 28000 Dreiecke ohne Haar, mittel 13500, fern 4000, der Bau dauert unter einer Sekunde") {
	CHECK(ready(), "die Koerperdatei laedt nicht"); if (!ready()) return; double most = 0; auto pruefe = [&](const std::vector<Wearing>& w, const BodyLook& l, int nr) {
		const auto f = bodyFit(l); const auto t = std::chrono::steady_clock::now(); const auto m = outfitMesh(w, f); const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count(); most = std::max(most, ms); CHECK(m != nullptr, "Garderobe %d fehlt", nr); if (!m) return; const auto b = bodyMesh(l, m->hides); CHECK(m->hides == outfitHides(w), "Garderobe %d: verdeckte Haut", nr);
		CHECK(b->triangles(0) + m->triangles(0) <= 28000, "Garderobe %d nah: Haut %zu + Kleid %zu", nr, b->triangles(0), m->triangles(0)); CHECK(b->triangles(1) + m->triangles(1) <= 13500, "Garderobe %d mittel: %zu + %zu", nr, b->triangles(1), m->triangles(1)); CHECK(b->triangles(2) + m->triangles(2) <= 4000, "Garderobe %d fern: %zu + %zu", nr, b->triangles(2), m->triangles(2)); CHECK(outfitMesh(w, f) == m, "Garderobe %d wird zweimal gebaut", nr); };
	int nr = 0; for (const auto& w : garderoben()) { pruefe(w, koerper(nr % 4), nr); ++nr; } for (int k = 0; k < 4; ++k) pruefe(playerWear(k), koerper(k), 10 + k); for (int k = 1; k <= 12; ++k) pruefe(npcWear(k), koerper(k % 4), 20 + k); printf("    laengster Bau einer Garderobe: %.0f ms\n", most); CHECK(most < 1000, "%.0f ms fuer eine Garderobe", most);
}
static void sitz(int nr) { // Tiefe unter der Haut in allen zwoelf Haltungen. Verglichen wird nur mit Haut, die gezeichnet wird: was das Kleid ausblendet, kann nicht durchstechen
	CHECK(ready(), "die Koerperdatei laedt nicht"); if (!ready()) return; const auto w = garderoben()[size_t(nr)];
	for (int who = 0; who < 2; ++who) { const BodyLook l = koerper(who + nr % 3); const auto f = bodyFit(l); const auto m = outfitMesh(w, f); if (!m) { CHECK(false, "kein Netz"); return; } const auto b = bodyMesh(l, m->hides); std::vector<V3> hp, hn, kp, kn; std::vector<Xf> pose; std::vector<int> ort(b->lod[0].v.size(), 0), wo; for (const SkinPart& q : b->lod[0].parts) if (q.look == 0) for (uint32_t i = q.first; i < q.first + q.count; ++i) { const uint32_t e = b->lod[0].i[i]; const SkinVertex& v = b->lod[0].v[e]; const bool ohr = dist(v.p, f->ear[0]) < .045f || dist(v.p, f->ear[1]) < .045f; ort[e] = ohr ? 0 : gegend(*b, nullptr, v); } for (const SkinVertex& v : m->lod[0].v) wo.push_back(gegend(*m, m.get(), v)); // Ohren liegen unter der Muetze an
		for (int s = 0; s < int(Stance::Count); ++s) { const std::vector<Xf> at = bodyStance(*f, Stance(s)); WearSim sim; sim.settle(*m, at, 0, pose, .5f); haut(*b, at, hp, hn); haut(*m, pose, kp, kn); Netz g(hp); g.teil = &ort; float deep = 0; V3 stelle; int n = 0; size_t wer = 0; for (size_t i = 0; i < kp.size(); ++i) { const int e = g.near(kp[i], {}, hn, wo[i]); if (e < 0) continue; const float d = -dot(kp[i] - hp[size_t(e)], hn[size_t(e)]); if (d > .008f) ++n; if (d > deep) { deep = d; stelle = kp[i]; wer = i; } }
			CHECK(deep < .008f, "Garderobe %d, Koerper %d, %s: %.1f mm unter der Haut bei %.2f %.2f %.2f (%d Ecken), in Ruhe %.3f %.3f %.3f, Farbe %.2f %.2f %.2f, Kinn %.3f", nr, who, stanceName(Stance(s)), double(deep) * 1000, double(stelle.x), double(stelle.y), double(stelle.z), n, double(m->lod[0].v[wer].p.x), double(m->lod[0].v[wer].p.y), double(m->lod[0].v[wer].p.z), double(m->lod[0].v[wer].c.r), double(m->lod[0].v[wer].c.g), double(m->lod[0].v[wer].c.b), double(f->chin.z)); } }
}
TEST(wr_fit0, "Kleidung sitzt: der Held in zwoelf Haltungen, nichts tiefer als 8 mm unter sichtbarer Haut") { sitz(0); }
TEST(wr_fit1, "Kleidung sitzt: Hemd und langer Rock in zwoelf Haltungen") { sitz(1); }
TEST(wr_fit2, "Kleidung sitzt: Kittel, Pluderhose, Strohhut in zwoelf Haltungen") { sitz(2); }
TEST(wr_fit3, "Kleidung sitzt: Robe mit Schaerpe in zwoelf Haltungen") { sitz(3); }
TEST(wr_fit4, "Kleidung sitzt: Wams, Umhang, Handschuhe in zwoelf Haltungen") { sitz(4); }
TEST(wr_fit5, "Kleidung sitzt: Pullover und Wollmuetze in zwoelf Haltungen") { sitz(5); }

TEST(wr_cover, "Kleidung deckt: wo Haut ausgeblendet ist, schliesst Stoff an, kein Loch am Hals, Handgelenk, Bund und Knoechel") {
	CHECK(ready(), "die Koerperdatei laedt nicht"); if (!ready()) return; const BodySkin& S = bodySkin(); int nr = 0;
	for (const auto& w : garderoben()) { const auto f = bodyFit(koerper(nr % 4)); const auto m = outfitMesh(w, f); if (!m) continue; const uint32_t hid = m->hides; const SkinLod& L = m->lod[0]; std::vector<V3> kp; for (const SkinVertex& v : L.v) kp.push_back(v.p); for (size_t t = 0; t + 2 < L.i.size(); t += 3) kp.push_back((L.v[L.i[t]].p + L.v[L.i[t + 1]].p + L.v[L.i[t + 2]].p) * (1 / 3.f)); std::vector<V3> dummy(kp.size(), V3{0, 0, 1}); const Netz g(kp, .07f); int rand = 0, bloss = 0; V3 wo;
		for (size_t t = 0; t < S.tri.size(); t += 3) { bool a = false, b = false; for (size_t e = 0; e < 3; ++e) ((hid >> uint32_t(S.zone[S.tri[t + e]])) & 1u ? a : b) = true; if (!a || !b) continue; ++rand; const V3 p = f->p[S.tri[t]]; if (g.near(p, {0, 0, 1}, dummy) < 0) { ++bloss; wo = p; } }
		CHECK(rand > 0 && bloss * 25 <= rand, "Garderobe %d: %d von %d Randstellen ohne Stoff, etwa bei %.2f %.2f %.2f", nr, bloss, rand, double(wo.x), double(wo.y), double(wo.z)); ++nr; }
}
TEST(wr_move, "Bewegung: im Stand schlafen die Ketten, im Lauf wehen sie nach hinten, nichts reisst, gleiche Schritte ergeben gleiche Lagen") {
	CHECK(ready(), "die Koerperdatei laedt nicht"); if (!ready()) return; const auto f = bodyFit(koerper(1)); const auto m = outfitMesh(playerWear(0), f); if (!m) { CHECK(false, "kein Netz"); return; } CHECK(m->chain.size() >= 12, "%zu Ketten", m->chain.size());
	auto saum = [&](const std::vector<Xf>& at, float cut) { float x = 0; int n = 0; for (const WearChain& c : m->chain) { if (c.kind != 1) continue; const V3 r = m->bones[size_t(c.first)].rest.p; if (r.x > cut) continue; x += at[size_t(c.first + c.n - 1)].p.x - at[0].p.x; ++n; } return n ? x / float(n) : 0.f; };
	WearSim a, b; std::vector<Xf> pa, pb; const std::vector<Xf> still = bodyStance(*f, Stance::Stand); for (int k = 0; k < 600; ++k) a.tick(*m, still, {}, 0, 1 / 60.f, pa); CHECK(a.asleep(), "nach zehn Sekunden Stand wird noch gerechnet"); const float ruhe = saum(pa, .0f); const std::vector<Xf> vor = pa; for (int k = 0; k < 60; ++k) a.tick(*m, still, {}, 0, 1 / 60.f, pa); float d = 0; for (size_t k = 0; k < pa.size(); ++k) d = std::max(d, dist(pa[k].p, vor[k].p)); CHECK(d < 1e-4f, "im Schlaf wandert der Stoff %.2f mm", double(d) * 1000);
	a.reset(); for (int k = 0; k < 150; ++k) { const std::vector<Xf> at = bodyStance(*f, k / 14 % 2 ? Stance::Lauf : Stance::Schritt, {}, Xf{{float(k) / 60 * 5.5f, 0, 0}, {}}); a.tick(*m, at, {}, 0, 1 / 60.f, pa); b.tick(*m, at, {}, 0, 1 / 60.f, pb); for (const Xf& x : pa) if (!std::isfinite(x.p.x + x.p.y + x.p.z + x.q.w)) { CHECK(false, "Lage im Schritt %d nicht endlich", k); return; } }
	CHECK(!a.asleep(), "im Lauf eingeschlafen"); printf("    Saum in Ruhe %.3f, im Lauf %.3f\n", double(ruhe), double(saum(pa, 0))); CHECK(saum(pa, 0) < ruhe - .04f, "der Schoss weht im Lauf nicht: %.3f gegen %.3f", double(saum(pa, 0)), double(ruhe)); d = 0; for (size_t k = 0; k < pa.size(); ++k) d = std::max(d, dist(pa[k].p, pb[k].p)); CHECK(d < 1e-6f, "zwei gleiche Laeufe weichen %.3f mm ab", double(d) * 1000);
	for (const WearChain& c : m->chain) for (int j = 1; j < int(c.n); ++j) { const float L = dist(m->bones[size_t(c.first + j)].rest.p, m->bones[size_t(c.first + j - 1)].rest.p), l = dist(pa[size_t(c.first + j)].p, pa[size_t(c.first + j - 1)].p); CHECK(std::fabs(l - L) < .004f, "Glied %d einer Kette ist %.1f statt %.1f mm lang", j, double(l) * 1000, double(L) * 1000); }
}
TEST(wr_leg, "Bewegung: Schoss und Rock weichen den Beinen aus, in keiner Haltung steckt ein Knie mehr als 4 cm im Stoff") {
	CHECK(ready(), "die Koerperdatei laedt nicht"); if (!ready()) return; for (int nr : {0, 1, 3}) { const auto f = bodyFit(koerper(nr)); const auto m = outfitMesh(garderoben()[size_t(nr)], f); if (!m) continue; std::vector<Xf> p;
		for (Stance s : {Stance::Schritt, Stance::Lauf, Stance::Hieb}) { const auto at = bodyStance(*f, s); WearSim k; k.settle(*m, at, 0, p, 1); for (int q = 0; q < 2; ++q) { const V3 h = at[size_t(onSide(BodyBone::ThighL, q))].p, n = at[size_t(onSide(BodyBone::CalfL, q))].p; float worst = 0; for (const WearChain& c : m->chain) if (c.kind == 1) for (int j = 1; j < int(c.n); ++j) { const V3 x = p[size_t(c.first + j)].p; const float t = clampf(dot(x - h, n - h) / len2(n - h), .15f, 1), r = mix(m->legR[0], m->legR[1], t); if (dot(x - h, n - h) < 0 || dot(x - h, n - h) > len2(n - h)) continue; worst = std::max(worst, r - dist(x, mix(h, n, t))); } CHECK(worst < .04f, "Garderobe %d, %s: Kette %.0f mm im Bein", nr, stanceName(s), double(worst) * 1000); } } }
}
