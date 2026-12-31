// Akt V: Die Finsternis. Erst die schwarze Sonne, dann der Riss, dann der Saum: Fuenf Hueter halten den Rand des Tuchs, und jeder muss noch loslassen.
#include "Daten.h"

namespace aether {
void sagaAkt5(SagaPages& p) {
	p.steps.insert(p.steps.end(), {
		{"5.laternen", 5, "Diesmal sind wir mehr", "Es ist Mittag und Nacht. Am Rahmen stehen Leute aus allen Dörfern mit Laternen. Yuna sagt, einer müsse hinaufgehen und viele müssten halten.", "rahmen", "szene.5.laternen", "Rund um den Rahmen stehen Laternen aus acht Dörfern. Keine sieht aus wie die andere."},
		{"5.eclipse", 5, "Sonne und Nacht zugleich", "Hinter dem Rahmen am Siegelstein steht Eclipse über dem Riss. Es ist kein Feind. Es ist eine Umarmung, die niemand mehr lösen kann.", "eclipse", "boss.eclipse.siege", "Es ist wieder Tag. Im Tuch hängen eine schwarze und eine goldene Scheibe, eine Handbreit auseinander."},
		{"5.riss", 5, "Man kann ihn nur nähen", "Der Riss liegt offen. Du hast die Nadel, den Faden, die gesparte Nacht und das Leinen. Und hinter dir halten viele Hände.", "riss", "boss.riss.siege", "Im Tuch ist kein Loch mehr, sondern ein Flicken aus grobem Leinen. Darauf sieht man, wenn man will, ein Tal."},
		{"5.saum", 5, "Der Saum", "Der Flicken sitzt. Aber am Rand franst das Tuch aus, und Yuna wird unruhig. Sie wartet am Siegelstein, wo alles angefangen hat.", "siegelstein", "szene.5.saum", "Der Wegweiser hat einen letzten Arm. Er zeigt nach Westen, und darauf steht: «Rand»."},
		{"5.saeumer", 5, "Zwölf Schellen", "Der letzte Säumer geht seit dem Schnitt den Rand ab und zählt. Er hat gewartet, bis alle anderen ruhen. Jetzt dreht er sich um.", "saeumer", "boss.saeumer.siege", "Am unteren Rand des Tuchs hängen zwölf kleine Schellen. Es fehlt keine."},
		{"5.heimweh", 5, "Das neunte Haus", "Im Moor hinter Heimholz geht ein Haus um und sucht seine Leute. Klopf an. Es war immer höflich.", "heimweh", "boss.heimweh.siege", "Im Tuch ist ein kleines Fenster eingenäht. Abends brennt darin Licht."},
		{"5.velune", 5, "Lass eines brennen", "Am erloschenen Leuchtturm sammelt Velune Lichter ein, weil eines einmal ausging. Sie kommt erst nach Einbruch der Nacht.", "velune", "boss.velune.siege", "Auf dem Tuch sitzt eine weisse Motte aus Seide. Man meint, sie bewege die Flügel, wenn man eine Laterne hebt."},
		{"5.ormund", 5, "Alle sind draussen", "Vor Ebbe läutet einer unter dem Sand noch immer Sturm. Almuth war neun und hat ihm das Seil gereicht. Sag ihm, dass sie alt geworden ist.", "ormund", "boss.ormund.siege", "Neben den Schellen hängt eine Glocke aus Grünspan. Sie schweigt sehr freundlich."},
		{"5.eldorn", 5, "Welche Jahreszeit ist es", "Auf der Lichtung im Nebelwald trägt Eldorn einen Wald, den es nicht mehr gibt. Er ist der Letzte, der noch etwas festhält.", "eldorn", "boss.eldorn.siege", "Aus dem Holz des Rahmens wächst ein Zweig. Aurel hat den Hobel wieder weggelegt."},
		{"5.naht", 5, "Der letzte Stich", "Alle sind da. Am Rahmen fehlt noch ein Stich, und Yuna hält dir die Nadel hin. Sie sagt, den ersten hat ihre Familie gemacht. Der letzte ist deiner.", "rahmen", "szene.5.naht", "Schau nach oben."}});

	p.scenes.insert(p.scenes.end(), {
		{"5.laternen", "rahmen", {{"Yuna", {1.5f, .9f}, .3f}, {"Balz", {1.2f, 2.3f}, -.4f}, {"Vreni", {1.7f, -.9f}, .1f}, {"Imke", {1.3f, -2.3f}, .5f}, {"Harun", {3.4f, 2.f}, 2.8f}, {"Olin", {3.5f, -.4f}, 3.1f, "szene.4.olin,!wahl.olin=2"}, {"Haldis", {2.6f, 3.4f}, -2.2f, "szene.1.hallgrund"}, {"Urgna", {4.6f, -1.9f}, 2.7f, "szene.2.glutzahn"}, {"Sirune", {2.8f, -3.4f}, 2.2f, "szene.4.hochlaub"}},
			{{"", "Der Platz ist voll. So viele Laternen hat Lärchenfall noch nie gesehen, und keine zwei sind gleich."}, {"Balz", "Siebenwimpel ist da. Alle. Wir haben die Kurbeln mitgebracht. Ich weiss nicht, wozu. Man fühlt sich besser mit einer Kurbel."},
			{"Vreni", "Winterruh auch. Runa hat den Baum mitgenommen. Einen Ast davon. Falls jemand ein Wort braucht."}, {"Imke", "Aschbrunn hat Teller gebracht. Hundert. Es sind noch gute."}, {"Harun", "Und wir haben Wasser. Wer lange hält, bekommt Durst."}, {"Olin", "Ich halte auch. Ich kann sehr gleichmässig halten. Ausnahmsweise ist das einmal nützlich.", "szene.4.olin,!wahl.olin=2"},
			{"", "Vom Berg her kommt eine Reihe kleiner, sehr gerader Laternen. Haldis geht voran. Sie hat den Schlüssel dabei, für alle Fälle.", "szene.1.hallgrund"}, {"Haldis", "Einundzwanzig Zwerge, und alle haben die Hände frei. Das hatten wir noch nie. Wo braucht ihr sie?", "szene.1.hallgrund"},
			{"", "Eine Trommel biegt um die Weberei. Dahinter ganz Glutzahn, mit Kohlebecken auf den Schultern. Urgna und Hadrun haben eines zusammen getragen.", "szene.2.glutzahn"}, {"Urgna", "Wir haben Holz dabei. Und Feuer. Und Skarri. Das Dritte tut mir leid.", "szene.2.glutzahn"},
			{"", "Und dann wird es zwischen den Dächern hell wie unter einem Baum. Hochlaub kommt zu Fuss. Barfuss.", "szene.4.hochlaub"}, {"Sirune", "Jeden Abend vierzehn Lampen. Jetzt stehen wir darunter. Olmar weint. Er sagt, es sei der Wind.", "szene.4.hochlaub"},
			{"Yuna", "Als Ylva schnitt, stand sie allein am Siegelstein. Sunna war oben, Toras war unten, und niemand hielt den Stoff. Darum ist er weitergerissen. Heute halten wir ihn. Alle."},
			{"Yuna", "Einer geht hinauf und näht. Wir anderen stehen hier unten, fassen den Rand und lassen nicht los. Mehr müssen wir nicht können."}},
			"halt", "Sie schauen dich an. Es ist dunkel, und sie haben alle ein wenig Angst. Man sieht es an den Laternen.",
			{{"Haltet fest. Ich bin gleich zurück.", {{"Imke", "Das hat schon einmal jemand gesagt. … Aber dir glaube ich es."}}}, {"Ich habe auch Angst.", {{"Balz", "Gut. Ich hatte schon gedacht, ich sei der Einzige."}, {"Vreni", "Angst haben kann man auch zu fünfzigst. Es verteilt sich."}}},
			{"Singt etwas. Egal was.", {{"Harun", "Etwas Langes. Dann vergeht die Zeit. Das ist jetzt ausnahmsweise erwünscht."}, {"", "Jemand fängt an. Es ist ein Lied über Suppe. Nach der zweiten Zeile singen alle mit."}}}},
			{{"Yuna", "Geh jetzt. Und denk daran: Du nähst nicht Licht an Dunkel. Du legst uns dazwischen."}}, "vorrat:3"},
		{"5.saum", "siegelstein", {{"Yuna", {.6f, 0}, 0}, {"Fenja", {.2f, 1.7f}, -.5f}, {"Mira", {.2f, -1.7f}, .5f}},
			{{"Yuna", "Fühl einmal. Nein, nicht hinsehen. Fühlen. In der Mitte ist es fest. Und hier, am Rand?"}, {"Fenja", "Es ist weich. Es löst sich auf."}, {"Yuna", "Ein Tuch ohne Saum hält einen Winter. Dann zieht jemand an einem Faden, und das war es."},
			{"Mira", "Ich war im Westen mit der Post. Im Nebelwald und an der Küste. Dort steht noch jemand. Fünf stehen dort. Ganz aussen, wo die Karte aufhört."}, {"Yuna", "Natürlich. Als das Tuch riss, ist jemand an den Rand gegangen und hat ihn festgehalten. Mit dem, was er gerade hatte. Einem Strick. Einem Haus. Einem Licht. Einer Glocke. Einem Wald."},
			{"Fenja", "Und seither halten sie. Und werden immer grösser davon."}, {"Yuna", "Ja. Aber ein Saum entsteht nicht, weil einer festhält. Man schlägt den Rand um und näht ihn. Dafür müssen sie loslassen. Alle fünf. Sie werden es nicht freiwillig tun."}},
			"rand", "Mira hat die Namen schon auf Umschläge geschrieben. Sie hält dir den Stift hin. Was kommt hinein?",
			{{"«Danke. Ihr könnt loslassen.»", {{"Mira", "Fünfmal dasselbe. Aber von Hand. Gut. Ich bringe ihnen das, sobald sie Hände frei haben."}}}, {"«Es ist Suppe da.»", {{"Fenja", "Das stimmt sogar. Es sind noch zwanzig Teller übrig."}, {"Mira", "Das ist der erste Brief seit Wochen, bei dem ich weiss, dass er ankommt."}}},
			{"Nichts. Ich sage es ihnen selbst.", {{"Yuna", "Das dauert länger."}, {"Mira", "Es kommt auch weiter."}}}},
			{{"Yuna", "Fang beim Säumer an. Er heisst ja schon so."}}, "garn:3"},
		{"5.naht", "rahmen", {{"Yuna", {1.5f, .9f}, .3f}, {"Fenja", {1.2f, 2.3f}, -.4f}, {"Aurel", {1.7f, -.9f}, .1f}, {"Mira", {1.3f, -2.3f}, .5f}, {"Nilo", {3.2f, 1.6f}, 2.8f}, {"Olin", {2.2f, 3.2f}, -2.2f}, {"Lerua", {2.4f, -3.1f}, 2.3f}},
			{{"Yuna", "Der Saum liegt. Zwölf Schellen, ein Fenster, eine Motte, eine Glocke, ein Zweig. Ich habe jeden Stich gefühlt. Fenja sagt, er sei krumm."}, {"Fenja", "Er ist sehr krumm. Ich würde nichts daran ändern."},
			{"Nilo", "Wer war eigentlich der Böse?"}, {"Mira", "Ich glaube, es gab keinen. Es hatten nur alle sehr lange niemanden, der ihnen sagt, dass es vorbei ist."}, {"Nilo", "Das ist aber eine lange Geschichte für keinen Bösen."}, {"Olin", "Bei uns gab es nie einen. Es gab auch nie eine Geschichte. So herum ist es besser."},
			{"Yuna", "Geheftet mit der Saite eines Wals, angezeichnet mit einem Stück Mond, gestochen mit einer Nadel, die singt. Wenn das nicht hält, dann hält nichts.", "szene.1.gerippe,szene.2.glutzahn,szene.4.mond"},
			{"Yuna", "Es fehlt ein einziger Stich. Oben, in der Mitte, wo das Nadelöhr war. Darüber ist Licht, darunter ist Dunkel, und dazwischen sind wir."}, {"Aurel", "Und der Knopf. Falls. Ich habe ihn dabei. Er lag gerade herum."}, {"", "Der Knopf liegt auf einem Karren. Vier Männer haben ihn heraufgezogen."},
			{"Yuna", "Ganz zu, dann ist es still, und es hält für immer. Oder ein Knopfloch. Dann können die beiden einmal am Tag herein, auf einen Augenblick. Aber dann braucht es jemanden, der den Knopf hält. Jeden Tag."}},
			"naht", "Die Nadel liegt in deiner Hand. Sie ist nicht mehr schwer.",
			{{"Ganz zunähen. Sie sollen ruhen, und wir auch.", {{"", "Du setzt den Stich. Der Faden läuft durch, und dann ist er zu Ende, genau dort, wo er zu Ende sein muss."}, {"", "Am Himmel steht eine feine rote Naht. Wer sie nicht kennt, hält sie für eine Wolke am Abend."}, {"Yuna", "Fertig. … Ich habe das Wort noch nie gesagt und gemeint."},
				{"", "Zwei Stimmen, sehr nah und sehr leise: «Und das Geschirr?» – «Ist gemacht.»"}}},
			{"Ein Knopfloch. Ich halte den Knopf.", {{"Aurel", "Hm. Gut. … Er passt. Ich habe natürlich vorher gemessen."}, {"", "Du legst die Schlinge um den Knopf und öffnest sie, nur einen Fingerbreit. Von oben fällt Licht, von unten steigt Dunkel, und auf dem Dorfplatz treffen sie sich und tun niemandem etwas."},
				{"Fenja", "Da stehen zwei. Dort, am Brunnen. Sie … sie waschen ab."}, {"Yuna", "Das hat aber auch gedauert."}, {"", "Dann machst du den Knopf wieder zu. Morgen um dieselbe Zeit. Dreiundvierzig Hüter hatte das Tal. Du bist der vierundvierzigste, und du darfst abends heim."}}}},
			{{"Mira", "Ich habe Post. Neun Briefe. Alle aus Orten, die morgen auch noch da sind."}, {"Nilo", "Und was machen wir jetzt?"}, {"Yuna", "Jetzt, Nilo? Jetzt gibt es Suppe. Und danach schauen wir nach, was der Wind macht."}}, "garn:5"}});

	p.words.insert(p.words.end(), {
		// Finsternis
		{"Berta", "szene.5.laternen,!boss.eclipse.siege", "Die Ziegen haben sich hingelegt. Mittags. Eine schaut mich an, als wäre ich schuld. Mach schnell, ich halte den Blick nicht aus.", 5},
		{"Lucan", "szene.5.laternen,!boss.eclipse.siege", "Ich habe ausgerechnet, wann es wieder hell wird. Das Ergebnis ist kein Zeitpunkt. Es ist ein Name. Deiner.", 5},
		{"Vesna", "szene.5.laternen,!boss.eclipse.siege", "Ich bin zum ersten Mal oben, und es ist dunkel. Ich fühle mich ganz daheim. Ich habe allen gezeigt, wie man eine Laterne hält, ohne sie zu erwürgen.", 5},
		{"Berta", "boss.eclipse.siege", "Hell! Die Ziegen sind aufgestanden, als wäre nichts gewesen. Sie haben dir nicht gedankt. Ich schon. Hier. Käse.", 5},
		{"Oda", "boss.eclipse.siege,wahl.halt=1", "«Ich bin gleich zurück», hast du gesagt, und dann warst du es. Weisst du, wie selten das ist? Ich erzähle es schon weiter.", 5},
		{"Oda", "boss.eclipse.siege,wahl.halt=2", "Du hast gesagt, du hast Angst. Darauf haben es siebzig Leute auch gesagt. Danach war es wie ein Fest, nur mit Zittern.", 5},
		{"Oda", "boss.eclipse.siege,wahl.halt=3", "Das Suppenlied! Neunundzwanzig Strophen. Ab der zwölften haben wir sie erfunden. In der letzten kommst du vor. Du bist die Petersilie.", 5},
		{"Fenja", "boss.riss.siege", "Man sieht den Flicken von hier unten. Wenn die Sonne schräg steht. Er ist ein bisschen dunkler als der Rest. Das ist unser Tal, von der Rückseite.", 5},
		{"Yuna", "boss.eclipse.siege,!boss.riss.siege", "Er ist kein Tier, und er ist nicht böse. Er ist die Stelle, an der niemand hält. Schlag nicht nach ihm. Man schlägt ja auch keinen Knopf an. Man näht.", 5},
		{"Kasimir", "boss.riss.siege", "Neue Seite. Ich habe eine Stunde lang überlegt, was ich hinschreibe. Dann habe ich geschrieben: «Es hält.» Der Rest steht ja am Himmel.", 5},
		// Saum
		{"Walburg", "szene.5.saum,!boss.saeumer.siege", "Ein Maultier ohne Säumer steht bei uns im Stall. Schon immer. Es frisst wenig und schaut zur Tür. Wir haben nie gefragt, wem es gehört.", 5},
		{"Eskil", "boss.saeumer.siege,szene.5.saum", "Jemand ist in der Nacht durchs Dorf gegangen, sehr langsam, mit einem Maultier am Strick. Ich habe zweimal gepfiffen. Er hat zurückgepfiffen.", 5},
		{"Ansgar", "szene.5.saum,!boss.heimweh.siege", "Mira hat mir erzählt, dass fünf den Rand halten. Und eines davon hat Fenster. … Klopf dreimal. Beim zweiten Mal war Marga meistens noch in der Küche.", 5},
		{"Ansgar", "boss.heimweh.siege,szene.5.saum", "Ich habe die Glocke heute neunmal geläutet und bin danach hineingegangen. In das neunte. Es roch nach ihr. Es hat hinter mir ganz leise die Tür zugemacht.", 5},
		{"Liv", "szene.5.saum,!boss.velune.siege", "Die grosse Motte ist nicht böse. Sie macht nur alle Lichter aus, damit keines allein ausgehen muss. Das hat mir ein Frosch erklärt.", 5},
		{"Thede", "boss.velune.siege,szene.5.saum", "Drüben im Norden blinkt wieder einer. Der alte Leuchtturm! Ich habe zurückgeblinkt. Jetzt reden wir die ganze Nacht, und keiner von uns kann aufhören.", 5},
		{"Almuth", "szene.5.saum,!boss.ormund.siege", "Wenn du ihn siehst: Sag ihm, das Mädchen mit dem Seil hat neun Enkel. Und dass alle hinausgekommen sind. Auch die Katze. Die Katze hat ihm sicher Sorgen gemacht.", 5},
		{"Almuth", "boss.ormund.siege", "Es ist still unter dem Sand. Ich bin heute Nacht aufgewacht davon. Dann habe ich das Fenster aufgemacht und selbst einmal geläutet. Für ihn. Er soll wissen, dass es jemand kann.", 5},
		{"Maike", "szene.5.saum,!boss.eldorn.siege", "Er weiss nicht, dass unter ihm alles nachgewachsen ist. Nimm ihm ein Blatt mit. Ein frisches. Zeig es ihm ganz am Schluss.", 5},
		{"Maike", "boss.eldorn.siege,szene.5.saum", "Auf der Lichtung ist Frühling. Nur dort. Drei Schritte weiter ist Herbst, und niemand streitet.", 5},
		{"Mira", "boss.eldorn.siege,wahl.rand=1", "Ich habe die fünf Umschläge abgegeben. «Danke. Ihr könnt loslassen.» Der Säumer hat ihn dem Maultier vorgelesen.", 5},
		{"Mira", "boss.eldorn.siege,wahl.rand=2", "Vier sind zur Suppe gekommen. Das Haus passte nicht durch die Gasse. Wir haben ihm einen Teller hinausgestellt.", 5},
		{"Mira", "boss.eldorn.siege,wahl.rand=3", "Du hast es ihnen selbst gesagt. Allen fünfen. Ich habe leere Umschläge dabeigehabt, nur für den Fall. Ich schicke sie jetzt mir.", 5},
		// Danach
		{"Yuna", "szene.5.naht,wahl.naht=1", "Am Abend sieht man sie am besten, die Naht. Fenja sieht sie, meine ich. Sie erzählt sie mir. Heute war sie rosa, mit einem Zipfel.", 5},
		{"Yuna", "szene.5.naht,wahl.naht=2", "Sie waren wieder da, heute Mittag. Sunna redet zu viel, und Toras trocknet ab, ohne hinzusehen. Ich habe drei Tassen hingestellt. Es fühlt sich an, als hätte ich nie etwas anderes getan.", 5},
		{"Aurel", "szene.5.naht,wahl.naht=1", "Der Knopf? Der ist jetzt ein Tisch. Vier Löcher, da stellt man die Becher hinein. Sag nichts. Er ist sehr praktisch.", 5},
		{"Aurel", "szene.5.naht,wahl.naht=2", "Jeden Mittag geht er auf und zu. Es knarrt ein wenig. Ich könnte ihn ölen. Aber dann hört man ja nicht mehr, dass jemand kommt.", 5},
		{"Nilo", "szene.5.naht,wahl.naht=1", "Fenjas Stecknadel ist wieder da! Sie lag heute früh auf dem Dorfplatz. Sie war ganz warm. Und mein Apfel auch. Angebissen!", 5},
		{"Nilo", "szene.5.naht,wahl.naht=2", "Toras hat mir gezeigt, wie man Schatten faltet. Man kann einen Hasen machen, der bleibt! Und Sunna sagt, ich darf beim Knopf helfen, wenn ich gross bin. Also bald.", 5},
		{"Runa", "szene.5.naht,wahl.baum=1", "Es hat getaut. «Wir sind noch da», hat der Baum gesagt, mit deiner Stimme. Und dann hat das ganze Dorf geantwortet. Ich musste nichts aufhängen. Es war ja Frühling.", 5},
		{"Runa", "szene.5.naht,wahl.baum=2", "Es hat getaut. «Platz zehn ist noch frei», rief der Baum. Und Oda hat von der Bank herübergerufen: Nein, da sitze ich!", 5},
		{"Runa", "szene.5.naht,wahl.baum=3", "Es hat getaut. Dein Atemzug kam ganz am Schluss. Niemand hat gesprochen. Dann hat Einar ausgeatmet, und dann alle.", 5}});
}
} // namespace aether
