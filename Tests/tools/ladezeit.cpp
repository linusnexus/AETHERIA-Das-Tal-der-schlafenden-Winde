// Wohin geht die Ladezeit im Kern? Baut die Welt mit genau den Rufen des Browsers (Web/spiel.cpp) und nennt je Abschnitt die Prozessorzeit und eine Pruefsumme.
// Aufruf: aether_ladezeit [vorrat.bin] [profil=<datei>] [tief]. vorrat.bin: Haeute der Tiere, wird angelegt, wenn sie fehlt. profil: Stapel alle 4 ms, lesbar mit Tests/tools/profil.py. tief: auch Kollision und Land abtasten.
// Zwei Fassungen des Kerns bauen dieselbe Welt, wenn alle Pruefsummen gleich sind.
#include "../../Web/spiel.cpp"
#include "Aether/Outer.h"
#include "../../Source/AetheriaCore/Private/Wardens/Gestalt.h"
#include <csignal>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <execinfo.h>
#include <fstream>
#include <map>
#include <sys/time.h>
#include <unistd.h>

namespace {
struct Summe { // FNV ueber 8 Byte auf einmal; nur feste Werte, nie Fuellbytes von Strukturen
	uint64_t h = 1469598103934665603ull;
	void roh(const void* p, size_t n) { const uint8_t* b = static_cast<const uint8_t*>(p); for (; n >= 8; n -= 8, b += 8) { uint64_t x; std::memcpy(&x, b, 8); h = (h ^ x) * 1099511628211ull; h ^= h >> 29; } for (; n; --n, ++b) h = (h ^ *b) * 1099511628211ull; }
	template <class T> void z(const T& x) { static_assert(std::is_arithmetic_v<T> || std::is_enum_v<T>); roh(&x, sizeof x); }
	void t(const std::string& s) { z(s.size()); roh(s.data(), s.size()); }
	void v(V3 a) { z(a.x); z(a.y); z(a.z); } void c(const Col& a) { z(a.r); z(a.g); z(a.b); z(a.a); } void q(const Quat& a) { z(a.x); z(a.y); z(a.z); z(a.w); } void x(const Xf& a) { v(a.p); q(a.q); }
	void m(const Mesh& a) { z(a.v.size()); for (const Vertex& e : a.v) { v(e.p); v(e.n); c(e.c); z(e.u); z(e.v); } z(a.i.size()); roh(a.i.data(), a.i.size() * sizeof a.i[0]); }
	void d(const Tri& a) { v(a.a); v(a.b); v(a.c); z(a.mat); z(a.flags); } void d(const std::vector<Tri>& a) { z(a.size()); for (const Tri& e : a) d(e); }
	void g(const Geo& a) { t(a.id); for (const Mesh& e : a.m) m(e); d(a.col); }
	void i(const std::vector<Inst>& a) { z(a.size()); for (const Inst& e : a) { z(e.proto); x(e.x); z(e.scale); c(e.tint); } }
};
double rechenzeit() { timespec t; clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &t); return double(t.tv_sec) * 1e3 + double(t.tv_nsec) / 1e6; }

constexpr int kTief = 48; struct Stapel { int n = 0, teil = 0; void* p[kTief]; }; std::vector<Stapel> stapel; volatile int stapelZahl = 0, teilJetzt = -1;
void probe(int) { const int k = __sync_fetch_and_add(&stapelZahl, 1); if (size_t(k) < stapel.size()) { stapel[size_t(k)].teil = teilJetzt; stapel[size_t(k)].n = backtrace(stapel[size_t(k)].p, kTief); } }

Summe netze; size_t netzEcken = 0; // was der Zeichner beim Start bekommt
void upload(const char* id, int mat, const void* v, int nv, const void* i, int ni, const void* inst, int n) { netze.t(id); netze.z(mat); netze.roh(v, size_t(nv) * 28); netze.roh(i, size_t(ni) * 4); netze.roh(inst, size_t(n) * 48); netzEcken += size_t(nv); }

Summe bauten; size_t bautenZahl = 0; // vor start genommen: danach sind die Ecken gepackt (World::packen)
void welt(const World& w) {
	const auto sag = [](const char* n, const Summe& s, size_t zahl) { std::printf("  %-14s %016llx  %zu\n", n, static_cast<unsigned long long>(s.h), zahl); };
	{ Summe s; for (float h : w.terrain.h) s.z(h); for (V3 n : w.terrain.nrm) s.v(n); for (const Col& c : w.terrain.mask) s.c(c); for (const auto* l : {&w.terrain.streams, &w.terrain.trails}) for (const Polyline& p : *l) { s.t(p.id); for (const PolyPt& q : p.pts) { s.v(q.p); s.z(q.w); } } sag("Gelaende", s, w.terrain.h.size()); }
	const auto geos = [&](const char* n, const std::vector<Geo>& a) { Summe s; size_t t = 0; for (const Geo& g : a) { s.g(g); t += g.triangles(); } sag(n, s, t); }; std::printf("  %-14s %016llx  %zu\n", "Bauten", static_cast<unsigned long long>(bauten.h), bautenZahl); geos("Kacheln", w.chunks); geos("Pflanzen", w.protos);
	{ Summe s; s.i(w.inst); s.i(w.grass); sag("Standorte", s, w.inst.size() + w.grass.size()); }
	{ Summe s; for (const Dyn& d : w.dyn) { s.t(d.id); s.g(d.geo); s.x(d.rest); } for (const Door& d : w.doors) { s.t(d.id); s.z(d.dyn); s.v(d.center); s.v(d.half); s.z(d.yaw); s.t(d.label); s.z(d.openAngle); } sag("Bewegliches", s, w.dyn.size()); }
	{ Summe s; for (const Light& l : w.lights) { s.v(l.p); s.c(l.c); s.z(l.radius); s.z(l.power); s.z(l.nightOnly); s.z(l.indoor); } sag("Lichter", s, w.lights.size()); }
	{ Summe s; for (const Place& p : w.places) { s.t(p.id); s.t(p.name); s.t(p.building); s.z(p.kind); s.v(p.p); s.z(p.floor); s.z(p.nav); s.z(p.gated); } for (const Seat& p : w.seats) { s.t(p.id); s.v(p.p); s.z(p.yaw); s.v(p.up); s.z(p.wade); } for (const PolyPt& p : w.canal) { s.v(p.p); s.z(p.w); } sag("Orte", s, w.places.size()); }
	{ Summe s; for (const NavNode& n : w.nav.n) { s.t(n.id); s.v(n.p); for (int k : n.to) s.z(k); } for (const auto& [k, i] : w.nav.byId) { s.t(k); s.z(i); } sag("Wege", s, w.nav.n.size()); }
	{ Summe s; s.m(w.water); s.m(w.cloudSea); s.m(w.fall); for (const Sheet& a : w.sheets) { s.t(a.id); s.z(a.fall); s.m(a.m); } sag("Wasser", s, w.sheets.size()); }
	{ Summe s; for (const Block& b : w.blocks) { s.t(b.id); s.g(b.full); s.g(b.room); s.g(b.fein); s.g(b.away); s.v(b.mid); s.z(b.r); } for (const BlockSet& b : w.sets) { s.z(b.block); s.x(b.x); s.z(b.village); } sag("Doerfer", s, w.sets.size()); }
	{ Summe s; s.d(w.col.all()); for (const DynBox& b : w.col.boxes) { s.v(b.c); s.v(b.h); s.q(b.q); s.z(b.on); s.z(b.mat); s.z(b.flags); } sag("Kollision", s, w.col.count()); }
	{ Summe s; s.g(g.buildGeo); sag("Umbauten", s, g.buildGeo.triangles()); }
	{ Summe s; size_t n = 0; for (int i = 0; i < int(wardenDefs().size()); ++i) if (const auto L = wardenLook(i)) { const auto m = L->netz(); for (const SkinLod& l : m->lod) { for (const SkinVertex& q : l.v) { s.v(q.p); s.v(q.n); s.z(q.u); s.z(q.v); s.c(q.c); for (int k = 0; k < 4; ++k) { s.z(q.b[k]); s.z(q.w[k]); } } s.roh(l.i.data(), l.i.size() * 4); for (const SkinPart& p : l.parts) { s.z(p.first); s.z(p.count); } n += l.v.size(); } } sag("Hueter", s, n); }
}
// Strahlen und Kapseln durch die ganze Welt: prueft auch die Reihenfolge im Gitter und das Land samt Pflanzenkoerpern
void tief(const World& w) {
	const auto sag = [](const char* n, const Summe& s) { std::printf("  %-14s %016llx\n", n, static_cast<unsigned long long>(s.h)); }; Rng r(4711); const auto f = [&](float a, float b) { return a + (b - a) * r.f(); };
	{ Summe s; std::vector<Contact> c; for (int k = 0; k < 120000; ++k) { const bool tal = k % 3 != 0; const float R = tal ? 300.f : 1200.f; V3 o{f(-R, R), f(-R, R), 0}; const float z = k % 7 == 1 ? f(230, 700) : k % 7 == 2 ? f(-900, -60) : w.ground({o.x, o.y, 200}) + f(0, 12); o.z = z; const RayHit h = w.col.ray(o, norm(V3{f(-1, 1), f(-1, 1), f(-1, .3f)}), 60, k % 2 != 0); s.z(h.hit); s.z(h.t); s.v(h.p); s.v(h.n); s.z(h.mat); c.clear(); w.col.capsule(o, o + V3{0, 0, 1.2f}, .4f, c); for (const Contact& q : c) { s.v(q.n); s.z(q.depth); s.v(q.p); s.z(q.mat); s.z(q.flags); } } sag("Tasten", s); }
	{ Summe s; for (int y = -1270; y < 1270; y += 7) for (int x = -1270; x < 1270; x += 7) { s.z(landGround(float(x), float(y))); s.v(landNormal(float(x), float(y))); const LandWater q = landWater(float(x), float(y)); s.z(q.z); s.v(q.flow); s.t(q.id); } sag("Landboden", s); }
	{ // Je Kachel sortiert: in welcher Reihenfolge der Nachschub kam, haengt nur davon ab, wer zuerst wohin geschaut hat
		std::vector<uint8_t> o; w.col.outer->write(o); std::vector<uint32_t> u(o.size() / 4); std::memcpy(u.data(), o.data(), u.size() * 4); Summe s; size_t k = 0; const auto kopf = [&](size_t n) { s.roh(&u[k], n * 4); k += n; };
		const auto satz = [&](size_t breit) { const size_t n = u[k]; kopf(1); std::vector<std::vector<uint32_t>> l; for (size_t i = 0; i < n; ++i, k += breit) l.emplace_back(u.begin() + ptrdiff_t(k), u.begin() + ptrdiff_t(k + breit)); std::sort(l.begin(), l.end()); for (const auto& e : l) s.roh(e.data(), breit * 4); };
		kopf(1); const size_t formen = u[k]; kopf(1); for (size_t i = 0; i < formen; ++i) satz(10); satz(15); for (int t = 0; t < Outer::kTiles * Outer::kTiles; ++t) { satz(10); satz(6); satz(1); } if (k != u.size()) std::puts("  Landkoerper: Aufbau unbekannt"); sag("Landkoerper", s); }
}
} // namespace
void standorte(const char* id, const void* p, int n) { netze.t(id); netze.roh(p, size_t(n) * 48); }

int main(int argc, char** argv) {
	std::string vorrat, profil; bool ganz = false; for (int i = 1; i < argc; ++i) { const std::string a = argv[i]; if (a.rfind("profil=", 0) == 0) profil = a.substr(7); else if (a == "tief") ganz = true; else vorrat = a; }
	if (!vorrat.empty()) { std::string d; if (FILE* q = std::fopen(vorrat.c_str(), "rb")) { char b[65536]; for (size_t n; (n = std::fread(b, 1, sizeof b, q)) > 0;) d.append(b, n); std::fclose(q); } else { peltKeep(true); larderAll(); const std::string t = peltFile(); if (FILE* o = std::fopen(vorrat.c_str(), "wb")) { std::fwrite(t.data(), 1, t.size(), o); std::fclose(o); } std::printf("Vorrat angelegt, jetzt noch einmal aufrufen\n"); return 0; } if (!vorratOeffnen(reinterpret_cast<const uint8_t*>(d.data()), d.size())) std::printf("Vorrat passt nicht\n"); }
	if (!profil.empty()) { void* p[4]; backtrace(p, 4); stapel.resize(120000); struct sigaction a{}; a.sa_handler = probe; a.sa_flags = SA_RESTART; sigaction(SIGPROF, &a, nullptr); const itimerval t{{0, 4000}, {0, 4000}}; setitimer(ITIMER_PROF, &t, nullptr); }
	const double t0 = rechenzeit(); double t = t0; const auto uhr = [&](const char* n) { const double j = rechenzeit(); std::printf("%-10s %8.0f ms\n", n, j - t); std::fflush(stdout); t = j; };
	for (int k = 0; k < bauTeile(); ++k) { teilJetzt = k; bauTeil(k); uhr(("teil " + std::to_string(k)).c_str()); } std::printf("welt       %8.0f ms\n", t - t0);
	teilJetzt = 98; size_t n = 0; for (const auto& a : g.world.geos) for (const auto& m : a.m) n += m.v.size(); const std::vector<uint8_t> licht(n, 255); for (auto& a : g.world.geos) { for (auto& m : a.m) for (auto& v : m.v) v.c.a = 1; /* wie das Licht aus lauter 255 */ bauten.g(a); bautenZahl += a.triangles(); } t = rechenzeit(); teilJetzt = 20; if (!start(licht.data(), licht.size())) { std::printf("Start misslingt\n"); return 1; } uhr("start");
	teilJetzt = 21; std::multimap<double, std::string> stueck; const double v0 = rechenzeit(); (void)vorratTeile(); stueck.emplace(v0 - rechenzeit(), "zaehlen"); for (int k = 0; k < vorratTeile(); ++k) { const double a = rechenzeit(); vorratTeil(k); stueck.emplace(a - rechenzeit(), larderName(k)); } uhr("vorrat"); { int n = 0; for (const auto& [ms, name] : stueck) if (++n <= 6) std::printf("  %-16s %5.0f ms\n", name.c_str(), -ms); } teilJetzt = 99;
	if (!profil.empty()) { const itimerval aus{}; setitimer(ITIMER_PROF, &aus, nullptr); if (FILE* o = std::fopen(profil.c_str(), "w")) { std::ifstream karte("/proc/self/maps"); std::string z; std::getline(karte, z); std::fprintf(o, "basis %s\n", z.substr(0, z.find('-')).c_str()); for (int k = 0; k < std::min(int(stapelZahl), int(stapel.size())); ++k) { std::fprintf(o, "%d", stapel[size_t(k)].teil); for (int i = 2; i < stapel[size_t(k)].n; ++i) std::fprintf(o, " %p", stapel[size_t(k)].p[i]); std::fprintf(o, "\n"); } std::fclose(o); } }
	std::printf("Pruefsummen\n"); welt(g.world); std::printf("  %-14s %016llx  %zu\n", "Startnetze", static_cast<unsigned long long>(netze.h), netzEcken); { Summe s; s.t(g.save()); std::printf("  %-14s %016llx\n", "Spielstand", static_cast<unsigned long long>(s.h)); } if (ganz) tief(g.world);
	return 0;
}
