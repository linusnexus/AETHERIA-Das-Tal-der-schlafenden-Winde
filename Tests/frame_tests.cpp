// Bildvertrag zwischen Kern und Zeichner
#include "Aether/Frame.h"
#include "Aether/FxKit.h"
#include "Aether/Game.h"
#include "test.h"
#include <cstring>
using namespace aether;

TEST(frame_live, "Bild: Kopf und Listen eines laufenden Spiels sind vollständig, endlich und in Grenzen") {
	static Game g = protoGame(); g.addPlayer("a", "A"); static Show s; s.init(g); s.cam.reset(g.players[0].m); Options o; Frame f; for (int i = 0; i < 30; ++i) { g.events.clear(); g.tick(1 / 60.f); s.tick(g, 0, 1 / 60.f, {}, o); f.build(g, s, 0, o, 1 / 60.f, 1920, 1080); }
	const float* h = reinterpret_cast<const float*>(&f.head); for (size_t k = 0; k < sizeof(FrameHead) / 4; ++k) CHECK(std::isfinite(h[k]), "Wert %zu", k); CHECK(f.head.cut[0] == 0); CHECK(f.head.fov[0] > 30 && f.head.fov[0] < 120);
	const auto& V = f.list[size_t(FrameList::FluxV)]; const auto& I = f.list[size_t(FrameList::FluxI)]; const auto* idx = static_cast<const uint32_t*>(I.p); uint32_t top = 0; for (uint32_t k = 0; k < I.n; ++k) top = std::max(top, idx[k]); CHECK(I.n > 3000 && top < V.n, "%u von %u", top, V.n); const auto* d = static_cast<const FluxDraw*>(f.list[size_t(FrameList::Flux)].p); uint32_t sum = 0; for (uint32_t k = 0; k < f.list[size_t(FrameList::Flux)].n; ++k) { CHECK(d[k].first == sum); sum += d[k].count; CHECK(d[k].mat < uint32_t(Mat::Count)); } CHECK(sum == I.n);
	std::vector<uint32_t> rev; for (const auto& q : f.geos) rev.push_back(q.rev); CHECK(f.geos.size() > 50); for (int i = 0; i < 20; ++i) { g.events.clear(); g.tick(1 / 60.f); s.tick(g, 0, 1 / 60.f, {}, o); f.build(g, s, 0, o, 1 / 60.f, 1920, 1080); } int again = 0; for (size_t k = 0; k < rev.size(); ++k) if (f.geos[k].rev != rev[k]) { ++again; printf("  neu: %s\n", f.geos[k].id.c_str()); } CHECK(again <= 1, "%d Netze gingen ohne Grund neu hinueber", again);
	s.cam.out.p += V3{40, 0, 0}; f.build(g, s, 0, o, 1 / 60.f, 1920, 1080); CHECK(f.head.cut[0] == 1);
}
TEST(frame_file, "Bild: Datei für das Studio enthält alles, was die Beschreibung verspricht") {
	const std::string& L = frameLayout(); int deep = 0; for (char c : L) { deep += c == '{' || c == '['; deep -= c == '}' || c == ']'; CHECK(deep >= 0); } CHECK(deep == 0); CHECK(L.find(",}") == std::string::npos && L.find(",]") == std::string::npos); CHECK(L.find("\"vharok\"") != std::string::npos);
	size_t lists = 0; for (size_t p = L.find("\"stride\""); p != std::string::npos; p = L.find("\"stride\"", p + 1)) ++lists; CHECK(lists == size_t(FrameList::Count) + 1, "%zu", lists);
	static Game g = protoGame(); g.addPlayer("a", "A"); static Show s; s.init(g); s.cam.reset(g.players[0].m); Options o; Frame f; g.tick(1 / 60.f); s.tick(g, 0, 1 / 60.f, {}, o);
	auto m = std::make_shared<SkinMesh>(); m->id = "probe"; m->bones = {{"a", -1, {}}}; SkinLod l; for (V3 p : {V3{0, 0, 0}, V3{1, 0, 0}, V3{0, 1, 0}}) { SkinVertex q; q.p = p; q.n = {0, 0, 1}; l.v.push_back(q); } l.i = {0, 1, 2}; l.parts = {{Mat::Stone, 0, 3, 2}}; m->lod.push_back(l); m->bound(); s.stg.body(m, m->restPose(), {}, 5); f.build(g, s, 0, o, 1 / 60.f, 1280, 720);
	int netze = 0, proben = 0; { std::vector<uint8_t> da(s.stg.skins.size()); for (const BodyDraw& q : s.stg.bodies) if (q.mesh >= 0) da[size_t(q.mesh)] = 1; for (size_t k = 0; k < da.size(); ++k) if (da[k] && s.stg.skins[k].m) { netze += int(s.stg.skins[k].m->lod.size()); proben += s.stg.skins[k].m->id == "probe"; } } // jede Stufe jedes gezeigten Koerpers, auch der Wal am Himmel
	std::vector<uint8_t> b; writeFrame(f, s.stg, "{\"name\":\"probe\"}", b); CHECK(b.size() % 4 == 0); auto u = [&](size_t at) { uint32_t x; std::memcpy(&x, &b[at], 4); return x; }; size_t at = 8; int n[8] = {}; while (at + 16 <= b.size()) { const std::string tag(reinterpret_cast<const char*>(&b[at]), 4); const uint32_t bytes = u(at + 12); const char* T[] = {"LAYO", "INFO", "HEAD", "LIST", "SKIN", "PROP", "GEOM"}; for (int k = 0; k < 7; ++k) n[k] += tag == T[k]; at += 16 + (bytes + 3) / 4 * 4; } CHECK(at == b.size()); CHECK(n[0] == 1 && n[1] == 1 && n[2] == 1 && n[3] == int(FrameList::Count) && n[4] == netze && proben == 1 && n[6] > 30, "%d %d von %d, %d Proben, %d", n[3], n[4], netze, proben, n[6]);
	FlatMesh q; flat(*m, 0, q); CHECK(q.v.size() == 3 && q.v[0].w[0] == 255 && q.part[0].look == 2);
}
