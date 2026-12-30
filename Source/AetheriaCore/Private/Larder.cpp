#include "Aether/Larder.h"
#include "Aether/Fauna.h"
#include "Aether/Samen.h"
#include "Aether/Warden.h"
#include "Wardens/Gestalt.h"
#include <string>
#include <vector>

namespace aether {
namespace {
struct Piece { std::string name; int kind, i; bool young; }; // 0 Tier, 1 Nyxar, 2 Aurelion, 3 Sternblume
const std::vector<Piece>& pieces() {
	static const std::vector<Piece> P = [] {
		std::vector<Piece> p; for (int k = 0; k < int(Kin::Count); ++k) { p.push_back({std::string("tier.") + kinDef(Kin(k)).key, 0, k, false}); if (Kin(k) == Kin::Chamois || Kin(k) == Kin::Marmot) p.push_back({p.back().name + ".jung", 0, k, true}); }
		p.push_back({"nyxar", 1, 0, false}); p.push_back({"aurelion", 2, 0, false}); for (int i = 0; i < kSterne; ++i) p.push_back({i ? "sternblume." + std::to_string(i) : std::string("sternblume"), 3, i, false});
		return p; }(); return P;
}
}
int larderParts() { return int(pieces().size()); }
const char* larderName(int k) { return k >= 0 && k < larderParts() ? pieces()[size_t(k)].name.c_str() : ""; }
const char* larderSkin(int k) { if (k < 0) return ""; if (k < larderParts()) { const int a = pieces()[size_t(k)].kind; return a == 0 ? "tier" : a == 3 ? "sternblume" : larderName(k); }
	static const std::vector<const char*> h = [] { std::vector<const char*> o; for (int i = 0; i < int(wardenDefs().size()); ++i) if (hatGestalt(i)) o.push_back(wardenSkin(i)); return o; }(); const size_t j = size_t(k - larderParts()); return j < h.size() ? h[j] : ""; }
void larderPart(int k) {
	if (k < 0 || k >= larderParts()) return; const Piece& p = pieces()[size_t(k)];
	if (p.kind == 0) { Beast b; b.kin = Kin(p.i); b.young = p.young; b.mood = b.kin == Kin::Eagle ? Mood::Soar : Mood::Graze; BodyCall c; (void)beastBody(b, FaunaView{}, 0, {9, 0, 1}, [](float, float, float) { return 0.f; }, c); }
	else if (p.kind == 1) growNyxar(); else if (p.kind == 2) growAurelion(); else { (void)sternBlume(p.i); (void)sternSamen(p.i); }
}
void larderAll() { for (int k = 0; k < larderParts(); ++k) larderPart(k); for (int i = 0; i < int(wardenDefs().size()); ++i) (void)wardenLook(i); }
} // namespace aether
