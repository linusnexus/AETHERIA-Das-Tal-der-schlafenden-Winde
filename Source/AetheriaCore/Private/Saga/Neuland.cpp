// Neue Orte in der Hauptgeschichte: Gerippe, Hallgrund, Glutzahn, Tintenarchiv, Mondgarten, Hochlaub.
// Zum Naehen braucht es mehr als Nadel und Faden: Heftfaden, Fingerhut, eine gehaertete Nadel, das Schnittmuster, Kreide und Licht. Jeder dieser Orte hat eines davon.
// Wer die Geschichte vor diesen Schritten schon weitergespielt hat, verliert nichts: sagaAt holt sie nach dem letzten Stich nach (SagaStep::neu)
#include "Daten.h"
#include <algorithm>
#include <string>

namespace aether {
static void nach(std::vector<SagaStep>& S, const char* id, std::vector<SagaStep> neu) { // fuegt nach diesem Schritt ein
	for (SagaStep& s : neu) s.neu = true; const auto at = std::find_if(S.begin(), S.end(), [&](const SagaStep& s) { return std::string(s.id) == id; }); S.insert(at == S.end() ? at : at + 1, neu.begin(), neu.end());
}

void sagaNeuland(SagaPages& p) {
	nach(p.steps, "1.siebenschnur", {
		{"1.gerippe", 1, "Der Wal, der nicht aufhört", "Im Grasmeer zwischen gebleichten Knochen steht ein Tor. Dahinter liegt ein Himmelswal, tot seit elf Jahren. Mira sagt, er atmet. Jemand zählt mit.", "gerippe", "szene.1.gerippe", "Unter dem Rahmen steht eine Rolle Darmsaite, dick wie ein Handgelenk. Sie brummt, wenn Wetter kommt."},
		{"1.gallrich", 1, "Ein Tisch für einen", "Im Magen des Wals wohnt Gallrich zur Untermiete, seit einer einzigen Nacht. Isgard möchte, dass jemand den Mietvertrag mit ihm bespricht.", "gallrich", "boss.gallrich.siege", "Ein Flicken in Rosa und Galle hängt im Tuch. Um die Mittagszeit knurrt er."},
		{"1.rippmeister", 1, "Der die Rippen richtet", "In der Werkstatt der Rippen biegt einer den toten Wal gerade, Tag für Tag, damit er wieder fliegt. Darum kann der Wal nicht aufhören zu atmen.", "rippmeister", "boss.rippmeister.siege", "Zwei weisse Bögen sind ins Tuch gestickt. Dazwischen ist Platz zum Ausatmen."}});
	nach(p.steps, "1.firnvater", {
		{"1.hallgrund", 1, "Es klopft von unten", "Seit der Firnvater die Schultern gesenkt hat, klopft es im Berg über Winterruh. Dreimal, Pause, dreimal. Vreni sagt, das ist kein Stein. Das ist Besuch, der höflich ist.", "dorf.zwerge", "szene.1.hallgrund", "Neben dem Rahmen steht ein Fingerhut, so gross wie ein Schild. Nilo wohnt seit gestern darin."}});
	nach(p.steps, "2.nadel", {
		{"2.glutzahn", 2, "Der Strom wird kalt", "Brenna hat die Nadel an den Amboss gehalten, und sie hat sich gebogen. Härten kann man so etwas nur im Glutstrom unter Glutzahn. Dort trommelt seit zwei Nächten jemand.", "dorf.orks", "szene.2.glutzahn", "Die Nadel im Balken schimmert blau wie ein Taubenhals. Wer sie anschnippt, hört eine Trommel."}});
	nach(p.steps, "2.uhr", {
		{"2.archiv", 2, "Alles, was niemand fertig schrieb", "Harun hat ein Buch im Sand gefunden, so gross wie ein Tor, und es ist eines. Dahinter liegt jeder Satz, den je einer weggelegt hat. Auch der Schnitt des Himmels, gezeichnet.", "archiv", "szene.2.archiv", "Am Rahmen hängt ein Bogen Papier mit gestrichelten Linien. In der Mitte ist ein schwarzer Balken."},
		{"2.zensor", 2, "Bitte nicht lesen", "Im gestrichenen Saal zieht einer schwarze Balken durch alles, was wehtun könnte. Auch durch das Schnittmuster, genau in der Mitte.", "zensor", "boss.zensor.siege", "Der Balken auf dem Schnittmuster ist verblasst. Darunter steht: «hier vorsichtig»."},
		{"2.tintenmaul", 2, "Kinder ohne Schluss", "Die andere Hälfte des Musters liegt auf dem Grund des Tintenmeers. Mutter Tinte gibt nichts her, was einen Anfang hat.", "tintenmaul", "boss.tintenmaul.siege", "Das Schnittmuster ist ganz. Fenja hat das Tintenfass daneben gestellt und einen Zettel: «Bitte fertig schreiben»."}});
	nach(p.steps, "4.doppel", {
		{"4.mond", 4, "Von oben gesehen", "Yuna weiss nicht, wo die Naht hinkommt. Von unten sieht man nur ein Loch. Im Bergsee steht der Mond, sagt Lerua, und zwar aufrecht, wie eine Tür.", "mond", "szene.4.mond", "Auf dem Rahmen liegt ein Stück Kreide, das nachts leuchtet. Wo es lag, fehlt am Mond ein Krümel."},
		{"4.selenar", 4, "Leise, er schläft", "Im Steingarten betet ein Priester seit achthundert Jahren, damit etwas nicht aufwacht. Alle, die ihm geholfen haben, knien noch dort.", "selenar", "boss.selenar.siege", "Eine Mondsichel aus grauem Filz hängt im Tuch. Sie ist kalt und sehr geduldig."},
		{"4.hungermond", 4, "Der Krater hat Zähne", "Der Mond hat Hunger, seit es ein Loch gibt, durch das man das Tal riecht. Mena braucht ihren Garten noch. Und wir brauchen den Mond.", "hungermond", "boss.hungermond.siege", "Ein runder Flicken steckt im Tuch, am Rand angebissen. Jemand hat eine Lilie daraufgestickt."}});
	nach(p.steps, "4.teller", {
		{"4.hochlaub", 4, "Licht in den Kronen", "Im Dunkeln sieht man es zum ersten Mal: Weit im Westen, hoch im Nebelwald, brennen Lichter. Hunderte. Zum Nähen braucht man Licht, sagt Yuna. Geh und frag, ob sie herunterkommen.", "dorf.elfen", "szene.4.hochlaub", "Im Lärchenbaum am Platz hängen Lichter wie Tropfen. Morgens sind es immer zwei mehr."}});

	p.scenes.insert(p.scenes.end(), {
		{"1.gerippe", "gerippe", {{"Isgard", {.4f, 0}, 0}, {"Mira", {.2f, 1.9f}, -.6f}},
			{{"", "Der Wind geht hinein. Er geht sehr lange hinein. Dann steht er still, und der ganze Wald zwischen den Rippen hält die Luft an."},
			{"Isgard", "… achtunddreissig, neununddreissig. Jetzt. Halt dich an etwas fest, das keine Fahne ist."}, {"", "Er atmet aus. Zwischen den Rippen legen sich die Farne flach, eine Welle nach der anderen, bis nach hinten, wo das Herz hängt."},
			{"Mira", "Ich habe einen Brief für einen Wal. Ich habe gedacht, das sei ein Übername."}, {"Isgard", "Leg ihn unters Kinn. Er liest langsam. Er ist seit elf Jahren tot, und das Einzige, was ihm fehlt, ist jemand, der es ihm sagt."},
			{"Isgard", "Früher waren es vierzig Sekunden. Seit bei euch oben ein Loch ist, zieht es ihn. Er atmet hinauf, verstehst du? Er will hindurch.", "!szene.5.naht"}, {"Isgard", "Seit ihr oben genäht habt, atmet er ruhiger. Er hört nur nicht auf. Er wartet auf jemanden, der ihm sagt, dass er darf.", "szene.5.naht"},
			{"Isgard", "Zwei halten ihn davon ab, in Ruhe tot zu sein. Der eine isst drinnen. Der andere richtet draussen die Rippen gerade. Beide meinen es gut mit sich."}},
			"wal", "Sie hat elf Jahre lang gezählt. Jetzt schaut sie dich an, als wärst du dran.",
			{{"Ich zähle eine Runde mit.", {{"", "Ihr zählt zu zweit. Bei neunzehn legt sie dir die Hand auf den Rücken, damit du nicht fällst."}, {"Isgard", "Zu zweit ist es kürzer. Das hätte mir jemand sagen können."}}},
			{"Wie hiess er?", {{"Isgard", "Das hat noch nie jemand gefragt. … Ich weiss es nicht. Ich sage «du». Er hat bisher nicht widersprochen."}, {"Mira", "Auf dem Umschlag steht «An den Grossen». Ich glaube, das genügt."}}},
			{"Er darf aufhören. Ich sage es den beiden.", {{"Isgard", "Sag es laut. Der eine hört nur seinen Bauch, der andere nur seinen Hammer."}}}},
			{{"Isgard", "Und wenn es still ist, nimm dir von der Saite. Die hat ein Tier zusammengehalten, das grösser war als dein Dorf. Dann hält sie auch einen Himmel, bis jemand richtig näht."}, {"Mira", "Heftfaden! Yuna hat gesagt, sie bräuchte Heftfaden. Ich dachte, sie meint etwas Kleineres."}}, "garn:4"},

		{"1.hallgrund", "dorf.zwerge", {{"Haldis", {0, 0}, 0}, {"Grumbert", {-.4f, 1.8f}, -.5f}, {"Tilla", {.7f, -1.4f}, .9f}},
			{{"", "Dreimal klopft es. Du klopfst dreimal zurück. Danach ist es so still, dass man hört, wie drinnen jemand einen Hut aufsetzt."},
			{"", "Der Berg geht auf. Nicht schnell. Neunzig Jahre Öl laufen in den Angeln, und das Licht, das herausfällt, ist warm wie aus einer Küche."},
			{"Grumbert", "Es geht. Es geht! Ich habe es jeden Tag geölt. Ich habe nur nie gewusst, ob dahinter noch jemand ist."}, {"Tilla", "Vierunddreissigtausendzweihundertelf. So viele Tage. Ich habe es von Grossmutter übernommen."},
			{"Haldis", "Komm herein, du lässt die Kälte hinaus. Haldis. Ich halte hier die Schlüssel. Es ist einer. Aber er ist schwer."},
			{"Haldis", "In der Nacht, als oben alles riss, stand draussen einer mit dem Rücken gegen den Winter. Wir haben ihn gehört. Also haben wir von unten gestützt. Er hielt den Berg, wir hielten ihn."},
			{"Grumbert", "Man macht keine Tür auf, wenn man gerade die Decke hält. Das versteht jeder."}, {"Haldis", "Vorgestern hat er die Schultern gesenkt. Die Decke ist geblieben, wo sie ist. Wir standen noch eine ganze Weile da, mit erhobenen Händen. Man kommt sich albern vor."},
			{"Tilla", "Einundzwanzig Säulen! Und jetzt braucht man sie gar nicht mehr. Ich darf in eine hineinmalen."}, {"Haldis", "Ihr näht einen Himmel, sagt der Berg. Wer so etwas näht, sticht sich. Da. Den hat meine Urgrossmutter getrieben. Alle meinten, es sei eine Suppenschüssel."}},
			"tor", "Der Schlüsselbund mit dem einen Schlüssel hängt an ihrem Finger. Das Tor steht noch offen, und es schneit ein wenig herein.",
			{{"Lasst es offen. Winterruh hat Suppe für zwei.", {{"Haldis", "Suppe. Von jemandem, der sie nicht selbst gekocht hat. Grumbert, meinen guten Hut."}, {"Grumbert", "Offen. Die ganze Nacht? … Dann setze ich mich dazu. Nur, damit es nicht allein ist."}}},
			{"Macht es zu, wenn ihr wollt. Ich weiss jetzt, wie man klopft.", {{"Haldis", "Das ist das Höflichste, was je ein Langer zu mir gesagt hat."}, {"Tilla", "Ich zähle ab jetzt, wie oft es klopft. Das ist lustiger. Eins!"}}},
			{"Eine Suppenschüssel. Seid ihr sicher, dass es keine ist?", {{"Haldis", "Nein. Aber sie hat Dellen für die Nadel. Suppe braucht keine Dellen."}, {"Tilla", "Ich habe schon daraus gegessen. Beides geht."}}}},
			{{"Haldis", "Trag ihn auf dem Rücken. Als Schild taugt er auch, falls unterwegs etwas eine andere Meinung hat."}, {"Grumbert", "Und sag oben, wir waren nicht weg. Wir hatten nur die Hände voll."}}, "ziegel:4"},

		{"2.glutzahn", "dorf.orks", {{"Urgna", {0, 0}, 0}, {"Hadrun", {-.5f, 2.f}, -.6f}, {"Skarri", {.9f, -1.7f}, 1.2f}, {"Brammok", {-.6f, -2.1f}, .6f}, {"Tharga", {1.4f, 1.5f}, 2.4f}},
			{{"", "Durch den Rachen eines Drachen geht man aufrecht, wenn der Drache gross genug war. In den Rippen hängen Lampen. Eine Trommel schlägt, langsam, wie ein Herz, das nachdenkt."},
			{"Urgna", "Du bist durch ihr Maul gegangen und hast dir die Füsse abgeputzt. Gut. Das tun nicht alle. Das ist Glutzahn. Wir haben sie nicht erlegt. Wir haben sie zugedeckt."},
			{"Hadrun", "Der Strom wird kalt, Urgna."}, {"Urgna", "Der Strom ist alt. Alte Leute haben kalte Füsse."}, {"Hadrun", "Am Rand steht er schon. Ich bin heute darübergegangen. Mit Stiefeln."},
			{"Skarri", "Darum trommle ich! Seit zwei Nächten. Es hört nur keiner hin, alle finden bloss, ich sei besser geworden."},
			{"Urgna", "Zwanzig Winter hielten wir ihr das Feuer warm. Sie lag am Strom, blind und müde, und wir trugen Holz. Als sie ging, hat sie uns den Strom dagelassen. Und jetzt soll ich glauben, dass sie friert?"},
			{"Hadrun", "Sie nicht. Vharok hat ihn geheizt, all die Jahre, mit seinem Hammer. Seit er ruht, heizt ihn niemand mehr."}, {"", "Es wird still am Strom. Sogar die Trommel hört zu."}, {"Urgna", "… Dann tragen wir eben wieder Holz."}},
			"glut", "Urgna bückt sich nach dem Holz. Sie ist grösser, als du dachtest. Sie hält dir einen Scheit hin, so lang wie du.",
			{{"Ich trage mit.", {{"", "Sie stehen in einer Reihe, vom Tor bis zum Strom, und reichen Holz weiter. Niemand befiehlt. Man hört nur Skarri, und alle gehen in ihrem Takt."}, {"Brammok", "Der Lange trägt falsch herum. Lass ihn. Er trägt."}}},
			{"Trommle lauter, Skarri. Das ganze Land soll kommen.", {{"Skarri", "Lauter? Das hat noch NIE jemand zu mir gesagt!"}, {"", "Aus Aschbrunn kommt eine Antwort, Hammer auf Amboss. Kurz darauf kommen Leute mit Karren. Brenna hat Kohle dabei und tut, als wäre sie zufällig hier."}}},
			{"Erzählt mir dabei von ihr.", {{"Urgna", "Sie hat geschnarcht. Davon sind die Kinder eingeschlafen. Seit sie tot ist, müssen wir singen, und keiner von uns kann singen."}, {"Hadrun", "Sie mochte Birnen. Eine Drachin. Ganze Karren voll. Man hat es ihr aber angesehen."}}}},
			{{"", "Erst knackt es. Dann läuft ein roter Riss durch die schwarze Haut, und der Strom macht die Augen auf. Tharga hält die Nadel hinein, und niemand atmet."}, {"Tharga", "Nicht reden. Beim Härten hört man zu. … Da. Hörst du? Sie singt."}, {"Hadrun", "Jetzt biegt sie sich nicht mehr. Jetzt biegt sich höchstens das andere."}, {"Urgna", "Ein Jahr haben wir nicht miteinander geredet, meine Schwester und ich. Nur über den Strom. … Der Strom ist warm, Hadrun. Worüber reden wir jetzt?"}}, "ziegel:5"},

		{"2.archiv", "archiv", {{"Balz Kettling", {.4f, 0}, 0}, {"Orsina", {.2f, 1.9f}, -.6f}},
			{{"Balz Kettling", "Füsse abstreifen, nichts zu Ende lesen, und wenn etwas dich beim Namen ruft: Das ist bloss ein Anfang."}, {"Orsina", "Ich habe mitgerechnet. Es sind mehr angefangene Sätze, als es Leute gibt. Wer hat die alle nicht fertiggeschrieben?"},
			{"Balz Kettling", "Alle. Jeder ein paar. Meiner heisst «Liebe Johanna, ich wollte dir schon lange». Er steht im dritten Gang. Ich gehe nicht oft in den dritten Gang."},
			{"Balz Kettling", "Ihr sucht den Schnitt. Den vom Himmel. Schublade siebenhundertzwölf. Tretet zurück, sie klemmt, und dann klemmt sie nicht mehr."},
			{"", "Die Schublade kommt und hört nicht auf zu kommen. Papier faltet sich auf, über die Pulte, über die Leitern, unter der Decke hindurch, bis ihr alle drei darunter steht wie unter einem Zelt."},
			{"Orsina", "Da ist das Tal. Da ist Elysara, gestrichelt. Und das da unten ist Umbrael, spiegelverkehrt. Das war ein einziges Stück!"},
			{"Balz Kettling", "Ylva hat es gezeichnet, bevor sie geschnitten hat. Sie war gründlich. Man sieht, wo sie den Stift angesetzt hat, fünfmal, und jedes Mal wieder aufgehört."}, {"Orsina", "Und die Mitte? In der Mitte ist nur ein schwarzer Balken."}},
			"schnitt", "Balz fährt mit dem Daumen über das Schwarz. Es glänzt noch ein wenig.",
			{{"Wer hat das gestrichen?", {{"Balz Kettling", "Der Zensor. Er kann es nicht ertragen, wenn etwas wehtut. Also streicht er es. Danach tut es weh, und keiner weiss mehr, warum."}}},
			{"Was glaubt ihr, dass da steht?", {{"Orsina", "Eine Zahl. Die genaue Breite."}, {"Balz Kettling", "Eine Entschuldigung. In der Mitte steht fast immer eine Entschuldigung."}}},
			{"Wir nähen auch ohne die Mitte.", {{"Orsina", "Das ist, als würde man eine Brücke bauen und die Mitte schätzen."}, {"Balz Kettling", "Das haben schon viele getan. Ihre Pläne liegen in Schublade neun."}}}},
			{{"Balz Kettling", "Der Zensor sitzt im gestrichenen Saal. Und was er nicht streichen konnte, hat er ins Meer geworfen. Dort hütet es Mutter Tinte, und die gibt nichts wieder her, was einmal angefangen hat."}, {"Orsina", "Ich bleibe hier und falte. Jemand muss dieses Ding wieder zusammenfalten. Es gibt eine richtige Reihenfolge, ich spüre das."}}, "garn:3"},

		{"4.mond", "mond", {{"Mena", {.5f, 0}, 0}},
			{{"", "Der erste Schritt dauert vier. Unter dir ist das Tal so klein, dass man es in eine Jackentasche stecken möchte."}, {"Mena", "Nicht winken. Alle winken. Es sieht einen keiner. … Ich habe trotzdem jedes Mal zurückgewinkt."},
			{"Mena", "Setz dich auf die Bank. Von hier aus siehst du euren Himmel von hinten. Die Rückseite zeigt einem sonst niemand gern."},
			{"", "Über dem Tal liegt ein Schimmer wie Tuch, das man gegen das Fenster hält. Und mitten darin ist ein Riss, viel länger, als er von unten aussieht. An den Rändern hängen Fäden. Sie bewegen sich.", "!szene.5.naht"},
			{"", "Über dem Tal liegt ein Schimmer wie Tuch, das man gegen das Fenster hält. Quer hindurch läuft eine rote Naht. Von hier oben sieht man jeden einzelnen Stich.", "szene.5.naht"},
			{"Mena", "Unten seht ihr ein Loch. Es ist eine Linie. Sie macht dort einen Bogen, siehst du, um euer Dorf herum. Als hätte jemand mit der Schere aufgepasst."},
			{"Mena", "Ich habe an dem Abend gerade die Zwiebeln gesetzt. Ich sah Ylva schneiden. Sie hat so geweint, dass sie nichts gesehen hat, und dann ist sie doch um euch herumgefahren."}},
			"mond", "Sie bricht vom Rand des Beets ein Stück Mond ab, bläst den Staub weg und hält es dir hin.",
			{{"Zeig mir die Linie noch einmal. Langsam.", {{"Mena", "Mit dem Finger, so. Hier fängt sie an, da wird sie unsicher, und ganz am Schluss ist sie sehr gerade. Man ist immer gerade, wenn es vorbei ist."}}},
			{"Hast du es je jemandem erzählt?", {{"Mena", "Wem denn? Die einen knien, der andere hat Hunger. Du bist der Erste, der sich auf die Bank setzt."}, {"Mena", "Es ist übrigens deine Bank. Ich habe sie vor neunzig Jahren gebaut, für den Fall."}}},
			{"Komm mit hinunter.", {{"Mena", "Wer giesst dann? … Frag mich noch einmal, wenn die Lilien geblüht haben. In vierzig Jahren. Ich bin nicht abgeneigt."}}}},
			{{"Mena", "Damit zeichnet ihr an. Es hält auf allem, auch auf Luft. Aber zuerst muss Ruhe sein. Solange Selenar betet, bewegt sich hier keiner, und solange der Krater hungrig ist, wird der Mond jede Nacht ein Stück kleiner."}, {"Mena", "Dann fehlt euch die Kreide. Und mir der Boden."}}, "lichtsplitter:4"},

		{"4.hochlaub", "dorf.elfen", {{"Sirune", {0, 0}, 0}, {"Olmar", {-.4f, 1.9f}, -.5f}, {"Pelis", {.8f, -1.5f}, 1.f}, {"Jorwin", {-.6f, -2.2f}, .6f}},
			{{"", "Es ist Mittag, und man sieht die Hand vor Augen nicht. Dann merkst du, dass die Sterne zwischen den Ästen zu tief hängen. Und dass einer davon hustet.", "!boss.eclipse.siege"}, {"", "Es ist hell in den Kronen und grün wie unter Wasser. Hoch oben geht jemand über eine Brücke, und die Brücke singt ein wenig.", "boss.eclipse.siege"},
			{"Olmar", "Halt! Wer da? … Verzeihung. Das wollte ich immer schon einmal rufen. Es kam nur nie jemand."}, {"Pelis", "Er steht auf dem BODEN! Darf man das? Olmar, darf man das?"},
			{"Sirune", "Als der Himmel riss, sind unsere Leute hinaufgezogen. Nur für eine Nacht, bis sich unten alles beruhigt. Wir haben die Tage gezählt. Dann die Winter. Dann haben wir gezählt, wer sich noch erinnert, wie Gras sich anfühlt."},
			{"Jorwin", "Ich. Einmal. Mir ist ein Hammer hinuntergefallen."}, {"Olmar", "Von oben sieht man euer Dorf. Jeden Abend vierzehn Lampen. Ich habe ihnen Namen gegeben. Heute sind sie am Mittag angegangen, und ich habe gedacht: Die fürchten sich ja auch.", "!boss.eclipse.siege"},
			{"Olmar", "Von oben sieht man euer Dorf. Jeden Abend vierzehn Lampen. Ich habe ihnen Namen gegeben.", "boss.eclipse.siege"}, {"Sirune", "Du willst unser Licht. Wir geben es gern. Es hängt nur an uns, und wir hängen hier oben."}},
			"boden", "Unten an der letzten Stufe stehen sie dicht beieinander. Zwischen dem Holz und dem Moos ist eine Handbreit Luft. Niemand geht weiter.",
			{{"Ich halte dir die Hand hin, Pelis.", {{"", "Pelis springt mit beiden Füssen. Es macht ein kleines nasses Geräusch."}, {"Pelis", "Es ist WEICH! Ihr habt nie gesagt, dass es weich ist!"}, {"Sirune", "Wir haben es vergessen, mein Herz."}}},
			{"Ich lösche meine Laterne und warte.", {{"", "Es wird ganz dunkel. Dann steigt oben jemand die erste Stufe herab. Dann noch jemand. Man sieht nur Lichter, die langsam tiefer kommen, wie Schnee."}, {"Olmar", "Vierzehn Lampen und eine, die auf uns gewartet hat. Die bekommt auch einen Namen."}}},
			{"Zieht die Schuhe aus. Sonst merkt ihr ja nichts.", {{"Jorwin", "Der redet vernünftig. Halt mir das Seil."}, {"", "Vierzig Paar Schuhe stehen auf der letzten Stufe, ordentlich, der Grösse nach."}}}},
			{{"", "Und dann gehen alle Lichter an. In den Kronen, auf den Brücken, in den Astlöchern, bis hinauf, wo man sie von Sternen nicht mehr unterscheidet. Der ganze Wald kommt herunter."}, {"Sirune", "Hundert Jahre. Und es war eine Handbreit. … Geh voraus, wir kennen den Weg nicht. Wir haben ihn nur jeden Abend angeschaut."}}, "lichtsplitter:5"}});

	p.words.insert(p.words.end(), {
		// Gerippe
		{"Yuna", "szene.1.gerippe,wahl.wal=1", "Darmsaite von einem Wal. Isgard hat dazugeschrieben, wie viele Atemzüge darin sind. Und dass du mitgezählt hast.", 1},
		{"Yuna", "szene.1.gerippe,wahl.wal=2", "Darmsaite von einem Wal. Mira sagt, er heisse «der Grosse». Ich nähe nicht gern mit jemandem, dessen Namen ich nicht kenne. So geht es.", 1},
		{"Yuna", "szene.1.gerippe,wahl.wal=3", "Darmsaite von einem Wal. Du hast ihm gesagt, dass er aufhören darf. Das sollte man öfter jemandem sagen, bevor er tot ist.", 1},
		{"Nilo", "boss.rippmeister.siege", "Ist der Wal jetzt ganz tot? Gut. Also nicht gut. Aber gut für ihn, oder?", 1},
		{"Mira", "szene.1.gerippe,!boss.gallrich.siege", "Isgard schreibt, der im Magen habe wieder Geschirr geworfen. Er habe zwölf Teller gedeckt, und alle zwölf für sich.", 1},
		{"Mira", "boss.gallrich.siege", "Der im Magen ist ausgezogen. Isgard hat gelüftet. Sie schreibt, es dauere noch ein paar Jahre.", 1},
		{"Aurel", "szene.1.gerippe,!boss.rippmeister.siege", "Ein Hammerschlag alle paar Atemzüge, immer von der Rippenwerkstatt her. So klopft einer, der nicht wissen will, dass er fertig ist.", 1},
		// Hallgrund
		{"Vreni", "szene.1.hallgrund,wahl.tor=1", "Haldis hat drei Teller gegessen und gesagt, es sei zu wenig Stein darin. Sie kommt morgen wieder.", 1},
		{"Vreni", "szene.1.hallgrund,wahl.tor=2", "Es klopft jetzt jeden Abend im Berg. Dreimal. Ich klopfe mit dem Kochlöffel zurück, dann schlafen beide Seiten besser.", 1},
		{"Vreni", "szene.1.hallgrund,wahl.tor=3", "Eine Suppenschüssel, in der man einen Himmel näht. Ich hätte sie genommen. Für beides.", 1},
		{"Nilo", "szene.1.hallgrund", "In dem Fingerhut hallt es! Ich hab hineingerufen, ob jemand da ist. Es war jemand da. Ich.", 1},
		// Glutzahn
		{"Brenna", "szene.2.glutzahn,wahl.glut=1", "Ich habe gehört, du hast Holz getragen, bei den Orks. Falsch herum. Das ist dort ein grosses Lob.", 2},
		{"Brenna", "szene.2.glutzahn,wahl.glut=2", "Ich war zufällig in der Nähe. Mit sechs Karren Kohle. Das kann vorkommen.", 2},
		{"Brenna", "szene.2.glutzahn,wahl.glut=3", "Birnen. Die Drachin mochte Birnen. Ich habe zwei Bäume bestellt. Sag niemandem, wofür.", 2},
		{"Lini", "szene.2.glutzahn", "In der Nacht hört man die Trommel bis hierher. Ich schlafe dann im Takt.", 2},
		// Tintenarchiv
		{"Harun", "szene.2.archiv,wahl.schnitt=1", "Einer, der alles streicht, was wehtut. Ich kenne das. Ich habe drei Tropfen am Tag gestrichen und es Pünktlichkeit genannt.", 2},
		{"Harun", "szene.2.archiv,wahl.schnitt=2", "Orsina schreibt mir Briefe aus dem Archiv. Sie sind sehr genau. In der Mitte stand diesmal: Entschuldige, dass ich so streng war.", 2},
		{"Harun", "szene.2.archiv,wahl.schnitt=3", "Die Mitte schätzen. So habe ich geheiratet. Es ging gut, aber es war knapp.", 2},
		{"Fenja", "boss.tintenmaul.siege", "Ich habe einen Satz fertig geschrieben, der im Archiv lag. Er hiess: «Morgen fange ich an mit». Ich habe geschrieben: Suppe.", 2},
		{"Harun", "szene.2.archiv,!boss.zensor.siege", "Balz sagt, der Zensor habe ein weiches Herz und eine sehr breite Feder. Das ist die gefährlichste Mischung, die ich kenne.", 2},
		{"Harun", "boss.zensor.siege", "Unter dem Balken stand: hier vorsichtig. Zwei Worte. Und dafür hat einer so viel Tinte gebraucht.", 2},
		{"Fenja", "szene.2.archiv,!boss.tintenmaul.siege", "Mein Tintenfass ist heute Nacht zweimal übergelaufen. Dabei war es leer. Irgendwo ruft jemand seine Kinder heim.", 2},
		// Mondgarten
		{"Lerua", "szene.4.mond,wahl.mond=1", "Du hast dir die Linie zeigen lassen. Bei uns verläuft sie andersherum. Ich habe nachgesehen. Sie macht auch bei uns einen Bogen.", 4},
		{"Lerua", "szene.4.mond,wahl.mond=2", "Eine Bank, die neunzig Jahre auf jemanden wartet. Ich habe unsere heute abgestaubt.", 4},
		{"Lerua", "szene.4.mond,wahl.mond=3", "Du hast sie eingeladen. In vierzig Jahren also. Ich lege schon einmal einen Teller bereit. Bei uns hält er so lange.", 4},
		{"Nilo", "boss.hungermond.siege", "Der Mond hatte HUNGER? Und niemand hat ihm etwas gebracht? Ich hab ihm einen Apfel hingehalten. Bis mir der Arm wehtat.", 4},
		{"Lerua", "szene.4.mond,!boss.selenar.siege", "Wenn es ganz still ist, hört man auf dem Bergsee einen beten. Er sagt seit achthundert Jahren denselben Satz. Er lautet: Nur noch kurz.", 4},
		{"Lerua", "boss.selenar.siege", "Das Beten hat aufgehört. Die im Steingarten sind aufgestanden, einer nach dem anderen, und haben sich zuerst die Knie gerieben.", 4},
		{"Nilo", "szene.4.mond,!boss.hungermond.siege", "Der Mond hat heute wieder ein Stück weniger. Ich hab nachgemessen, mit dem Daumen. Da beisst einer ab!", 4},
		// Hochlaub
		{"Fenja", "szene.4.hochlaub,wahl.boden=1", "Pelis läuft seit gestern ohne Schuhe durch jede Pfütze und meldet, wie sie war. Ich führe Liste. Sieben waren hervorragend.", 4},
		{"Fenja", "szene.4.hochlaub,wahl.boden=2", "Olmar hat mir gesagt, wie unsere Lampe heisst. Ich darf es nicht weitersagen. Es ist ein sehr guter Name.", 4},
		{"Fenja", "szene.4.hochlaub,wahl.boden=3", "Vierzig Paar Schuhe auf einer Treppe. Nilo hat eines anprobiert. Es sind jetzt neununddreissig und ein halbes.", 4},
		{"Aurel", "szene.4.hochlaub", "Brücken aus Seil, hundert Jahre alt, und keine knarrt. Ich habe Jorwin gefragt, wie. Er hat gesagt: Man muss zuhören, wer darübergeht.", 4}});
}
} // namespace aether
