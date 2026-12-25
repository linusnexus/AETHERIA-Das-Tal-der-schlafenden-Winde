#include "Aether/World.h"
#include "test.h"
#include <malloc.h>
#include <atomic>
#include <cstdlib>
#include <new>
using namespace aether;
static std::atomic<long long> now{0}, top{0};
void* operator new(size_t n) { void* p = std::malloc(n); const long long k = now += (long long)malloc_usable_size(p); long long t = top; while (k > t && !top.compare_exchange_weak(t, k)) {} return p; }
void operator delete(void* p) noexcept { if (p) now -= (long long)malloc_usable_size(p); std::free(p); }
void operator delete(void* p, size_t) noexcept { if (p) now -= (long long)malloc_usable_size(p); std::free(p); }
TEST(zz_speicher, "ZZ Speicher") {
	static World w; for (int i = 0; i < World::kParts; ++i) { top = now.load(); w.buildPart(i, false); std::printf("Teil %d: danach %lld MB, Spitze %lld MB\n", i, now / 1000000, top / 1000000); }
	size_t vs = 0, vc = 0, is = 0, ic = 0, cs = 0, cc = 0; auto add = [&](const Geo& g) { for (const Mesh& m : g.m) { vs += m.v.size() * sizeof(Vertex); vc += m.v.capacity() * sizeof(Vertex); is += m.i.size() * 4; ic += m.i.capacity() * 4; } cs += g.col.size() * sizeof(Tri); cc += g.col.capacity() * sizeof(Tri); };
	for (const Geo& g : w.geos) add(g); std::printf("geos v %zu/%zu i %zu/%zu col %zu/%zu MB\n", vs >> 20, vc >> 20, is >> 20, ic >> 20, cs >> 20, cc >> 20); vs = vc = is = ic = cs = cc = 0; for (const Geo& g : w.chunks) add(g); std::printf("chunks v %zu/%zu i %zu/%zu\n", vs >> 20, vc >> 20, is >> 20, ic >> 20); vs = vc = is = ic = 0; for (const Geo& g : w.protos) add(g); std::printf("protos v %zu/%zu\n", vs >> 20, vc >> 20);
	std::printf("inst %zu grass %zu (je %zu) MB, tris %zu MB\n", w.inst.capacity() * sizeof(w.inst[0]) >> 20, w.grass.capacity() * sizeof(w.grass[0]) >> 20, sizeof(w.grass[0]), w.col.count() * sizeof(Tri) >> 20);
}
