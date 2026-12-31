// Fische, Speisen, Kraeuter und ihre Zahlen. Laengen in cm, Zeiten in Spielstunden, Wert in gewoehnlichen Gegnern gleicher Stufe.
// Je Gewaesser drei: einer beisst immer, einer nur zu seiner Stunde gern, einer ist selten und gross.
#include "Aether/AngelnDaten.h"

namespace aether {
const char* gewaesserName(Gewaesser w) { static const char* const n[] = {"Weiher", "Bäche im Tal", "Bergsee", "Flüsse", "Seen und Moore", "Küste", "Glutsee", "Mondteich"}; static_assert(std::size(n) == size_t(Gewaesser::Count)); return n[std::min(size_t(w), size_t(Gewaesser::Count) - 1)]; }
const char* gewaesserKey(Gewaesser w) { static const char* const n[] = {"weiher", "bach", "bergsee", "fluss", "see", "kueste", "glut", "mond"}; static_assert(std::size(n) == size_t(Gewaesser::Count)); return n[std::min(size_t(w), size_t(Gewaesser::Count) - 1)]; }
const std::vector<FischArt>& fische() {
	using G = Gewaesser; using M = Fischmuster; static const std::vector<FischArt> v = { // hoch dick bauch schwanz gabel ruecken maul bart
		{"weiherploetz", "Weiherplötz", "Steht in Schwärmen unter dem Steg und frisst, was vom Brot übrig bleibt.", G::Weiher, 0, 14, 33, .25f, 5.5f, 1.5f, 1.3f, 0, 0, {.31f, .115f, .40f, .27f, .65f, .10f, .15f, 0, 0x4a5a52, 0xb9c0b0, 0xe6e2d2, 0xa8683c, M::Glatt, 0, 0, 0}},
		{"laternenbarsch", "Laternenbarsch", "Seine Binden fangen an zu glimmen, sobald die Laternen brennen. Niemand weiss, wer damit angefangen hat.", G::Weiher, 1, 22, 46, .5f, 9, 2.0f, 3, 17.5f, 6.5f, {.35f, .15f, .36f, .25f, .35f, .17f, .45f, 0, 0x37482f, 0x98984e, 0xe4d9ae, 0xc07a34, M::Binden, 0x243022, .8f, 0xffc060}},
		{"grossvaterwels", "Grossvater Wels", "Liegt seit Menschengedenken im tiefsten Loch. In seiner Lippe stecken drei Haken, und keiner gehört dir.", G::Weiher, 2, 105, 188, .85f, 25, 2.3f, 9, 20, 5, {.20f, .19f, .20f, .17f, 0, .05f, 1, .30f, 0x2e2f2a, 0x5a5a48, 0xb9b096, 0x3f4038, M::Marmor, 0x23241f, 0, 0}},

		{"bachtupfen", "Bachtupfen", "Steht hinter jedem Stein, der Schatten wirft. Zwei gleiche hat noch keiner gefangen.", G::Bach, 0, 17, 38, .4f, 6.5f, 2.0f, 1.5f, 5, 11, {.24f, .12f, .38f, .22f, .25f, .11f, .40f, 0, 0x4f5236, 0xb0a060, 0xf0e2b4, 0xa88444, M::Tupfen, 0x5a2f22, 0, 0}},
		{"muehlgroppe", "Mühlengroppe", "Lebt unter dem Rad und ist beleidigt, wenn es stillsteht.", G::Bach, 1, 9, 19, .3f, 5, 1.7f, 2.6f, 19, 6, {.21f, .22f, .20f, .20f, 0, .12f, .95f, 0, 0x4a4032, 0x8a7a5c, 0xd8ccac, 0x7a684a, M::Marmor, 0x2f2820, 0, 0}},
		{"altermueller", "Der alte Müller", "Eine Forelle, so alt wie das Mühlrad. Der Unterkiefer ist krumm vom vielen Schimpfen.", G::Bach, 2, 72, 108, .8f, 20, 2.6f, 9, 4, 8, {.25f, .14f, .36f, .22f, .15f, .10f, .70f, 0, 0x33331f, 0x8c6f34, 0xd8b66a, 0x6e4e26, M::Tupfen, 0x1f1812, 0, 0}},

		{"eisfelchen", "Eisfelchen", "So klar wie der See. Nur am Rücken sieht man, wo er aufhört und das Wasser anfängt.", G::Bergsee, 0, 22, 44, .3f, 6, 1.9f, 1.5f, 0, 0, {.23f, .10f, .42f, .24f, .85f, .10f, .10f, 0, 0x4a6a7c, 0xc4d6dc, 0xf2f4f0, 0x7d95a0, M::Glatt, 0, 0, 0}},
		{"goldsaibling", "Goldbauchsaibling", "Kommt herauf, wenn die Sonne auf dem Wasser liegt, und nimmt ein wenig davon mit hinunter.", G::Bergsee, 1, 28, 58, .55f, 10, 2.3f, 3.2f, 16, 20, {.25f, .12f, .38f, .23f, .45f, .11f, .45f, 0, 0x2f4a4a, 0x6f8a68, 0xe8a63c, 0xd89038, M::Tupfen, 0xf0dca0, 0, 0}},
		{"seewaechter", "Der Seewächter", "Er zieht eine Bahn um den ganzen See, jede Nacht dieselbe. Wer ihn zurücksetzt, hat Glück beim Heimweg, sagt man.", G::Bergsee, 2, 128, 205, .95f, 28, 2.8f, 10, 21, 5, {.17f, .11f, .45f, .19f, .55f, .09f, .85f, 0, 0x22323a, 0x587078, 0xc8d2c4, 0x3c5058, M::Binden, 0x1c2a30, .5f, 0x9fd8ff}},

		{"flussbarbe", "Flussbarbe", "Tastet sich gegen den Strom und lässt sich von keiner Mühle umstimmen.", G::Fluss, 0, 28, 62, .5f, 8, 2.1f, 1.6f, 0, 0, {.20f, .13f, .34f, .22f, .55f, .11f, .35f, .10f, 0x5a4e34, 0xb49a62, 0xeee0bc, 0xb07a44, M::Glatt, 0, 0, 0}},
		{"stromstreif", "Stromstreif", "Schneller, als man hinsehen kann. Der Streifen ist das Letzte, was man von ihm sieht.", G::Fluss, 1, 24, 49, .6f, 9, 3.0f, 3.2f, 5, 10, {.21f, .10f, .40f, .25f, .90f, .10f, .25f, 0, 0x3c5246, 0xa8bca8, 0xf0efe0, 0x6c8478, M::Band, 0x7a4aa0, 0, 0}},
		{"stoerkoenig", "Störkönig", "Trägt fünf Reihen Schilde und eine Krone aus Kies. Er war vor den Brücken da.", G::Fluss, 2, 185, 310, 1.f, 30, 2.5f, 11, 20, 7, {.14f, .13f, .30f, .20f, .60f, .07f, .10f, .07f, 0x3a3c40, 0x7c7a70, 0xe0d8c4, 0x55555a, M::Band, 0xc4b890, 0, 0}},

		{"moorkarpfen", "Moorkarpfen", "Rund wie ein Kissen und ungefähr so eilig. Unterschätzt haben ihn schon viele.", G::See, 0, 26, 58, .55f, 9, 1.5f, 1.7f, 0, 0, {.38f, .18f, .36f, .24f, .45f, .12f, .30f, .05f, 0x4c3c1e, 0xa07c36, 0xe0be78, 0x80582a, M::Glatt, 0, 0, 0}},
		{"schilfhecht", "Schilfhecht", "Steht still wie ein Halm, bis einer zu nahe kommt. Dann steht der andere still.", G::See, 1, 52, 98, .75f, 12, 3.0f, 3.4f, 5, 11, {.15f, .10f, .48f, .19f, .55f, .10f, .80f, 0, 0x3c4a22, 0x86924a, 0xe6e2b4, 0x8a6c34, M::Marmor, 0xc4c478, 0, 0}},
		{"irrlichtaal", "Irrlichtaal", "Wer im Moor einem Licht folgt, folgt ihm. Wer ihn fängt, muss den Weg zurück selbst finden.", G::See, 2, 112, 176, .8f, 26, 2.2f, 10, 21, 4, {.085f, .075f, .25f, .06f, 0, .035f, .30f, 0, 0x1c2a26, 0x3c5a4c, 0x9ab09a, 0x2c4038, M::Tupfen, 0x8af0c0, 1.1f, 0x7cffc8}},

		{"brandungsbrasse", "Brandungsbrasse", "Lässt sich von jeder Welle an den Strand tragen und findet das jedes Mal lustig.", G::Kueste, 0, 22, 47, .45f, 7.5f, 1.9f, 1.6f, 0, 0, {.42f, .13f, .36f, .28f, .75f, .13f, .20f, 0, 0x5c6c78, 0xccd2d0, 0xf4f2ea, 0x8a8e90, M::Binden, 0x707c84, 0, 0}},
		{"segelmakrele", "Segelmakrele", "Stellt die Rückenflosse in den Wind und spart sich das Schwimmen.", G::Kueste, 1, 34, 66, .7f, 10, 3.4f, 3.4f, 5, 10, {.21f, .13f, .40f, .27f, 1.f, .26f, .20f, 0, 0x1f4a6a, 0x9cc0cc, 0xf6f6f0, 0x2c5a80, M::Binden, 0x17364e, 0, 0}},
		{"blauerwanderer", "Der blaue Wanderer", "Einmal im Jahr zieht er an der Kaimauer vorbei und schaut, ob das Dorf noch steht.", G::Kueste, 2, 175, 290, 1.f, 32, 3.2f, 11, 4, 9, {.26f, .19f, .42f, .30f, 1.f, .10f, .25f, 0, 0x142c50, 0x5c7ea8, 0xe4eaee, 0xd8a83c, M::Glatt, 0, 0, 0}},

		{"glutling", "Glutling", "Schwimmt, wo andere kochen. Fass ihn am Schwanz an, dort ist er nur heiss.", G::Glut, 0, 15, 34, .4f, 7, 1.8f, 1.8f, 0, 0, {.30f, .15f, .36f, .26f, .20f, .15f, .50f, 0, 0x201a1a, 0x4a2c22, 0xffa040, 0xf08028, M::Marmor, 0xff8a30, 1.3f, 0xff7a20}},
		{"schlackenbarsch", "Schlackenbarsch", "Seine Schuppen sind Stein. Man angelt ihn nicht, man baut ihn ab.", G::Glut, 1, 32, 61, .75f, 13, 1.6f, 3.6f, 18, 6, {.40f, .21f, .34f, .26f, 0, .16f, .75f, 0, 0x1c1a1e, 0x37323a, 0x6a5048, 0x2a2426, M::Marmor, 0x584a50, 1.f, 0xffa030}},
		{"ofenvater", "Ofenvater", "Die Schmiede in Aschbrunn heizen seit hundert Jahren mit seinem Atem. Sag ihnen nicht, dass du es warst.", G::Glut, 2, 135, 230, 1.f, 30, 2.1f, 12, 20, 5, {.23f, .22f, .22f, .18f, 0, .06f, 1.f, .24f, 0x141214, 0x3a2620, 0xe06a20, 0x2c1c18, M::Marmor, 0xff9030, 1.6f, 0xff8420}},

		{"mondsichling", "Mondsichling", "Bei Neumond ist er rund. Heute ist kein Neumond.", G::Mond, 0, 16, 36, .4f, 7, 1.7f, 1.8f, 0, 0, {.46f, .09f, .44f, .34f, .95f, .14f, .15f, 0, 0x8ea2c0, 0xdce8f6, 0xffffff, 0xb8cbe8, M::Glatt, 0, .7f, 0xcfe4ff}},
		{"sternflosse", "Sternflosse", "Auf jeder Flanke ein anderer Himmel. Mena sagt, einer davon sei der von morgen.", G::Mond, 1, 30, 57, .65f, 11, 2.2f, 3.6f, 20, 5, {.30f, .12f, .38f, .38f, .55f, .24f, .30f, 0, 0x141a34, 0x2c3a6c, 0x8a9ad0, 0x5a70b8, M::Tupfen, 0xf4ecc4, 1.2f, 0xfff0b8}},
		{"stilleflut", "Die stille Flut", "Auf dem Mond gibt es kein Meer. Nur sie erinnert sich noch, wie es war, und zieht es im Schlaf hin und her.", G::Mond, 2, 160, 260, 1.f, 32, 2.3f, 13, 21, 4, {.24f, .15f, .36f, .34f, .80f, .16f, .30f, .16f, 0x3a4a78, 0xa8bce4, 0xf6f8ff, 0x7c94cc, M::Band, 0xf0e4b0, 1.3f, 0xe8f0ff}},
	}; return v;
}
int fischNo(const std::string& id) { for (size_t i = 0; i < fische().size(); ++i) if (id == fische()[i].id) return int(i); return -1; }

const std::vector<Kraut>& kraeuterBuch() { // alles steht schon in der Welt; gezupft wird nur ein wenig davon
	static const std::vector<Kraut> v = {
		{"frauenmantel", "Frauenmantel", "In jedem Blatt liegt morgens ein Tropfen. Rosa sagt, das sei der beste.", {"neu.tal.frauenmantel"}},
		{"ringpilz", "Ringpilze", "Wachsen im Kreis und schweigen, wenn man näher kommt.", {"neu.tal.pilze1", "neu.tal.pilze2"}},
		{"heidelbeere", "Heidelbeeren", "Färben die Finger blau und die Ausrede gleich mit.", {"nebel.heidelbeere"}},
		{"sanddorn", "Sanddorn", "Sauer genug, um einen Fährmann zu wecken.", {"kueste.sanddorn"}},
		{"salbei", "Wiesensalbei", "Riecht nach Sommer, auch wenn keiner ist.", {"gras.wiesensalbei"}},
		{"brombeere", "Brombeeren", "Der Dornenwald gibt sie her. Er nimmt aber etwas dafür.", {"dorn.brombeere"}},
		{"edelraute", "Edelraute", "Bitter und silbern. Klirrt ein wenig, wenn man sie pflückt.", {"glas.edelraute"}},
		{"frostbeere", "Frostbeeren", "Erst kalt, dann süss, dann noch einmal kalt.", {"frost.frostbeere"}},
		{"feuerkraut", "Feuerkraut", "Wächst als Erstes, wo es gebrannt hat, und schmeckt danach.", {"asche.feuerkraut"}},
		{"feige", "Kaktusfeigen", "Aussen Wüste, innen Oase.", {"uhr.feigenkaktus"}},
	}; return v;
}
int krautNo(const std::string& id) { for (size_t i = 0; i < kraeuterBuch().size(); ++i) if (id == kraeuterBuch()[i].id) return int(i); return -1; }

const std::vector<Speise>& speisen() { // alle auf demselben Platz «gegessen» wie das Rasthaus; wer am Feuer steht, isst mit
	static const std::vector<Speise> v = {
		{"steckfisch", "Fisch am Stecken", "Ein Stecken, ein Fisch, ein Feuer. Mehr hat es noch nie gebraucht.", {{"fisch", 1}}, Boon::Life, .10f, 480, true, "", ""},
		{"pilzpfanne", "Pilzpfanne mit Plötz", "Die Pilze zuerst, sonst schmollen sie.", {{"weiherploetz", 1}, {"ringpilz", 2}}, Boon::Wind, .12f, 900, false, "Im Tal wachsen Pilze im Kreis. Wer davon nimmt, denkt an eine Pfanne.", "kraut.ringpilz"},
		{"mantelforelle", "Forelle im Kräutermantel", "Eingewickelt, zugebunden, in die Glut gelegt. Ausgepackt wird sie erst, wenn es keiner mehr aushält.", {{"bachtupfen", 1}, {"frauenmantel", 2}}, Boon::Guard, .10f, 900, false, "Frauenmantel aus dem Tal hält mehr zusammen als nur Tau.", "kraut.frauenmantel"},
		{"saeumertopf", "Säumertopf", "Was der Fluss hergibt, was der Sack noch hat, und lange genug warten.", {{"fisch", 3}}, Boon::Life, .14f, 1200, false, "In jedem Rasthaus steht er auf dem Herd. Wer dort isst, schaut in den Topf.", "rast"},
		{"rauchfelchen", "Geräucherter Felchen", "Über Lärchenspänen, mit Beeren dazu. Danach fällt einem alles wieder ein.", {{"eisfelchen", 2}, {"heidelbeere", 2}}, Boon::Lore, .12f, 1200, false, "Die blauen Beeren aus dem Nebelwald gehören zu etwas Geräuchertem.", "kraut.heidelbeere"},
		{"sanddornbrasse", "Brasse mit Sanddorn", "So sauer, dass man die Augen schliesst. Danach sieht man schärfer.", {{"brandungsbrasse", 1}, {"sanddorn", 3}}, Boon::Crit, .12f, 1200, false, "An der Küste hängt etwas Saures im Gebüsch.", "kraut.sanddorn"},
		{"salbeibarbe", "Barbe mit Salbei", "Die Hirten im Grasmeer braten sie auf der Schaufel.", {{"flussbarbe", 1}, {"salbei", 2}}, Boon::Might, .10f, 1200, false, "Der Salbei im Grasmeer riecht schon nach Braten.", "kraut.salbei"},
		{"beerenkarpfen", "Karpfen mit Brombeeren", "Wer den letzten Stein auf dem Teller findet, darf sich etwas wünschen.", {{"moorkarpfen", 1}, {"brombeere", 3}}, Boon::Luck, .12f, 1200, false, "Im Dornenwald wachsen Beeren, für die sich die Kratzer lohnen.", "kraut.brombeere"},
		{"frostsuppe", "Klare Frostsuppe", "Man löffelt sie heiss, und sie wärmt erst, wenn sie kalt ist.", {{"goldsaibling", 1}, {"frostbeere", 2}, {"edelraute", 1}}, Boon::Guard, .15f, 1200, false, "Beeren aus dem Eis und ein silbernes Kraut vom Glasgrat. Sammle erst die Beeren.", "kraut.frostbeere"},
		{"aschemantel", "Glutling im Aschemantel", "Er kocht sich selbst. Du musst ihn nur davon abhalten, zu weit zu gehen.", {{"glutling", 2}, {"feuerkraut", 2}}, Boon::Might, .15f, 1200, false, "In den Aschelanden wächst ein Kraut, das kein Feuer fürchtet.", "kraut.feuerkraut"},
		{"mondsuppe", "Mondsuppe", "Man isst sie schweigend, und am Boden des Tellers steht ein anderer Himmel.", {{"mondsichling", 1}, {"feige", 2}}, Boon::Luck, .15f, 1200, false, "Dafür brauchst du einen Fisch, den es hier unten nicht gibt.", "fang.mondsichling"},
		{"festtafel", "Festtafel", "Ein Fisch, für den man Nachbarn braucht. Wer am Feuer steht, bekommt einen Teller.", {{"gross", 1}, {"fisch", 2}, {"frauenmantel", 2}}, Boon::Sparks, .15f, 1200, false, "Fang erst einmal einen, von dem ein ganzes Dorf satt wird.", "fang.gross"},
	}; return v;
}
int speiseNo(const std::string& id) { for (size_t i = 0; i < speisen().size(); ++i) if (id == speisen()[i].id) return int(i); return -1; }
} // namespace aether
