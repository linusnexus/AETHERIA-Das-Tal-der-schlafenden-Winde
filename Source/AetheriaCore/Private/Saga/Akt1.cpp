// Akt I: Der Riss im Tuch. Siebenwimpel streitet, Winterruh fluestert, und in der Sonne ist ein Punkt.
#include "Daten.h"

namespace aether {
void sagaAkt1(SagaPages& p) {
	p.steps.insert(p.steps.end(), {
		{"1.loch", 1, "Ein Loch im Leinen", "Yuna hat ein Tuch vom Webstuhl genommen, und in der Mitte sieht man Sterne. Am Vormittag. Geh zu ihr in die Weberei.", "weberei", "", "szene.1.loch", "Am Dorfplatz steht ein Rahmen unter einem kleinen Dach. Darin hängt das Tuch mit dem Loch."},
		{"1.wimpel", 1, "Siebenwimpel", "Mira ist mit der Post vorausgegangen, nach Siebenwimpel am Glasgrat, hinter dem Osttor. Das Dorf hört man angeblich, bevor man es sieht.", "dorf.glas", "", "szene.1.wimpel", "Aurel hat neben dem Rahmen einen Wegweiser gesetzt. Am ersten Arm klingen sieben Ziegel."},
		{"1.trommler", 1, "Der Berg mit dem Bauch", "Am Trommelpass schlägt seit Wochen jemand den Takt. Siebenwimpel schläft im Stehen. Geh in den Pausen hinein, nicht im Schlag.", "trommler", "", "boss.trommler.besiegt", "Im Tuch am Dorfplatz hängt ein Flicken in Schieferblau und Kupfer. Wer das Ohr daranhält, hört eine Pause."},
		{"1.siebenschnur", 1, "Sieben Drachen, ein Knoten", "Über dem Grat fliegen die sieben Drachen des Dorfes als ein einziger Leib. Jemand hat sie vor langer Zeit aneinandergebunden und seither nicht mehr darüber geredet.", "siebenschnur", "", "boss.siebenschnur.besiegt", "Sieben kleine Rauten hängen im Tuch, jede an ihrem eigenen Faden."},
		{"1.skerrin", 1, "Das Nest am Gipfel", "Zuoberst am Glasgrat brütet ein Vogel aus Scherben. Worauf, das weiss niemand. Es leuchtet.", "skerrin", "", "boss.skerrin.besiegt", "Ein gläserner Flicken steckt im Tuch. Morgens wirft er einen rosa Fleck auf das Pflaster."},
		{"1.winter", 1, "Ein sehr langer Abend", "In Winterruh am Fuss der Frostgipfel ist es immer kurz vor dem Schlafengehen. Mira wartet dort. Sei leise.", "dorf.frost", "", "szene.1.winter", "Vor Miras Haus lehnt ein Schlitten aus Winterruh. Er passt in keine Jahreszeit."},
		{"1.reif", 1, "Zwei auf dem Eis", "Auf dem gefrorenen See gehen zwei Wölfe, der eine hell, der andere dunkel. Sie lassen niemanden aufs Eis. Sie haben ihre Gründe.", "reif", "", "boss.reif.besiegt", "Zwei Sicheln liegen Rücken an Rücken im Tuch, hell und dunkel."},
		{"1.frostine", 1, "Der längste Abend", "Im Eistheater von Winterruh tanzt jemand seit hundert Jahren denselben dritten Akt. Es fehlt nur der Schluss.", "frostine", "", "boss.frostine.besiegt", "Ein Schneestern ist ins Tuch gestickt. Er schmilzt nicht, auch nicht im Juli."},
		{"1.firnvater", 1, "Der Hang hört zu", "Im Gletscherkessel steht ein Riese und hält mit dem Rücken einen Winter fest. Er hat seit dem Schnitt die Schultern nicht bewegt.", "firnvater", "", "boss.firnvater.besiegt", "Ein Sechseck aus Gletscherblau hängt im Tuch. An heissen Tagen stellen sich die Dohlen davor."},
		{"1.scherbe", 1, "Die Sonne hat ein Loch", "Bring die Scherbe aus Skerrins Nest zum Rahmen am Dorfplatz. Lucan ist aus Seraphina heruntergekommen, zum ersten Mal in seinem Leben.", "rahmen", "", "szene.1.scherbe", "Im Giebel des Rahmens steckt die Scherbe. Mittags zeichnet sie die Sonne aufs Tuch, mit einem Punkt darin."}});

	p.scenes.insert(p.scenes.end(), {
		{"1.loch", "weberei", {{"Yuna", {.2f, 0}, 0}, {"Fenja", {1.5f, 1.3f}, -2.2f}, {"Mira", {1.7f, -1.2f}, 2.4f}},
			{{"Yuna", "Komm herein. Und tritt nicht auf das Tuch, sonst fällst du womöglich hindurch."}, {"Fenja", "Es hat ein Loch. Ich war es nicht. Ich habe zweimal nachgesehen, ob ich es war."},
			{"Yuna", "Seit der Faden geknüpft ist, zieht etwas an ihm. Leise, wie ein Kind am Rocksaum. Heute früh war das Tuch fertig, und in der Mitte fehlte ein Stück.", "faden.ende=1"},
			{"Yuna", "Seit die Winde wach sind, flattert irgendwo etwas, das ich nicht finde. Heute früh war das Tuch fertig, und in der Mitte fehlte ein Stück.", "faden.ende=2"},
			{"Fenja", "Man sieht Sterne darin. Am Vormittag! Und meine Stecknadel ist hineingefallen. Ich habe bis hundert gezählt. Sie ist nicht unten angekommen."},
			{"Yuna", "Ylva hat sauber geschnitten. Aber dort, wo Licht und Dunkel sich schon berührt hatten, blieb ein Loch. So gross wie ein Nadelöhr. Niemand hat es gestopft, weil niemand davon wusste."},
			{"Mira", "Störe ich? Ich habe Post für Orte, die es gestern nicht gab. Siebenwimpel. Winterruh. Und ich weiss auf einmal, wo die liegen. Das macht mir mehr Sorgen als euer Loch."}, {"Yuna", "Dann reisst es nicht nur. Es kommt auch etwas zurück."}},
			"loch", "Was machen wir mit dem Tuch? Wegwerfen kommt nicht in Frage. Es ist gutes Leinen.",
			{{"Spann es in einen Rahmen. Wir flicken es.", {{"Yuna", "Flicken. Das habe ich nie gelernt. Weben heisst anfangen. Flicken heisst zugeben, dass etwas kaputt ist."}, {"Fenja", "Ich habe eine ganze Schachtel Flicken. Für Nilos Hosen. Die kennen sich mit Löchern aus."}}},
			{"Häng es hinaus ins Licht. Ich will sehen, was dahinter ist.", {{"Yuna", "Hinaus. Gut. Dann schaut es wenigstens nicht die ganze Nacht mich an."}, {"Fenja", "Ich habe schon hineingeschaut. Etwas hat zurückgeschaut. Vielleicht war es auch nur ein Stern mit Wimpern."}}},
			{"Deck es zu, bis wir mehr wissen.", {{"Yuna", "Ein Tischtuch über dem Himmel. Meine Grossmutter hätte gelacht und danach die Tür verriegelt."}, {"Fenja", "Ich nehme das mit den Kirschen. Das hat sowieso schon Flecken."}}}},
			{{"Yuna", "Aurel soll einen Rahmen bauen, draussen am Platz. Hier drinnen wird es mir zu gross. Gestern passte mein Daumen hinein, heute die Faust."}, {"Mira", "Ich gehe mit den Briefen voraus. Siebenwimpel zuerst, das liegt oben am Grat, hinter dem Osttor. Komm nach, sobald du fertig gestaunt hast."}}, "garn:2"},
		{"1.wimpel", "dorf.glas", {{"Mira", {0, 0}, 0}, {"Ladina", {-.6f, 1.9f}, -.7f}, {"Flurin", {-.6f, -1.9f}, .7f}},
			{{"Mira", "Da bist du. Ich habe heute elf Briefe zugestellt. Alle zwischen diesen zwei Haustüren."}, {"Ladina", "Sag dem Herrn Nachbarn, dass ich Besuch habe."}, {"Flurin", "Sag der Frau Nachbarin, dass ich Augen habe."}, {"Mira", "Es sind vier Schritte. Ich habe sie gezählt. Ich verlange trotzdem das volle Porto."},
			{"Ladina", "Sieben Familien, sieben Drachen. Als das Licht ausging, banden wir sie aneinander, damit keiner verloren geht. Jeder mit seinem eigenen Knoten."}, {"Flurin", "Und dann hat jemand zuerst gezogen."}, {"Ladina", "Sag ihm, das war er."},
			{"Flurin", "Wir haben unten im Tal um mehr Wind gebeten. Ihr habt geliefert. Seither fliegt das Ding.", "faden.ende=2"}, {"Flurin", "Unten im Tal hat jemand am Faden gezogen. Bei uns hing das andere Ende am ersten Drachen. Seither fliegt das Ding.", "faden.ende=1"},
			{"Ladina", "Dreissig Meter Drachen, sieben Köpfe Eigensinn. Er schaut abends in die Fenster. Und am Pass trommelt der Berg, dass die Milch sauer wird."}},
			"nachbarn", "Soll ich noch etwas ausrichten? Ich stehe gerade günstig.",
			{{"Sagt es euch selbst. Ihr steht nebeneinander.", {{"Ladina", "Selbst? Mit dem Mund? … Flurin. Deine Dachrinne tropft. Seit neun Jahren."}, {"Flurin", "Ich weiss. Ich wollte sehen, wie lange du das aushältst."}}},
			{"Ich übernehme die Post. Wort für Wort.", {{"Flurin", "Endlich jemand mit Manieren. Sag ihr, ihre Geranien sind hässlich."}, {"Ladina", "Sag ihm, es sind Begonien."}}},
			{"Ich bin wegen der Drachen da. Den Streit löst ihr selbst.", {{"Ladina", "Das ist dieselbe Geschichte. Die Drachen sind nur der Teil, den man von weitem sieht."}, {"Flurin", "Sag dem Gast, da hat sie ausnahmsweise recht."}}}},
			{{"Ladina", "Der Trommler sitzt am Pass, die Drachen stehen über dem Grat. Und zuoberst am Gipfel glänzt es. Dort oben war noch nie jemand, der es danach erzählen wollte."}, {"Mira", "Ich muss weiter nach Winterruh. Aurel stellt unten im Tal einen Wegweiser auf. Er hat gefragt, wie weit es ist. Ich habe gesagt: Es kommt darauf an."}}, "ziegel:3"},
		{"1.winter", "dorf.frost", {{"Barbla", {0, 0}, 0}, {"Duri", {-.4f, 1.7f}, -.5f}, {"Mira", {-.3f, -1.7f}, .5f}},
			{{"Duri", "Leise."}, {"Mira", "Er meint es ernst. Hier flüstern alle. Ich habe eine Stunde lang geglaubt, ich werde taub."}, {"Barbla", "Über uns hängt der Winter, Kind. Ein ganzer Hang voll. Er hält, solange niemand laut wird. Also wird hier seit langem niemand laut."}, {"Duri", "Mein Grossvater hat einmal geniest. Seither fehlt uns die Kirche."},
			{"Barbla", "Und es ist immer Abend. Kurz vor dem Schlafengehen. Wir haben schon alles erzählt, was man abends erzählt. Zweimal."},
			{"Mira", "Barbla, ich habe einen Brief für dich. Er lag in der Tasche meiner Mutter und vorher in der Tasche ihrer Mutter. Unzustellbar, steht darauf. Es gab euch ja nicht mehr."}, {"Barbla", "Das ist die Schrift meiner Tochter. Sie ging am Morgen ins Tal hinunter, Faden kaufen. Zum Nachtessen wollte sie zurück sein."},
			{"Barbla", "«Mutter, der Weg ist weg. Ich bleibe vorläufig hier und erzähle allen von euch. Warte nicht mit der Suppe.» … Vor…"}, {"Duri", "Vorläufig. Verzeihung. Ich bin Souffleur im Eistheater. Ich helfe Leuten weiter, wenn sie stocken."},
			{"Mira", "In Valdoria wohnt eine Oda. Sie erzählt den ganzen Tag, und das hat sie von ihrer Grossmutter. Ich glaube, die Suppe hat Enkel bekommen."}, {"Duri", "Im Theater tanzt Frostine. «Der längste Abend», dritter Akt. Das Licht ging aus, die Leute liefen hinaus, und seither fehlt ihr der letzte Satz. Mir auch."}},
			"stichwort", "Der Bub grübelt seit hundert Jahren daran herum. Sag du es ihm: Wie soll das Stück aufhören?",
			{{"«Und dann gingen alle heim.»", {{"Duri", "«Und dann gingen alle heim.» … Das ist gut. Das hat hier schon lange niemand mehr gesagt."}}}, {"«Noch einmal, bitte.»", {{"Duri", "«Noch einmal, bitte.» Grausam und wunderbar. Sie wird dich dafür hassen und es trotzdem tun."}}},
			{"Mit gar keinem Satz. Mit Applaus.", {{"Duri", "Applaus? Hier? Da kommt uns der ganze Hang herunter. … Gut. Ich schreibe es auf. Aber ganz klein."}}}},
			{{"Barbla", "Auf dem See gehen zwei Wölfe und lassen keinen aufs Eis. Und im Kessel steht der Alte und hält den Hang. Sei freundlich zu ihm. Er hat es schwer."}, {"Mira", "Ich gehe zu Oda. So etwas kann man nicht schreiben, das muss jemand sagen. Nimm den Schlitten mit hinunter, hier steht er nur im Weg."}}, "vorrat:2"},
		{"1.scherbe", "rahmen", {{"Yuna", {1.5f, .9f}, .3f}, {"Lucan", {1.7f, -.9f}, .1f}, {"Fenja", {1.2f, 2.3f}, -.4f}},
			{{"Lucan", "Verzeihung, darf ich mich setzen? Ich bin zum ersten Mal unten. Alles ist hier so … untergebracht."}, {"Fenja", "Er hat sich am Brunnen festgehalten. Eine ganze Weile."}, {"Yuna", "Zeig die Scherbe. Aus dem Nest, sagst du? Der Vogel hat darauf gebrütet?"},
			{"Lucan", "Halt sie vors Auge. Siehst du die Sonne? Und den Punkt darin? Den habe ich seit Wochen in meinen Tafeln. Ich hielt ihn für Tinte."}, {"Lucan", "Es ist kein Fleck. Es ist eine Stelle, an der nichts ist. Und sie wächst genau so schnell wie das Loch in Yunas Tuch. Ich habe mit dem Daumen gemessen, dreimal."},
			{"Yuna", "Dann hängt es zusammen. Was hier reisst, reisst dort. Und mit jedem Fingerbreit kommt ein Stück Land zurück, das damals abgefallen ist."}, {"Fenja", "Und jedes Mal wohnt schon jemand darauf."},
			{"Yuna", "Um so etwas zu nähen, braucht man vier Dinge. Eine Nadel, einen Faden, genug Zeit und jemanden, der den Stoff hält. Ich habe im Moment eine Stecknadel. Und die ist hineingefallen."}},
			"sagen", "Sagen wir es den Leuten?",
			{{"Allen. Heute noch.", {{"Yuna", "Gut. Dann läute ich. Und danach koche ich etwas, sonst reden alle durcheinander."}, {"Fenja", "Nilo weiss es schon. Also weiss es Dreistegen auch."}}},
			{"Erst, wenn wir wissen, wie man es flickt.", {{"Yuna", "Schweigen kann ich. Aber der Rahmen steht mitten auf dem Dorfplatz. Wir sagen, es sei ein neues Muster."}, {"Lucan", "Ein sehr neues."}}},
			{"Frag zuerst Oda. Die weiss es bestimmt längst.", {{"Yuna", "Oda hat vor zwanzig Jahren zu mir gesagt: «Das Loch wird grösser, wenn man nicht hinschaut.» Ich dachte, sie meint meine Strümpfe."}, {"Fenja", "Was hat sie denn gemeint?"}}}},
			{{"Lucan", "Ich bleibe ein paar Tage. Von hier unten sieht der Himmel aus, als hätte ihn jemand aufgehängt. Das sollte ich mir notieren."}, {"Yuna", "Dann suchen wir eine Nadel. Und eine Nacht, die lang genug ist."}}, "lichtsplitter:3"}});

	p.words.insert(p.words.end(), {
		// Das Loch, der Rahmen, der Wegweiser
		{"Aurel", "szene.1.loch", "Ein Rahmen für ein Loch. Ich habe nach dem Mass gefragt, und Yuna hat gesagt: Lass Luft. Ich lasse nie Luft.", 1},
		{"Nilo", "szene.1.loch", "Ich hab einen Apfel durch das Loch geworfen. Er kam nicht zurück! Dann hab ich Fenjas Mütze geworfen. Sag ihr nichts.", 1},
		{"Fenja", "szene.1.wimpel,wahl.loch=1", "Nilos Hosenflicken halten am Himmel nicht. Ich habe es versucht. Jetzt hat er ein Loch in der Hose, und das andere ist immer noch da.", 1},
		{"Fenja", "szene.1.wimpel,wahl.loch=2", "Letzte Nacht hat das Loch geleuchtet. Ich habe ihm gute Nacht gesagt. Man weiss ja nie, wer zuhört.", 1},
		{"Fenja", "szene.1.wimpel,wahl.loch=3", "Das Kirschentuch hängt durch. Nach innen. Ich lege jeden Abend einen Stein darauf, und jeden Morgen ist er weg.", 1},
		{"Aurel", "szene.1.wimpel", "Der Wegweiser hat zwölf Arme, und elf sind leer. Ich baue nie auf Vorrat. Aber ich habe Mira gefragt, wie viele Briefe sie noch hat.", 1},
		// Donnerbauch
		{"Corvin", "szene.1.loch,!boss.trommler.besiegt", "Leg die Hand an die Mauer. Bum. Bum. Pause. Seit zwei Wochen. Irgendwo im Osten klopft ein Berg an, und niemand sagt herein.", 1},
		{"Ladina", "szene.1.wimpel,!boss.trommler.besiegt", "Der Trommler am Pass? Meine Urgrossmutter hat ihm noch Suppe gebracht. Er war einmal der Wegweiser, wenn Nebel lag. Man ging einfach auf den Lärm zu.", 1},
		{"Corvin", "boss.trommler.besiegt", "Die Mauer schweigt. Ich habe eine Stunde das Ohr daran gehabt. Jetzt fehlt mir etwas. Sag ihm, sonntags darf er.", 1},
		{"Flurin", "boss.trommler.besiegt", "Er trommelt nur noch bei Nebel. Dreimal kurz, einmal lang. Das heisst: Hier ist der Pass. Das hiess es immer. Es hat bloss niemand mehr gefragt.", 1},
		{"Nilo", "boss.trommler.besiegt", "Man kann auch auf dem eigenen Bauch trommeln! Hör! Fenja sagt, bei mir klingt es hohl.", 1},
		// Siebenschnur
		{"Nilo", "szene.1.wimpel,!boss.siebenschnur.besiegt", "Da oben fliegt ein Drachen, der ist länger als unser Dorf! Darf ich mit? Nein? Und wenn ich in einer Stunde nochmal frage?", 1},
		{"Flurin", "szene.1.wimpel,!boss.siebenschnur.besiegt", "Sieben Knoten. Meiner ist der oberste, ein doppelter Säumerknoten. Den macht keiner auf. Ich auch nicht, ich habe es versucht.", 1},
		{"Ladina", "boss.siebenschnur.besiegt,wahl.nachbarn=1", "Wir haben die Knoten zusammen aufgemacht. Er hat gehalten, ich habe gezogen. Am Schluss blieb einer übrig, und der war von uns beiden.", 1},
		{"Ladina", "boss.siebenschnur.besiegt,wahl.nachbarn=2", "Du hast ausgerichtet, ich habe gezogen, du hast ausgerichtet, er hat gezogen. Drei Tage lang. Aber die Drachen sind los. Sag ihm, er war nicht ganz unnütz.", 1},
		{"Ladina", "boss.siebenschnur.besiegt,wahl.nachbarn=3", "Wir haben gestritten, bis alle sieben Knoten offen waren. Das ging erstaunlich gut. Man zieht fester, wenn man wütend ist.", 1},
		{"Flurin", "boss.siebenschnur.besiegt", "Die Dachrinne ist dicht. Sie hat die Leiter gehalten. Geredet haben wir nicht. Aber es war ein anderes Nichtreden als sonst.", 1},
		{"Yuna", "boss.siebenschnur.besiegt", "Sieben rote Drachen, einer neben dem anderen, bis zu uns herüber. Ich stand auf dem Balkon und habe jeden einzeln gegrüsst.", 1},
		// Skerrin
		{"Isaura", "szene.1.loch,!boss.skerrin.besiegt", "Am Glasgrat sitzt ein Vogel aus Scherben, sagt man. Ich habe meinen Ausschuss gezählt. Seit Jahren fehlt jede Nacht ein Stück.", 1},
		{"Ladina", "szene.1.wimpel,!boss.skerrin.besiegt", "Wenn bei uns etwas zerbricht, kehren wir es nicht zusammen. Am Morgen ist es weg. Praktisch, dachten wir. Bis wir gesehen haben, was sie daraus baut.", 1},
		{"Isaura", "boss.skerrin.besiegt", "Sie hat alles aufgehoben, was damals zersprang, und wollte es wieder ganz brüten. Ich verstehe sie gut. Ich habe auch so eine Kiste unter dem Bett.", 1},
		{"Morwen", "boss.skerrin.besiegt", "Eine Feder von ihr liegt bei mir auf der Bank. Sie klirrt, wenn jemand flunkert. Ich habe sie Rurik zum Nachtessen mitgebracht. Es wurde ein lauter Abend.", 1},
		// Winterruh
		{"Oda", "szene.1.winter", "Ich habe eine Urgrossmutter. Sie ist einundsiebzig, ich bin zweiundachtzig. Sie hat gesagt, ich halte mich krumm.", 1},
		{"Oda", "szene.1.winter", "Dann hat sie mir die Suppe gewärmt. Dieselbe Suppe. Sie stand noch auf dem Herd. Es fehlte Salz, und ich habe nichts gesagt. In meinem Alter!", 1},
		{"Barbla", "szene.1.winter", "Meine Tochter hat also Enkel gehabt, und eine davon redet wie ein Wasserfall. Gut. Bei uns war es lange genug still.", 1},
		// Rauh und Reif
		{"Barbla", "szene.1.winter,!boss.reif.besiegt", "Ich war sieben und bin eingebrochen. Etwas hat mich am Kragen herausgezogen, eines hell, eines dunkel. Seither lassen die zwei niemanden mehr aufs Eis.", 1},
		{"Ragna", "szene.1.loch,!boss.reif.besiegt", "Zwei Wölfe auf einem gefrorenen See? Dann ist darunter Fisch. Oder etwas, das ihnen wichtiger ist als Fisch. Das wäre bedenklicher.", 1},
		{"Barbla", "boss.reif.besiegt", "Heute lagen sie vor meiner Tür, alle beide, quer. Ich kam nicht hinaus. Da habe ich ihnen endlich danke gesagt. Vierundsechzig Jahre zu spät, aber leise.", 1},
		{"Berta", "boss.reif.besiegt", "Zwei Wölfe, die auf Kinder aufpassen? Meine Ziegen wollen das schriftlich.", 1},
		// Frostine
		{"Duri", "szene.1.winter,!boss.frostine.besiegt", "Sie tanzt jeden Abend den dritten Akt. Es ist immer Abend. Ich sitze in meinem Kasten und flüstere ihr die Schritte vor. Sie hört nur, dass niemand klatscht.", 1},
		{"Miriel", "szene.1.loch,!boss.frostine.besiegt", "Unter den Frostgipfeln spielt etwas, immer dieselben sechzehn Takte. Der siebzehnte fehlt. Das macht mich ganz krank.", 1},
		{"Duri", "boss.frostine.besiegt,wahl.stichwort=1", "«Und dann gingen alle heim.» Sie hat sich verbeugt, den Mantel genommen und ist gegangen. Durch den Haupteingang. Ich habe das Licht gelöscht. Endlich.", 1},
		{"Duri", "boss.frostine.besiegt,wahl.stichwort=2", "«Noch einmal, bitte.» Jetzt tanzt sie jeden Samstag, und danach geht sie etwas trinken. Ich habe wieder Arbeit. Ich habe geweint. Geflüstert, natürlich.", 1},
		{"Duri", "boss.frostine.besiegt,wahl.stichwort=3", "Applaus! Vierzig Leute, mit Handschuhen. Es klang, wie wenn Schnee vom Dach rutscht. Sie hat sich so tief verbeugt, dass man sie einen Moment lang nicht sah.", 1},
		{"Miriel", "boss.frostine.besiegt", "Der siebzehnte Takt! Ich habe ihn bis hier herauf gehört. Er war ganz einfach. Das sind immer die schwierigsten.", 1},
		// Firnvater
		{"Aurel", "szene.1.winter,!boss.firnvater.besiegt", "Einer, der seit hundert Jahren einen Hang festhält, mit dem Rücken? Ohne Stütze, ohne Keil? Den würde ich einstellen.", 1},
		{"Duri", "szene.1.winter,!boss.firnvater.besiegt", "Wenn der Alte im Kessel einatmet, rieselt es. Wenn er ausatmet, halten wir uns fest. Niesen darf er nicht. Das haben wir ihm sogar vorgesungen. Leise.", 1},
		{"Duri", "boss.firnvater.besiegt", "HALLO! … Entschuldigung. Ich wollte nur wissen, wie das klingt.", 1},
		{"Barbla", "boss.firnvater.besiegt", "Der Hang ist abgegangen, ganz sanft, auf der anderen Seite. Und dann hat Duri gelacht. Laut. Ich wusste gar nicht, dass er Zähne hat.", 1},
		{"Aurel", "boss.firnvater.besiegt", "Er hat die Schultern erst fallen lassen, als alle aus dem Weg waren. So hört man auf. Das merke ich mir.", 1},
		// Wer es weiss und wer nicht
		{"Berta", "wahl.sagen=1", "Ein Loch in der Sonne! Wenigstens sagt ihr es einem. Ich habe den Käse umgedreht, für alle Fälle.", 1},
		{"Berta", "wahl.sagen=2", "Ein neues Muster, soso. Mit Sternen, die blinzeln. Ich erfahre wieder einmal alles vom Käse.", 1},
		{"Oda", "wahl.sagen=3", "Du hast Yuna zu mir geschickt? Richtig so. Ich habe damals wirklich ihre Strümpfe gemeint. Aber das braucht sie nicht zu wissen.", 1},
		{"Hanne", "wahl.sagen=1", "Yuna hat es uns gesagt, und dann gab es Suppe. Ich war erschrocken und satt. Das ist besser als erschrocken und hungrig.", 1},
		{"Hanne", "wahl.sagen=2", "Ein Muster, sagt Yuna. Ich färbe seit dreissig Jahren Stoff. Dieses Schwarz bekommt niemand hin. Was ist es wirklich?", 1},
		{"Hanne", "wahl.sagen=3", "Oda sagt, das Loch sei grösser geworden, weil niemand hingeschaut hat. Seither stehen jeden Abend drei Leute vor dem Rahmen und schauen streng.", 1},
		{"Lucan", "szene.1.scherbe", "Ein Dorf, in dem alles auf dem Boden steht. Ich habe zwei Nächte nicht geschlafen, weil mir niemand gesagt hat, woran die Häuser hängen.", 1}});
}
} // namespace aether
