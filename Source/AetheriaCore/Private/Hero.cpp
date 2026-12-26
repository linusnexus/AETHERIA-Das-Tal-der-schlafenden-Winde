// Aussehen des Helden: Tabellen, Pruefung, Ablage als Fakten, Text fuer das Netz. Sechs Helden und Bewohner in HeroFolk.cpp, Zufall in HeroDice.cpp.
#include "Aether/Hero.h"
#include "Aether/Quest.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace aether {

// ------------------------------------------------------------------ Tabellen
const PegDef& pegDef(Peg p) {
	static const PegDef d[size_t(Peg::Count)] = {{"hemd", "Hemd", false}, {"jacke", "Jacke", true}, {"beine", "Beine", false}, {"schuhe", "Schuhe", false}, {"kopf", "Kopf", true}, {"haende", "Hände", true}, {"umhang", "Umhang", true}, {"guertel", "Gürtel und Schürze", true}, {"tasche", "Tasche", true}, {"schal", "Schal", true}}; return d[size_t(p) % size_t(Peg::Count)];
}
Peg pegOf(const WearDef& d) {
	if (d.extra) return d.slot == WearSlot::Umhang ? Peg::Tasche /* Kartenrolle */ : d.lay >= 70 && d.lay < 80 ? Peg::Schal : d.lay >= 65 && d.lay < 70 ? Peg::Tasche : d.slot == WearSlot::Haende ? Peg::Haende : d.slot == WearSlot::Kopf ? Peg::Kopf : Peg::Guertel;
	switch (d.slot) { case WearSlot::Kopf: return Peg::Kopf; case WearSlot::Brust: return d.lay < 45 ? Peg::Hemd : Peg::Jacke; case WearSlot::Haende: return Peg::Haende; case WearSlot::Beine: return Peg::Beine; case WearSlot::Fuesse: return Peg::Fuesse; default: return Peg::Umhang; }
}
const WearDef* wearLike(const std::string& id, uint8_t& cut) {
	if (const WearDef* d = id.empty() ? nullptr : wearDef(id)) return d; struct Like { const char *id, *as; uint8_t cut; }; // noch ohne eigenen Schnitt. Sobald es ihn gibt, gilt er von selbst
	static const Like l[] = {{"bluse", "hemd", 0}, {"weste", "wams", 1}, {"koller", "wams", 1}, {"mantel", "fliegerjacke", 0}, {"fischerjacke", "fliegerjacke", 0}, {"rock.kurz", "rock.lang", 1}, {"bergstiefel", "stiefel", 0}, {"fellstiefel", "stiefel", 0}, {"sandalen", "wickelschuhe", 0}, {"fingerlinge", "handschuhe", 0}, {"armriemen", "armband", 0}, {"guertel.breit", "guertel", 1}, {"umhang.kurz", "umhang.lang", 1}, {"schulterumhang", "umhang.lang", 1}, {"pelzkragen", "umhang.lang", 1}};
	for (const Like& q : l) if (id == q.id) if (const WearDef* d = wearDef(q.as)) { cut = q.cut; return d; } return nullptr;
}
int wearCuts(const std::string& id) { for (const char* three : {"weste", "koller"}) if (id == three) return 3; for (const char* two : {"wams", "robe", "hose", "rock.lang", "rock.kurz", "schuerze", "umhang.lang", "guertel", "bluse", "mantel", "sandalen"}) if (id == two) return 2; return 1; }
const std::vector<VoiceDef>& voiceDefs() { static const std::vector<VoiceDef> d{{"warm", "Warm", 0}, {"hell", "Hell", .25f}, {"rau", "Rau", -.1f}, {"tief", "Tief", -.3f}, {"still", "Still", 0}}; return d; }
const ArmDef& armDef(Arm a) {
	static const ArmDef d[size_t(Arm::Count)] = {
		{"sword", "Schwert", "Ausgewogen. Fünf Hiebe, keine Ausreden."}, {"great", "Zweihänder", "Langsam und endgültig. Vorher Platz machen."}, {"twin", "Doppelklingen", "Sehr schnell, sehr nah. Wer stehen bleibt, macht etwas falsch."}, {"spear", "Speer", "Hält alles, was beisst, auf Armlänge und noch ein Stück weiter."},
		{"hammer", "Hammer", "Schwer. Der Boden erinnert sich daran."}, {"bow", "Bogen", "Trifft von weitem. Von nahem tritt man lieber zurück."}, {"staff", "Stab", "Webt Licht in die Luft. Zum Stützen taugt er auch."}, {"scythe", "Sense", "Weite Kreise. Was sie löst, kommt als Licht zurück."}}; return d[size_t(a) % size_t(Arm::Count)];
}
const TraitDef& traitDef(Trait t) {
	static const TraitDef d[size_t(Trait::Count)] = {{"kraft", "Kraft", "Schaden und Wucht"}, {"licht", "Licht", "Leben und Fertigkeiten"}, {"ausdauer", "Ausdauer", "Langer Atem, Schutz und Traglast"}, {"glueck", "Glück", "Volle Treffer und bessere Funde"}}; return d[size_t(t) % size_t(Trait::Count)];
}
void clampStart(HeroStart& s) { int sum = 0; for (uint8_t& t : s.trait) { t = uint8_t(std::clamp(int(t), kTraitMin, kTraitMax)); sum += t; } if (sum != kTraitSum) for (uint8_t& t : s.trait) t = kTraitSum / int(Trait::Count); if (s.held > kHeroes) s.held = 0; if (s.arm >= Arm::Count) s.arm = Arm::Sword; }

// ------------------------------------------------------------------ Farben
uint32_t hexOf(Col c) { auto q = [](float v) { v = std::isfinite(v) ? sat(v) : 0; return uint32_t((v <= .0031308f ? v * 12.92f : 1.055f * std::pow(v, 1 / 2.4f) - .055f) * 255 + .5f); }; return q(c.r) << 16 | q(c.g) << 8 | q(c.b); }
namespace {
struct Hsv { float h, s, v; }; // auf sRGB, h in Grad
Hsv hsv(uint32_t x) { const float r = float(x >> 16 & 255) / 255, g = float(x >> 8 & 255) / 255, b = float(x & 255) / 255, hi = std::max({r, g, b}), lo = std::min({r, g, b}), d = hi - lo; float h = 0; if (d > 1e-5f) h = hi == r ? 60 * (g - b) / d : hi == g ? 120 + 60 * (b - r) / d : 240 + 60 * (r - g) / d; return {h < 0 ? h + 360 : h, hi > 0 ? d / hi : 0, hi}; }
uint32_t rgbOf(Hsv q) { auto f = [&](float n) { const float k = std::fmod(n + q.h / 60, 6.f); return uint32_t(sat(q.v - q.v * q.s * std::max(0.f, std::min({k, 4 - k, 1.f}))) * 255 + .5f); }; return f(5) << 16 | f(3) << 8 | f(1); }
Col calmCloth(Col c) { Hsv q = hsv(hexOf(c)); const bool red = (q.h < 21 || q.h > 344) && q.s > .60f && q.v > .52f; if (!red) return hex(hexOf(c)); q.s = .50f; q.v = std::min(q.v, .66f); return hex(rgbOf(q)); } // Zinnober bleibt den Schnueren
Col calmSkin(Col c) { const Hsv q = hsv(hexOf(c)); if (q.s <= .72f && q.v >= .16f && q.v <= .985f) return hex(hexOf(c)); return hex(rgbOf({q.h, std::min(q.s, .71f), clampf(q.v, .17f, .98f)})); }

// ------------------------------------------------------------------ Kennungen als Zahl: 24 Bit, haengen nicht an der Reihenfolge der Listen
template <class D> std::string idOf(const std::vector<D>& d, uint32_t code) { if (code) for (const D& q : d) if (wearCode(q.id) == code) return q.id; return {}; }
int steps(float v) { return std::clamp(int(std::lround((std::isfinite(v) ? v : 0.f) * 50 + 50)), 0, 100); } // Regler -1..1 in hundert Schritten, 50 ist die Mitte
uint32_t part(float v, float n) { return uint32_t(std::lround(sat(std::isfinite(v) ? v : 0) * n)); }

// Alles ausser den Formreglern. Reihenfolge ist der Netzvertrag: nur hinten ergaenzen
struct Field { std::string key; int bits; uint32_t (*get)(const HeroLook&); void (*set)(HeroLook&, uint32_t); };
#define COLF(name, at) {name, 24, [](const HeroLook& l) { return hexOf(l.at); }, [](HeroLook& l, uint32_t v) { l.at = hex(v); }}
#define UNIT(name, at, n, b) {name, b, [](const HeroLook& l) { return part(l.at, n); }, [](HeroLook& l, uint32_t v) { l.at = std::min(1.f, float(v) / float(n)); }}
#define NUMB(name, at, b) {name, b, [](const HeroLook& l) { return uint32_t(l.at); }, [](HeroLook& l, uint32_t v) { l.at = decltype(l.at)(v); }}
#define IDEN(name, at, list) {name, 24, [](const HeroLook& l) { return wearCode(l.at); }, [](HeroLook& l, uint32_t v) { l.at = idOf(list, v); }}
template <size_t P> void peg(std::vector<Field>& f) {
	const std::string k = std::string("kleid.") + pegDef(Peg(P)).id; /* beine, haende und kopf heissen auch Regler */ f.push_back({k, 24, [](const HeroLook& l) { return wearCode(l.wear[P].id); }, [](HeroLook& l, uint32_t v) { l.wear[P].id = idOf(wearDefs(), v); }});
	f.push_back({k + ".art", 4, [](const HeroLook& l) { return uint32_t(l.wear[P].mix & 3) | uint32_t(l.wear[P].cut & 3) << 2; }, [](HeroLook& l, uint32_t v) { l.wear[P].mix = v & 3; l.wear[P].cut = uint8_t(v >> 2 & 3); }});
}
template <size_t... P> void pegs(std::vector<Field>& f, std::index_sequence<P...>) { (peg<P>(f), ...); }
const std::vector<Field>& fields() {
	static const std::vector<Field> F = [] {
		std::vector<Field> f{NUMB("volk", body.folk, 3), NUMB("saat", body.seed, 16), COLF("haut", body.skin), COLF("lippe", body.lip), COLF("auge", body.eye), UNIT("rouge", body.blush, 30, 5), UNIT("sprossen", body.freckle, 30, 5), UNIT("narbe", body.scar, 30, 5), NUMB("narbe.art", body.scarKind, 3), UNIT("zeichnung", body.paint, 30, 5), NUMB("zeichnung.art", body.paintKind, 3), COLF("zeichnung.farbe", body.paintC),
			IDEN("frisur", hair, hairDefs()), IDEN("bart", beard, beardDefs()), IDEN("braue", brow, browDefs()), COLF("haar", hairC.root), COLF("haar.spitze", hairC.tip), {"haar.straehne", 24, [](const HeroLook& l) { return hexOf(l.hairC.streak); }, [](HeroLook& l, uint32_t v) { l.hairC.streak = hex(v, l.hairC.streak.a); }}, UNIT("haar.anteil", hairC.streak.a, 30, 5), UNIT("haar.grau", hairC.grey, 30, 5), COLF("haar.band", hairC.band),
			COLF("stoff", dye[0]), COLF("stoff.zweit", dye[1]), COLF("schnur", dye[2]), COLF("leder", dye[3]), {"muster", 5, [](const HeroLook& l) { return l.motif >= Motif::Count ? 0u : uint32_t(l.motif) + 1; }, [](HeroLook& l, uint32_t v) { l.motif = v && v <= uint32_t(Motif::Count) ? Motif(v - 1) : Motif::Count; }},
			NUMB("stimme", voice, 4), {"stimme.lage", 5, [](const HeroLook& l) { return part(l.pitch * .5f + .5f, 30); }, [](HeroLook& l, uint32_t v) { l.pitch = std::min(1.f, float(v) / 15 - 1); }}};
		pegs(f, std::make_index_sequence<size_t(Peg::Count)>{}); return f; }();
	return F;
}

// ------------------------------------------------------------------ Bits als Text: 64 Zeichen, die jeder Auftrag durchlaesst
constexpr char kAlpha[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789._";
struct BitsOut { std::string s; uint32_t acc = 0; int n = 0; void put(uint32_t v, int b) { for (int i = b - 1; i >= 0; --i) { acc = acc << 1 | (v >> i & 1); if (++n == 6) { s += kAlpha[acc]; acc = 0; n = 0; } } } std::string done() { while (n) put(0, 1); return s; } };
struct BitsIn { const std::string& s; size_t at = 0; int left = 0; uint32_t acc = 0; bool ok = true; // ok false: Text zu Ende
	uint32_t get(int b) { uint32_t v = 0; for (; b > 0; --b) { if (!left) { if (at >= s.size()) { ok = false; return 0; } const char* p = std::strchr(kAlpha, s[at]); if (!p || !s[at]) { ok = false; at = s.size(); return 0; } acc = uint32_t(p - kAlpha); ++at; left = 6; } v = v << 1 | (acc >> --left & 1); } return v; } };
std::string key(const std::string& id, const char* k) { return "p." + id + "." + k; }
} // namespace

uint32_t wearCode(const std::string& id) { if (id.empty()) return 0; uint32_t h = 2166136261u; for (char c : id) { h ^= uint8_t(c); h *= 16777619u; } h = (h >> 24) ^ (h & 0xffffffu); return h ? h : 1; }

// ------------------------------------------------------------------ Aussehen
uint64_t HeroLook::key() const {
	uint64_t h = body.key() ^ 0x9e3779b97f4a7c15ull; auto put = [&](uint64_t v) { h = (h ^ v) * 1099511628211ull; h ^= h >> 29; }; for (const Field& f : fields()) put(f.get(*this)); return h;
}
std::vector<Wearing> HeroLook::dressed() const {
	// Welche Farben ein Stueck traegt, je Platz vier Mischungen: Hauptfarbe, Zweitfarbe
	const Col S = dye[0], Z = dye[1], C = dye[2], L = dye[3], D = mix(S * .42f, L * .5f, .35f), d = L * .5f, h = mix(L, hex(0xc9a679), .5f), N = hex(0xe9dfc6); const Col ink[size_t(Peg::Count)][4][2] = {
		{{Z, S}, {S, Z}, {N, L}, {D, Z}}, {{S, Z}, {Z, S}, {L, Z}, {D, S}}, {{D, S}, {L, S}, {S, Z}, {Z, L}}, {{L, S}, {d, Z}, {h, S}, {S, L}}, {{S, Z}, {Z, S}, {L, Z}, {D, Z}}, {{L, S}, {d, Z}, {h, S}, {S, L}}, {{S, Z}, {Z, S}, {D, S}, {L, Z}}, {{L, Z}, {Z, S}, {S, Z}, {d, L}}, {{L, h}, {d, L}, {h, L}, {S, L}}, {{C, Z}, {Z, C}, {S, Z}, {N, S}}};
	std::vector<Wearing> v; std::vector<int> lay; for (size_t p = 0; p < size_t(Peg::Count); ++p) { uint8_t cut = wear[p].cut; const WearDef* q = wearLike(wear[p].id, cut); if (!q) continue; Wearing w{q->id, q->base}; const Col* k = ink[p][wear[p].mix & 3]; w.a.main = k[0]; w.a.second = k[1]; w.a.main.a = w.a.second.a = 1; w.a.trim = C; w.a.cut = cut; w.a.seed = body.seed * 31 + uint32_t(p); if (motif != Motif::Count && p != size_t(Peg::Fuesse) && p != size_t(Peg::Tasche) && p != size_t(Peg::Haende)) w.a.motif = motif; size_t at = v.size(); while (at > 0 && lay[at - 1] > int(q->lay)) --at; v.insert(v.begin() + ptrdiff_t(at), w); lay.insert(lay.begin() + ptrdiff_t(at), int(q->lay)); }
	return v;
}
void dressIn(HeroLook& l, const char* list) {
	for (HeroWear& w : l.wear) w = {}; for (const char* c = list; *c;) {
		while (*c == ' ') ++c; const char* e = std::strchr(c, '='); if (!e) return; const std::string at(c, e); c = e + 1; std::string id; while (*c && *c != ' ') id += *c++; HeroWear w; int n[2] = {0, 0}, k = 0; for (int i = 0; i < 2; ++i) { const size_t d = id.rfind('.'); if (d == std::string::npos || d + 2 != id.size() || id[d + 1] < '0' || id[d + 1] > '3') break; n[k++] = id[d + 1] - '0'; id.resize(d); }
		w.id = id; w.mix = uint8_t(k == 2 ? n[1] : n[0]); w.cut = uint8_t(k == 2 ? n[0] : 0); for (size_t p = 0; p < size_t(Peg::Count); ++p) if (at == pegDef(Peg(p)).id) l.wear[p] = id.empty() ? HeroWear{} : w; }
}
namespace { // gemessen am Grundnetz: Mitte je Volk, Regler Groesse hinauf und hinunter
const float kTall[size_t(Volk::Count)][3] = {{1.674f, .275f, .140f}, {1.898f, .261f, .214f}, {1.517f, .173f, .105f}, {1.715f, .275f, .160f}};
float restTall(const BodyLook& b) { const float g = b[Shape8::Beine], h = b[Shape8::Hals]; return kTall[std::min<size_t>(b.folk, size_t(Volk::Count) - 1)][0] + .07f * b[Shape8::Geschlecht] + (g > 0 ? .147f : .108f) * g + .047f * h; }
}
float heroTall(const BodyLook& b) { const float g = b[Shape8::Groesse]; const float* k = kTall[std::min<size_t>(b.folk, size_t(Volk::Count) - 1)]; return restTall(b) + (g > 0 ? k[1] : k[2]) * g; }
void clampHero(HeroLook& l) { // rastet zugleich auf das Raster der Ablage ein: was man sieht, ist genau das, was gespeichert und verschickt wird
	auto grid = [](float& v) { v = float(part(v, 30)) / 30.f; }; l.body.kid = 0; if (l.body.folk >= uint8_t(Volk::Count)) l.body.folk = 0; for (float& k : l.body.k) k = std::isfinite(k) ? clampf(k, -1, 1) : 0; l.body.scarKind = std::min<uint8_t>(l.body.scarKind, 2); l.body.paintKind = std::min<uint8_t>(l.body.paintKind, 3); clampBody(l.body); for (float& k : l.body.k) k = float(steps(k) - 50) / 50.f; if (heroTall(l.body) > kHeroTall) { const float* k = kTall[l.body.folk]; const float left = kHeroTall - restTall(l.body); l.body[Shape8::Groesse] = std::max(-50.f, std::floor(left / (left > 0 ? k[1] : k[2]) * 50)) / 50; } for (float* k : {&l.body.blush, &l.body.freckle, &l.body.scar, &l.body.paint, &l.hairC.grey, &l.hairC.streak.a}) grid(*k);
	l.body.skin = calmSkin(l.body.skin); l.body.lip = calmSkin(l.body.lip); l.body.seed &= 0xffff; for (Col* c : {&l.body.eye, &l.body.paintC, &l.hairC.root, &l.hairC.tip, &l.hairC.band, &l[Dye::Schnur]}) *c = hex(hexOf(*c)); l.hairC.streak = hex(hexOf(l.hairC.streak), l.hairC.streak.a);
	if (hairIndex(hairDefs(), l.hair) < 0) l.hair = "kurz"; if (hairIndex(beardDefs(), l.beard) < 0) l.beard = "ohne"; if (hairIndex(browDefs(), l.brow) < 0) l.brow = "natur"; hairSkin(hairIndex(hairDefs(), l.hair), hairIndex(beardDefs(), l.beard), hairIndex(browDefs(), l.brow), l.hairC, l.body); // Haargrund auf der Haut folgt der Frisur
	if (!wearDefs().empty()) for (size_t p = 0; p < size_t(Peg::Count); ++p) { HeroWear& w = l.wear[p]; w.mix &= 3; w.cut &= 3; const WearDef* d = wearLike(w.id, w.cut); if (d && pegOf(*d) != Peg(p)) d = nullptr; if (d) { w.id = d->id; w.cut = uint8_t(std::min<int>(w.cut, wearCuts(w.id) - 1)); continue; } w = {}; if (!pegDef(Peg(p)).bare) for (const WearDef& q : wearDefs()) if (pegOf(q) == Peg(p)) { w.id = q.id; break; } } // ohne Hose geht niemand los
	for (Dye d : {Dye::Stoff, Dye::Zweit, Dye::Leder}) l[d] = calmCloth(l[d]); if (l.motif > Motif::Count) l.motif = Motif::Count; if (l.voice >= voiceDefs().size()) l.voice = 0; l.pitch = std::isfinite(l.pitch) ? float(part(l.pitch * .5f + .5f, 30)) / 15.f - 1 : 0;
}

// ------------------------------------------------------------------ Fakten
bool heroKnown(const Facts& f, const std::string& id) { return f.has(key(id, "aus")); }
HeroLook heroOf(const Facts& f, const std::string& id, int slot) {
	if (!heroKnown(f, id)) return playerHero(slot); HeroLook l; const std::string k = key(id, "aus."); for (const ShapeDef& d : shapeDefs()) { const float v = f.get(k + d.key); l.body[d.id] = v > 0 ? clampf((v - 51) / 50, -1, 1) : 0; }
	for (const Field& q : fields()) { const float v = f.get(k + q.key); q.set(l, v >= 1 && v <= 16777216.f ? uint32_t(v) - 1 : 0); } clampHero(l); return l;
}
void heroKeep(Facts& f, const std::string& id, const HeroLook& look, const HeroStart& start) {
	HeroLook l = look; clampHero(l); HeroStart s = start; clampStart(s); const std::string k = key(id, "aus"); for (auto i = f.v.lower_bound(k); i != f.v.end() && i->first.compare(0, k.size(), k) == 0;) i = f.v.erase(i);
	f.set(k, 1); for (const ShapeDef& d : shapeDefs()) if (const int v = steps(l.body[d.id]); v != 50) f.set(k + "." + d.key, float(v + 1)); for (const Field& q : fields()) if (const uint32_t v = q.get(l); v || (q.bits == 24 && q.key.find("frisur") == std::string::npos)) f.set(k + "." + q.key, float(v + 1));
	f.set(key(id, "held"), float(s.held)); f.set(key(id, "waffe"), float(int(s.arm) + 1)); for (size_t t = 0; t < size_t(Trait::Count); ++t) f.set(key(id, "wert.") + traitDef(Trait(t)).id, float(s.trait[t]));
}
HeroStart startOf(const Facts& f, const std::string& id) { HeroStart s; s.held = uint8_t(clampf(f.get(key(id, "held")), 0, kHeroes)); if (const float a = f.get(key(id, "waffe")); a >= 1) s.arm = Arm(uint8_t(std::min(a, 200.f)) - 1); for (size_t t = 0; t < size_t(Trait::Count); ++t) if (const float v = f.get(key(id, "wert.") + traitDef(Trait(t)).id); v >= 1) s.trait[t] = uint8_t(std::min(v, 200.f)); clampStart(s); return s; }
uint64_t heroStamp(const Facts& f, const std::string& id) { uint64_t h = 1469598103934665603ull; const std::string k = key(id, "a"); for (auto i = f.v.lower_bound(k); i != f.v.end() && i->first.compare(0, k.size(), k) == 0; ++i) { uint32_t v; std::memcpy(&v, &i->second, 4); h = (h ^ v) * 1099511628211ull; h = (h ^ i->first.size() ^ uint8_t(i->first.back()) << 8) * 1099511628211ull; } return h; }

// ------------------------------------------------------------------ Ruestung ueber der Kleidung
static const char* slotKey(WearSlot s) { static const char* k[] = {"kopf", "brust", "haende", "beine", "fuesse", "umhang"}; return k[size_t(s) % size_t(WearSlot::Count)]; }
void gearKeep(Facts& f, const std::string& id, WearSlot s, const std::string& wear, int rarity) { const std::string k = key(id, "an.") + slotKey(s); f.set(k, float(wearCode(wear))); f.set(k + ".sel", wear.empty() ? 0.f : float(std::clamp(rarity, 0, 5) + 1)); }
std::vector<Wearing> gearOn(const Facts& f, const std::string& id, std::vector<Wearing> v) {
	for (size_t s = 0; s < size_t(WearSlot::Count); ++s) {
		const std::string k = key(id, "an.") + slotKey(WearSlot(s)); const float c = f.get(k); if (c < 1) continue; const WearDef* d = wearDef(idOf(wearDefs(), uint32_t(c))); if (!d || d->slot != WearSlot(s)) continue; Wearing w{d->id, d->base}; w.a.rarity = uint8_t(clampf(f.get(k + ".sel") - 1, 0, 5));
		v.erase(std::remove_if(v.begin(), v.end(), [&](const Wearing& q) { const WearDef* o = wearDef(q.id); return o && o->slot == d->slot && !(o->lay < 20 && d->lay >= 40) && (!o->extra || pegOf(*o) == pegOf(*d)); }), v.end()); // Hemd und Hose bleiben unter einem Brustpanzer
		size_t at = v.size(); while (at > 0) { const WearDef* o = wearDef(v[at - 1].id); if (!o || o->lay <= d->lay) break; --at; } v.insert(v.begin() + ptrdiff_t(at), w);
	}
	return v;
}

// ------------------------------------------------------------------ Netz
std::string packHero(const HeroLook& look) { HeroLook l = look; clampHero(l); BitsOut o; o.put(1, 4); o.put(uint32_t(Shape8::Count), 7); for (float k : l.body.k) o.put(uint32_t(steps(k)), 7); for (const Field& q : fields()) o.put(q.get(l), q.bits); return o.done(); }
bool readHero(const std::string& t, HeroLook& out) {
	BitsIn r{t}; if (r.get(4) != 1) return false; const uint32_t n = r.get(7); if (!r.ok || n > 120) return false; HeroLook l; for (uint32_t i = 0; i < n; ++i) { const uint32_t v = r.get(7); if (!r.ok || v > 100) return false; if (i < uint32_t(Shape8::Count)) l.body.k[i] = (float(v) - 50) / 50; }
	size_t got = 0; for (const Field& q : fields()) { const uint32_t v = r.get(q.bits); if (!r.ok) break; q.set(l, v); ++got; } if (got < 20) return false; clampHero(l); out = l; return true; // eine aeltere Fassung kennt hinten weniger Felder, der Rest behaelt die Vorgabe
}
int packStart(const HeroStart& s) { int n = s.held | int(s.arm) << 3; for (size_t t = 0; t < size_t(Trait::Count); ++t) n |= int(s.trait[t] & 7) << (6 + 3 * int(t)); return n; }
bool readStart(int n, HeroStart& s) { if (n < 0 || n >= 1 << 18) return false; s.held = uint8_t(n & 7); s.arm = Arm(n >> 3 & 7); for (size_t t = 0; t < size_t(Trait::Count); ++t) s.trait[t] = uint8_t(n >> (6 + 3 * int(t)) & 7); clampStart(s); return true; }
std::string cleanName(const std::string& t, const std::string& fallback) {
	std::string o; int n = 0; bool gap = false; for (size_t i = 0; i < t.size() && n < 20;) {
		const uint8_t c = uint8_t(t[i]); uint32_t u = c; int len = 1; if (c >= 0xC2 && c < 0xE0 && i + 1 < t.size() && (uint8_t(t[i + 1]) & 0xC0) == 0x80) { u = (c & 31u) << 6 | (uint8_t(t[i + 1]) & 63u); len = 2; } else if (c >= 0x80) { ++i; continue; }
		const bool letter = (u >= 'a' && u <= 'z') || (u >= 'A' && u <= 'Z') || (u >= 0xC0 && u < 0x250 && u != 0xD7 && u != 0xF7), other = (u >= '0' && u <= '9') || u == '.' || u == '-' || u == '\''; if (u == ' ' || u == '_') gap = !o.empty(); else if (letter || other) { if (gap) { if (n >= 19) break; o += ' '; ++n; gap = false; } o.append(t, i, size_t(len)); ++n; } i += size_t(len); }
	return o.empty() ? fallback : o;
}

// ------------------------------------------------------------------ Alte Staende
bool heroIn(const std::string& save, const std::string& id) { return save.find("\nf " + key(id, "aus") + " ") != std::string::npos; }
std::string heroPatch(const std::string& save, const std::string& id, const std::string& name, const HeroLook& l, const HeroStart& s) {
	const size_t h = save.rfind("\nh "); if (h == std::string::npos) return save; Facts f; heroKeep(f, id, l, s); auto line = [](const std::pair<const std::string, float>& q) { char b[40]; std::snprintf(b, sizeof b, " %.9g\n", double(q.second)); return "f " + q.first + b; };
	std::string o; o.reserve(save.size() + 2048); auto next = f.v.begin(); bool head = true, facts = true; const std::string own = key(id, "aus"), me = "p " + id + " "; size_t i = 0; while (i <= h) {
		size_t e = save.find('\n', i); if (e == std::string::npos || e > h) e = h; const std::string q = save.substr(i, e - i); i = e + 1; if (head) { head = false; o += q + "\n"; continue; }
		if (facts && q.rfind("f ", 0) == 0) { const std::string k = q.substr(2, q.find(' ', 2) - 2); for (; next != f.v.end() && next->first < k; ++next) o += line(*next); if (next != f.v.end() && next->first == k) continue; if (k == own || k.rfind(own + ".", 0) == 0) continue; o += q + "\n"; continue; }
		if (facts) { facts = false; for (; next != f.v.end(); ++next) o += line(*next); } if (!name.empty() && q.rfind(me, 0) == 0) { std::string n = name; for (char& c : n) if (c == ' ') c = '_'; const size_t a = me.size(), b = q.find(' ', a); o += me + n + (b == std::string::npos ? "" : q.substr(b)) + "\n"; continue; } o += q + "\n"; }
	if (facts) for (; next != f.v.end(); ++next) o += line(*next); uint32_t x = 2166136261u; for (char c : o) { x ^= uint8_t(c); x *= 16777619u; } return o + "h " + std::to_string(x) + "\n";
}
} // namespace aether
