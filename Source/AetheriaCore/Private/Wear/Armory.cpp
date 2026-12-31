// Ruestkammer: Verzeichnis der 27 Saetze, Weg von der Tasche zum Aussehen
#include "Aether/Armor.h"
#include "Aether/Items.h"
#include "Armory.h"
#include <algorithm>
#include <deque>
#include <utility>

namespace aether {
const std::vector<ArmorLook>& armorLooks() {
	using W = ArmorWeight; static const std::vector<ArmorLook> d{
		{"wander", W::Leder, false, hex(0x7d4f2e), hex(0xd9cdb4), hex(0x8c9a6b)}, {"saeumer", W::Platte, false, hex(0x8d949a), hex(0x6e4a2f), hex(0xc99a4b), true}, {"loden", W::Stoff, false, hex(0x55624f), hex(0x8f9c9b), hex(0xc58b3c)},
		{"stein", W::Platte, false, hex(0x6f7780), hex(0x8a6a48), hex(0xb57a45)}, {"tang", W::Platte, false, hex(0x2f7f80), hex(0xd99a9a), hex(0xeae6d8)}, {"falter", W::Stoff, true, hex(0xe6dcc4), hex(0x6f7b93), hex(0xc9d2dc), true},
		{"gras", W::Leder, false, hex(0xd2ad5a), hex(0x6fa3c4), hex(0xf2ead6), true}, {"dorn", W::Leder, true, hex(0x2f4a35), hex(0xd98a94), hex(0xe0b04c)}, {"nacht", W::Platte, false, hex(0x566076), hex(0x8f9fb2), hex(0xa98a4c)},
		{"garten", W::Stoff, true, hex(0xf1e9d6), hex(0x86b0cf), hex(0x7f9d58), true}, {"sonne", W::Platte, false, hex(0xefe7d4), hex(0xd9ab4e), hex(0x7fb2d6), true}, {"wal", W::Platte, false, hex(0xe4d9bc), hex(0x4a3428), hex(0xe0a040), true}, {"scherbe", W::Leder, false, hex(0xbfdfe6), hex(0xe7a9b4), hex(0x4a5058)},
		{"firn", W::Leder, false, hex(0xe9edef), hex(0x5f93b5), hex(0xd9c7a0)}, {"schlacke", W::Platte, false, hex(0x35322f), hex(0xe8893a), hex(0x8a6f58), true}, {"tinte", W::Stoff, false, hex(0x1e2f6e), hex(0xf0ead8), hex(0xd0a848), true}, {"stunde", W::Stoff, false, hex(0xd9b66b), hex(0x2f4f8a), hex(0xf0e8d4)},
		{"sturm", W::Leder, false, hex(0x3f5f86), hex(0xeef1f2), hex(0xb8733f), true}, {"kristall", W::Platte, false, hex(0xcfe3ea), hex(0x1d2027), hex(0x9fb4d8), true}, {"koenig", W::Platte, false, hex(0xb08d4a), hex(0xe5ddc8), hex(0x26344f), true},
		{"spiegel", W::Platte, false, hex(0xc3ccd4), hex(0xe6dcdf), hex(0x20242c), true}, {"finster", W::Stoff, false, hex(0x1c2030), hex(0xf4f1e8), hex(0x7d8598), true}, {"mond", W::Platte, false, hex(0xb4bcc8), hex(0x26304c), hex(0xd8c88c), true}, {"urgewebe", W::Stoff, true, hex(0xe3d8c0), hex(0x1b1a1c), hex(0xc8402c), true},
		{"motte", W::Stoff, true, hex(0x5a6f8c), hex(0xdfe6ee), hex(0xb9c7a4), true}, {"glocke", W::Platte, false, hex(0x3f7f78), hex(0x9a7440), hex(0xd8b25c)}, {"krone", W::Leder, true, hex(0x5a4128), hex(0x6f8a45), hex(0xd9a83c), true},
	}; return d;
}
namespace {
constexpr uint32_t zb(Zone z) { return zoneBit(z); }
constexpr uint32_t kHides[4] = {0, zb(Zone::Brust) | zb(Zone::Bauch) | zb(Zone::Huefte) | kNoUnder | zb(Zone::OberarmL) | zb(Zone::OberarmR) | zb(Zone::UnterarmL) | zb(Zone::UnterarmR), zb(Zone::HandL) | zb(Zone::HandR), zb(Zone::Huefte) | kNoUnder | zb(Zone::OberschenkelL) | zb(Zone::OberschenkelR) | zb(Zone::UnterschenkelL) | zb(Zone::UnterschenkelR) | zb(Zone::FussL) | zb(Zone::FussR)};
constexpr const char* kTeil[4] = {"kopf", "brust", "haende", "beine"}; constexpr WearSlot kPlatz[4] = {WearSlot::Kopf, WearSlot::Brust, WearSlot::Haende, WearSlot::Beine};
template <size_t N> void teil(WearKit& k, const WearArgs& a) { armorPiece(k, a, int(N / 4), int(N % 4)); }
template <size_t... N> constexpr std::array<void (*)(WearKit&, const WearArgs&), sizeof...(N)> teile(std::index_sequence<N...>) { return {&teil<N>...}; }
int platzVon(GearSlot s) { return int(s) - int(GearSlot::Head); }
}
const WearDef* armorDef(const std::string& id) {
	if (id.compare(0, 5, "satz.") != 0) return nullptr;
	static const std::vector<WearDef> d = [] { // die Woerter leben so lange wie das Programm
		static std::deque<std::string> wort; static constexpr auto bau = teile(std::make_index_sequence<kArmorSets * 4>()); std::vector<WearDef> v; const auto& L = armorLooks();
		for (size_t s = 0; s < L.size() && s < size_t(kArmorSets); ++s) for (size_t p = 0; p < 4; ++p) { WearDef q; wort.push_back(std::string("satz.") + L[s].set + "." + kTeil[p]); q.id = wort.back().c_str(); q.name = s < setDefs().size() ? setDefs()[s].name : ""; q.slot = kPlatz[p]; q.hides = kHides[p]; q.build = bau[s * 4 + p]; q.lay = p == 0 ? (L[s].crown ? 79 : 90) : p == 1 ? 52 : p == 2 ? 90 : 22; q.base.main = L[s].main; q.base.second = L[s].second; q.base.trim = L[s].trim; q.base.seed = uint32_t(s * 4 + p + 1); v.push_back(q); } return v; }();
	for (const WearDef& q : d) if (id == q.id) return &q; return nullptr;
}
bool gearPlain(const Gear& g) { return g.id >= 1 && g.id <= 5 && g.level == 1 && g.def.compare(0, 12, "satz.wander.") == 0; }
std::vector<Wearing> gearOn(const Pack* p, std::vector<Wearing> v) {
	if (!p) return v; for (GearSlot s : {GearSlot::Legs, GearSlot::Chest, GearSlot::Hands, GearSlot::Head}) {
		const Gear* g = p->at(s); if (!g || gearPlain(*g)) continue; const WearDef* d = armorDef(g->def); if (!d || d->slot != kPlatz[size_t(platzVon(s))]) continue;
		v.erase(std::remove_if(v.begin(), v.end(), [&](const Wearing& q) { const WearDef* o = wearDef(q.id); if (!o || armorDef(q.id)) return false;
			switch (s) { case GearSlot::Head: return o->slot == WearSlot::Kopf && !o->extra; /* der Schal bleibt */ case GearSlot::Hands: return o->slot == WearSlot::Haende;
			case GearSlot::Chest: return o->slot == WearSlot::Brust || o->slot == WearSlot::Umhang || (o->slot == WearSlot::Kopf && o->extra) || (o->slot == WearSlot::Beine && o->extra); // Hemd, Jacke, Umhang, Schal, Guertel: der Harnisch bringt alles selbst mit
			default: return o->slot == WearSlot::Fuesse || (o->slot == WearSlot::Beine && !o->extra); } }), v.end());
		Wearing w{d->id, d->base}; w.a.rarity = uint8_t(std::min(int(g->rar), int(Rarity::Count) - 1)); size_t at = v.size(); while (at > 0) { const WearDef* o = wearDef(v[at - 1].id); if (!o || o->lay <= d->lay) break; --at; } v.insert(v.begin() + ptrdiff_t(at), w);
	}
	return v;
}
static int satzVon(const Wearing& w) { if (w.id.compare(0, 5, "satz.") != 0) return -1; const auto& L = armorLooks(); for (size_t i = 0; i < L.size(); ++i) { const size_t n = std::char_traits<char>::length(L[i].set); if (w.id.compare(5, n, L[i].set) == 0 && w.id.size() > 5 + n && w.id[5 + n] == '.') return int(i); } return -1; }
bool gearBack(const std::vector<Wearing>& v) { for (const Wearing& w : v) if (const int i = satzVon(w); i >= 0 && armorLooks()[size_t(i)].back && w.id.find(".brust") != std::string::npos) return true; return false; }
ArmorAura armorAura(const std::vector<Wearing>& v) { // Farbe vom Bruststueck, sonst vom ersten Stueck
	ArmorAura a; bool brust = false; for (const Wearing& w : v) { const int i = satzVon(w); if (i < 0 || w.a.rarity < 4) continue; a.k += w.a.rarity > 4 ? .25f : .125f; const bool b = w.id.find(".brust") != std::string::npos; if (brust || (!b && a.k > .25f)) continue; brust = b; const ArmorLook& L = armorLooks()[size_t(i)]; const Col hell = L.main.r + L.main.g + L.main.b > L.trim.r + L.trim.g + L.trim.b ? L.main : L.trim; a.c = std::string(L.set) == "urgewebe" ? hex(0xffe6b8) : mix(hell, hex(0xfff0d0), .45f); } return a;
}
uint64_t gearStamp(const Pack* p) { uint64_t h = 14695981039346656037ull; if (p) for (GearSlot s : {GearSlot::Head, GearSlot::Chest, GearSlot::Hands, GearSlot::Legs}) { const Gear* g = p->at(s); if (g && gearPlain(*g)) g = nullptr; h = (h ^ (uint64_t(s) + 1)) * 1099511628211ull; if (!g) continue; for (char c : g->def) h = (h ^ uint8_t(c)) * 1099511628211ull; h = (h ^ (uint64_t(g->rar) + 100)) * 1099511628211ull; } return h; }
} // namespace aether
