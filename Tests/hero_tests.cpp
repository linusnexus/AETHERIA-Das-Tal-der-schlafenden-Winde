// Held: Vorlagen, Ablage, Netztext, alte Staende, Zufall, Bewohner
#include "Aether/Folk.h"
#include "Aether/Game.h"
#include "Aether/Hero.h"
#include "test.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
using namespace aether;

static std::string slurp(const std::string& p) { std::ifstream f(p, std::ios::binary); std::stringstream s; s << f.rdbuf(); return s.str(); }
static bool plain(const char* t) { // Schweizer Schreibung, kein Titel in Grossbuchstaben
	if (std::strstr(t, "ß") || std::strstr(t, "\"") || std::strstr(t, "  ") || std::strstr(t, "--")) return false; int run = 0; for (const char* c = t; *c; ++c) { run = *c >= 'A' && *c <= 'Z' ? run + 1 : 0; if (run > 2) return false; } return true;
}
static float hueOf(uint32_t c, float& sat_, float& val) { const float r = float(c >> 16) / 255, g = float(c >> 8 & 255) / 255, b = float(c & 255) / 255, hi = std::max({r, g, b}), lo = std::min({r, g, b}), d = hi - lo; sat_ = hi > 0 ? d / hi : 0; val = hi; if (d < 1e-5f) return 0; float h = hi == r ? 60 * (g - b) / d : hi == g ? 120 + 60 * (b - r) / d : 240 + 60 * (r - g) / d; return h < 0 ? h + 360 : h; }
static HeroLook known(HeroLook l) { if (wearDefs().empty()) for (HeroWear& w : l.wear) w = {}; if (shapeDefs().empty()) for (float& k : l.body.k) k = 0; return l; } // solange Garderobe und Regler fehlen, merkt sie sich niemand
static bool vermilion(Col c) { float s, v; const float h = hueOf(hexOf(c), s, v); return (h < 18 || h > 346) && s > .62f && v > .55f; }

TEST(hero_defs, "Held: neun Vorlagen mit Herkunft, Waffe, Werten und eigenem Aussehen") {
	const auto& D = heroDefs(); CHECK(int(D.size()) == kHeroes); std::set<int> arms, folks; std::set<std::string> id, hair; std::set<uint64_t> look;
	for (size_t i = 0; i < D.size(); ++i) {
		const HeroDef& d = D[i]; id.insert(d.id); arms.insert(int(d.start.arm)); folks.insert(d.look.body.folk); hair.insert(d.look.hair); look.insert(d.look.key()); CHECK(d.start.held == i + 1, "%s", d.id); int sum = 0; for (uint8_t t : d.start.trait) { sum += t; CHECK(t >= kTraitMin && t <= kTraitMax, "%s", d.id); } CHECK(sum == kTraitSum, "%s %d", d.id, sum);
		int ends = 0; const std::string f = d.from; for (size_t k = 0; k < f.size(); ++k) if ((f[k] == '.' || f[k] == '!' || f[k] == '?') && (k + 1 == f.size() || f[k + 1] == ' ')) ++ends; CHECK(ends == 3, "%s: %d Saetze", d.id, ends); CHECK(f.size() < 300, "%s: %zu Zeichen", d.id, f.size()); CHECK(std::strlen(d.line) < 90, "%s", d.id); CHECK(plain(d.from) && plain(d.line) && plain(d.name), "%s", d.id);
		HeroLook l = d.look; clampHero(l); CHECK(l.hair == d.look.hair && l.beard == d.look.beard && l.brow == d.look.brow, "%s: Haar gibt es nicht", d.id); if (!wearDefs().empty()) for (size_t p = 0; p < size_t(Peg::Count); ++p) if (uint8_t c = 0; const WearDef* q = wearLike(d.look.wear[p].id, c)) CHECK(l.wear[p].id == q->id, "%s: Stueck %s fehlt in der Garderobe", d.id, d.look.wear[p].id.c_str());
		for (Dye k : {Dye::Stoff, Dye::Zweit, Dye::Leder}) CHECK(!vermilion(d.look[k]), "%s: Zinnober gehoert den Schnueren", d.id); CHECK(heroScore(l) > .62f, "%s: %.2f", d.id, double(heroScore(l)));
	}
	CHECK(id.size() == 9 && arms.size() == 8 && look.size() == 9 && hair.size() == 9, "%zu %zu %zu %zu", id.size(), arms.size(), look.size(), hair.size()); CHECK(folks.size() == size_t(Volk::Count), "alle sieben Voelker");
	for (int a = 0; a < int(Arm::Count); ++a) { const ArmDef& q = armDef(Arm(a)); CHECK(q.id && plain(q.name) && plain(q.text)); } for (int t = 0; t < int(Trait::Count); ++t) CHECK(plain(traitDef(Trait(t)).text)); for (const DyeFamily& f : dyeFamilies()) CHECK(plain(f.name) && !vermilion(f.dye[0]) && !vermilion(f.dye[1]) && !vermilion(f.dye[3]), "%s", f.id);
}
TEST(hero_keep, "Held: Ablage als Fakten, hin und zurück ohne Verlust") {
	for (uint32_t s = 1; s <= 200; ++s) {
		HeroLook l = known(heroDice(s)); Facts f; HeroStart a; a.held = uint8_t(s % 7); a.arm = Arm(s % 8); a.trait[0] = 5; a.trait[1] = 1; CHECK(!heroKnown(f, "x1")); f.set("p.x1.klinge", 1); f.set("p.x10.aus.volk", 3); heroKeep(f, "x1", l, a); CHECK(heroKnown(f, "x1") && !heroKnown(f, "x2")); const HeroLook m = heroOf(f, "x1"); Facts g; heroKeep(g, "x1", m, a);
		size_t n = 0; for (const auto& q : f.v) if (q.first.rfind("p.x1.", 0) == 0 && q.first != "p.x1.klinge") { ++n; CHECK(g.get(q.first) == q.second, "%s %.0f %.0f", q.first.c_str(), double(q.second), double(g.get(q.first))); CHECK(q.second == std::floor(q.second) && q.second >= 1 && q.second <= 16777216.f, "%s", q.first.c_str()); } CHECK(n < 110, "%zu Eintraege", n); CHECK(f.get("p.x1.klinge") == 1 && f.get("p.x10.aus.volk") == 3); CHECK(m.key() == heroOf(g, "x1").key() && m.key() == l.key());
		const HeroStart b = startOf(f, "x1"); CHECK(b.held == a.held && b.arm == a.arm); if (s > 1) { const uint64_t k = heroStamp(f, "x1"); HeroLook q = l; q.hairC.root = q.hairC.root * .5f; heroKeep(f, "x1", q, a); CHECK(heroStamp(f, "x1") != k); }
	}
	Facts f; HeroLook l = playerHero(1); const HeroLook d = heroOf(f, "neu", 1); CHECK(d.key() == l.key(), "ohne Eintrag wie frueher");
}
TEST(hero_net, "Held: Netztext kurz, geprüft und robust") {
	for (uint32_t s = 1; s <= 200; ++s) { const HeroLook l = known(heroDice(s)); const std::string t = packHero(l); CHECK(t.size() <= 190, "%zu", t.size()); HeroLook m; CHECK(readHero(t, m)); CHECK(packHero(m) == t, "Saat %u", s); Order o; o.k = Ord::Use; o.s = t; o.n = packStart({3, Arm::Bow, {2, 4, 4, 2}}); Order q; CHECK(readOrder(packOrder(o), q) && q.s == t && q.n == o.n, "passt nicht in einen Auftrag"); }
	HeroStart a; CHECK(readStart(packStart({3, Arm::Bow, {2, 4, 4, 2}}), a) && a.held == 3 && a.arm == Arm::Bow && a.trait[1] == 4); CHECK(readStart(packStart({3, Arm::Bow, {6, 6, 6, 6}}), a) && a.trait[0] == 3, "geschenkte Werte zaehlen nicht"); CHECK(!readStart(-1, a) && !readStart(1 << 21, a));
	Rng r(5); static const char al[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789._ -\x01\xff"; int ok = 0; for (int i = 0; i < 20000; ++i) { std::string t = packHero(heroDefs()[size_t(i) % kHeroes].look); if (i % 3 == 0) t.resize(r.next() % (t.size() + 1)); for (uint32_t k = r.next() % 6; k > 0 && !t.empty(); --k) t[r.next() % t.size()] = al[r.next() % (sizeof al - 1)]; if (i % 5 == 0) { t.clear(); for (uint32_t k = r.next() % 240; k > 0; --k) t += al[r.next() % 64]; if (!t.empty()) t[0] = 'E'; }
		HeroLook l; if (!readHero(t, l)) continue; ++ok; for (float v : l.body.k) CHECK(v >= -1 && v <= 1); CHECK(l.body.folk < uint8_t(Volk::Count) && l.body.kid == 0 && l.voice < voiceDefs().size() && hairIndex(hairDefs(), l.hair) >= 0 && hairIndex(beardDefs(), l.beard) >= 0); for (Dye k : {Dye::Stoff, Dye::Zweit, Dye::Leder}) CHECK(!vermilion(l[k])); HeroLook m = l; clampHero(m); CHECK(m.key() == l.key()); } CHECK(ok > 200, "%d", ok);
}
TEST(hero_name, "Held: Namen aus dem Netz") {
	CHECK(cleanName("  Yara  von  Tal ", "x") == "Yara von Tal"); CHECK(cleanName("Zoë-Lys", "x") == "Zoë-Lys"); CHECK(cleanName("<b>Böse\n\t|</b>", "x") == "bBöseb"); CHECK(cleanName("\xff\xfe\x01", "Gast") == "Gast"); CHECK(cleanName("", "Gast") == "Gast"); CHECK(cleanName("abcdefghijklmnopqrstuvwxyz", "x").size() == 20);
	std::set<std::string> folk{"Yuna", "Aurel", "Mira", "Nilo", "Ilda", "Fenja"}; for (const FolkDef& d : folkDefs()) folk.insert(d.name); std::set<std::string> seen; for (uint32_t s = 1; s < 600; ++s) { const std::string n = heroName(s, s & 1 ? 1.f : -1.f); seen.insert(n); CHECK(cleanName(n, "x") == n && !folk.count(n), "%s", n.c_str()); } CHECK(seen.size() > 40, "%zu", seen.size()); for (const HeroDef& d : heroDefs()) CHECK(!folk.count(d.name), "%s gibt es schon", d.name);
}
TEST(hero_old, "Held: alte Stände öffnen den Baukasten einmal und behalten sonst alles") {
	int n = 0; for (const auto& e : std::filesystem::directory_iterator(kSavesDir)) if (e.path().extension() == ".txt") {
		const std::string t = slurp(e.path().string()); std::istringstream in(t); std::string q, id; while (std::getline(in, q)) if (q.rfind("p ", 0) == 0) { id = q.substr(2, q.find(' ', 2) - 2); break; } CHECK(!id.empty()); CHECK(!heroIn(t, id), "%s", e.path().filename().c_str()); HeroLook l = known(heroDefs()[size_t(n) % kHeroes].look); clampHero(l); const HeroStart s = heroDefs()[size_t(n) % kHeroes].start; const std::string u = heroPatch(t, id, "Zoë Lys", l, s); CHECK(heroIn(u, id));
		std::vector<std::string> a, b; { std::istringstream p(t); while (std::getline(p, q)) a.push_back(q); std::istringstream w(u); while (std::getline(w, q)) b.push_back(q); } std::vector<std::string> added, gone; std::multiset<std::string> A(a.begin(), a.end()), B(b.begin(), b.end()); std::set_difference(B.begin(), B.end(), A.begin(), A.end(), std::back_inserter(added)); std::set_difference(A.begin(), A.end(), B.begin(), B.end(), std::back_inserter(gone));
		for (const std::string& g : gone) CHECK(g.rfind("h ", 0) == 0 || g.rfind("p " + id + " ", 0) == 0, "verloren: %s", g.c_str()); for (const std::string& g : added) CHECK(g.rfind("h ", 0) == 0 || g.rfind("p " + id + " Zoë_Lys", 0) == 0 || g.rfind("f p." + id + ".", 0) == 0, "zu viel: %s", g.c_str()); CHECK(a[0] == b[0]);
		Game g = protoGame(); std::string err; CHECK(g.load(u, &err), "%s: %s", e.path().filename().c_str(), err.c_str()); const Player* P = nullptr; for (const Player& p : g.players) if (p.id == id) P = &p; CHECK(P != nullptr); if (P) { CHECK(P->name == "Zoë Lys" || P->name == "Zoë_Lys", "%s", P->name.c_str()); CHECK(heroOf(g.f, id).key() == l.key(), "%s", e.path().filename().c_str()); } const std::string v = g.save(); Game g2 = protoGame(); CHECK(g2.load(v)); CHECK(heroOf(g2.f, id).key() == l.key()); CHECK(heroPatch(u, id, "Zoë Lys", l, s) == u, "zweimal ist wie einmal"); ++n; }
	CHECK(n >= 5, "%d", n);
}
TEST(hero_dice, "Held: Zufallsfiguren klingen zusammen und gleichen sich nicht") {
	std::map<std::string, int> hair, beard, wear; std::map<int, int> folk; float low = 1, sum = 0; std::set<uint64_t> keys; int women = 0; constexpr int N = 1500;
	for (uint32_t s = 1; s <= N; ++s) { const HeroLook l = heroDice(s); const float k = heroScore(l); low = std::min(low, k); sum += k; ++hair[l.hair]; ++beard[l.beard]; ++folk[l.body.folk]; for (const HeroWear& w : l.wear) ++wear[w.id]; keys.insert(l.key()); women += l.body[Shape8::Geschlecht] < 0; HeroLook m = l; clampHero(m); CHECK(m.key() == l.key()); CHECK(heroDice(s).key() == l.key()); if (l.body[Shape8::Geschlecht] < 0 && l.body.folk != uint8_t(Volk::Zwerge)) CHECK(l.beard == "ohne"); for (Dye d : {Dye::Stoff, Dye::Zweit, Dye::Leder}) CHECK(!vermilion(l[d])); }
	CHECK(low > .50f, "schlechteste %.2f", double(low)); CHECK(sum / N > .82f, "im Mittel %.2f", double(sum / N)); CHECK(keys.size() == N); CHECK(hair.size() >= 12, "%zu Frisuren", hair.size()); CHECK(beard.size() >= 6); CHECK(folk.size() == size_t(Volk::Count)); CHECK(women > N * 2 / 5 && women < N * 3 / 5, "%d", women); for (const auto& q : hair) CHECK(q.second < N / 5, "%s %d", q.first.c_str(), q.second);
	for (uint32_t s = 1; s <= 60; ++s) for (int p = 0; p < int(HeroPart::Count); ++p) { HeroLook a = heroDice(s), b = a; dicePart(b, HeroPart(p), s * 7); const bool face = HeroPart(p) == HeroPart::Gesicht, body = HeroPart(p) == HeroPart::Koerper; for (const ShapeDef& d : shapeDefs()) if ((d.group == 0) ? !body : !face && HeroPart(p) != HeroPart::Volk) if (d.id != Shape8::Groesse || heroTall(b.body) < kHeroTall - .02f) /* sonst hat der Tuersturz gekuerzt */ CHECK(a.body[d.id] == b.body[d.id], "%s aendert %s", std::to_string(p).c_str(), d.key); if (HeroPart(p) != HeroPart::Haar) CHECK(a.hair == b.hair); if (HeroPart(p) != HeroPart::Kleidung) for (size_t w = 0; w < size_t(Peg::Count); ++w) CHECK(a.wear[w].id == b.wear[w].id); }
}
TEST(hero_folk, "Held: jeder Bewohner ist an etwas zu erkennen") {
	std::vector<std::pair<std::string, HeroLook>> v; static const char* first[] = {"", "Yuna", "Aurel", "Mira", "Nilo", "Fenja", "Ilda"}; for (int s = 1; s <= 6; ++s) v.push_back({first[s], folkHero(s)}); for (size_t i = 0; i < folkDefs().size(); ++i) v.push_back({folkDefs()[i].name, folkHero(kFolkStyle + int(i))});
	auto far = [](const HeroLook& a, const HeroLook& b) { float d = 0; for (size_t k = 0; k < size_t(Shape8::Count); ++k) d += std::fabs(a.body.k[k] - b.body.k[k]); d += a.hair != b.hair ? 1.2f : 0; d += a.beard != b.beard ? .8f : 0; d += a.body.folk != b.body.folk ? 1 : 0; auto c = [](Col p, Col q) { return std::fabs(std::sqrt(p.r) - std::sqrt(q.r)) + std::fabs(std::sqrt(p.g) - std::sqrt(q.g)) + std::fabs(std::sqrt(p.b) - std::sqrt(q.b)); }; return d + 1.5f * c(a.body.skin, b.body.skin) + 1.5f * c(a.hairC.tip, b.hairC.tip); };
	for (size_t i = 0; i < v.size(); ++i) for (size_t j = 0; j < i; ++j) CHECK(far(v[i].second, v[j].second) > 3.f, "%s und %s: %.2f", v[i].first.c_str(), v[j].first.c_str(), double(far(v[i].second, v[j].second)));
	for (auto& q : v) { const int at = folkIndex(q.first); const bool kid = q.first == "Nilo" || q.first == "Fenja" || (at >= 0 && folkDefs()[size_t(at)].age > 0 && folkDefs()[size_t(at)].age < 14); CHECK((q.second.body.kid > 0) == kid, "%s", q.first.c_str()); HeroLook l = q.second; clampHero(l); CHECK(l.hair == q.second.hair && l.beard == q.second.beard && l.brow == q.second.brow, "%s", q.first.c_str()); }
	for (size_t i = 0; i < folkDefs().size(); ++i) { const FolkDef& d = folkDefs()[i]; const HeroLook l = folkHero(kFolkStyle + int(i)); if (d.beard) CHECK(l.beard != "ohne" && (l.body[Shape8::Geschlecht] > 0 || l.body.folk == uint8_t(Volk::Zwerge)), "%s traegt Bart", d.name); if (d.village >= 0) { const Realm r = villages()[size_t(d.village)].realm; CHECK((r == Realm::Sky) == (l.body.folk == 1) && (r == Realm::Deep) == (l.body.folk == 2), "%s", d.name); } }
	CHECK(folkHero(250).key() == folkHero(250).key() && folkHero(250).key() != folkHero(249).key());
}
TEST(hero_folkwear, "Held: in den elf Dörfern um das Tal (acht Gebiete, drei Völker) trägt jeder die Tracht seines Gebiets, im Tal bleibt die Kleidung nach Beruf") {
	std::map<int, std::set<std::string>> looks; int um = 0; for (size_t i = 0; i < folkDefs().size(); ++i) {
		const FolkDef& d = folkDefs()[i]; const int st = kFolkStyle + int(i); const auto w = folkWear(st), alt = npcWear(st); bool gleich = w.size() == alt.size(); std::string text; for (size_t k = 0; k < w.size(); ++k) { CHECK(wearDef(w[k].id), "%s: %s", d.name, w[k].id.c_str()); gleich = gleich && w[k].id == alt[k].id && hexOf(w[k].a.main) == hexOf(alt[k].a.main); text += w[k].id + std::to_string(hexOf(w[k].a.main)) + " "; }
		const bool fern = d.village >= 0 && villages()[size_t(d.village)].far; CHECK(gleich != fern, "%s", d.name); if (fern) { ++um; looks[d.village].insert(text); } const auto z = folkWear(st); CHECK(z.size() == w.size() && z[0].id == w[0].id, "%s wechselt die Kleider", d.name); }
	size_t ferne = 0; for (const auto& w : villages()) ferne += w.far; CHECK(um > 30 && ferne == 11 && looks.size() == ferne, "%d Leute in %zu Dörfern", um, looks.size()); for (const auto& q : looks) CHECK(q.second.size() >= 3, "Dorf %d: nur %zu verschiedene Trachten", q.first, q.second.size());
}
