// Kleine Augenblicke hinter den Portalen: beim ersten Schritt hinein, unterwegs und vor jedem Kampfplatz. Jeder nur einmal.
// Keine festen Orte: «tor» ist die Ankunft des Portals, «vor» der Rand des Kampfplatzes, «unterwegs» alles dazwischen. So passen sie, sobald die Welt steht.
#include "Daten.h"
#include "Aether/Arena.h"
#include "Aether/Game.h"
#include "Aether/Region.h"

namespace aether {
const std::vector<SagaMoment>& sagaMoments() {
	static const std::vector<SagaMoment> v = {
		// Sturmreich: Post
		{"sturm.tor", "sturmreich", "", {{"", "Unter dir ist nichts als Wolken. In der Mitte steht ein Gewitter und rührt sich nicht vom Fleck, wie jemand, der auf Antwort wartet."}, {"", "Neben dem Rahmen klemmt ein Zettel unter einem Stein: «Bin gleich zurück. K.» Die Tinte ist über hundert Jahre alt."}}},
		{"sturm.weg", "sturmreich", "*", {{"", "Am Geländer hängen Namen, in Kupfer geritzt, einer unter dem anderen. Yannick. Yara. Beim nächsten hat jemand sehr lange überlegt."}}},
		{"sturm.kaelis", "sturmreich", "kaelis", {{"", "Hufe, dann Donner, dann wieder Hufe. Eine helle Stimme ruft einen Namen, wartet genau einen Atemzug und reitet weiter."}}},
		{"sturm.astrolab", "sturmreich", "astrolab", {{"", "Es tickt. Auf dem Boden steht ein Kalender aus Messing, und alle seine Blätter zeigen denselben Tag."}}},
		// Vergessene Stadt: die Krone und das Lied
		{"stadt.tor", "stadt", "", {{"", "Eine ganze Stadt, sauber gefegt. In den Fenstern stehen Laternen, und keine einzige ist angezündet. Man wollte wohl niemanden wecken."}, {"", "Weit hinten spielt eine Orgel. Sie kommt jedes Mal bis kurz vor den Schluss."}}},
		{"stadt.weg", "stadt", "*", {{"", "An einer Tür steht mit Kreide: «Sind im Keller, bis es vorbei ist. Suppe steht auf dem Herd.» Der Topf ist leer und abgewaschen."}}},
		{"stadt.kantor", "stadt", "kantor", {{"", "Der Boden zittert im Takt. In den Bänken liegen Gesangbücher, alle auf derselben Seite aufgeschlagen. Es fehlt nur der letzte Vers."}}},
		{"stadt.koenig", "stadt", "koenig", {{"", "Vor dem Thronplatz liegt ein Kissen, in der Mitte eingedrückt. Darauf hat lange eine Krone gelegen."}, {"", "Er sitzt sehr gerade. Man merkt, dass er zuhört."}}},
		// Kristallabgrund: ein Lichtstrahl, der nicht hinausfand
		{"kristall.tor", "kristall", "", {{"", "Jeder Schritt klingt fünfmal. Beim fünften Mal klingt er ein wenig beleidigt."}, {"", "Das Licht aus deiner Laterne läuft in den Stein und kommt an einer anderen Stelle wieder heraus, in Rot."}}},
		{"kristall.weg", "kristall", "*", {{"", "Zwischen den Kristallen murmelt es. «Ich zuerst.» – «Nein, ich.» – «Wir waren einmal alle zugleich da.»"}}},
		{"kristall.hydra", "kristall", "prismahydra", {{"", "Fünf Farben schauen dich an, und keine lässt die andere ausreden."}}},
		// Spiegelreich: Laerchenfall, sehr ordentlich
		{"spiegel.tor", "spiegel", "", {{"", "Es ist euer Dorf. Der Weiher liegt so glatt da, als hätte ihn jemand gebügelt."}, {"", "Auf der Schwelle liegt eine Matte. «Bitte abputzen» steht darauf, in Spiegelschrift. Du hast es sofort lesen können. Das ist ein wenig unheimlich."}}},
		{"spiegel.weg", "spiegel", "*", {{"", "Kein Fenster ist schmutzig, kein Holzstoss schief. An der Wand hängt ein Bild von eurem Dorfplatz. Jemand hat Nilo hineingemalt und den Dreck an seinen Knien auch."}}},
		{"spiegel.silber", "spiegel", "silber", {{"", "Aus hundert Rahmen schaut dich dein eigenes Gesicht an. In einem davon blinzelt es zu spät."}}},
		{"spiegel.doppel", "spiegel", "doppel", {{"", "Jemand schnürt einen Rucksack. Er macht es genau wie du, nur gründlicher. Dann schnürt er ihn wieder auf."}}},
		// Leere: wo der Faden riss
		{"leere.tor", "leere", "", {{"", "Hier ist nichts. Nicht dunkel, nicht hell, einfach noch nicht gemacht. Unter deinen Füssen hält ein Stück Leinen."}, {"", "Du spürst einen Zug am Rand. Das sind sie. Sie halten."}}},
		{"leere.weg", "leere", "*", {{"", "Ein roter Faden hängt in der Luft, sauber abgeschnitten. Hier stand Ylva. Hier hat niemand gehalten."}, {"", "Von sehr weit unten singt jemand ein Lied über Suppe."}}},
		{"leere.eclipse", "leere", "eclipse", {{"", "Zwei Lichter, ein helles und ein dunkles, so eng ineinander, dass keines mehr atmen kann. Es sieht nicht aus wie ein Kampf."}}},
		{"leere.riss", "leere", "riss", {{"", "Der Rand franst, wo du hinschaust, und hält still, wo du die Hand hinlegst. Die Nadel wird warm."}}},
		// ---- gerippe
		{"gerippe.tor", "gerippe", "", {{"", "Rippen, hoch wie Kirchen. Zwischen ihnen hängt das Licht wie altes Bernsteinglas, und der Boden gibt ein wenig nach."}, {"", "Es ist warm. Tote Dinge sollten nicht warm sein."}}},
		{"gerippe.weg", "gerippe", "*", {{"", "Alle Fasern an den Rippen legen sich in dieselbe Richtung. Dann holt etwas Luft, das seit hundert Jahren tot ist."}}},
		{"gerippe.gallrich", "gerippe", "gallrich", {{"", "Ein Tisch für einen, mit Tischtuch. Daneben hängen Haken, der Grösse nach. Aus dem Dunkel fragt jemand, ob du zum Essen bleibst."}}},
		{"gerippe.rippmeister", "gerippe", "rippmeister", {{"", "Es klopft, viermal, mit vier Händen. Hier baut jemand weiter, was längst fertig war."}}},
		// ---- archiv
		{"archiv.tor", "archiv", "", {{"", "Regale, so hoch, dass oben Wetter ist. Ein Blatt landet vor deinen Füssen. Darauf steht: «Ein Blatt landete vor den Füssen.»"}, {"", "Es riecht nach Leim und nach Regen, der nie gefallen ist."}}},
		{"archiv.weg", "archiv", "*", {{"", "Jemand hat in alle Bücher dasselbe an den Rand geschrieben: «Stimmt das?» Beim letzten steht darunter: «Nein.»"}}},
		{"archiv.zensor", "archiv", "zensor", {{"", "Hier sind die Seiten schwarz. Balken für Balken, sauber mit dem Lineal. Dazwischen steht noch ein einziges Wort: «Bitte»."}}},
		{"archiv.tintenmaul", "archiv", "tintenmaul", {{"", "Das Meer hat keine Wellen, es hat Sätze. Sie fangen alle an und hören nicht auf."}}},
		// ---- mond
		{"mond.tor", "mond", "", {{"", "Über dir hängt eine Insel im Schwarzen, rund und blau. Du suchst Lärchenfall. Es ist kleiner als dein Daumen."}, {"", "Du springst ein wenig, aus Versehen, und kommst lange nicht wieder herunter."}}},
		{"mond.weg", "mond", "*", {{"", "Ein Garten aus Stein, jedes Blatt ist noch dran. Zwischen den Beeten steht eine Giesskanne. Sie ist voll Sand."}}},
		{"mond.selenar", "mond", "selenar", {{"", "Die steinernen Köpfe schauen alle in dieselbe Richtung. Nur einer nicht, der schaut dich an."}}},
		{"mond.hungermond", "mond", "hungermond", {{"", "Der Krater ist glatt am Rand, wie abgebissen."}, {"", "Er ist abgebissen."}}}};
	return v;
}
int sagaMoment(const Facts& f, V3 p) { // welcher Augenblick hier dran ist, -1: keiner
	const bool ende = f.has("faden.ende"); const auto& M = sagaMoments();
	for (const PortalDef& d : portals()) { if (fernAt(p) != fernAt(d.to) || !(ende || (d.region >= kRegGerippe && f.has(std::string("gebiet.") + d.id)))) continue; // Gerippe, Archiv und Mondgarten haengen nicht an der Geschichte: dort genuegt es, angekommen zu sein
		if (std::fabs(p.z - d.to.z) > 260 || dist(p, d.to) > 460 || dist(p, d.to) > dist(p, d.p)) continue; bool frei = dist(p, d.to) > 55; int weg = -1; // naeher am Rahmen diesseits heisst: noch nicht hindurch
		for (size_t i = 0; i < M.size(); ++i) { const std::string w = M[i].at; if (std::string(M[i].portal) != d.id) continue; const bool neu = !f.has(std::string("moment.") + M[i].id); if (w == "*") { if (neu) weg = int(i); continue; } if (w.empty()) { if (neu && dist(p, d.to) < 16) return int(i); continue; }
			const ArenaDef* a = arenaOf(w); if (!a) continue; const float r = dist(p, {a->p.x, a->p.y, a->z}); if (r < a->r + 40) frei = false; if (neu && r < a->r + 20 && !wardenBeaten(f, w) && !wardenWhy(f, wardenIndex(w))) return int(i); }
		if (frei && weg >= 0) return weg; }
	return -1;
}
} // namespace aether
