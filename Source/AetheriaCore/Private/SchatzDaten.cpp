// Was in den vergrabenen Truhen liegt, die Saetze der Sammlung und die Rueckseiten der Karten. Regeln: Schatz.cpp
#include "Aether/Schatz.h"

namespace aether {
const std::vector<FundDef>& funde() {
	static const std::vector<FundDef> d = {
		{"tal.kreisel", 0, "Ein Kreisel aus Lärchenholz", "Er läuft noch. Wer ihn vergrub, wollte ihn wohl nicht teilen."},
		{"tal.glocke", 0, "Die kleinste Glocke", "Kaum grösser als ein Daumen. Sie klingt wie die grosse im Turm, nur aus sehr weiter Ferne."},
		{"tal.brief", 0, "Ein Brief an den Wind", "«Bring mir bitte meinen Drachen zurück.» Darunter, in anderer Schrift: «Geht nicht.»"},
		{"nebel.pfeife", 1, "Eine Nebelpfeife", "Man bläst hinein und hört nichts. Ringsum bleiben die Tropfen einen Herzschlag lang stehen."},
		{"nebel.moosbuch", 1, "Das Moosbuch", "Die Seiten sind längst zugewachsen. Beim Umblättern riecht es nach Regen."},
		{"nebel.eichel", 1, "Eine eiserne Eichel", "Jemand hat sie gegossen und dann gegossen. Sie hat tatsächlich eine Wurzel getrieben."},
		{"kueste.kamm", 2, "Ein Kamm aus Perlmutt", "Drei Zinken fehlen. Das Meer hat sie behalten, als Pfand."},
		{"kueste.logbuch", 2, "Das letzte Logbuch", "Letzter Eintrag: «Land in Sicht.» Der vorletzte: «Es bewegt sich.»"},
		{"kueste.flasche", 2, "Eine Flasche voll Ebbe", "Entkorken nur bei Flut, steht auf dem Etikett. Es klingt nach einem Rat aus Erfahrung."},
		{"gras.pfeil", 3, "Ein Pfeil ohne Spitze", "Hirtenkinder schiessen damit auf Wolken. Eine soll getroffen worden sein."},
		{"gras.schelle", 3, "Die Schelle des Leitschafs", "Wer sie trägt, dem folgt man. Manchmal sieht man abends, wer."},
		{"gras.uhrgras", 3, "Eine Handvoll Uhrgras", "Es neigt sich zur Sonne, auch in der Schachtel und auch um Mitternacht."},
		{"dorn.fingerhut", 4, "Ein goldener Fingerhut", "Innen eine winzige Gravur: «Trotzdem.»"},
		{"dorn.maske", 4, "Eine Maske aus Rosenholz", "Von innen sieht man freundlicher hinaus als von aussen hinein."},
		{"dorn.duft", 4, "Der siebte Duft", "Sechs kennt jede Gärtnerin. Der siebte riecht nach dem Tag, an dem man wieder gesund war."},
		{"glas.linse", 5, "Eine Linse aus Bergkristall", "Alles, was man dadurch ansieht, ist ein klein wenig näher als vorher. Auch danach noch."},
		{"glas.stimmgabel", 5, "Eine gläserne Stimmgabel", "Schlag sie an, und der ganze Grat gibt dir den Ton zurück. Etwas tiefer, zur Sicherheit."},
		{"glas.scherbe", 5, "Eine Scherbe Mittag", "Sie wirft um zwölf Uhr Licht an die Wand, ganz gleich, wie spät es ist."},
		{"frost.handschuh", 6, "Ein einzelner Handschuh", "Warm. Seit wie langer Zeit, möchte man lieber nicht ausrechnen."},
		{"frost.schlittschuh", 6, "Kufen aus Walbein", "In die Riemen ist eine Rechnung geritzt: elf Seen, ein Winter, kein Sturz."},
		{"frost.atem", 6, "Ein gefrorener Atemzug", "Im Eis steht noch das halbe Wort, das jemand damit sagen wollte."},
		{"asche.muenze", 7, "Eine halb geschmolzene Münze", "Die Zahl ist weg, das Gesicht lacht noch. Vielleicht deshalb."},
		{"asche.samen", 7, "Ein Feuersamen", "Er keimt nur in der Glut. Bis dahin ist er sehr geduldig und ziemlich heiss."},
		{"asche.spieluhr", 7, "Eine russige Spieluhr", "Sie kennt nur vier Töne und spielt sie, als wären es alle."},
		{"uhr.sand", 8, "Eine verlorene Stunde", "Ein Säckchen Sand, sorgfältig zugebunden. Irgendwem fehlt sie bis heute."},
		{"uhr.zeiger", 8, "Der dritte Zeiger", "Er zeigt weder Stunde noch Minute. Auf wen er zeigt, der hat noch Zeit."},
		{"uhr.kalender", 8, "Ein Kalender mit einem Tag mehr", "Der Tag ist angekreuzt. Daneben steht: «War schön.»"},
		{"dorn.krone", 4, "Die Krone der Gärtnerin", "Aus lebendigen Zweigen gebunden. Sie blüht, wenn du dich verlaufen hast, und zeigt mit einem Dorn nach Hause.", true, Boon::Luck, .01f},
		{"glas.herz", 5, "Das Herz des Grats", "Ein Stein, in dem Licht umgeht wie in einem Haus. Halt ihn ans Ohr: Da oben singt noch immer jemand.", true, Boon::Might, .015f},
		{"frost.laterne", 6, "Die Laterne der Verschollenen", "Fünf gingen los, sechs kamen an. Die Laterne hat nie verraten, wen sie unterwegs aufgelesen hat.", true, Boon::Guard, .015f},
		{"asche.hammer", 7, "Der Hammer der ersten Glut", "So schwer, dass ihn nur trägt, wer nichts damit beweisen will.", true, Boon::Crit, .04f},
		{"uhr.werk", 8, "Das Werk der Mitternacht", "Alle Räder laufen, nur nicht im Kreis. Wer hineinschaut, erinnert sich an etwas, das erst noch kommt.", true, Boon::Lore, .04f}};
	return d;
}
const std::vector<SatzDef>& fundSaetze() {
	static const std::vector<SatzDef> d = {{0, "Kleinigkeiten aus dem Tal", Boon::Luck, .01f}, {1, "Aus dem Nebel geborgen", Boon::Lore, .03f}, {2, "Was die Ebbe freigab", Boon::Life, .015f}, {3, "Hirtendinge", Boon::Wind, .04f}, {4, "Unter den Rosen", Boon::Guard, .01f}, {5, "Vom Grat gesammelt", Boon::Crit, .03f}, {6, "Lange kalt gelegen", Boon::Life, .015f}, {7, "Der Glut entrissen", Boon::Might, .015f}, {8, "Verlorene Zeit", Boon::Sparks, .04f}};
	return d;
}
int fundNo(const std::string& id) { const auto& F = funde(); for (size_t i = 0; i < F.size(); ++i) if (id == F[i].id) return int(i); return -1; }
bool fundDa(const Facts& f, int i) { return i >= 0 && i < int(funde().size()) && f.has(std::string("schatz.fund.") + funde()[size_t(i)].id); }
bool satzVoll(const Facts& f, int s) { if (s < 0 || s >= int(fundSaetze().size())) return false; for (size_t i = 0; i < funde().size(); ++i) if (!funde()[i].gross && funde()[i].region == fundSaetze()[size_t(s)].region && !fundDa(f, int(i))) return false; return true; }
float schatzBoon(const Facts& f, Boon b) {
	if (!f.has("schatz.zahl")) return 0; float k = 0; for (size_t s = 0; s < fundSaetze().size(); ++s) if (fundSaetze()[s].b == b && satzVoll(f, int(s))) k += fundSaetze()[s].k; for (size_t i = 0; i < funde().size(); ++i) if (funde()[i].gross && funde()[i].b == b && fundDa(f, int(i))) k += funde()[i].k; return k;
}
std::string schatzTitel(const Schatzkarte& k) {
	static const char* klein[] = {"Hastig gezeichnet", "Mit Kohle auf Packpapier", "Aus einem Schulheft gerissen", "Dreimal gefaltet", "Mit ruhiger Hand gezeichnet", "Auf der Rückseite einer Rechnung"}; if (!k.gross) return klein[k.saat / 128 % 6];
	switch (k.region) { case 4: return "Die Karte der Gärtnerin"; case 5: return "Die Karte des Grats"; case 6: return "Die Karte der Verschollenen"; case 7: return "Die Karte der ersten Glut"; case 8: return "Die Karte der Mitternacht"; default: return "Eine grosse Karte"; }
}
const char* schatzVers(const Schatzkarte& k) {
	static const char* v[9][2] = {
		{"Wo die Lärchen nach Harz riechen und abends alle Fenster warm sind.", "Von dort aus hört man die Glocken noch."},
		{"Wo man die eigenen Schritte hört, bevor man die Füsse sieht.", "Nimm dir Zeit. Der Nebel nimmt sie sich sowieso."},
		{"Wo das Meer zweimal am Tag vergisst, wem der Strand gehört.", "Bei Salz und Tang, aber mit trockenen Füssen."},
		{"Wo das Gras höher steht als die Schafe und der Wind immer vorausläuft.", "Viel Himmel, wenig Schatten."},
		{"Wo alles blüht und nichts dich vorbeilassen will.", "Handschuhe einpacken. Das ist kein Bild, das ist ein Rat."},
		{"Wo der Boden klirrt und die Sonne aus sieben Richtungen kommt.", "Augen zusammenkneifen, dann erkennst du es."},
		{"Wo der eigene Atem vor einem ankommt.", "Unter dem Schnee, nicht darin."},
		{"Wo es nachts am Boden heller ist als am Himmel.", "Grab dort, wo es nur warm ist."},
		{"Wo der Sand nach oben rieselt, wenn keiner hinsieht.", "Komm früh. Oder spät. Es gleicht sich aus."}};
	return v[std::clamp(k.region, 0, 8)][k.saat / 1024 % 2];
}
} // namespace aether
