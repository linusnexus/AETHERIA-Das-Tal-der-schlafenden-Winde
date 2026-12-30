// Seite «held»: Zustand des Baukastens. «heldkatalog»: alles, was es zu waehlen gibt, einmal gelesen. Schluessel in «w» sind dieselben wie bei held.setz.
#include "Aether/Session.h"
#include "Aether/Heroes.h"
#include "ViewJson.h"

namespace aether {
bool viewHeld(Session& s, Json& j); bool viewHeldAll(Session& s, Json& j); // stehen in HudData.cpp
namespace {
std::string css(Col c) { char b[10]; std::snprintf(b, sizeof b, "#%06x", hexOf(c) & 0xffffffu); return b; }
const char* const kPartId[] = {"volk", "koerper", "gesicht", "haar", "farbe", "kleidung", "name"};
const uint32_t kCloth[] = {0xf1e6cf, 0xe2e6e8, 0xd9c79a, 0xc29049, 0xa8823c, 0x96664c, 0x8a5964, 0x7a4a3a, 0x93a083, 0x6f8a5c, 0x5c7d76, 0x3e594f, 0x3f8a86, 0x3f6078, 0x375483, 0x524769, 0x7d6f8f, 0x5d6064, 0x37373d, 0x322a26};
const uint32_t kCord[] = {0xc8402c, 0xa83a3a, 0xd8743a, 0xd8a03c, 0xe8c35a, 0xf1e6cf, 0x5f8f74, 0x3f6f5a, 0x3f8a86, 0x3f6078, 0x5a78b4, 0xb49ad6, 0x8a5964, 0x37373d};
const uint32_t kHide[] = {0xb08a5c, 0x8f6643, 0x6b4a33, 0x5a4030, 0x46353a, 0x322a26, 0x6a6258, 0x9a8a74};
const uint32_t kHair[] = {0x0f0d0e, 0x23160f, 0x3a2114, 0x4f3520, 0x6e5330, 0x927a50, 0xd6bf8a, 0x5a2410, 0x9a4a1e, 0xb4703e, 0x3a3a3c, 0x77787a, 0xd8d8d2, 0xc4cce0, 0x1c3046, 0x2f5d6b, 0x3e594f, 0x524769, 0x8a5964};
template <class A> void tones(Json& j, const char* k, const A& a) { j.key(k).open('['); for (const auto c : a) if constexpr (std::is_same_v<std::decay_t<decltype(c)>, Col>) j.text(css(c)); else j.text(css(hex(c))); j.close(']'); }
void names(Json& j, const char* k, std::initializer_list<const char*> l) { j.key(k).open('['); for (const char* n : l) j.text(n); j.close(']'); }
void hairs(Json& j, const char* k, const std::vector<HairDef>& d) { j.key(k).open('['); for (const HairDef& h : d) { j.open('{').put("id", h.id).put("n", h.name).put("lang", int(h.len)); if (h.band) j.put("band", 1); j.close('}'); } j.close(']'); }
} // namespace

bool viewHeld(Session& s, Json& j) {
	const HeroStudio& H = s.hero; if (!H.on) return false; const HeroDraft& d = H.now; const HeroLook& l = d.look; const BodyLook& b = l.body;
	j.open('{').put("schritt", H.step == HeroStudio::Step::Wahl ? "wahl" : "bau").put("alt", H.old).put("wahl", H.pick).put("teil", kPartId[size_t(H.part) % std::size(kPartId)]).put("licht", studioLight(H.light).id).put("undo", H.canUndo()).put("redo", H.canRedo()).put("vergleich", H.versus).put("name", d.name).put("los", H.end != HeroStudio::End::None);
	j.key("w").open('{').put("volk", int(b.folk)); for (const ShapeDef& q : shapeDefs()) j.put((std::string("form.") + q.key).c_str(), double(b[q.id]), 2);
	j.put("haut", css(b.skin)).put("lippen", css(b.lip)).put("augen", css(b.eye)).put("farbe.gesicht", css(b.paintC)).put("roete", double(b.blush), 2).put("sprossen", double(b.freckle), 2).put("narbe", double(b.scar), 2).put("narbe.art", int(b.scarKind)).put("bemalung", double(b.paint), 2).put("bemalung.art", int(b.paintKind));
	j.put("haar", l.hair).put("bart", l.beard).put("brauen", l.brow).put("ansatz", css(l.hairC.root)).put("spitzen", css(l.hairC.tip)).put("straehnen.farbe", css(l.hairC.streak)).put("straehnen", double(l.hairC.streak.a), 2).put("grau", double(l.hairC.grey), 2).put("band", css(l.hairC.band));
	for (const HairTone& t : hairTones()) if (hexOf(t.c.root) == hexOf(l.hairC.root) && hexOf(t.c.tip) == hexOf(l.hairC.tip)) { j.put("ton", t.id); break; }
	j.put("stoff", css(l[Dye::Stoff])).put("zweit", css(l[Dye::Zweit])).put("schnur", css(l[Dye::Schnur])).put("leder", css(l[Dye::Leder])); for (const DyeFamily& f : dyeFamilies()) { bool same = true; for (size_t k = 0; k < size_t(Dye::Count); ++k) same &= hexOf(f.dye[k]) == hexOf(l.dye[k]); if (same) { j.put("familie", f.id); break; } }
	for (size_t p = 0; p < size_t(Peg::Count); ++p) { const std::string n = pegDef(Peg(p)).id; j.put(n.c_str(), l.wear[p].id).put((n + ".farbe").c_str(), int(l.wear[p].mix)).put((n + ".schnitt").c_str(), int(l.wear[p].cut)); } j.put("motiv", int(l.motif)).put("stimme", int(l.voice)).put("stimmlage", double(l.pitch), 2);
	int sum = 0; j.put("waffe", armDef(d.start.arm).id); for (size_t t = 0; t < size_t(Trait::Count); ++t) { j.put((std::string("wert.") + traitDef(Trait(t)).id).c_str(), int(d.start.trait[t])); sum += d.start.trait[t]; } j.put("frei", kTraitSum - sum).close('}').close('}'); return true;
}

bool viewHeldAll(Session&, Json& j) {
	j.open('{').key("helden").open('['); for (const HeroDef& h : heroDefs()) { j.open('{').put("id", h.id).put("n", h.name).put("aus", h.from).put("satz", h.line).put("volk", volkDef(h.look.body.folk).name).put("waffe", armDef(h.start.arm).id).put("waffeN", armDef(h.start.arm).name).key("werte").open('['); for (uint8_t t : h.start.trait) j.num(t); j.close(']').close('}'); } j.close(']');
	j.key("teile").open('['); static const char* const pn[] = {"Volk", "Körper", "Gesicht", "Haar", "Farben", "Kleidung", "Name"}; for (size_t p = 0; p < std::size(kPartId); ++p) j.open('{').put("id", kPartId[p]).put("n", pn[p]).close('}'); j.close(']');
	j.key("lichter").open('['); for (int k = 0; k < int(StudioLight::Count); ++k) j.open('{').put("id", studioLight(StudioLight(k)).id).put("n", studioLight(StudioLight(k)).name).close('}'); j.close(']');
	j.key("voelker").open('['); for (int f = 0; f < int(Volk::Count); ++f) { const VolkDef& v = volkDef(f); j.open('{').put("id", v.id).put("n", v.name).put("t", v.text).put("gabe", gabeDef(f).name).put("gabet", gabeDef(f).text); tones(j, "haut", v.skin); tones(j, "lippen", v.lip); tones(j, "augen", v.eye); tones(j, "farben", v.paint); j.close('}'); } j.close(']');
	names(j, "gruppen", {"Körper", "Kopf", "Nase", "Augen", "Mund", "Ohren"}); j.key("formen").open('['); for (const ShapeDef& d : shapeDefs()) j.open('{').put("k", std::string("form.") + d.key).put("n", d.name).put("lo", d.lo).put("hi", d.hi).put("g", int(d.group)).put("von", double(std::max(-1.f, d.min)), 2).put("bis", double(std::min(1.f, d.max)), 2).close('}'); j.close(']');
	names(j, "narben", {"Auf der Wange", "Durch die Braue", "Über der Nase", "Über Mund und Kinn", "Drei Krallen"}); names(j, "bemalungen", {"Windstriche", "Stirnfaden", "Falkenmaske", "Kinnlinien", "Blattranken", "Breite Streifen", "Eckzeichen"}); hairs(j, "haare", hairDefs()); hairs(j, "baerte", beardDefs()); hairs(j, "brauen", browDefs());
	j.key("toene").open('['); for (const HairTone& t : hairTones()) j.open('{').put("id", t.id).put("n", t.name).put("a", css(t.c.root)).put("b", css(t.c.tip)).close('}'); j.close(']'); tones(j, "haarfarben", kHair);
	j.key("familien").open('['); for (const DyeFamily& f : dyeFamilies()) { j.open('{').put("id", f.id).put("n", f.name); tones(j, "f", f.dye); j.close('}'); } j.close(']'); tones(j, "stoffe", kCloth); tones(j, "schnuere", kCord); tones(j, "leder", kHide);
	j.key("haken").open('['); for (size_t p = 0; p < size_t(Peg::Count); ++p) { const PegDef& d = pegDef(Peg(p)); j.open('{').put("id", d.id).put("n", d.name).put("leer", d.bare).key("stuecke").open('['); for (const WearDef& w : wearDefs()) if (pegOf(w) == Peg(p)) j.open('{').put("id", w.id).put("n", w.name).put("s", wearCuts(w.id)).close('}'); j.close(']').close('}'); } j.close(']');
	names(j, "motive", {"Ohne", "Windwellen", "Schwalben", "Bergrauten", "Glocken", "Streifen", "Karo", "Fischgrat", "Ranken", "Schuppen", "Halme", "Scherben", "Schnee", "Funken", "Stunden", "Farne", "Wie genäht"});
	j.key("stimmen").open('['); for (const VoiceDef& v : voiceDefs()) j.text(v.name); j.close(']'); j.key("waffen").open('['); for (int a = 0; a < int(Arm::Count); ++a) { const ArmDef& d = armDef(Arm(a)); j.open('{').put("id", d.id).put("n", d.name).put("t", d.text).close('}'); } j.close(']');
	j.key("werte").open('['); for (size_t t = 0; t < size_t(Trait::Count); ++t) { const TraitDef& d = traitDef(Trait(t)); j.open('{').put("id", d.id).put("n", d.name).put("t", d.text).close('}'); } j.close(']').put("wertMin", kTraitMin).put("wertMax", kTraitMax).close('}'); return true;
}
static_assert(size_t(Motif::Count) == 16, "Namen der Motive oben nachfuehren"); static_assert(size_t(HeroPart::Count) == std::size(kPartId));
} // namespace aether
