// Seite «kochen»: Speisen, was drin ist, was im Korb liegt. Dazu die Zeile «angel» der Anzeige: Spannung der Schnur und der Fang. Nur Anzeige, die Regeln stehen in Angeln.h.
// Auftrag der Seite: «angeln.koche.<speise>»
#include "Aether/AngelnDaten.h"
#include "Aether/Market.h"
#include "Aether/Session.h"
#include "ViewJson.h"
#include <algorithm>
#include <cmath>

namespace aether {
static std::string farbe(uint32_t c) { char b[8]; std::snprintf(b, sizeof b, "#%06x", unsigned(c & 0xffffffu)); return b; }
static std::string cm(float v) { char b[24]; std::snprintf(b, sizeof b, v < 100 ? "%.1f cm" : "%.0f cm", double(v)); for (char& c : b) if (c == '.') c = ','; return b; }
static std::string wirkung(Boon b, float k) { return std::string(boonName(b)) + " +" + std::to_string(int(std::lround(k * 100))) + " %"; }
static void bild(Json& j, const FischBau& b) { j.key("bild").open('{').put("h", double(b.hoch), 3).put("m", double(b.bauch), 2).put("s", double(b.schwanz), 2).put("g", double(b.gabel), 2).put("r", double(b.ruecken), 2).put("bart", double(b.bart), 2).put("maul", double(b.maul), 2).put("oben", farbe(b.oben)).put("seite", farbe(b.seite)).put("unten", farbe(b.unten)).put("flosse", farbe(b.flosse)).put("muster", int(b.muster)); if (b.muster != Fischmuster::Glatt) j.put("zeichnung", farbe(b.zeichnung)); if (b.licht > 0) j.put("schein", farbe(b.schein)); j.close('}'); }
static const char* const kRang[] = {"Neuling am Wasser", "Gelegenheitsangler", "Uferkenner", "Meister der Schnur", "Freund der Alten", "Legende am Wasser"};
static std::string zutatName(const std::string& id) { if (id == "fisch") return "ein beliebiger Fisch"; if (id == "gross") return "ein seltener grosser Fisch"; if (const int k = krautNo(id); k >= 0) return kraeuterBuch()[size_t(k)].name; const int i = fischNo(id); return i >= 0 ? fische()[size_t(i)].name : id; }
bool viewKochen(Session& s, Json& j) {
	const Game& g = s.g; const int pl = s.local; if (s.title || pl < 0 || pl >= int(g.players.size())) return false; const Angeln& A = g.mod.angeln; const bool feuer = kochstelle(g, g.players[size_t(pl)].m.p).z > -9000; const int kauf = A.kaeufer(g, pl); j.open('{').put("feuer", feuer).put("rang", kRang[size_t(std::clamp(A.rang(g, pl), 0, 5))]); if (kauf >= 0) { j.put("kauft", tradePosts()[size_t(kauf)].name); j.put("alles", A.preis(g, pl, "")); }
	for (const Kochtopf& t : A.toepfe) if (t.pl == pl) j.put("kocht", speisen()[size_t(t.speise)].name); for (const Tonic& t : g.mod.handel.tonics) if (t.slot == 0 && t.who == g.players[size_t(pl)].id) j.key("wirkt").open('{').put("n", t.name).put("w", wirkung(t.b, t.k)).put("min", std::ceil(double(t.left) / 60)).close('}');
	int nr = 0; j.list("speisen", speisen(), [&](const Speise& q) { const int i = nr++; const bool kennt = A.kennt(g, pl, i); j.open('{').put("id", q.id).put("kennt", kennt); if (kennt) j.put("n", q.name).put("t", q.text).put("w", wirkung(q.b, q.k)).put("min", int(std::lround(double(q.dauer) / 60))); else j.put("n", "Unbekanntes Rezept").put("t", q.fund); if (kennt) { j.list("aus", q.aus, [&](const Zutat& z) { j.open('{').put("n", zutatName(z.id)).put("hat", A.hat(g, pl, z.id)).put("braucht", z.n); if (fischNo(z.id) >= 0 || std::string(z.id) == "fisch" || std::string(z.id) == "gross") j.put("fisch", true); j.close('}'); }); if (const char* no = A.kochWhy(g, pl, i)) j.put("nein", no); } j.close('}'); });
	const Angler* a = A.buch(g, pl); j.list("korb", fische(), [&](const FischArt& f) { const auto b = a ? a->buch.find(f.id) : decltype(a->buch.find(f.id)){}; if (!a || b == a->buch.end()) return; j.open('{').put("id", f.id).put("n", f.name).put("m", b->second.korb).put("rekord", cm(b->second.rekord)).put("zahl", b->second.gefangen).put("s", f.selten).put("p", A.preis(g, pl, f.id)); bild(j, f.bau); j.close('}'); });
	j.list("kraut", kraeuterBuch(), [&](const Kraut& k) { if (const int n = A.hat(g, pl, k.id); n > 0) j.open('{').put("n", k.name).put("m", n).put("t", k.text).close('}'); });
	j.close('}'); return true;
}
static std::string wann(const FischArt& a) { if (a.von == a.bis) return "Beisst zu jeder Stunde"; const char* w = a.von < 8 && a.bis > a.von ? "früh am Tag" : a.von >= 19 ? "in der Nacht" : a.von > a.bis ? "am Abend und nachts" : "am Nachmittag"; return std::string("Beisst am liebsten ") + w; }
void fischBuch(const Game& g, int pl, Json& j) { // Tagebuch: je Gewaesser seine Fische. Steht da, sobald einer gefangen ist
	const Angeln& A = g.mod.angeln; const Angler* a = A.buch(g, pl); if (!a || a->buch.empty()) return; int arten = 0, rezepte = 0; const auto fang = [&](const FischArt& f) -> const Fischbuch* { const auto i = a->buch.find(f.id); return i == a->buch.end() || i->second.gefangen <= 0 ? nullptr : &i->second; }; for (const FischArt& f : fische()) arten += fang(f) != nullptr; for (int i = 0; i < int(speisen().size()); ++i) rezepte += A.kennt(g, pl, i);
	j.key("fische").open('{').put("rang", kRang[size_t(std::clamp(A.rang(g, pl), 0, 5))]).put("arten", arten).put("von", int(fische().size())).put("rezepte", rezepte).put("kochbuch", int(speisen().size())).key("wasser").open('[');
	for (int w = 0; w < int(Gewaesser::Count); ++w) { bool da = false; for (const FischArt& f : fische()) da |= f.wo == Gewaesser(w) && fang(f); j.open('{').put("n", gewaesserName(Gewaesser(w))).put("da", da).key("fische").open('['); for (const FischArt& f : fische()) if (f.wo == Gewaesser(w)) { const Fischbuch* b = fang(f); j.open('{').put("id", f.id).put("s", f.selten).put("zahl", b ? b->gefangen : 0); if (b) j.put("n", f.name).put("t", f.text).put("rekord", cm(b->rekord)); else j.put("wann", wann(f)); bild(j, f.bau); j.close('}'); } j.close(']').close('}'); }
	j.close(']').close('}');
}
void angelTafel(Json& j, const Game& g, int pl) { // Anzeige: nur solange eine Schnur draussen ist
	const Leine* L = g.mod.angeln.leine(pl); if (!L || L->z == Angelzug::Wurf || L->z == Angelzug::Weg || L->art < 0) return; static const char* const lage[] = {"", "wurf", "warten", "biss", "drill", "fang", "weg"}; j.key("angel").open('{').put("z", lage[size_t(L->z)]);
	if (L->z == Angelzug::Drill) { j.put("sp", double(sat(L->spann)), 2).put("k", double(L->kraft), 2).put("w", double(sat((L->weite - L->ufer) / (kLeineMax - L->ufer))), 2); if (L->flieht()) j.put("flieht", true); else if (L->warnt()) j.put("warnt", true); if (L->zieht()) j.put("zieht", true); }
	else if (L->z == Angelzug::Fang && L->t > .85f) { const FischArt& a = fische()[size_t(L->art)]; j.put("n", a.name).put("cm", cm(L->cm)).put("s", a.selten).put("t", a.text); if (L->gut) j.put("gut", true); if (L->neu) j.put("neu", true); if (L->rekord) j.put("rekord", true); } j.close('}');
}
} // namespace aether
