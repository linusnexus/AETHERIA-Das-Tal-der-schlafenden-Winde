// Akt 0: Geruechte und Nachhall von Huetern, die in keinem Akt einen Platz haben, und von Endbossen, solange der Weg in die spaeteren Akte noch zu ist.
// Diese Saetze draengen sich nie vor: sie kommen erst, wenn jemand sonst nichts Neues weiss.
#include "Daten.h"

namespace aether {
void sagaAkt0(SagaPages& p) {
	p.words.insert(p.words.end(), {
		{"Veit", "!boss.mahlgast.siege", "Oben an der Unteren Mühle läuft ein Stein ohne Wasser. Der letzte Müller hat gesagt: Lauf schön weiter. Und ist Salz holen gegangen. Das war mein Grossonkel."},
		{"Veit", "boss.mahlgast.siege", "Er steht still? Ein guter Stein. Ein bisschen genau genommen hat er es. Das sind mir die liebsten."},
		{"Kilian", "!boss.glimmrachen.siege", "Auf der Nebelbucht soll ein Licht sein, das einen ruft. Mich ruft nie jemand, wenn ich auf dem Wasser bin. Ausser Rosa, und die ruft: Komm sofort zurück."},
		{"Kilian", "boss.glimmrachen.siege", "Eine Lotsenlampe, die immer noch gelotst hat, von innen. Ich habe meine am Floss zur Sicherheit einmal scharf angeschaut."},
		{"Ragna", "!boss.thalassa.siege", "Am Meer kommt die Ebbe, wann sie will, höre ich. Unser See kommt gar nicht. Der ist einfach da. Ich mag das an ihm."},
		{"Elin", "boss.thalassa.siege", "Sechs Stunden hinaus, sechs Stunden heim. Das ist auch Flicken. Man geht mit dem Faden hin und kommt mit dem Faden zurück."},
		{"Bruno", "!boss.halmar.siege", "Im Grasmeer rennt einer im Kreis. Ich habe Schafe, die das auch tun. Meistens hat ihnen jemand etwas gesagt."},
		{"Rosa", "!boss.unk.siege", "Muhme Unk? Die hatte früher einen Kräutergarten, besser als meiner. Sie ging jeden Abend die Kinder suchen. Geh freundlich hin. Und mit hohen Schuhen."},
		{"Rosa", "boss.hecke.siege", "Einer, der schneidet, damit jemand herausfindet. Ich habe die Schafgarbe heute wild stehen lassen. Es fiel mir schwer."},
		{"Caelia", "boss.ysra.siege", "Eine Rose, die sich um Leute schliesst, damit ihnen nichts geschieht. Meine Blüten haben heute den ganzen Tag offen gestanden. Aus Solidarität, glaube ich."},
		{"Berta", "!boss.hortulan.siege", "Ein Graf, der alles aufisst, damit es für alle reicht? So einen hatten wir in der Verwandtschaft. Man muss den Käse in kleine Stücke schneiden und langsam reden."},
		{"Corvin", "boss.strohkoenig.siege", "Einer vergisst, ihn loszubinden, und er steht Wache, bis er selbst geht. Seither schaue ich am Abend nach, ob ich alle Lehrlinge losgeschickt habe. Ich habe gar keine."},
		// Endbosse, wenn alles Gebaute davor geschafft ist
		{"Lina", "boss.vharok.siege,boss.orun.siege,!boss.saeumer.siege", "Ich zeichne gerade den Rand. Fünfmal habe ich dort denselben Fleck auf der Karte. Es ist keine Tinte. Es bewegt sich, und einer davon zählt."},
		{"Matteo", "boss.vharok.siege,boss.orun.siege,!boss.saeumer.siege", "Vom Westen her hört man Schellen. Zwölf, dann elf, dann zehn. Ich habe ihm einen Korb hingestellt. Am Morgen war er ordentlich am Strick festgebunden."},
		{"Eskil", "boss.vharok.siege,boss.orun.siege,!boss.saeumer.siege", "Er hat sich umgedreht. Der an der Wechselstation. Ich lag im Moos und habe nicht geatmet. Es ist sonst keiner mehr wach, verstehst du? Jetzt schaut er, wer noch kommt."},
		{"Oda", "boss.saeumer.siege,!boss.eldorn.siege", "Als das Tuch riss, sind fünf an den Rand gegangen und haben festgehalten. So hat es meine Grossmutter erzählt. Bei den Namen ist sie immer eingeschlafen."},
		{"Geske", "boss.heimweh.siege,!boss.ormund.siege", "Es schlägt lauter da unten. Sechs Schläge, dann Luft holen. Seit gestern holt er nur noch einmal Luft. Ich glaube, er weiss, dass du kommst."},
		{"Emmerich", "boss.saeumer.siege,!boss.velune.siege", "Man sagt, im Nebelwald löscht jemand alle Lichter. Einem Laternenanzünder tut das weh. Einem alten Laternenanzünder tut sie leid."},
		{"Yuna", "boss.eldorn.siege", "Vom Westen her riecht es nach Frühling. Ich habe die Tür offen gelassen. Der Webstuhl hat eine Weile von selbst geklappert, ganz leise, wie jemand, der im Schlaf lacht."}});
}
} // namespace aether
