// Seite «brett»: die Zettel eines Dorfs, die eigenen Auftraege, der Ruf. Nur Anzeige, die Regeln stehen in Kopfgeld.h.
// Auftraege der Seite: «kopfgeld.nimm.<dorf> n», «kopfgeld.lohn n», «kopfgeld.weg n», «kopfgeld.folgen n», «kopfgeld.paket n»
#include "Aether/Kopfgeld.h"
#include "Aether/Outer.h"
#include "Aether/Session.h"
#include "ViewJson.h"
#include <algorithm>
#include <cmath>

namespace aether {
static std::string farbe(uint32_t c) { char b[8]; std::snprintf(b, sizeof b, "#%06x", unsigned(c & 0xffffffu)); return b; }
static void bild(Json& j, const Zettel& z) { // was der Zeichner fuer den Kopf auf dem Zettel braucht: Kopfform, Leib, Lichtfarbe, Schmuck, Saat
	const NightLook* L = nullptr; const int i = z.art == Jagd::Gesucht ? gesuchtNo(z.wer) : -1; std::string alt; if (i >= 0) L = &gesuchte()[size_t(i)].look; else if (z.art != Jagd::Hueter && z.art != Jagd::Fracht) for (int k = 0; k < int(MobKind::Count); ++k) if (z.wer == mobDef(MobKind(k)).key) { L = nightLook(MobKind(k)); if (!L) alt = z.wer; }
	j.key("bild").open('{').put("wer", z.wer); if (L) j.put("kopf", int(L->kopf)).put("plan", int(L->plan)).put("zier", L->zier).put("dornen", L->dornen).put("saat", L->saat).put("glut", farbe(L->glut)); else if (!alt.empty()) j.put("alt", alt); j.close('}');
}
static void zettel(Json& j, int dorf, const Zettel& z, int L) {
	static const char* wie[] = {"leicht", "ebenbürtig", "gefährlich"}; j.put("art", int(z.art)).put("an", jagdName(z.art)).put("n", kopfTitel(z)).put("t", kopfText(z)).put("wo", kopfOrt(dorf, z)).put("st", z.stufe).put("s", z.schwere).put("wie", wie[std::clamp(z.schwere, 0, 2)]).put("funken", kopfFunken(z)).put("ruf", kopfRuf(z)); const Spoils b = kopfBeute(z); j.put("beute", b.from == Source::Marked ? "Zwei Fundstücke, eher selten" : "Zwei Fundstücke");
	if (L > 0 && z.stufe - L >= kTooStrong) j.put("stark", true); if (const int i = z.art == Jagd::Gesucht ? gesuchtNo(z.wer) : -1; i >= 0) { const GesuchtDef& G = gesuchte()[size_t(i)]; j.put("rat", G.rat).put("diener", std::to_string(G.n) + " " + mobDef(G.diener).name); if (G.schutz) j.put("schutz", true); } if (z.art == Jagd::Rudel) j.put("zahl", z.n); if (z.art == Jagd::Lager) j.put("nachts", true); bild(j, z);
}
static std::string weite(V3 von, V3 nach) { const Realm r = realmAt(nach); if (nach.z < -900) return ""; return r != realmAt(von) ? std::string(r == Realm::Sky ? "in Elysara" : r == Realm::Deep ? "in Umbrael" : "im Tal") : "noch " + std::to_string(int(dist(von, nach) + .5f)) + " m"; }
static void auftrag(Json& j, const Game& g, int pl, const Auftrag& a, bool hier) {
	const Kopfgeld& K = g.mod.kopfgeld; const KopfZiel Z = K.ziel(g, a); j.open('{').put("id", a.id).put("dorf", brettName(a.dorf)); zettel(j, a.dorf, a.z, g.mod.rpg.level(g, pl)); j.put("tun", Z.text); if (const std::string w = weite(g.players[size_t(pl)].m.p, Z.p); !w.empty()) j.put("weit", w); if (K.folgt(g) == a.id) j.put("folgt", true); if (a.kampf) j.put("kampf", true);
	if (a.fertig()) { j.put("fertig", true); if (hier) { if (const char* no = K.lohnWhy(g, pl, a)) j.put("nein", no); else j.put("lohn", true); } if (a.z.art == Jagd::Fracht) j.put("funken", std::floor(kopfFunken(a.z) * (.5 + .25 * std::min(a.zahl, 2)))); } else if (a.z.art == Jagd::Fracht && a.traeger < 0) j.put("paket", hier && dist(g.players[size_t(pl)].m.p, brettOrt(g.world, a.dorf).p) < kBrettWeit); // liegt irgendwo; true: hier gibt es ein neues
	j.close('}');
}
bool viewBrett(Session& s, Json& j) {
	const Game& g = s.g; const int pl = s.local, d = brettNo(s.hud.board); if (s.title || d < 0 || pl < 0 || pl >= int(g.players.size())) return false; const Kopfgeld& K = g.mod.kopfgeld; const int L = g.mod.rpg.level(g, pl), R = rufStufe(g.f, d), P = int(g.f.get(std::string("ruf.") + brettDorf(d)));
	static const char* was[] = {"Hilf dem Dorf ein paar Mal, dann hängt hier ein Zettel mehr, und die Läden lassen dir etwas nach.", "Als Nächstes: eine Laterne am Brett, bessere Funde in den Läden, noch etwas mehr Nachlass.", "Als Nächstes: dein Name über dem Brett und der beste Preis, den dieses Dorf macht.", "Mehr Ansehen hat hier niemand."};
	j.open('{').put("id", brettDorf(d)).put("name", brettName(d)).put("st", L).put("traegt", int(K.alle.size())).put("platz", kKopfPlatz); j.key("ruf").open('{').put("st", R).put("n", rufName(R)).put("p", P).put("ab", rufSchwelle(R)).put("bis", R < kRufStufen ? rufSchwelle(R + 1) : P).put("rabatt", int(std::lround(rufRabatt(g.f, brettDorf(d)) * 100))).put("t", was[R]).close('}');
	j.list("zettel", K.aushang(g, d), [&](const Zettel& z) { j.open('{').put("nr", z.nr); zettel(j, d, z, L); if (z.weg) j.put("weg", true); if (const char* no = K.nimmWhy(g, d, z)) j.put("nein", no); j.close('}'); });
	j.list("mein", K.alle, [&](const Auftrag& a) { auftrag(j, g, pl, a, true); }); j.close('}'); return true;
}
void kopfBuch(const Game& g, int pl, Json& j) { // Fach im Tagebuch: was man angenommen hat und wo man wie viel gilt
	const Kopfgeld& K = g.mod.kopfgeld; const int n = int(g.f.get("kopf.zahl")); bool ruf = false; for (int d = 0; d < kBrettDoerfer; ++d) ruf |= g.f.get(std::string("ruf.") + brettDorf(d)) > 0; if (K.alle.empty() && !n && !ruf) return;
	j.key("kopfgelder").open('{').put("zahl", n).put("platz", kKopfPlatz); j.list("liste", K.alle, [&](const Auftrag& a) { auftrag(j, g, pl, a, false); });
	j.key("ruf").open('['); for (int d = 0; d < kBrettDoerfer; ++d) if (const int p = int(g.f.get(std::string("ruf.") + brettDorf(d))); p > 0) { const int r = rufStufe(g.f, d); j.open('{').put("n", brettName(d)).put("st", r).put("w", rufName(r)).put("p", p).put("bis", r < kRufStufen ? rufSchwelle(r + 1) : p).close('}'); } j.close(']').close('}');
}
} // namespace aether
