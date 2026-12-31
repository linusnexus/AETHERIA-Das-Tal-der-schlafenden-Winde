// Zensor (Stufe 54, der gestrichene Saal im Tintenarchiv. Ein schwarzer Balken, wo das Gesicht waere). Er schreitet und streicht: erst Zeilen, dann Boden, dann eine Fertigkeit (streichen)
#include "Baukasten.h"
#include "Aether/Arms.h"
#include "Aether/Game.h"

namespace aether { using bau::Art;
namespace {
constexpr float kStrich = 6; // so lange bleibt eine gestrichene Fertigkeit weg
void (*kBau)(Game&, WardenFight&, const WKit&, float) = nullptr; // Takt des Baukastens, braucht x[0] bis x[2]
void streichen(Game& g, WardenFight& w, const WKit& k, float dt) { // x[3]: unter null die Pause bis zum naechsten Strich, sonst Nummer der Fertigkeit mal 1000 + (Figur + 1) mal 10 + Restzeit
	if (kBau) kBau(g, w, k, dt); float& x = w.x[3]; const int n = int(g.players.size()); const float hoch[4] = {1, .32f, .57f, .97f}; // so viel Glanz bleibt hoechstens
	if (x < 0) { x = std::min(0.f, x + dt); return; } if (x > 0) { const int art = std::min(3, int(x / 1000)), pl = int((x - 1000 * float(art)) / 10) - 1; const float rest = x - 1000 * float(art) - 10 * float(pl + 1) - dt; const bool da = pl >= 0 && pl < n && g.players[size_t(pl)].used; if (da) { FightState& F = g.players[size_t(pl)].fight; F.glow = std::min(F.glow, hoch[art]); } if (rest <= .02f) { x = -5; if (da) g.emit(EvKind::Toast, pl, w.p, "Der Strich verblasst. Die Fertigkeit steht wieder da."); } else x -= dt; return; }
	if (w.phase < 2 || w.st != WSt::Act) return; const WMove* m = w.move(); if (!m || w.t < m->windup * .8f) return;
	for (int i = 0; i < n; ++i) { Player& P = g.players[size_t(i)]; FightState& F = P.fight; if (!P.used || F.down > 0 || F.hurt > dt * 1.5f || dist(P.m.p, w.home) > k.arena + 8) continue; const Blow b = F.glow >= .999f ? Blow::F3 : F.glow >= .6f ? Blow::F2 : Blow::F1; const Strike s = blowOf(g.mod.waffen.arm(g, i), b); // die staerkste, die gerade bereit waere
		const int art = b == Blow::F3 ? 3 : b == Blow::F2 ? 2 : 1; x = 1000 * float(art) + 10 * float(i + 1) + kStrich; F.glow = std::min(F.glow, hoch[art]); const char* name = s != Strike::None ? g.mod.waffen.skillName(g, i, s) : nullptr; g.emit(EvKind::Toast, i, P.m.p, std::string("Gestrichen: «") + (name && *name ? name : "Fertigkeit") + "» fehlt sechs Sekunden lang."); g.emit(EvKind::Sound, -1, P.m.p + V3{0, 0, 1.4f}, "zettel"); break; }
}
}
const WKit* zensorKit() { static const WKit k = [] { bau::Satz s{.id = "zensor", .h = 8, .r = 1.55f, .hp = 1.12f, .flink = 1.1f, .elem = Elem::None, .ruf = "Das gestrichene Wort laut lesen", .zuege = {
	{.art = Art::Zoegern, .key = "zoegern", .name = "Er liest noch zu Ende", .wucht = 1.08f, .folge = "schwung", .kette = .4f},
	{.art = Art::Schwung, .key = "schwung", .name = "Erste Streichung", .folge = "gegen", .kette = .6f},
	{.art = Art::Gegen, .key = "gegen", .name = "Zweite Streichung", .folge = "stich", .kette = .4f},
	{.art = Art::Stich, .key = "stich", .name = "Randbemerkung", .zahl = 2},
	{.art = Art::Hammer, .key = "hammer", .name = "Siegel drauf"},
	{.art = Art::Stampf, .key = "stampf", .name = "Hier gibt es nichts zu sehen"},
	{.art = Art::Ansturm, .key = "ansturm", .name = "Er schreitet ein"},
	{.art = Art::Salve, .key = "salve", .name = "Gestrichene Wörter", .ab = 2, .zahl = 8},
	{.art = Art::Regen, .key = "regen", .name = "Löcher im Text", .ab = 2, .weit = 1.12f, .zahl = 7},
	{.art = Art::Griff, .key = "griff", .name = "Beschlagnahmt", .ab = 2, .folge = "hammer", .kette = .45f},
	{.art = Art::Wirbel, .key = "wirbel", .name = "Der ganze Absatz", .ab = 2, .zahl = 4},
	{.art = Art::Welle, .key = "welle", .name = "Zeile um Zeile", .ab = 3, .zahl = 4},
	{.art = Art::Mauer, .key = "mauer", .name = "Nur ein Wort bleibt stehen", .ab = 3},
	{.art = Art::Ruf, .key = "ruf", .name = "Das Buch wird geschlossen", .ab = 3, .zahl = 12}}
	}; WKit r = bau::satz(s); kBau = r.tick; r.tick = streichen; return r; }(); return &k; }
} // namespace aether
