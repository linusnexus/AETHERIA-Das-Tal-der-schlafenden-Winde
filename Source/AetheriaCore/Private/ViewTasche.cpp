// Tasche: vergleicht jedes Stueck mit dem getragenen, begruendet und schreibt die Seite als JSON.
#include "Aether/ViewBag.h"
#include "ViewJson.h"

namespace aether::view {

const char* gearKey(Gear s) { static const char* k[] = {"waffe1", "waffe2", "kopf", "brust", "haende", "beine", "talisman1", "talisman2"}; return k[size_t(s) % size_t(kGears)]; }
const char* gearName(Gear s) { static const char* k[] = {"Erste Waffe", "Zweite Waffe", "Kopf", "Brust", "Hände", "Beine", "Talisman", "Zweiter Talisman"}; return k[size_t(s) % size_t(kGears)]; }
const char* rarityName(int r) { static const char* k[] = {"Schlicht", "Solide", "Selten", "Kostbar", "Sagenhaft", "Himmelsgewebt"}; return k[size_t(std::clamp(r, 0, kRarities - 1))]; }
const std::vector<KindDef>& kindDefs() {
	static const std::vector<KindDef> d = {
		{"sword", "Schwert", "Schwerter", Gear::Arm1, "mittel", "Flinke Folgen, ein sicherer Stich und die Lichtwelle."},
		{"great", "Zweihänder", "Zweihänder", Gear::Arm1, "langsam", "Weit und schwer. Wer damit trifft, trifft alle."},
		{"twin", "Doppelklingen", "Doppelklingen", Gear::Arm1, "sehr schnell", "Viele kleine Schnitte, die nacheinander aufplatzen."},
		{"spear", "Speer", "Speere", Gear::Arm1, "mittel", "Hält Abstand und sticht durch die Deckung."},
		{"hammer", "Hammer", "Hämmer", Gear::Arm1, "langsam", "Bricht Haltung und Boden, meistens in dieser Reihenfolge."},
		{"bow", "Bogen", "Bögen", Gear::Arm1, "fern", "Aus der Ferne, solange die Ferne hält."},
		{"staff", "Stab", "Stäbe", Gear::Arm1, "fern", "Webt Muster in die Luft, die andere lieber nicht berühren."},
		{"scythe", "Sense", "Sensen", Gear::Arm1, "mittel", "Volle Kreise. Gelöstes Licht fliegt zu dir zurück."},
		{"kopf", "Kopf", "Kopfbedeckungen", Gear::Head, "", ""}, {"brust", "Brust", "Brustteile", Gear::Chest, "", ""}, {"haende", "Hände", "Handschuhe", Gear::Hands, "", ""}, {"beine", "Beine", "Beinteile", Gear::Legs, "", ""},
		{"talisman", "Talisman", "Talismane", Gear::Charm1, "", ""},
	};
	return d;
}
const KindDef* kindDef(const std::string& id) { for (const KindDef& k : kindDefs()) if (id == k.id) return &k; return nullptr; }
bool fits(const std::string& kind, Gear s) { const KindDef* k = kindDef(kind); return k && (k->seat == s || (k->seat == Gear::Arm1 && s == Gear::Arm2) || (k->seat == Gear::Charm1 && s == Gear::Charm2)); }

// ------------------------------------------------------------------ Vergleich
static int shown(float v) { return std::isfinite(v) ? int(std::lround(clampf(v, 0, 1e8f))) : 0; }
float worth(const Total& t) { return std::sqrt(std::max(1.f, t.harm) * std::max(1.f, t.life) / clampf(1 - t.guard, .05f, 1)); }
Delta delta(const Total& a, const Total& b) {
	Delta d{shown(b.harm) - shown(a.harm), shown(b.life) - shown(a.life), shown(b.guard * 100) - shown(a.guard * 100), 0, 0}; const float part[3] = {float(std::abs(d.harm)) / std::max(1.f, a.harm), float(std::abs(d.life)) / std::max(1.f, a.life), float(std::abs(d.guard)) / std::max(5.f, 100 - a.guard * 100)}; for (int i = 1; i < 3; ++i) if (part[i] > part[d.most] * 1.02f) d.most = i; const float k = std::log(worth(b) / worth(a));
	d.verdict = k > .004f ? 1 : k < -.004f ? -1 : 0; if (!d.harm && !d.life && !d.guard) d.verdict = 0; return d;
}
int suitCount(const Bag& b, const std::string& suit, const Piece* with, Gear at) { int n = 0; for (int i = 0; i < kGears; ++i) { const Piece* p = with && int(at) == i ? with : b.piece(b.worn[i]); if (with && p == with && int(at) != i) p = nullptr; if (p && p->suit == suit) ++n; } return n; }
Swap swapped(const Bag& b, const Piece& p, Gear at) {
	const bool second = at == Gear::Arm2 || at == Gear::Charm2; const Total& now = at == Gear::Arm1 ? b.now[0] : at == Gear::Arm2 ? b.now[1] : b.now[b.hand & 1];
	Swap s; s.d = delta(now, p.with[second ? 1 : 0]);
	for (const Suit& q : b.suits) { const int a = suitCount(b, q.id), z = suitCount(b, q.id, &p, at); if (a == z) continue; for (const SuitFx& f : q.fx) if ((a >= f.at) != (z >= f.at)) (z >= f.at ? s.gain : s.lose).push_back(q.name + ", " + std::to_string(f.at) + " Teile: " + f.text); }
	return s;
}

// ------------------------------------------------------------------ JSON
static std::string tooStrong(const Piece& p, int level) { const int d = p.need - level; return "Noch zu stark für dich. Tragbar ab Stufe " + std::to_string(p.need) + (d == 1 ? ", dir fehlt noch eine." : ", dir fehlen noch " + std::to_string(d) + "."); }
void totalJson(Json& j, const char* k, const Total& t) { j.key(k).open('[').num(shown(t.harm)).num(shown(t.life)).num(shown(t.guard * 100)).close(']'); }
void rowsJson(Json& j, const char* k, const std::vector<Row> (&why)[3]) { j.key(k).open('['); for (const auto& w : why) { j.open('['); for (const Row& r : w) j.open('[').text(r.name).text(r.value).num(sat(r.k), 3).close(']'); j.close(']'); } j.close(']'); }
static void piece(Json& j, const Bag& b, const Piece& p) {
	int seat = -1; for (int i = 0; i < kGears; ++i) if (b.worn[i] == p.id && p.id) seat = i;
	j.open('{').put("id", p.id).put("art", p.kind).put("bild", p.look).put("name", p.name).put("selten", int(p.rare)).put("stufe", p.level).put("wert", int(worth(p.with[0]))).put("fund", p.found).put("an", seat);
	if (p.plus) j.put("plus", int(p.plus)); if (!p.from.empty()) j.put("von", p.from); if (!p.suit.empty()) j.put("satz", p.suit); if (!p.element.empty()) j.put("element", p.element); if (p.locked) j.put("sperre", true); if (p.fresh) j.put("neu", true);
	if (b.level > 0 && p.need > b.level) j.put("ab", p.need).put("grund", tooStrong(p, b.level));
	if (!p.traits.empty()) j.list("eig", p.traits, [&](const std::string& t) { j.text(t); });
	if (!p.yield.empty()) j.list("erlag", p.yield, [&](const Yield& y) { j.open('[').text(y.id).text(y.name).num(y.n).close(']'); });
	j.key("mit").open('['); for (int i = 0; i < kGears; ++i) if (fits(p.kind, Gear(i))) { const Swap s = swapped(b, p, Gear(i)); j.open('{').put("platz", i).key("d").open('[').num(s.d.harm).num(s.d.life).num(s.d.guard).close(']').put("u", s.d.verdict).put("z", s.d.most); if (!s.gain.empty()) j.list("dazu", s.gain, [&](const std::string& t) { j.text(t); }); if (!s.lose.empty()) j.list("weg", s.lose, [&](const std::string& t) { j.text(t); }); j.close('}'); } j.close(']').close('}');
}
void commonJson(Json& j) { // Woerterbuch der Seite: Plaetze, Arten, Seltenheiten
	j.key("plaetze").open('['); for (int i = 0; i < kGears; ++i) j.open('[').text(gearKey(Gear(i))).text(gearName(Gear(i))).close(']'); j.close(']').key("seltenheiten").open('['); for (int i = 0; i < kRarities; ++i) j.text(rarityName(i)); j.close(']');
	j.key("arten").open('{'); for (const KindDef& k : kindDefs()) j.key(k.id).open('[').text(k.name).text(k.plural).num(int(k.seat)).text(k.pace).text(k.text).close(']'); j.close('}');
}
std::string bagJson(const Bag& b) {
	Json j; j.open('{').put("seite", "tasche").put("name", b.name).put("stufe", b.level).put("ep", sat(b.xp), 3).put("funken", b.sparks).key("platz").open('[').num(double(b.pieces.size())).num(b.cap).close(']').put("hand", b.hand & 1);
	j.key("jetzt").open('['); for (const Total& t : b.now) j.open('[').num(shown(t.harm)).num(shown(t.life)).num(shown(t.guard * 100)).close(']'); j.close(']'); rowsJson(j, "warum", b.why);
	j.key("getragen").open('['); for (uint32_t w : b.worn) j.num(w); j.close(']'); commonJson(j);
	j.list("stuecke", b.pieces, [&](const Piece& p) { piece(j, b, p); });
	j.key("saetze").open('{'); for (const Suit& s : b.suits) { const int n = suitCount(b, s.id); j.key(s.id.c_str()).open('{').put("name", s.name).put("teile", s.parts).put("hat", n).key("wirkung").open('['); for (const SuitFx& f : s.fx) j.open('[').num(f.at).text(f.text).yes(n >= f.at).close(']'); j.close(']').close('}'); } j.close('}');
	j.list("vorrat", b.stock, [&](const Stock& s) { j.open('{').put("id", s.id).put("name", s.name).put("text", s.text).put("gruppe", s.group).put("zahl", s.n); if (s.cap) j.put("voll", s.cap); j.close('}'); });
	j.close('}'); return j.s;
}

} // namespace aether::view
