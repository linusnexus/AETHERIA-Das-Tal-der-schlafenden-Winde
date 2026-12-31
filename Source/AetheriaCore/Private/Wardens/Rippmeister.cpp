// Der Rippenmeister (Stufe 38, Werkstatt der Rippen, Haupthueter). Er baut den Wal zu Ende, und wer hereinkommt, wird verbaut. Vier Haende, ein Takt: Axt, Saege, Schlegel, dann die leere Hand, die nachmisst.
// Mit jedem Abschnitt wachsen Rippen vom Rand herein (enge): der Platz wird kleiner, der Meister nicht
#include "Baukasten.h"

namespace aether { using bau::Art;
namespace {
void enger(Game& g, WardenFight& w, const WKit& k, float dt) { // was vom Platz bleibt: wer im Kranz der Rippen steht, wird alle 0,8 s gestochen und hineingestossen. x[3] ist die Uhr dafuer
	bau::ticke(g, w, k, dt); if (w.st != WSt::Idle && w.st != WSt::Act) return; if (w.st == WSt::Act && w.mv >= 0 && k.moves[size_t(w.mv)].key == std::string("regen")) { w.x[3] = 2.5f; return; } /* die Rippen brechen jetzt mitten im Platz auf: wer davor nach aussen flieht, wird am Rand nicht auch noch gestochen und hat danach Zeit zurueckzukommen */ const float R = bau::enge(w); w.x[3] = std::max(0.f, w.x[3] - dt); if (R > k.arena - 2 || w.x[3] > 0) return;
	for (size_t i = 0; i < g.players.size(); ++i) { const Player& p = g.players[i]; const V3 q = flat(p.m.p - w.home); const float l = len(q); if (!p.used || p.fight.down > 0 || l < R || l > k.arena + 1 || std::fabs(p.m.p.z - w.home.z) > 5) continue; g.wound(int(i), .5f, q * (-1 / std::max(l, .1f)), 6.5f, false); w.x[3] = .8f; }
}
}
const WKit* rippmeisterKit() { static const WKit k = [] { bau::Satz s{.id = "rippmeister", .h = 19, .r = 3.1f, .hp = 1.06f, .flink = 1.0f, .elem = Elem::None, .haupt = true, .arena = 34, .ruf = "An die oberste Rippe schlagen", .zuege = {
	{.art = Art::Schwung, .key = "schwung", .name = "Anreissen, ansetzen, durchziehen", .zahl = 3, .folge = "hammer", .kette = .5f},
	{.art = Art::Hammer, .key = "hammer", .name = "Der Zapfen muss sitzen", .weit = .85f},
	{.art = Art::Stich, .key = "stich", .name = "Stemmeisen", .zahl = 3, .folge = "gegen", .kette = .4f},
	{.art = Art::Gegen, .key = "gegen", .name = "Späne fallen"},
	{.art = Art::Stampf, .key = "stampf", .name = "Er prüft den Boden"},
	{.art = Art::Zoegern, .key = "zoegern", .name = "Zweimal messen", .folge = "schwung", .kette = .4f},
	{.art = Art::Ansturm, .key = "ansturm", .name = "Der Meister kommt selbst"},
	{.art = Art::Regen, .key = "regen", .name = "Rippen aus dem Boden", .ab = 2, .zahl = 9},
	{.art = Art::Hammer, .key = "hammer.2", .name = "Vier Hände, ein Takt", .ab = 2, .weit = .8f, .tempo = 1.1f, .zahl = 4},
	{.art = Art::Salve, .key = "salve", .name = "Knochennägel", .ab = 2, .zahl = 12},
	{.art = Art::Welle, .key = "welle", .name = "Das Schiff klingt nach", .ab = 2, .zahl = 3},
	{.art = Art::Wirbel, .key = "wirbel", .name = "Alle Werkzeuge zugleich", .ab = 3, .zahl = 5},
	{.art = Art::Mauer, .key = "mauer", .name = "Der Käfig schliesst sich", .ab = 3},
	{.art = Art::Sprung, .key = "sprung", .name = "Schlussstein", .ab = 3, .folge = "stampf", .kette = .4f},
	{.art = Art::Ruf, .key = "ruf", .name = "Er baut dich ein", .ab = 3, .zahl = 8}}
	}; WKit b = bau::satz(s); b.tick = enger; return b; }(); return &k; }
} // namespace aether
