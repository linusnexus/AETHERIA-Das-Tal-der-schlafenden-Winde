// Seiten «tasche», «werte» und «fertigkeiten». Nur Anzeige, die Regeln stehen in Items.h, Rpg.h und Arms.h. Zahlen, Pfeile und Gruende entstehen hier, die Oberflaeche rechnet nichts nach.
// Auftraege: «tasche.anlegen.<platz> n», «tasche.ablegen.<platz> 0», «tasche.hand 0», «tasche.sperren n», «tasche.zerlegen n», «tasche.verstaerken n», «rpg.punkt.<wert> n», «rpg.punkte.neu 0»
#include "Aether/Arms.h"
#include "Aether/Heroes.h"
#include "Aether/Session.h"
#include "ViewStueck.h"
#include <algorithm>
#include <cstdlib>

namespace aether {
const std::string& uiFrage(); // HudData.cpp: was hinter dem Seitennamen stand
namespace {
// Angriff: was zehn Hiebe der Staerke 1 zusammen gegen einen gleich starken Gegner zeigen (einer allein waere zu grob gerundet). Abwehr: dieselbe Skala fuer das, was man aushaelt. Beides fragt die Regeln, nichts ist nachgebaut
struct Total { double a = 0, w = 0; };
struct Trial { // Anprobe: eine Tasche, in der nur das Getragene liegt, damit auch hundertzwanzig Stuecke schnell verglichen sind
	const Game& g; int pl, L; Bag bag; double ka, kw;
	Trial(const Game& game, int who, const Pack& p) : g(game), pl(who), L(std::max(1, game.mod.rpg.level(game, who))) {
		Pack q; q.who = p.who; q.on = p.on; q.hand = p.hand; for (int id : p.on) if (const Gear* x = p.find(id)) q.all.push_back(*x); bag.all.push_back(std::move(q));
		Bite b; b.level = L; ka = double(g.mod.rpg.deal(g, pl, L)) / std::max(1e-6, double(bag.deal(g, pl, L))); kw = double(bag.take(g, pl, L)) / std::max(1e-6, double(g.mod.rpg.take(g, pl, b)));
	}
	Pack& pack() { return bag.all[0]; }
	Total now() const { const double one = double(shownHarm(10, L)); return {std::round(one * ka * double(bag.deal(g, pl, L))), std::round(one * kw / std::max(1e-6, double(bag.take(g, pl, L))))}; }
};
constexpr Boon kSide[] = {Boon::Wind, Boon::Luck, Boon::Crit, Boon::Sparks, Boon::Lore}; // was nicht in Angriff und Abwehr steckt
std::string signedPercent(float k) { const int n = int(std::lround(k * 100)); return (n < 0 ? "−" : "+") + std::to_string(std::abs(n)) + " %"; }
bool own(Session& s, const Pack*& p, const Stats*& st) { const Game& g = s.g; if (s.local < 0 || s.local >= int(g.players.size())) return false; p = g.mod.tasche.pack(g, s.local); st = g.mod.rpg.stats(g, s.local); return p && st; }
void head(Json& j, const Game& g, int pl, const Stats& st) { j.put("name", g.players[size_t(pl)].name).put("st", st.level).put("xp", double(st.level >= kMaxLevel ? 1.f : st.xp / levelXp(st.level)), 3).put("funken", st.funken).put("offen", st.open()); }

// Fertigkeiten in Worten, je Art drei. Was sie tun, steht in Arms.cpp (release)
const char* const kSkill[int(Arm::Count)][3] = {
	{"Drei schnelle Schnitte im Vorstürmen.", "Ein weiter Kreis aus Licht trifft alles ringsum.", "Eine Sichel aus Licht fliegt geradeaus und schneidet durch alles, was im Weg steht."},
	{"Der Schlag reisst einen Spalt auf, der geradeaus weiterläuft.", "Eine Wand aus Luft wirft alles ringsum zurück und bringt es aus dem Stand.", "Ein Sprung, ein Aufschlag, und sechs Risse laufen nach allen Seiten."},
	{"Acht Schnitte, schneller als man zählen kann.", "Ein Schritt mitten durch den Gegner hindurch.", "Ein Netz aus Fäden schneidet alles in deiner Nähe und zieht sich am Ende zu."},
	{"Eine Lanze aus Wind durchschlägt alles bis weit hinaus.", "Der Speer kreist viermal und hält dir den Rücken frei.", "Sieben Lanzen fallen dort vom Himmel, wohin du zielst."},
	{"Eine Welle läuft durch den Boden und stösst alles fort.", "Fünf Brocken fliegen im Bogen und platzen, wo sie auftreffen.", "Drei Säulen brechen vor dir aus dem Boden, jede ein Stück weiter vorn."},
	{"Pfeile regnen eine Weile auf den Fleck, auf den du zielst.", "Ein Pfeil mit Sturm im Rücken, der durch alles hindurchgeht.", "Ein Stern statt einer Spitze: Er platzt beim Aufschlag."},
	{"Der Blitz springt von einem Gegner zum nächsten, bis zu siebenmal.", "Ein Kreis aus Zeichen brennt, solange er liegt, und hält fest, was darin steht.", "Neun Sterne fallen der Reihe nach auf das Ziel."},
	{"Eine Sichel fliegt hinaus und kommt zurück. Sie trifft auf beiden Wegen.", "Ein voller Kreis. Was er trifft, gibt dir Licht zurück.", "Ein dunkler Mond zieht alles zu sich heran und bricht dann auf."},
	{"Ein Keil fährt in den Boden, und zwei Spalten laufen schräg auseinander.", "Ein Hieb von unten bricht die Haltung und schlägt gleich vier Kerben.", "Ein Riss läuft vor dir hinaus. Einen Atemzug später bricht er auf."},
	{"Beide Ringe kreisen um dich und schneiden, was zu nahe kommt.", "Die Ringe springen von einem Gegner zum nächsten, bis zu fünfmal.", "Ein Mond geht über dem Ziel auf, zieht alles zu sich und platzt, wenn er voll ist."},
	{"Sechs Bolzen hintereinander, auch im Gehen.", "Ein Bolzen mit Lunte. Er haftet, wo er trifft, und zündet kurz darauf.", "Ein Bolzen so dick wie dein Arm. Er platzt, und sieben kleine Ladungen fliegen weiter."},
	{"Drei Krallen aus Licht reissen den Boden auf. Jede hinterlässt Wunden.", "Ein Sprung mitten durch die Gegner. Solange du springst, trifft dich nichts.", "Vier Hiebe ringsum reissen alle offenen Wunden auf."},
	{"Die Sichel fliegt an der Kette hinaus. Kleines zieht sie her, zu Grossem zieht sie dich.", "Ketten steigen aus dem Boden, schliessen einen Kreis und ziehen ihn zu.", "Zwei Sicheln kreisen weit um dich und nehmen alles mit."},
	{"Der Schild fliegt von Gegner zu Gegner und kehrt an den Arm zurück.", "Du rammst den Schild in den Boden. Unter der Kuppel hält ihr fast alles ab.", "Der Schild sammelt die Sonne und gibt sie in einem breiten Strahl zurück."}};
const char* const kSkillDo[] = {"fertigkeit1", "fertigkeit2", "lichtwelle"}; // Tasten, Options.cpp
} // namespace

bool viewBag(Session& s, Json& j) {
	const Pack* pk = nullptr; const Stats* me = nullptr; if (!own(s, pk, me)) return false; const Game& g = s.g; const int pl = s.local, L = me->level; const Pack& p = *pk; const bool field = g.mod.handel.at(g, pl, Trade::Smith) < 0;
	Trial t(g, pl, p); Pack& T = t.pack(); const Total now = t.now(); const int hand = p.hand; Total base[kSlots]; std::array<float, kBoons> had[kSlots]{};
	for (int i = 0; i < kSlots; ++i) { T.hand = i < 2 && T.at(GearSlot(i)) ? i : hand; base[i] = t.now(); for (Boon b : kSide) had[i][size_t(b)] = t.bag.boon(g, pl, b); } // eine Waffe wird verglichen, als haette man sie in der Hand
	T.hand = hand; j.open('{'); head(j, g, pl, *me); j.key("platz").open('[').num(double(p.all.size())).num(kBagRoom).close(']'); j.put("a", now.a).put("w", now.w).put("hand", hand).put("bank", !field);
	j.key("plaetze").open('['); for (int i = 0; i < kSlots; ++i) j.open('{').put("s", slotKey(GearSlot(i))).put("n", slotName(GearSlot(i))).put("nr", p.on[size_t(i)]).close('}'); j.close(']');
	std::vector<int> weak;
	j.list("stuecke", p.all, [&](const Gear& q) {
		const int on = p.worn(q.id); j.open('{').put("nr", q.id); piece(j, p, q, L); j.put("g", q.weapon() ? "waffen" : q.fits(GearSlot::CharmA) ? "talismane" : "ruestung"); if (q.keep) j.put("zu", true); harden(j, forgeFor(g, pl, q), p, q, me->funken, field);
		const Forge m = meltGain(q); j.key("erloes").open('{').put("p", std::floor(m.funken * double(1 + g.mod.tasche.boon(g, pl, Boon::Sparks)))).put("stoff", matName(m.mat)).put("m", m.n).close('}');
		if (on >= 0) { j.put("platz", on); if (on < 2 && !p.at(GearSlot(1 - on))) j.put("bleibt", "Eine Waffe bleibt immer bei dir."); j.close('}'); return; }
		bool better = false; j.key("kann").open('['); T.all.push_back(q);
		for (int i = 0; i < kSlots; ++i) if (q.fits(GearSlot(i))) {
			const int old = T.on[size_t(i)]; const Gear* w = T.find(old); T.on[size_t(i)] = q.id; T.hand = i < 2 ? i : hand; const Total n = t.now(); const double r = n.a / std::max(1.0, base[i].a) * n.w / std::max(1.0, base[i].w); float side = 0;
			j.open('{').put("i", i).put("a", n.a - base[i].a).put("w", n.w - base[i].w); if (w) j.put("statt", w->name());
			j.key("e").open('['); for (Boon b : kSide) if (const float d = t.bag.boon(g, pl, b) - had[i][size_t(b)]; std::fabs(d) >= .005f) { side += d / boonBase(b); j.open('{').put("n", boonName(b)).put("w", signedPercent(d)).put("g", d > 0).close('}'); } j.close(']');
			const int u = r > 1.004 ? 1 : r < .996 ? -1 : side > .05f ? 1 : side < -.05f ? -1 : 0; better |= u >= 0 || !w; j.put("u", u).put("um", std::round((r - 1) * 100)).close('}'); T.on[size_t(i)] = old; T.hand = hand;
		}
		T.all.pop_back(); j.close(']').close('}'); if (!better && !q.keep && q.rar <= Rarity::Solid) weak.push_back(q.id);
	});
	j.list("schwach", weak, [&](int id) { j.num(id); }); j.list("stoffe", p.mats, [&](const std::pair<const std::string, int>& m) { if (m.second > 0) j.open('{').put("id", m.first).put("n", matName(m.first)).put("m", m.second).close('}'); }); j.close('}'); return true;
}

// «werte 3 0 1 0»: so viele Punkte sind auf der Seite vorgemerkt, die Vorschau rechnet mit ihnen
bool viewTraits(Session& s, Json& j) {
	const Pack* p = nullptr; const Stats* me = nullptr; if (!own(s, p, me)) return false; const Game& g = s.g; const int pl = s.local, L = me->level; Stats q = *me;
	{ const char* c = uiFrage().c_str(); for (int i = 0; i < kTraits; ++i) { char* e = nullptr; const long n = std::strtol(c, &e, 10); if (e == c) break; c = e; q.pts[size_t(i)] += int(std::clamp(n, 0l, long(q.open()))); } }
	const Trial t(g, pl, *p); const Total now = t.now(); const auto edge = [&](Trait k) { return std::max(0.f, heroEdge(g.f, me->who, k)); };
	const auto wind = [&](const Stats& x) { return std::min(.3f, .0016f * float(x.at(Trait::Stamina)) + .02f * edge(Trait::Stamina) + .3f * g.mod.tasche.boon(g, pl, Boon::Wind)); }; const auto crit = [&](const Stats& x) { return x.crit() + .01f * edge(Trait::Luck) + g.mod.tasche.boon(g, pl, Boon::Luck); }; // wie Rpg::tick und Game::strike
	j.open('{'); head(j, g, pl, *me); j.put("fehlt", L >= kMaxLevel ? 0.0 : std::ceil(double(levelXp(L) - me->xp))).put("vor", q.spent() - me->spent()).put("jeStufe", kTraitPoints);
	static const char* const text[] = {"Jeder Hieb trifft härter.", "Du hältst mehr aus.", "Nach Sprung und Lauf bist du schneller wieder bei Atem.", "Treffer sitzen öfter genau, und Beute fällt reicher aus."}; static const char* const what[] = {"Angriff", "Abwehr", "Mehr Erholung je Sekunde", "Volltreffer"};
	j.key("werte").open('['); for (int i = 0; i < kTraits; ++i) {
		const Trait k = Trait(i); j.open('{').put("id", traitKey(k)).put("n", traitName(k)).put("t", text[i]).put("p", me->at(k)).put("vor", q.at(k) - me->at(k)).put("was", what[i]);
		const auto show = [&](const char* key, const Stats& x) { char b[32]; if (k == Trait::Might || k == Trait::Light) std::snprintf(b, sizeof b, "%.0f", (k == Trait::Might ? now.a : now.w) * double(x.share(k)) / double(me->share(k))); else std::snprintf(b, sizeof b, "%.1f %%", double(k == Trait::Stamina ? wind(x) : crit(x)) * 100); std::string o = b; std::replace(o.begin(), o.end(), '.', ','); j.put(key, o); }; show("jetzt", *me); show("dann", q); j.close('}');
	} j.close(']');
	const double cost = Rpg::respecCost(L); j.key("neu").open('{').put("p", cost).put("n", me->spent()); if (me->spent() == 0) j.put("nein", "Noch ist kein Punkt gesetzt."); else if (cost > me->funken) j.put("nein", "Dafür fehlen dir Funken."); j.close('}').close('}'); return true;
}

bool viewSkills(Session& s, Json& j) {
	const Pack* p = nullptr; const Stats* me = nullptr; if (!own(s, p, me)) return false; const Game& g = s.g; const int pl = s.local; j.open('{'); head(j, g, pl, *me); j.put("glanz", double(g.players[size_t(pl)].fight.glow), 2).put("hand", p->hand);
	j.key("waffen").open('['); for (int i = 0; i < 2; ++i) {
		const int slot = i ? 1 - p->hand : p->hand; const Gear* w = p->at(GearSlot(slot)); if (!w) continue; const Arm A = w->arm(); const RelicDef* r = relicOf(w->def); if (r && !r->sig) r = nullptr; j.open('{').put("nr", w->id).put("platz", slot).put("vorn", i == 0); piece(j, *p, *w, me->level); j.put("artn", armName(A));
		j.key("kunst").open('['); for (int k = 0; k < 3; ++k) {
			const Strike sk = blowOf(A, Blow(int(Blow::F1) + k)); if (sk == Strike::None) continue; const bool sig = r && k == 2; const int from = sk == Strike::Wave ? 1 : kSkillLevel[k]; // die Lichtwelle der Klinge kann man von Anfang an
			j.open('{').put("id", strikeDef(sk).key).put("n", sig ? r->sig : strikeDef(sk).name).put("t", sig ? r->text : kSkill[size_t(A)][k]).put("taste", kSkillDo[k]).put("glanz", std::round(double(std::min(1.f, glowCost(sk))) * 100)); if (sig) j.put("sig", true).put("sonst", strikeDef(sk).name); if (me->level < from) j.put("ab", from); j.close('}');
		} j.close(']').close('}');
	}
	j.close(']').close('}'); return true;
}
} // namespace aether
