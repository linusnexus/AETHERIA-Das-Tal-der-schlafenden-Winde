// Verzeichnis der Filme mit eigener Regie.
#include "Regie.h"

namespace aether {
// Der letzte Atemzug: kommt von selbst, wenn der Rippenmeister ruht und jemand bei Isgard steht
static FilmDef gerippeFrei(const Game& g) {
	FilmDef d = filmBuehne(g, "gerippe", {{"Isgard", {.4f, 0}, 0}}); if (d.rollen.size() < 2) return {};
	const auto fahrt = [&](V3 a, V3 b, V3 z, float t, float fov, std::vector<FilmWort> w, const char* tat = "") { FilmShot s; s.von = a; s.bis = b; s.ziel = z; s.dauer = t; s.fov = fov; s.worte = std::move(w); s.tat = tat; d.shots.push_back(std::move(s)); };
	filmSchnitt(g, d, {{"Isgard", "… achtunddreissig, neununddreissig, vierzig."}}, false);
	fahrt({50, -779, -435.6f}, {52, -774, -436}, {62, -752, -428}, 8, 58, {{"", "Er atmet aus. Es dauert viel länger als sonst. Und dann atmet er nicht mehr ein."}}, "gerippe.atem=1");
	filmSchnitt(g, d, {{"Isgard", "… Einundvierzig."}}, false);
	fahrt({39.5f, -777.5f, -436.4f}, {35, -781, -432}, {62, -752, -421}, 7.5f, 56, {{"", "Zwischen den Rippen richten sich die Farne auf, einer nach dem anderen, und bleiben stehen."}});
	filmSchnitt(g, d, {{"Isgard", "Zweiundvierzig habe ich noch nie gesagt. … Es klingt gar nicht schlimm."}, {"Isgard", "Setz dich einen Moment zu mir. Nur, bis ich weiss, was man mit so viel Zeit macht."}}, false); return d;
}
const std::vector<FilmRegie>& filmRegien() { static const std::vector<FilmRegie> v = {{"gerippe.frei", gerippeFrei}}; return v; }
} // namespace aether
