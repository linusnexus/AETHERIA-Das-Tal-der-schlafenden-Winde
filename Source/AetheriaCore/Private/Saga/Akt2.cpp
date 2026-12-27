// Akt II: Die losen Flicken. In Aschbrunn entsteht eine Nadel, in Stundenbrunn liegt eine gesparte Nacht.
#include "Daten.h"

namespace aether {
void sagaAkt2(SagaPages& p) {
	p.steps.insert(p.steps.end(), {
		{"2.asche", 2, "Das warme Dorf", "Yuna sagt, eine Nadel für so ein Loch macht man nicht im Tal. In Aschbrunn schlägt einer Tag und Nacht auf Eisen. Frag dort, für wen.", "dorf.asche", "szene.2.asche", "Der Wegweiser am Dorfplatz hat einen neuen Arm. Er ist immer ein wenig warm."},
		{"2.schlacke", 2, "Was im Glutsee kreist", "Unter der Kruste am Glutsee zieht Morr seine Bahnen. Es sind die Gäste einer Hochzeit, sagt Imke. Alle zusammen, weil keiner allein sein wollte.", "schlacke", "boss.schlacke.siege", "Eine Platte aus Schlacke hängt im Tuch, aussen schwarz. Innen glimmt es, wenn es im Dorf still ist."},
		{"2.aschenbraut", 2, "Hundert Gedecke", "In der verbrannten Kapelle wartet eine Braut. Sie ist sehr geduldig. Alle anderen sind schon Asche.", "aschenbraut", "boss.aschenbraut.siege", "Ein Stück Schleier liegt über dem Tuch. Marthe hat den Saum erkannt und nichts gesagt."},
		{"2.vharok", 2, "Der Ring, der nie passte", "Im Krater schmiedet Vharok seit jener Nacht an einem Ring. Sag ihm, dass niemand mehr wartet. Er wird es nicht gern hören.", "vharok", "boss.vharok.siege", "Ein kleiner Ring aus Weissglut ist im Tuch eingenäht. Er passt genau um das Loch."},
		{"2.nadel", 2, "Eine Nadel für den Himmel", "Vharok hat dir eine Nadel gegeben, so lang wie ein Arm. Bring sie nach Aschbrunn. Brenna will sie sehen, und Imke hat ein Recht darauf.", "dorf.asche", "szene.2.nadel", "Neben dem Rahmen steckt eine Nadel im Balken, lang wie ein Arm. Fenja darf sie nicht anfassen und tut es täglich."},
		{"2.uhr", 2, "Drei Tropfen zurück", "Zum Nähen braucht es Zeit, mehr als ein Tag hat. In Stundenbrunn stellt Harun jeden Abend die Wasseruhr zurück. Er weiss, wo die Zeit hinkommt.", "dorf.uhr", "szene.2.uhr", "Der Wegweiser hat einen Arm nach Stundenbrunn. Darauf steht keine Strecke, sondern eine Uhrzeit."},
		{"2.zeigerstich", 2, "Ein sehr langes halb vier", "Auf der grossen Sonnenuhr ist es seit sechzig Jahren halb vier. Etwas mit acht Beinen achtet darauf, dass es so bleibt.", "zeigerstich", "boss.zeigerstich.siege", "Ein Zeiger aus Bronze steckt im Tuch. Sein Schatten wandert richtig, auch wenn die Sonne es nicht tut."},
		{"2.sandmann", 2, "Nur kurz hingelegt", "In der Oase schlafen Kasims Leute seit Jahren im Schatten. Der Sandmann deckt sie jeden Abend zu. Geh nachts hin und setz dich nicht.", "sandmann", "boss.sandmann.siege", "Ein Flicken aus Mondblau hängt im Tuch. Wer lange hinsieht, gähnt. Nilo hat es bei allen ausprobiert."},
		{"2.orun", 2, "Bitte warten", "Im Stundentempel hält Orun eine Nacht zurück, Körnchen für Körnchen. Er hat sie für jemanden gespart, der nie gekommen ist.", "orun", "boss.orun.siege", "Eine kleine Sanduhr steht auf dem Rahmen. Oben liegt blauer Sand. Er fällt erst, wenn man es ihm sagt."},
		{"2.nacht", 2, "Nadel, Nacht und kein Faden", "Du hast eine Nadel und eine ganze Nacht. Yuna wartet am Rahmen. Sie hat angefangen, den Faden auszurechnen, und wieder aufgehört.", "rahmen", "szene.2.nacht", "Am Rahmen hängen drei leere Spulen. Auf den Zetteln steht: Gold, Violett, Leinen."}});

	p.scenes.insert(p.scenes.end(), {
		{"2.asche", "dorf.asche", {{"Imke", {0, 0}, 0}, {"Brenna", {-.4f, 1.8f}, -.5f}, {"Gerwin", {-.4f, -1.8f}, .5f}, {"Lini", {.8f, 1.3f}, -1.1f}},
			{{"Lini", "Zieh die Schuhe aus! Der Boden ist warm. Unten kocht jemand."}, {"Brenna", "Unten schlägt jemand. Tag und Nacht, und immer knapp neben meinem Takt. Du suchst einen Schmied? Er nimmt keine Aufträge."},
			{"Gerwin", "Ich lege ihm Brot hin. Am nächsten Tag ist es Kohle. Aber es fehlt immer ein Bissen."}, {"Imke", "Er hat einen Auftrag. Er hat ihn nur nie abgegeben. Vor Jahren war hier Hochzeit. Hundert Gäste, hundert Teller. Ich habe die Tücher gefaltet."},
			{"Imke", "Am Morgen passte der Ring nicht. Vharok sagte: «Ich bin gleich zurück.» Dann wurde es dunkel, und in der Kapelle fiel eine Kerze um."}, {"Gerwin", "Die Gäste liefen zum See. Der war da schon keiner mehr."},
			{"Imke", "Die Braut sagte: «Wir warten.» Sie wartet noch. Er schmiedet noch. Und keiner von beiden weiss, dass der andere nicht aufgehört hat."}, {"Brenna", "Ich höre das zum ersten Mal, Imke. Ich wohne seit neununddreissig Jahren hier."}, {"Imke", "Es hat nie jemand gefragt. Ihr habt nur immer so leise geredet, wenn ich kam."}},
			"braut", "Einer muss es ihr sagen und einer ihm. Was würdest du sagen?",
			{{"Die Wahrheit. Er ist nie losgekommen.", {{"Imke", "Ja. Sie wird sehr zornig sein. Und dann hoffentlich sehr müde."}, {"Gerwin", "Beides darf sie."}}},
			{"Dass er sie die ganze Zeit geliebt hat.", {{"Imke", "Das wusste sie. Das war nie die Frage. Die Frage war, ob er noch kommt."}, {"Lini", "Kommt er denn?"}}},
			{"Dass die Gäste jetzt heimgehen dürfen.", {{"Imke", "Oh. An die hat sie sicher gedacht. Sie war so erzogen."}, {"Brenna", "Hundert Leute, die nur noch aus Anstand sitzen. Das kenne ich von anderen Hochzeiten."}}}},
			{{"Brenna", "Fang beim See an, bei Morr. Dann die Kapelle. Der Krater ist zuletzt dran, er lässt niemanden hinein, solange die beiden wach sind."}, {"Gerwin", "Nimm ihm ein Brot mit. Nicht, dass es hilft."}}, "vorrat:2"},
		{"2.nadel", "dorf.asche", {{"Imke", {0, 0}, 0}, {"Brenna", {-.4f, 1.8f}, -.5f}, {"Fenno", {-.4f, -1.8f}, .5f}, {"Marthe", {.8f, -1.4f}, 1.1f}},
			{{"", "Es ist still in Aschbrunn. Man merkt erst jetzt, dass vorher alle ein wenig lauter gesprochen haben."}, {"Brenna", "Zeig her. … Kein Grat. Kein Hammerschlag zu viel. Und das Öhr ist rund. Weisst du, wie schwer rund ist?"},
			{"Marthe", "Damit näht man kein Tuch. Damit näht man Wetter."}, {"Imke", "Er hat nach ihr gefragt, nicht wahr? Du musst nichts sagen. Ich habe heute zum ersten Mal für einen gedeckt, und der eine war ich, und es ging."},
			{"Fenno", "Und was ist mit den Ringen? Unten im Krater liegen Tausende! Der grösste geht um das ganze Dorf. Darf ich … kann man die kehren?"}, {"Brenna", "Man kann sie schmelzen, Bub. Ich brauche Eisen für elf Jahre. Aber einen sollten wir behalten."}},
			"ring", "Der allererste liegt obenauf. Er passt nicht. Was machen wir damit?",
			{{"Legt ihn in die Kapelle, auf ihren Teller.", {{"Imke", "Ja. Neben das Besteck. Er war ja pünktlich gemeint."}, {"Marthe", "Ich lege ein weisses Tuch darunter. Ich habe noch eines. Ich hatte immer noch eines."}}},
			{"Hängt ihn an den Brunnen, als Griff.", {{"Fenno", "Grossmutter Almut wird ihn vermessen."}, {"Imke", "Etwas, das man jeden Tag in die Hand nimmt. Das hätte beiden gefallen."}}},
			{"Schmelzt ihn ein. Er hat genug gewartet.", {{"Brenna", "Ich mache einen Nagel daraus. Einen einzigen. Der hält dann irgendwo etwas zusammen, und niemand weiss es."}, {"Imke", "Ich weiss es. Das genügt."}}}},
			{{"Brenna", "Bring die Nadel deiner Weberin. Und sag ihr, sie soll einen Fingerhut nehmen. Einen Eimer, meine ich."}, {"Marthe", "Wer näht, braucht Zeit. In Stundenbrunn, sagen die Säumer, wird welche beiseitegelegt."}}, "ziegel:4"},
		{"2.uhr", "dorf.uhr", {{"Harun", {0, 0}, 0}, {"Orsina", {-.4f, 1.8f}, -.5f}, {"Mino", {.8f, -1.3f}, 1.1f}, {"Kasim", {-.5f, -2.1f}, .6f}},
			{{"Orsina", "Drei Tropfen. Jeden Abend! Ich habe diese Uhr geeicht, und er stellt sie zurück, als wäre sie ein Suppentopf."}, {"Harun", "Die Uhr geht richtig, Kind. Die Wüste bleibt zurück. Irgendwo dort draussen legt jemand jeden Tag drei Tropfen Zeit auf die Seite."},
			{"Mino", "Das ist wie bei meinen Datteln. Ich lege jeden Tag eine zurück. Dann habe ich viele und bin hungrig."}, {"Harun", "Rechne, Orsina. Drei Tropfen am Tag, all die Jahre."}, {"Orsina", "Das macht … das ist … Das ist eine Nacht. Von der Dämmerung bis zum ersten Licht. Ziemlich genau."},
			{"Harun", "Seit dem Schnitt geht jeder Flicken nach seiner eigenen Uhr. In Winterruh zählt man neunzig Winter, hier sechzig Jahre, bei euch im Tal über hundert. Alle haben richtig gezählt."},
			{"Kasim", "Dann hört gut zu. In der Oase schlafen meine Leute. Sie haben sich nur kurz hingelegt. Ich stand Wache, und seither stehe ich."}, {"Orsina", "Und die Sonnenuhr hängt auf halb vier fest, weil um halb vier das Licht ausging. Alles hier hat sich an etwas festgehalten. Nur die Zeit nicht. Die hat jemand eingesteckt."}},
			"wache", "Kasim steht jeden Abend am Tor und zählt bis zwölf. Magst du ihm etwas sagen?",
			{{"Setz dich. Heute stehe ich.", {{"Kasim", "… Ich weiss gar nicht, wie man das macht. Welches Bein zuerst?"}, {"Mino", "Beide. Man lässt sich fallen. Ich zeige es dir."}}},
			{"Wie heissen sie? Alle elf.", {{"Kasim", "Tarik. Yara. Der alte Bahir. Nadim, der schnarcht. … Ich habe die Namen lange nicht laut gesagt. Sie sind noch alle da."}, {"Harun", "Wasser vergisst auch nichts. Es kommt nur nicht dazu, etwas zu sagen."}}},
			{"Ich hole sie. Zähl weiter.", {{"Kasim", "Eins. … Ich fange heute mit dir an."}, {"Orsina", "Er hat noch nie mit jemand anderem angefangen."}}}},
			{{"Harun", "Erst die Sonnenuhr und die Oase, dann der Tempel. Über dem Tor steht «Bitte warten». Nuria sagt, ihre Mutter hat es getan. Tu es nicht."}, {"Mino", "Wenn du die Nacht findest, darf ich ein Korn davon haben? Nur eines. Für meine Uhr."}}, "lichtsplitter:3"},
		{"2.nacht", "rahmen", {{"Yuna", {1.5f, .9f}, .3f}, {"Fenja", {1.2f, 2.3f}, -.4f}, {"Nilo", {1.7f, -.9f}, .1f}, {"Mira", {1.3f, -2.3f}, .5f}},
			{{"Yuna", "Eine Nadel, die man zu zweit tragen muss. Und eine Nacht im Glas. In meiner Jugend war die Aussteuer kleiner."}, {"Nilo", "Darf ich sie umdrehen? Nur ganz kurz? Dann wäre es jetzt dunkel!"}, {"Yuna", "Nein, Nilo. Es gibt nur eine."},
			{"Yuna", "«Gebt mir nur eine Nacht.» Das hat Ylva gesagt, bevor sie schnitt. Du hast es gehört, dort am Siegelstein. Sie hatte keine. Jetzt liegt eine auf meinem Balken, und sie ist hundert Jahre zu spät."}, {"Fenja", "Ist zu spät denn schlimm, wenn das Loch noch da ist?"},
			{"Yuna", "… Nein. Eigentlich nicht. Ein Loch hat Geduld. Aber jetzt kommt das Schwierige. Der Faden."}, {"Yuna", "Der erste Faden hatte drei Stränge. Gold von Sunna, Violett von Toras, Leinen von Ylva. Leinen habe ich. Die beiden anderen sind mit ihnen verschwunden."},
			{"Mira", "Lucan hat mir von einem Gewitter geschrieben, das seit über hundert Jahren im Kreis zieht. Darin ruft eine Botin Namen auf. Sie sucht eine Ylva."}, {"Fenja", "Dann hat Sunna ihr geschrieben. Und der Brief ist noch unterwegs!"}},
			"nacht", "Die Nacht steht im Glas auf dem Rahmen. Jeder kann sie sehen. Was soll mit ihr geschehen, bis wir sie brauchen?",
			{{"Schliess sie weg, Yuna.", {{"Yuna", "In die Truhe, unter die Winterdecken. Dort hat noch nie jemand etwas gefunden, ich auch nicht."}}},
			{"Lass sie stehen. Alle sollen darauf achten.", {{"Yuna", "Eine Nacht für alle. Gut. Dann schreibt Aurel ein Schild: Bitte nicht wenden."}, {"Nilo", "Ich passe auf! Ich schlafe daneben! Ich blinzle nicht einmal!"}}},
			{"Gib Nilo ein Korn davon.", {{"Yuna", "Ein Korn. Das sind … zwei Minuten Schlaf."}, {"Nilo", "Ich hebe es auf! Für wenn ich einmal müde bin. Also nie!"}, {"", "Er schläft auf der Stelle ein, im Stehen. Es dauert genau zwei Minuten."}}}},
			{{"Yuna", "Für den Himmel brauchen wir Mut und für die Tiefe Kasimir. Und das Leinen … das zeige ich dir in der Weberei. Bitte allein."}, {"Fenja", "Sie sagt sonst nie «allein»."}}, "garn:3"}});

	p.words.insert(p.words.end(), {
		// Aschbrunn
		{"Lini", "szene.2.asche,wahl.braut=2", "Du hast gesagt, er hat sie lieb. Dann soll er doch hingehen! Es sind nur zwölf Minuten. Ich bin es mit Fenno abgelaufen.", 2},
		{"Imke", "boss.aschenbraut.siege,wahl.braut=1", "Du hast es ihr gesagt, wie es war. Die Kerzen sind alle auf einmal ausgegangen. Sie hat gelacht, habe ich gehört. Oder war das der Wind? Nein. Sie hatte so ein Lachen.", 2},
		{"Imke", "boss.aschenbraut.siege,wahl.braut=2", "Sie hat gefragt, ob er noch kommt. Und du hast geschwiegen. Das war die richtige Antwort. Es gab keine schönere.", 2},
		{"Imke", "boss.aschenbraut.siege,wahl.braut=3", "Die Gäste sind gegangen. Die Stühle standen heute alle ordentlich am Tisch. Hundert Stühle! Wer erzogen ist, bleibt es.", 2},
		{"Gerwin", "boss.vharok.siege,szene.2.nadel", "Das letzte Brot war ganz aufgegessen. Bis auf die Rinde. Er mag also keine Rinde. Da bringe ich ihm jahrelang Brot, und er sagt nichts.", 2},
		{"Imke", "szene.2.nadel,wahl.ring=1", "Der Ring liegt auf ihrem Teller. Ich staube ihn ab, jeden Sonntag. Dann setze ich mich auf Platz siebzehn. Das war meiner.", 2},
		{"Almut", "szene.2.nadel,wahl.ring=2", "Ein Griff aus Kratergold am Eimer. Der Brunnen ist seither um eine Kerbe kühler. Ich habe dreimal gemessen. Ich messe morgen noch einmal.", 2},
		{"Brenna", "szene.2.nadel,wahl.ring=3", "Der Nagel ist geschlagen. Ich sage nicht, wo. Aber lehn dich ruhig an im Dorf. Irgendwo hält es besonders gut.", 2},
		{"Fenno", "szene.2.nadel", "Ich kehre jetzt Ringe. Siebenhundertzwölf bis heute. Brenna macht Pfannen daraus. In jeder brennt nichts mehr an.", 2},
		// Tal: Nadel und Hochzeit
		{"Corvin", "szene.2.asche,!boss.vharok.siege", "Tausende Ringe, und keiner passt. Beim Stein ist es umgekehrt: Man schlägt weg, bis er stimmt. Wer nur dazutut, wird nie fertig.", 2},
		{"Hanne", "szene.2.asche,!boss.aschenbraut.siege", "Eine Braut, die seit damals wartet. Ich habe einmal eine Stunde gewartet und dann den Kuchen allein gegessen. Den ganzen. Es hat geholfen.", 2},
		{"Rurik", "szene.2.asche,!boss.schlacke.siege", "Asche ist guter Boden. Schlacke nicht. In der Schlacke ist noch jemand. Meine Pilze machen darum einen Bogen, und die sind sonst nicht heikel.", 2},
		{"Imke", "boss.schlacke.siege", "Der See ist zu. Eine Haut wie auf Milch. Gestern sind zwölf Leute darübergegangen, nebeneinander, und haben sich an den Händen gehalten. Ich habe gezählt, bis keiner mehr da war.", 2},
		{"Hanne", "boss.aschenbraut.siege", "Ich habe ihren Schleier gewaschen, das Stück, das übrig ist. Er war gar nicht grau. Er war nur sehr lange nicht gewaschen.", 2},
		{"Nilo", "szene.2.nadel", "Die Nadel ist grösser als ich! Fenja sagt, wenn man sich damit sticht, muss man ein Jahr schlafen. Dann stech ich mich im Winter.", 2},
		{"Aurel", "szene.2.nadel", "Die steckt jetzt im Balken, eine Handbreit tief. In Eiche. Ich habe sie nur angelehnt.", 2},
		// Stundenbrunn
		{"Mino", "szene.2.uhr,wahl.wache=1", "Onkel Kasim hat sich hingesetzt! Er ist aber dreimal wieder aufgestanden, um nachzusehen, ob er noch steht.", 2},
		{"Kasim", "szene.2.uhr,wahl.wache=2,!boss.sandmann.siege", "Tarik, Yara, Bahir, Nadim. Ich sage sie jetzt jeden Abend. Mino zählt mit. Er findet, elf Namen sind besser als bis zwölf zählen.", 2},
		{"Kasim", "boss.sandmann.siege,wahl.wache=3", "Eins. Zwei. Drei. Vier. … Fünf, sechs, sieben sind heute früh gekommen, sie wollten noch frühstücken. Du hast gesagt: Zähl weiter. Ich zähle.", 2},
		{"Kasim", "boss.sandmann.siege,!wahl.wache=3", "Einer kam an und fragte, warum ich stehe. Ich hatte keine Antwort. Da habe ich mich hingesetzt. Es geht. Man muss nur beide Beine nehmen.", 2},
		{"Harun", "boss.orun.siege", "Die ganze Nacht ist fort, und doch fehlt nichts. Sie war ja nie unsere. Wir haben sie nur für jemanden gehütet. Wie Wasser.", 2},
		{"Nuria", "boss.orun.siege", "Meine Mutter hat am Tempel gewartet, bis man sie hereinbittet. Heute bin ich hineingegangen. Auf der Bank lag ihr Schal. Noch warm, bilde ich mir ein.", 2},
		// Tal: Zeit
		{"Lucan", "szene.2.uhr,!boss.orun.siege", "Jeder Flicken hat seine eigene Zeit? Das erklärt meine Tafeln! Ich dachte jahrelang, ich könne nicht rechnen. Ich kann es nur nicht überall.", 2},
		{"Kilian", "szene.2.uhr,!boss.sandmann.siege", "Einer, der einen einschlafen lässt, sobald man sich hinsetzt? Und dagegen will man etwas tun? Ich frage nur. Wo genau ist diese Oase?", 2},
		{"Ragna", "szene.2.uhr,!boss.zeigerstich.siege", "Sechzig Jahre lang halb vier. Nie Feierabend, nie Mittag. Da würde ich auch stechen.", 2},
		{"Ragna", "boss.zeigerstich.siege", "Fünf nach halb vier! Hast du es gesehen? Ich habe Feierabend gemacht. Dann wusste ich nicht, was man da tut. Also habe ich weitergearbeitet. Aber freiwillig.", 2},
		{"Oda", "boss.sandmann.siege", "Ich bin auf einer Bank eingenickt und wieder aufgewacht, als wäre nichts. In meinem Alter ist das jedes Mal eine nette Überraschung.", 2},
		{"Vesna", "boss.orun.siege", "Eine ganze Nacht, sagst du, unbenutzt? Pass gut auf sie auf. Die meisten Nächte, die ich kenne, sind an den Ecken schon ganz abgewetzt.", 2},
		// Nacht auf dem Rahmen
		{"Yuna", "szene.2.nacht,wahl.nacht=1", "Die Nacht liegt in der Truhe. Seither schlafen die Winterdecken durch. Ich höre sie manchmal seufzen.", 2},
		{"Aurel", "szene.2.nacht,wahl.nacht=2", "Ich habe das Schild gemacht. «Bitte nicht wenden.» Seither kommen alle und fragen, was passiert, wenn man es wendet. Ohne Schild hätte es niemand bemerkt.", 2},
		{"Fenja", "szene.2.nacht,wahl.nacht=3", "Nilo trägt sein Korn in einer Nussschale. Er hat es gestern Bruno gezeigt. Bruno schläft noch.", 2}});
}
} // namespace aether
