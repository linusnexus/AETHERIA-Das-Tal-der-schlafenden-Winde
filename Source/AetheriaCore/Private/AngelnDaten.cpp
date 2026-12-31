// Fische, Speisen und ihre Zahlen. Laengen in cm, Zeiten in Spielstunden, Wert in gewoehnlichen Gegnern gleicher Stufe.
#include "Aether/Angeln.h"

namespace aether {
const char* gewaesserName(Gewaesser w) { static const char* const n[] = {"Weiher"}; return n[std::min(size_t(w), size_t(Gewaesser::Count) - 1)]; }
const std::vector<FischArt>& fische() {
	using G = Gewaesser; using M = Fischmuster; static const std::vector<FischArt> v = {
		{"weiherploetz", "Weiherplötz", "Steht in Schwärmen unter dem Steg und frisst, was vom Brot übrig bleibt.", G::Weiher, 0, 14, 33, .25f, 5.5f, 1.5f, 1.3f, 0, 0, {.31f, .115f, .40f, .27f, .65f, .10f, .15f, 0, 0x4a5a52, 0xb9c0b0, 0xe6e2d2, 0xa8683c, M::Glatt, 0, 0, 0}},
		{"laternenbarsch", "Laternenbarsch", "Seine Binden fangen an zu glimmen, sobald die Laternen brennen. Niemand weiss, wer damit angefangen hat.", G::Weiher, 1, 22, 46, .5f, 9, 2.0f, 3, 17.5f, 6.5f, {.35f, .15f, .36f, .25f, .35f, .17f, .45f, 0, 0x37482f, 0x98984e, 0xe4d9ae, 0xc07a34, M::Binden, 0x243022, .8f, 0xffc060}},
		{"grossvaterwels", "Grossvater Wels", "Liegt seit Menschengedenken im tiefsten Loch. In seiner Lippe stecken drei Haken, und keiner gehört dir.", G::Weiher, 2, 105, 188, .85f, 25, 2.3f, 9, 20, 5, {.20f, .19f, .20f, .17f, 0, .05f, 1, .30f, 0x2e2f2a, 0x5a5a48, 0xb9b096, 0x3f4038, M::Marmor, 0x23241f, 0, 0}},
	}; return v;
}
int fischNo(const std::string& id) { for (size_t i = 0; i < fische().size(); ++i) if (id == fische()[i].id) return int(i); return -1; }
const std::vector<Speise>& speisen() {
	static const std::vector<Speise> v = {
		{"steckfisch", "Fisch am Stecken", "Ein Stecken, ein Fisch, ein Feuer. Mehr hat es noch nie gebraucht.", {{"fisch", 1}}, Boon::Life, .10f, 480, true, ""},
	}; return v;
}
int speiseNo(const std::string& id) { for (size_t i = 0; i < speisen().size(); ++i) if (id == speisen()[i].id) return int(i); return -1; }
} // namespace aether
