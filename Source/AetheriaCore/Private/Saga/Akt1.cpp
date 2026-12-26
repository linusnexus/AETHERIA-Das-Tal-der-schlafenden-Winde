// Akt I: Der Riss im Tuch. Siebenwimpel kurbelt, in Winterruh gefrieren die Worte, und in der Sonne ist ein Punkt.
#include "Daten.h"

namespace aether {
void sagaAkt1(SagaPages& p) {
	p.steps.insert(p.steps.end(), {
		{"1.loch", 1, "Ein Loch im Leinen", "Yuna hat ein Tuch vom Webstuhl genommen, und in der Mitte sieht man Sterne. Am Vormittag. Geh zu ihr in die Weberei.", "weberei", "szene.1.loch", "Am Dorfplatz steht ein Rahmen unter einem kleinen Dach. Darin hängt das Tuch mit dem Loch."},
		{"1.wimpel", 1, "Siebenwimpel", "Mira ist mit der Post vorausgegangen, nach Siebenwimpel am Glasgrat, hinter dem Osttor. Dort kurbelt jedes Haus, und niemand sagt, woran.", "dorf.glas", "szene.1.wimpel", "Aurel hat neben dem Rahmen einen Wegweiser gesetzt. Er hat vorerst einen Arm."},
		{"1.trommler", 1, "Hau-ruck, bumm", "Am Trommelpass schlägt jemand den Takt für eine Arbeit, die seit sechzig Jahren fertig ist. Geh in den Pausen hinein, nicht im Schlag.", "trommler", "boss.trommler.siege", "Im Tuch am Dorfplatz hängt ein Flicken in Schieferblau und Kupfer. Wer das Ohr daranhält, hört eine Pause."},
		{"1.siebenschnur", 1, "Sieben Drachen, ein Knoten", "Über dem Grat fliegen die sieben Drachen des Dorfes als ein einziger Leib. Sie haben sich aneinander festgehalten, damit keiner verloren geht.", "siebenschnur", "boss.siebenschnur.siege", "Eine Raute steckt im Tuch, rot wie die Drachen, und zieht an windigen Tagen ein wenig nach Osten."},
		{"1.skerrin", 1, "Die Scherbe, die nicht passt", "Zuoberst am Glasgrat poliert ein gefallener Engel seine Schwingen, Scherbe um Scherbe. Eine davon gehört nicht ihm. In ihr sieht man Himmel.", "skerrin", "boss.skerrin.siege", "Ein gläserner Flicken steckt im Tuch. Morgens wirft er einen rosa Fleck auf das Pflaster."},
		{"1.winter", 1, "Reihe vier, Platz zehn", "In Winterruh gefrieren die Worte und hängen an einem Baum. Mira wartet dort mit einem Brief, der sehr lange unterwegs war. Sprich langsam.", "dorf.frost", "szene.1.winter", "Vor Miras Haus lehnt ein Schlitten aus Winterruh. Er passt in keine Jahreszeit."},
		{"1.reif", 1, "Zwei auf dem Eis", "Auf dem gefrorenen See gehen Rauh und Reif, immer gleich weit voneinander. Zwischen ihnen läuft ein Sprung, und sie halten ihn zu.", "reif", "boss.reif.siege", "Zwei Sicheln liegen Rücken an Rücken im Tuch, hell und dunkel."},
		{"1.frostine", 1, "Dritter Akt", "Im Eistheater tanzt Frostine seit neunzig Wintern dieselbe Figur und wartet, dass die Leute aus der Pause zurückkommen. Nimm Platz neun oder zehn.", "frostine", "boss.frostine.siege", "Ein Schneestern ist ins Tuch gestickt. Er schmilzt nicht, auch nicht im Juli."},
		{"1.firnvater", 1, "Der Hang hört zu", "Im Gletscherkessel steht ein Riese und hält mit dem Rücken einen Winter fest. Birger sagt, er hat seit dem Schnitt die Schultern nicht bewegt.", "firnvater", "boss.firnvater.siege", "Ein Sechseck aus Gletscherblau hängt im Tuch. An heissen Tagen stellen sich die Dohlen davor."},
		{"1.scherbe", 1, "Die Sonne hat ein Loch", "Bring die Scherbe aus Skerrins Nest zum Rahmen am Dorfplatz. Lucan ist aus Seraphina heruntergekommen, zum ersten Mal in seinem Leben.", "rahmen", "szene.1.scherbe", "Im Giebel des Rahmens steckt die Scherbe. Mittags zeichnet sie die Sonne aufs Tuch, mit einem Punkt darin."}});

	p.scenes.insert(p.scenes.end(), {
		{"1.loch", "weberei", {{"Yuna", {.2f, 0}, 0}, {"Fenja", {1.5f, 1.3f}, -2.2f}, {"Mira", {1.7f, -1.2f}, 2.4f}},
			{{"Yuna", "Komm herein. Und tritt nicht auf das Tuch, sonst fällst du womöglich hindurch."}, {"Fenja", "Es hat ein Loch. Ich war es nicht. Ich habe zweimal nachgesehen, ob ich es war."},
			{"Yuna", "Seit der Faden geknüpft ist, zieht etwas an ihm. Leise, wie ein Kind am Rocksaum. Heute früh war das Tuch fertig, und in der Mitte fehlte ein Stück.", "faden.ende=1"},
			{"Yuna", "Seit die Winde wach sind, flattert irgendwo etwas, das ich nicht finde. Heute früh war das Tuch fertig, und in der Mitte fehlte ein Stück.", "faden.ende=2"},
			{"Fenja", "Man sieht Sterne darin. Am Vormittag! Und meine Stecknadel ist hineingefallen. Ich habe bis hundert gezählt. Sie ist nicht unten angekommen."},
			{"Yuna", "Ylva hat sauber geschnitten. Aber dort, wo Licht und Dunkel sich schon berührt hatten, blieb ein Loch. So gross wie ein Nadelöhr. Niemand hat es gestopft, weil niemand davon wusste."},
			{"Mira", "Störe ich? Ich habe Post für Orte, die gestern auf keiner Karte standen. Siebenwimpel. Winterruh. Und ich weiss auf einmal, wo die liegen. Das macht mir mehr Sorgen als euer Loch."}, {"Yuna", "Dann reisst es nicht nur. Es kommt auch etwas zurück."}},
			"loch", "Was machen wir mit dem Tuch? Wegwerfen kommt nicht in Frage. Es ist gutes Leinen.",
			{{"Spann es in einen Rahmen. Wir flicken es.", {{"Yuna", "Flicken. Das habe ich nie gelernt. Weben heisst anfangen. Flicken heisst zugeben, dass etwas kaputt ist."}, {"Fenja", "Ich habe eine ganze Schachtel Flicken. Für Nilos Hosen. Die kennen sich mit Löchern aus."}}},
			{"Häng es hinaus ins Licht. Ich will sehen, was dahinter ist.", {{"Yuna", "Hinaus. Gut. Dann schaut es wenigstens nicht die ganze Nacht mich an."}, {"Fenja", "Ich habe schon hineingeschaut. Etwas hat zurückgeschaut. Vielleicht war es auch nur ein Stern mit Wimpern."}}},
			{"Deck es zu, bis wir mehr wissen.", {{"Yuna", "Ein Tischtuch über dem Himmel. Meine Grossmutter hätte gelacht und danach die Tür verriegelt."}, {"Fenja", "Ich nehme das mit den Kirschen. Das hat sowieso schon Flecken."}}}},
			{{"Yuna", "Aurel soll einen Rahmen bauen, draussen am Platz. Hier drinnen wird es mir zu gross. Gestern passte mein Daumen hinein, heute die Faust."}, {"Mira", "Ich gehe mit den Briefen voraus. Siebenwimpel zuerst, das liegt oben am Grat, hinter dem Osttor. Komm nach, sobald du fertig gestaunt hast."}}, "garn:2"},
		{"1.wimpel", "dorf.glas", {{"Ladina", {0, 0}, 0}, {"Balz", {-.4f, 1.8f}, -.5f}, {"Annetta", {.5f, -1.5f}, .9f}, {"Mira", {-.6f, -2.2f}, .6f}},
			{{"Mira", "Da bist du. Ich habe elf Briefe zugestellt, und alle elf fangen gleich an: «Gibt es euch noch?» Ich habe elfmal Ja gesagt. Das steht mir eigentlich nicht zu."}, {"Ladina", "Setz dich. Iss. In dieser Reihenfolge oder umgekehrt, mir ist beides recht."},
			{"Balz", "Du kommst wegen des Lochs. Wir haben auch eines. Es ist rot und dreissig Meter lang."}, {"Annetta", "Das sind Weisshorn, Funke, Alte Liese, Nebelzahn, Sieh-mich, Klein-Grossmaul und Sturm! Man muss sie einzeln rufen. Im Knoten hört sonst keiner zu."},
			{"Balz", "In der Nacht des grossen Winds liessen wir alle sieben zugleich steigen, damit es schön aussieht. Dann ging oben etwas auf, und alles zog dorthin. Sie haben sich aneinander festgehalten."},
			{"Balz", "Seit bei euch der Faden geknüpft ist, zieht es wieder. Ich spüre es in der Kurbel. Jeden Abend ein bisschen mehr.", "faden.ende=1"}, {"Balz", "Seit bei euch die Winde wach sind, zieht es wieder. Ich spüre es in der Kurbel. Jeden Abend ein bisschen mehr.", "faden.ende=2"},
			{"Ladina", "Darum kurbeln wir. Drei Umdrehungen am Morgen, drei am Abend, jedes Haus. Das heisst: Wir sind noch da. Sie ziehen dann zurück. Wir glauben, das heisst: Wir auch."}},
			"kurbel", "Die Haspel vom Rasthaus ist frei. Magst du? Drei Umdrehungen sind üblich.",
			{{"Drei Umdrehungen, wie alle.", {{"", "Du drehst dreimal. Nach einer Weile ruckt die Schnur dreimal zurück."}, {"Annetta", "Das war Alte Liese! Sie ist immer die Höflichste."}}},
			{"Vier. Die vierte ist privat.", {{"Balz", "… So. Das macht hier sonst nur einer."}, {"Ladina", "Alle wissen es, Balz. Alle. Seit Jahren."}}},
			{"Ich halte sie nur fest. Ziehen können sie selbst.", {{"", "Du hältst still. Oben im Wind wird es für einen Atemzug ruhig."}, {"Balz", "Festhalten, ohne zu ziehen. Das hätten wir damals gebraucht. Das kann nur keiner, wenn es drauf ankommt."}}}},
			{{"Ladina", "Donnerbauch sitzt am Pass im Osten, die Drachen stehen über dem Grat. Und zuoberst am Gipfel glänzt es. Balz will nicht darüber reden, also reden wir laut über Suppe."}, {"Mira", "Ich muss weiter nach Winterruh. Aurel stellt unten im Tal einen Wegweiser auf. Er hat gefragt, wie weit es ist. Ich habe gesagt: Es kommt darauf an, wer wartet."}}, "ziegel:3"},
		{"1.winter", "dorf.frost", {{"Vreni", {0, 0}, 0}, {"Runa", {-.4f, 1.7f}, -.5f}, {"Mira", {-.3f, -1.7f}, .5f}, {"Pekka", {.7f, 1.2f}, -1.f}},
			{{"Runa", "Sprich langsam. Was man hier sagt, gefriert in drei Atemzügen, und ich muss es dann aufhängen."}, {"Mira", "Ich habe vorhin geniest. Es hängt schon."}, {"Pekka", "Dritter Ast! Man sieht sogar das Taschentuch!"},
			{"Mira", "Vreni, ich habe einen Brief. Er lag in der Tasche meiner Mutter und vorher in der Tasche ihrer Mutter. «Unzustellbar» steht darauf. Es gab euch ja auf einmal nicht mehr."}, {"Vreni", "Lies vor, Kind. Meine Augen sind im Ruhestand."},
			{"Mira", "«Liebe Freundin, ich habe eine Karte bekommen! Eistheater, Reihe vier, Platz zehn. Halt mir den Platz warm, ich nehme den nächsten Schlitten.»"}, {"Vreni", "Platz zehn. Mutter hatte Platz neun. Ich habe die Karte noch. Sie hat immer erzählt, neben ihr sei leer geblieben. Sie habe den Mantel daraufgelegt, damit sich niemand setzt."},
			{"Mira", "Der Brief ist aus Valdoria. Dort wohnt eine Oda, die redet den ganzen Tag. Ihre Grossmutter hat ihr von einer Freundin im Schnee erzählt, die nie geantwortet hat."}, {"Vreni", "Neunzig Winter war jede der anderen böse, und beide hatten nur schlechtes Wetter."},
			{"Runa", "Es gab an dem Abend keinen nächsten Schlitten. Es gab auch keinen Weg mehr. Wir haben gemeint, ihr wärt weg. Ihr habt gemeint, wir wären es."}},
			"baum", "Hier unten ist noch ein Ast frei. Sag etwas. Im Frühling taut es, dann hören es alle.",
			{{"«Wir sind noch da.»", {{"Runa", "«Wir sind noch da.» Das nehme ich rot. Rote Schnur ist für Worte, die jemand vermisst hat."}}}, {"«Platz zehn ist noch frei.»", {{"Vreni", "Du bist ein Frechdachs. Häng es ganz nach vorn, Runa. Dorthin, wo ich vorbeigehe."}}},
			{"Ich atme nur aus.", {{"Runa", "Ein Atemzug. Den hat mir noch niemand gegeben. Er hängt ganz klar am Zweig, man sieht hindurch."}, {"Pekka", "Meiner ist grösser!"}}}},
			{{"Vreni", "Dann muss jemand Frostine sagen, dass die Pause vorbei ist. Und Rauh und Reif, dass das Eis hält. Und dem Alten im Kessel. Ich mache unterdessen Suppe. Für zwei."}, {"Mira", "Ich hole Oda. So etwas schreibt man nicht zurück, das muss sich hinsetzen. Torsten leiht uns den Schlitten für zwei. Er hat gesagt, dafür habe er gewartet."}}, "vorrat:2"},
		{"1.scherbe", "rahmen", {{"Yuna", {1.5f, .9f}, .3f}, {"Lucan", {1.7f, -.9f}, .1f}, {"Fenja", {1.2f, 2.3f}, -.4f}},
			{{"Lucan", "Verzeihung, darf ich mich setzen? Ich bin zum ersten Mal unten. Alles ist hier so … untergebracht."}, {"Fenja", "Er hat sich am Brunnen festgehalten. Eine ganze Weile."}, {"Yuna", "Zeig die Scherbe. Ein Engel hat sie poliert, sagst du? Man sieht es. Kein einziger Fingerabdruck."},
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
		{"Aurel", "szene.1.wimpel", "Der Wegweiser hat einen Arm. Mira sagt, es kommen noch sieben dazu. Ich baue nie auf Vorrat, aber ich habe den Pfosten etwas dicker genommen.", 1},
		// Siebenwimpel
		{"Annetta", "szene.1.wimpel,wahl.kurbel=1", "Du hast dreimal gedreht, wie richtige Leute. Jetzt gehörst du ein bisschen dazu. Nicht ganz. Ungefähr bis zum Knie.", 1},
		{"Balz", "szene.1.wimpel,wahl.kurbel=2", "Eine vierte Umdrehung. … Für wen ist deine? Nein, sag es nicht. Man sagt es nicht. Man dreht es.", 1},
		{"Ursina", "szene.1.wimpel,wahl.kurbel=3", "Du hast nur gehalten, sagt Balz. Flurin will das jetzt auch lernen. Er übt an der Wäscheleine. Die Wäsche hält er nicht.", 1},
		{"Balz", "boss.siebenschnur.siege,wahl.kurbel=1", "Heute früh haben alle sieben dreimal geruckt. Nacheinander. Ich habe jedem geantwortet und bin zu spät zum Frühstück gekommen.", 1},
		{"Balz", "boss.siebenschnur.siege,wahl.kurbel=2", "Sturm hat heute viermal geruckt. Viermal! Er hat es sich gemerkt, all die Jahre. Es war gar nicht privat.", 1},
		{"Balz", "boss.siebenschnur.siege,wahl.kurbel=3", "Ich halte sie jetzt manchmal nur. Ohne zu drehen. Man spürt dann, dass sie es genauso machen.", 1},
		// Donnerbauch
		{"Corvin", "szene.1.loch,!boss.trommler.siege", "Leg die Hand an die Mauer. Bum, bum, bumm. Pause. Seit zwei Wochen. Irgendwo im Osten setzt jemand einen Pfosten, und er wird nicht fertig.", 1},
		{"Corvin", "boss.trommler.siege", "Die Mauer schweigt. Ich habe eine Stunde das Ohr daran gehabt. Einen Vorarbeiter, der Pause sagt, sollte man eigentlich behalten.", 1},
		{"Nilo", "boss.trommler.siege", "Man kann auch auf dem eigenen Bauch trommeln! Hör! Fenja sagt, bei mir klingt es hohl.", 1},
		// Siebenschnur
		{"Nilo", "szene.1.wimpel,!boss.siebenschnur.siege", "Da oben fliegt ein Drachen, der ist länger als unser Dorf! Darf ich mit? Nein? Und wenn ich in einer Stunde nochmal frage?", 1},
		{"Yuna", "boss.siebenschnur.siege", "Sieben rote Drachen, einer neben dem anderen, bis zu uns herüber. Ich stand auf dem Balkon und habe jeden einzeln gegrüsst.", 1},
		{"Nilo", "boss.siebenschnur.siege", "In Siebenwimpel gibt es ein Mädchen, das kennt alle Drachen beim Namen. Ich habe ihr geschrieben, dass meiner Nilo heisst. Der Drache. Ich ja auch.", 1},
		// Skerrin
		{"Isaura", "szene.1.loch,!boss.skerrin.siege", "Am Glasgrat putzt einer Scherben, erzählt man. Er hat einmal meine Urgrossmutter gefragt, wie man Glas wieder ganz macht. Sie hat gelacht. Das tut uns heute noch leid.", 1},
		{"Isaura", "boss.skerrin.siege", "Er wollte wieder ganz sein. Ich hätte ihm sagen können: Aus Scherben macht man kein altes Glas. Man macht ein Fenster daraus.", 1},
		{"Morwen", "boss.skerrin.siege", "Eine Feder von ihm liegt bei mir auf der Bank. Sie klirrt, wenn jemand flunkert. Ich habe sie Rurik zum Nachtessen mitgebracht. Es wurde ein lauter Abend.", 1},
		// Winterruh
		{"Oda", "szene.1.winter", "Reihe vier, Platz zehn! Die Karte lag im Kochbuch meiner Grossmutter, als Buchzeichen. Bei der Gerstensuppe. Ich habe die Suppe hundertmal gekocht und nie gefragt.", 1},
		{"Oda", "szene.1.winter", "Ich war dort. Auf einem Schlitten, in meinem Alter! Vreni und ich haben bis zum Morgen geredet. Es hing danach ein ganzer Ast voll. Runa musste anbauen.", 1},
		{"Vreni", "szene.1.winter,wahl.baum=2", "«Platz zehn ist noch frei.» Ich gehe jetzt jeden Tag daran vorbei. Extra. Mit meinem Knie!", 1},
		{"Vreni", "szene.1.winter,!wahl.baum=2", "Oda hat gesagt, ich rede zu wenig. Das hat mir in einundachtzig Jahren noch niemand vorgeworfen. Ich mag sie sehr.", 1},
		// Rauh und Reif
		{"Ragna", "szene.1.loch,!boss.reif.siege", "Ein Sprung im Eis, und zwei gehen links und rechts davon auf und ab? Entweder sie bewachen ihn, oder sie trauen sich nicht hinüber. Ich tippe auf beides.", 1},
		{"Berta", "boss.reif.siege", "Die zwei vom See schlafen jetzt nebeneinander. Bei meinen Ziegen klappt das auch erst, seit ich die Raufe in die Mitte gestellt habe.", 1},
		// Frostine
		{"Miriel", "szene.1.loch,!boss.frostine.siege", "Unter den Frostgipfeln spielt etwas, immer dieselben sechzehn Takte. Der siebzehnte fehlt. Das macht mich ganz krank.", 1},
		{"Miriel", "boss.frostine.siege", "Der siebzehnte Takt! Ich habe ihn bis hier herauf gehört. Er war ganz einfach. Das sind immer die schwierigsten.", 1},
		{"Oda", "boss.frostine.siege", "Wir haben die Vorstellung nachgeholt, Vreni und ich. Leere Bühne, Reihe vier, neun und zehn. Es war das beste Stück, das ich je nicht gesehen habe.", 1},
		// Firnvater
		{"Aurel", "szene.1.winter,!boss.firnvater.siege", "Einer, der einen ganzen Hang festhält, mit dem Rücken? Ohne Stütze, ohne Keil? Den würde ich einstellen.", 1},
		{"Aurel", "boss.firnvater.siege", "Er hat die Schultern erst fallen lassen, als alle aus dem Weg waren. So hört man auf. Das merke ich mir.", 1},
		{"Birger", "boss.firnvater.siege,szene.1.scherbe", "Ich habe geblasen. Das Horn. Fünfzehn Jahre hing es da. Pekka sagt, es klang wie eine Kuh, die in ein Fass fällt. Aber er hat losgelassen.", 1},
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
