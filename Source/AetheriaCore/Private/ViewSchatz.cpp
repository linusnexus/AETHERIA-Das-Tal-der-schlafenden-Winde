// Seite «schatz»: Karten der Gruppe und die Sammlung. «schatzblatt.<nummer>» gibt die Zeichnung einer Karte, die sich nie aendert und nur einmal gelesen wird. Gemalt wird in Web/ui/schatz.js
#include "Aether/Schatz.h"
#include "Aether/Session.h"
#include "ViewJson.h"
#include <algorithm>
#include <cmath>
#include <map>

namespace aether {
static std::string vorteil(Boon b, float k) { char t[24]; std::snprintf(t, sizeof t, "%.1f", double(k * 100)); std::string z = t; if (z.size() > 2 && z.compare(z.size() - 2, 2, ".0") == 0) z.resize(z.size() - 2); for (char& c : z) if (c == '.') c = ','; return std::string(boonName(b)) + " +" + z + " %"; }
bool viewSchatz(Session& s, Json& j) {
	const Game& g = s.g; const int pl = s.local; if (s.title || pl < 0 || pl >= int(g.players.size())) return false; const Schaetze& Z = g.mod.schatz; const int L = g.mod.rpg.level(g, pl); int da = 0; for (size_t i = 0; i < funde().size(); ++i) da += fundDa(g.f, int(i));
	j.open('{').put("zahl", int(g.f.get("schatz.zahl"))).put("platz", kSchatzPlatz).put("klein", Z.klein()).put("funde", da).put("von", int(funde().size()));
	j.key("karten").open('['); for (const Schatzkarte& k : Z.alle) { if (k.stand == Truhe::Offen) continue; j.open('{').put("id", k.id).put("saat", k.saat).put("n", schatzTitel(k)).put("vers", schatzVers(k)).put("st", k.stufe).put("hat", int(k.hat)); if (k.gross) j.put("gross", true); if (L > 0 && k.stufe - L >= kTooStrong) j.put("stark", true); if (k.stand == Truhe::Tief) { if (k.grab > 0) j.put("grab", int(k.grab * 100)); } else j.put("stand", k.stand == Truhe::Wacht ? 1 : 2); j.close('}'); } j.close(']');
	j.list("saetze", fundSaetze(), [&](const SatzDef& S) { const int no = int(&S - fundSaetze().data()); j.open('{').put("n", S.name).put("ort", regions()[size_t(S.region)].name).put("b", vorteil(S.b, S.k)); if (satzVoll(g.f, no)) j.put("voll", true); j.key("f").open('['); for (size_t i = 0; i < funde().size(); ++i) { const FundDef& F = funde()[i]; if (F.gross || F.region != S.region) continue; j.open('{').put("id", F.id); if (fundDa(g.f, int(i))) j.put("n", F.name).put("t", F.text); j.close('}'); } j.close(']').close('}'); });
	j.key("grosse").open('['); for (size_t i = 0; i < funde().size(); ++i) { const FundDef& F = funde()[i]; if (!F.gross) continue; j.open('{').put("id", F.id).put("ort", regions()[size_t(F.region)].name).put("b", vorteil(F.b, F.k)); if (fundDa(g.f, int(i))) j.put("n", F.name).put("t", F.text); j.close('}'); } j.close(']').close('}'); return true;
}
bool viewSchatzblatt(Session& s, int id, Json& j) {
	const Schatzkarte* k = s.g.mod.schatz.find(id); if (!k) return false; static std::map<uint64_t, std::string> fertig; const uint64_t was = uint64_t(k->saat) << 16 | uint64_t(k->region) << 8 | uint64_t(k->gross); if (const auto i = fertig.find(was); i != fertig.end()) { j.raw(i->second); return true; } if (fertig.size() > 12) fertig.clear();
	const Schatzblatt B = schatzBlatt(s.g, *k); Json o; const float lo = *std::min_element(B.h.begin(), B.h.end()); o.open('{').put("saat", k->saat).put("nord", double(B.nord), 3).put("schritt", double(B.schritt), 1).put("n", B.n).put("x", double(B.kreuz.x), 3).put("y", double(B.kreuz.y), 3).put("lo", double(lo), 2); o.key("h").open('['); for (float h : B.h) o.num(std::lround((h - lo) * 10)); o.close(']'); std::string w; for (uint8_t n : B.nass) w += n ? '1' : '0'; o.put("w", w); // Hoehen in Dezimetern ueber dem tiefsten Punkt
	o.list("wege", B.wege, [&](const Blattweg& l) { o.open('{').put("b", double(l.w), 3); if (l.bach) o.put("bach", true); o.key("p").open('['); for (const V2& q : l.pts) o.num(double(q.x), 3).num(double(q.y), 3); o.close(']').close('}'); });
	o.list("zeichen", B.zeichen, [&](const Blattzeichen& q) { o.open('[').num(int(q.art)).num(double(q.p.x), 3).num(double(q.p.y), 3).num(double(q.s), 3).num(double(q.dreh), 2).close(']'); }); o.close('}'); j.raw(o.s); fertig[was] = std::move(o.s); return true;
}
} // namespace aether
