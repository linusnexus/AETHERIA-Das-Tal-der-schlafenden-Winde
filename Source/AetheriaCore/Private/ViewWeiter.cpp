// Seite «weiter»: Wie geht es weiter? Was jetzt ansteht, was staerker macht und was noch verschlossen ist, jedes mit dem Weg dorthin. Gemalt im Tagebuch (Web/ui/tagebuch.js), gleich das erste Fach.
// Je Zeile: id, z (Zeichen), t, s (was zu tun ist), w (kurz rechts), tun (Auftrag: setzt die Marke auf Karte und Kompass), seite (Seite, die weiterhilft), st (Stufe des Gegners), stark (noch zu stark)
#include "Aether/Arms.h"
#include "Aether/Layout.h"
#include "Aether/Outland.h"
#include "Aether/Region.h"
#include "Aether/Saga.h"
#include "Aether/Session.h"
#include "Aether/Turm.h"
#include "Aether/Warden.h"
#include "Aether/World.h"
#include "Regions/Regions.h"
#include "ViewJson.h"
#include <algorithm>
#include <cmath>

namespace aether {
static std::string marke(V3 p) { return packOrder({Ord::Use, "marke", 0, {std::round(p.x), std::round(p.y), 0}, 0}); }
static std::string fern(float m) { char t[24]; if (m >= 950) std::snprintf(t, sizeof t, "%d,%d km", int(m / 1000), int(m / 100) % 10); else std::snprintf(t, sizeof t, "%d m", int(std::round(m / 10) * 10)); return t; }
bool viewWeiter(Session& s, Json& j) {
	const Game& g = s.g; const int pl = s.local; if (s.title || pl < 0 || pl >= int(g.players.size())) return false; const Player& P = g.players[size_t(pl)]; const Facts& f = g.f; const bool draussen = realmAt(P.m.p) == Realm::Valley && fernAt(P.m.p) == Fern::Kein; const int L = std::max(1, g.mod.rpg.level(g, pl)); const Stats* st = g.mod.rpg.stats(g, pl);
	auto zeile = [&](const std::string& id, const char* z, const std::string& t, const std::string& s2) { j.open('{').put("id", id).put("z", z).put("t", t).put("s", s2); };
	auto dorthin = [&](V3 p) { j.put("tun", marke(p)); if (draussen) j.put("w", fern(distXY(P.m.p, p))); };
	j.open('{').put("stufe", L); if (st) j.put("xp", std::floor(double(st->xp))).put("von", std::ceil(double(levelXp(L))));
	// ---- jetzt: die Geschichte, dazu die erste Waffe und wer noch auf Hilfe wartet
	j.key("jetzt").open('['); if (const QuestStep q = questStep(f, P.m.p); *q.title) { zeile("ziel", "drachen", q.title, q.text); if (realmAt(q.target) == realmAt(P.m.p)) j.put("w", fern(dist(P.m.p, q.target))); j.put("seite", "karte").close('}'); }
	if (!g.armed(pl)) { zeile("waffe", "schwert", "Hol dir eine Waffe", "In der Zimmerei von Lärchenfall hängen die Waffen der Nachtwache an der Wand. Nimm dir eine, sie kostet nichts."); dorthin(bladeRack(0).p); j.close('}'); }
	j.close(']');
	// ---- staerker werden: Stufe, offene Punkte, naechste Fertigkeit und die naechsten Hueter
	j.key("stark").open('['); if (st) { char t[96]; std::snprintf(t, sizeof t, "Noch %d Erfahrung bis Stufe %d. ", int(std::ceil(std::max(1.f, levelXp(L) - st->xp))), L + 1); zeile("stufe", "stern", "Stufe " + std::to_string(L), std::string(t) + "Erfahrung bringen Nachtwesen, Hüter, Kopfgelder und Bitten der Leute."); j.put("k", double(std::min(1.f, st->xp / levelXp(L))), 3).close('}');
		if (const int n = st->open(); n > 0) { zeile("punkte", "plus", n == 1 ? "Ein Punkt ist frei" : std::to_string(n) + " Punkte sind frei", "Verteile sie unter Werte, dann triffst du härter oder hältst mehr aus."); j.put("seite", "werte").close('}'); } }
	for (int i = 0; i < 3; ++i) if (kSkillLevel[i] > L) { static const char* const w[] = {"erste", "zweite", "dritte"}; zeile("kunst", "schloss", std::string("Die ") + w[i] + " Fertigkeit deiner Waffe", "Du lernst sie von selbst, sobald du Stufe " + std::to_string(kSkillLevel[i]) + " erreichst."); j.put("w", "Stufe " + std::to_string(kSkillLevel[i])).put("seite", "fertigkeiten").close('}'); break; }
	std::vector<BookPage> B = wardenBook(f); std::stable_sort(B.begin(), B.end(), [](const BookPage& a, const BookPage& b) { return a.level < b.level; }); int n = 0, ruht = 0; for (const BookPage& b : B) ruht += b.known == 3;
	const bool einer = std::any_of(B.begin(), B.end(), [](const BookPage& b) { return b.known != 3 && b.open && b.built; }); // ist noch keiner erreichbar, steht der erste mit dem Hinweis auf den Weg da
	for (const BookPage& b : B) { if (b.known == 3 || (einer && !b.open) || !b.built || n >= (einer ? 3 : 1)) continue; const WardenDef& W = wardenDef(wardenIndex(b.id)); const bool zu = b.level > L + 4; ++n; zeile("h." + b.id, "schaedel", W.name, std::string(W.place) + (!einer ? ". Der Weg dorthin ist noch zu. Weiter unten steht, wie er aufgeht." : zu ? ". Er ist noch zu stark für dich. Komm wieder, wenn du etwa Stufe " + std::to_string(b.level - 3) + " hast." : ". Du kannst es mit ihm aufnehmen.")); j.put("st", b.level); if (zu) j.put("stark", true); if (const LandSite* q = landSite(b.id)) dorthin({q->p.x, q->p.y, 0}); j.close('}'); }
	j.close(']');
	// ---- noch verschlossen: Kraefte, Laender und Welten mit dem, was sie oeffnet
	int offen = 0; j.key("zu").open('['); for (int i = 0; i < int(Power::Count); ++i) if (!g.hasPower(pl, Power(i))) { const PowerDef& d = powerDef(Power(i)); zeile(std::string("k.") + d.key, d.key, d.name, d.learn); j.put("w", "Kraft").close('}'); break; }
	std::vector<int> R; for (int r = 0; r < kRegions; ++r) if (regionOpen(f, r)) ++offen; else R.push_back(r); std::stable_sort(R.begin(), R.end(), [](int a, int b) { return regionBook(a).def.lo < regionBook(b).def.lo; });
	for (int r : R) { const RegionDef& d = regionBook(r).def; const char* w = regionWhy(g, r); zeile(std::string("l.") + d.id, r < int(kLands) ? "schloss" : "riss", d.name, w ? w : ""); j.put("st", d.lo).put("bis", d.hi); if (const LandSite* q = landSite(std::string("tor.") + d.id)) dorthin({q->p.x, q->p.y, 0}); j.close('}'); }
	j.close(']').put("offen", offen).put("laender", int(kRegions)).put("ruhen", ruht).put("hueter", int(B.size())).close('}'); return true;
}
} // namespace aether
