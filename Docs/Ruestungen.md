# Die 21 Rüstungssätze

Jeder Satz hat vier Stücke (Kopf, Brust, Hände, Beine), einen eigenen Schattenriss und eine Idee aus seinem Gebiet oder Hüter. Namen, Farben und Regeltexte stehen in `Private/Armor.cpp`, gebaut wird in `Private/Wear/<Satz>.cpp` mit der Schmiede (`Private/Wear/Forge.h`), die Oberfläche liegt in `Web/bild/haut/ruestung.glsl`.

## Was die Seltenheit ändert

Zuerst der Umriss, dann die Schichten, zuletzt die Farbe. Kein Stück wird nur umgefärbt.

| Stufe | Sichtbar |
| --- | --- |
| Schlicht | Grundform aus rohem Stoff, Leder oder dunklem Blech. Flicken, einfache Riemen, keine Zierde |
| Solide | Saum, Nieten und Beschläge, die erste zweite Lage |
| Selten | Schulterstücke in voller Grösse, zweite Farbe, Zeichen des Gebiets als Relief |
| Kostbar | gravierte Lagen, Einlagen in der Farbe des Elements mit schwachem Schein |
| Sagenhaft | Edelmetall, das Wahrzeichen des Satzes in voller Pracht, ein Teil bewegt sich |
| Himmelsgewebt | Perlmutt und Fäden, durch die Licht läuft, das Wahrzeichen schwebt oder leuchtet am Rand |

Leuchten gibt es erst ab Kostbar und auf höchstens 5 % der Fläche. Zinnoberrot trägt nur der Faden im Urgewebe. Bei elf Sätzen bleibt das Gesicht frei, bei zehn ist es bedeckt.

## Die Sätze

Je Satz: Idee und Form, dann Stoff und Farben mit dem, was die Seltenheit verändert, dann die Wirkung bei zwei und vier Teilen.

### 1 Wanderleder (Lärchenfall, Stufe 1, Gesicht frei)
Idee und Form: Wer oft unterwegs ist, trägt, was er braucht. Filzhut mit einseitig hochgeschlagener Krempe, kurzer Schultermantel, Deckenrolle quer auf dem Rücken, Schaftstiefel mit umgeschlagenem Rand.
Stoff und Farben: Kastanienleder, Leinen, Salbeigrün, Messing. Mit der Seltenheit wachsen Mantel und Federbusch, dazu punzierte Lärchenzweige, ein zweiter Lederbesatz, Kompass am Gurt; himmelsgewebt fliegt ein Schweif aus Windfäden vom Hut.
Zwei Teile: Ausdauer erholt sich 15 % schneller. Vier Teile: Ein Ausweichen im letzten Augenblick schenkt dir 4 s lang freien Atem: Sprint, Klettern und Ausweichen kosten nichts.

### 2 Säumerkette (Valdoria, Stufe 8, Gesicht frei)
Idee und Form: Das Tragjoch der Säumer ist die Rüstung. Ein geschnitztes Joch ragt waagrecht über beide Schultern, daran Haken, Seilrolle und Maultierglocken; darunter ein langes Kettenhemd mit gezacktem Saum und Kettenhaube.
Stoff und Farben: graue Ringe, Nussholz, Sattelleder, Glockenmessing. Schlicht ist das Joch ein Knüppel mit Seil, später geschnitzt, beschlagen und mit Glockenreihe; himmelsgewebt hängen Lichtlaternen an den Enden.
Zwei Teile: 8 % mehr Schutz. Abgewehrte Hiebe schieben dich nicht mehr zurück. Vier Teile: Nach einer gelungenen Abwehr wirft das Joch ein Seil: Der Gegner wird herangezogen, dein nächster Hieb innert 3 s trifft 40 % härter.

### 3 Nebelloden (Nebelwald, Stufe 11, Gesicht frei)
Idee und Form: Ein Waldgeist, der sich als Mensch ausgibt. Hohe spitze Kapuze mit langem Zipfel, weiter Lodenumhang mit Fransen aus Moos und Bartflechte, Geweihzweige an den Schultern.
Stoff und Farben: Moosgrün, Nebelgrau, Bernstein, Filz und Hirschhorn. Die Zweige wachsen von der Knospe zum Geweih, darauf Pilze und kleine Laternen aus Bernstein; himmelsgewebt sickert Nebel aus dem Saum.
Zwei Teile: Gegner bemerken dich erst auf halbe Entfernung. Vier Teile: Ausweichen lässt ein Nebelbild zurück, das 2 s lang alle Blicke auf sich zieht. Hiebe aus dem Nebel treffen 25 % härter.

### 4 Steinplatte (Steinmahr, Stufe 14, Gesicht bedeckt)
Idee und Form: Trockenmauer zum Anziehen. Kein Hals, ein grosser Findling auf der linken Schulter, rechts drei Schieferlagen, die Brust aus gefügten Blöcken mit Eisenklammern.
Stoff und Farben: Schiefergrau, Eisen, Kupfer, dazu Moos in den Fugen. Klammern werden Kupfer, dann Gold; Adern im Stein füllen sich mit Metall und Licht, der Findling bricht auf und schwebt in Stücken.
Zwei Teile: 12 % mehr Schutz. Deine Haltung bricht seltener. Vier Teile: Wer 1 s fest steht, wird zu Fels: Der nächste Treffer macht nur halben Schaden und die Splitter verletzen alle ringsum. Danach 12 s Pause.

### 5 Tangpanzer (Versunkene Küste, Stufe 17, Gesicht bedeckt)
Idee und Form: Was die Ebbe liegen lässt. Stehende Fächer aus Jakobsmuscheln auf den Schultern, Helm aus Krebspanzer mit Stielaugen, Brust aus Napfschnecken, Schurz aus Tangstreifen.
Stoff und Farben: tiefes Türkis, Muschelrosa, Schaumweiss, feuchter Glanz. Die Fächer wachsen zu dreifachen Kämmen, dazu Perlen und Korallenäste; himmelsgewebt läuft ein Wellenmuster aus Licht über die Rippen.
Zwei Teile: Nässe schadet dir nicht. Im Wasser und im Regen machst du 10 % mehr Schaden. Vier Teile: Jeder fünfte Treffer ruft eine Welle, die Gegner fünf Meter weit schiebt und Flutschaden macht.

### 6 Falterseide (Velune, Stufe 18, Gesicht frei)
Idee und Form: Ein Nachtfalter in Ruhe. Riesige Halskrause aus Falterflaum, gefaltete Flügel als Umhang mit Augenflecken und gebuchtetem Saum, Fühler wie Farnwedel.
Stoff und Farben: Creme, Dämmerblau, Mondsilber, Flaum und Seide. Die Flügel werden länger und bekommen Fenster aus feiner Seide, die Augenflecken Silber und Glanz; himmelsgewebt schlagen sie langsam.
Zwei Teile: Fertigkeiten kosten 10 % weniger Glanz. Vier Teile: Im Dunkeln laden Treffer 30 % mehr Glanz. Beim Gleiten rieselt Staub, der Gegner unter dir 1.5 s blendet.

### 7 Grasläufer (Grasmeer, Stufe 21, Gesicht frei)
Idee und Form: Der Läufer, den man nur am Wogen des Grases erkennt. Regenumhang aus Stroh in Lagen, hohe Halme im Rücken nach hinten gekämmt, Kamm aus Rosshaar auf der Stirnbinde.
Stoff und Farben: Strohgold, Himmelblau, Weiss, gebundenes Gras und Bast. Mehr Lagen, höhere Halme mit Ähren, blaue Bänder; himmelsgewebt wehen die Halme auch ohne Wind.
Zwei Teile: Du läufst 6 % schneller. Vier Teile: Nach 3 s Sprint wird dein nächster Hieb zum Ansturm: 60 % mehr Schaden, und er reisst eine Schneise durch alles, was im Weg steht.

### 8 Dornenkleid (Dornenwald, Stufe 27, Gesicht frei)
Idee und Form: Eine Rose, die zurückschlägt. Dornenkranz mit Blüte, geschnürtes Mieder aus Rinde und Leder, Ranken mit grossen Dornen über Arme und Schultern, Rock aus Blütenblättern.
Stoff und Farben: Dunkelgrün, Rosenrosa, Pollengold. Knospen gehen mit der Seltenheit auf, Dornen werden länger und bekommen Goldspitzen; himmelsgewebt blüht die Schulterrose im Takt.
Zwei Teile: Wer dich trifft, bekommt 15 % des Schadens zurück. Vier Teile: Treffer setzen Dornen, höchstens fünf. Ein schwerer Hieb lässt sie aufblühen: 12 % Schaden je Dorn, und jede Blüte heilt dich ein wenig.

### 9 Nachtstahl (Nyxar, Stufe 31, Gesicht bedeckt)
Idee und Form: Die Rüstung eines Königs, der das Licht nicht verzieh. Schulterstücke wie aufrechte Sicheln, Hörnerkrone, eine Seite abgebrochen, zerfetzter Umhang, Ring als Kern in der Brust.
Stoff und Farben: Russschwarz mit kalten Schneiden, stumpfes Altgold, Violett nur im Kern. Die Sicheln wachsen und verdoppeln sich, der Ring öffnet sich; himmelsgewebt kreisen Splitter um ihn.
Zwei Teile: Schwere und geladene Hiebe treffen 10 % härter. Vier Teile: Bricht die Haltung eines Gegners, öffnet sich ein dunkler Ring um ihn: 4 s lang trifft darin jeder Hieb 20 % härter und gibt dir Leben zurück.

### 10 Gärtnerornat (Elysara, Stufe 32, Gesicht frei)
Idee und Form: Feierkleid derer, die den Himmel jäten. Spalierbogen mit Blüten hinter dem Haupt, langes Gewand mit Stola und weiten Ärmeln, Schurz mit Taschen voller Samen.
Stoff und Farben: Elfenbein, Himmelblau, Blattgrün, Gold. Der Bogen treibt aus: Holz, Knospen, Blüten, Früchte aus Licht; Stola und Saum bekommen Stickerei.
Zwei Teile: Heilung wirkt 15 % stärker. Vier Teile: Nach jeder Stärkung wächst ein Beet um dich: 6 s lang heilt es dich und deine Mitreisenden, seine Ranken halten Gegner fest.

### 11 Sonnenplatte (Aurelion, Stufe 34, Gesicht bedeckt)
Idee und Form: Der Drache des Sonnenrads als Harnisch. Strahlenrad hinter den Schultern, Flügelhelm, Lamellen wie Schwungfedern, langer weisser Umhang.
Stoff und Farben: Weissgold, Himmelblau, Russ in den Fugen. Aus dem halben Reif wird ein Rad mit Strahlen in zwei Kränzen, die Federn bekommen Goldkiele; sagenhaft dreht sich das Rad langsam.
Zwei Teile: 10 % mehr Schutz. Nach einer Abwehr heilst du ein wenig. Vier Teile: Jede Abwehr im richtigen Augenblick lädt das Rad hinter deinen Schultern. Beim dritten Mal bricht ein Strahl hervor, der alle vor dir trifft und 2 s blendet.

### 12 Scherbenkleid (Glasgrat, Stufe 39, Gesicht bedeckt)
Idee und Form: Skerrins Gefieder, neu verbleit. Schnabelmaske aus Glas, Brust wie ein Kirchenfenster, dünne Scherben schräg nach hinten wie Schwungfedern.
Stoff und Farben: klares Glas, Morgenrosa, Eisblau, dunkles Blei. Mehr und längere Scherben in feinerem Blei, Regenbogen an den Kanten; himmelsgewebt schweben die äussersten frei.
Zwei Teile: 8 % mehr Aussicht auf kritische Treffer. Vier Teile: Kritische Treffer lassen eine Scherbe in der Luft stehen, höchstens drei. Ein schwerer Hieb bricht sie, jede macht 35 % Schaden.

### 13 Firnpelz (Frostgipfel, Stufe 45, Gesicht frei)
Idee und Form: Ein Mensch, eingerollt in ein Tier, das nichts dagegen hatte. Mächtiger runder Pelzkragen über beide Schultern, geschlitzte Schneebrille auf der Stirn, Beinplatten mit Sechsecken.
Stoff und Farben: Schneeweiss, Gletscherblau, Hornlicht. Der Pelz wird dichter und bekommt eine zweite Lage, Knochenplatten werden geschnitzt; himmelsgewebt funkelt Reif in den Haarspitzen.
Zwei Teile: Kälte und Frost wirken nur halb so stark. Vier Teile: Wirst du getroffen, legt sich Reif um dich: 5 s lang 25 % weniger Schaden, und wer dich schlägt, wird langsam. Danach 15 s Pause.

### 14 Schlackenpanzer (Aschelande, Stufe 53, Gesicht bedeckt)
Idee und Form: Eine Schmiede auf zwei Beinen. Schultern wie Ambosse mit Horn, zwei Kamine auf dem Rücken, Helm mit Ofenrost, Schurz aus dickem Leder.
Stoff und Farben: Basalt, Glutorange, angelaufener Stahl. Risse in der Schlacke glühen erst ab Kostbar, die Kamine bekommen Kupferringe und Rauch; himmelsgewebt fliesst Glut wie Schrift durch die Platten.
Zwei Teile: Glut verbrennt dich nicht. 12 % mehr Glutschaden. Vier Teile: Jeder Treffer heizt die Esse. Nach zehn Treffern glüht sie 8 s lang: Deine Hiebe brennen nach und nichts bricht deine Haltung.

### 15 Stundenrobe (Wüste der Uhren, Stufe 60, Gesicht frei)
Idee und Form: Zeitmesser der Wüste. Rundes Zifferblatt als Kragenscheibe, Turban mit Zeigernadeln, enge Mitte wie eine Sanduhr, langes Gewand in A-Form mit Pendeln am Saum.
Stoff und Farben: Sandgold, Lapis, Elfenbein, feines Tuch und Messing. Stundenmarken, zweiter Zeigerkranz und Mondscheibe kommen dazu; ab Sagenhaft gehen die Zeiger.
Zwei Teile: Fertigkeiten sind 12 % schneller wieder bereit. Vier Teile: Fällst du unter ein Licht, dreht sich das Zifferblatt zurück: Du stehst, wo du vor 3 s standest, mit dem Leben von damals. Einmal in 90 s.

### 16 Sturmgefieder (Kaelis, Stufe 64, Gesicht frei)
Idee und Form: Reiterin des Donnerrochens. Zwei hohe gebogene Federrahmen am Rücken, Helmhaube mit nach hinten gestrichenem Busch, Schultern wie Rochenflossen.
Stoff und Farben: Sturmblau, Weiss, Kupfer. Die Rahmen werden höher und bekommen eine zweite Federreihe, Kupferdraht wie Blitze; himmelsgewebt springen Funken von Feder zu Feder.
Zwei Teile: Angriffe aus der Luft treffen 15 % härter. Vier Teile: Windsprung durch einen Gegner lädt dich mit Blitz: Dein nächster Hieb springt auf bis zu vier weitere über.

### 17 Kristallpanzer (Kristallabgrund, Stufe 69, Gesicht bedeckt)
Idee und Form: Eine Druse, die einen Menschen umschliesst. Dicke sechseckige Säulen wachsen aus Schultern und Rücken, der Kopf ist ein einziges Prisma, darunter schwarzer Kettenstoff.
Stoff und Farben: klares und rauchiges Kristall, Schwarz, Regenbogen nur an den Kanten. Die Säulen werden höher und zahlreicher, Kerne in der Farbe des Elements; himmelsgewebt schwebt ein Kranz von Spitzen.
Zwei Teile: 10 % mehr Schaden mit allen Elementen. Vier Teile: Jedes Element, das du austeilst, färbt eine Säule auf deinem Rücken. Drei verschiedene Farben brechen das Licht: ein Strahl in jeder Farbe.

### 18 Königswehr (Der kopflose König, Stufe 74, Gesicht bedeckt)
Idee und Form: Was vom König blieb: die Haltung. Sehr hoher Halskragen, senkrechte Kannelur wie eine Säule, schwerer langer Umhang. Wo der Kopf wäre, ist Dunkel unter einer schwebenden Krone.
Stoff und Farben: Altgold, Knochenweiss, Tintenblau. Die Krone bekommt Zacken und Steine, der Kragen Lagen, der Umhang einen Hermelinrand; himmelsgewebt dreht sich ein zweiter Reif.
Zwei Teile: 15 % mehr Leben. Vier Teile: Je weniger Leben, desto härter deine Hiebe, bis 40 %. Einmal je Kampf weigert sich die Krone zu fallen: Ein tödlicher Treffer lässt dir ein halbes Licht.

### 19 Spiegelkleid (Der Doppelgänger, Stufe 80, Gesicht bedeckt)
Idee und Form: Zwei Hälften, die sich nicht einig sind. Entlang der Mitte geteilt: links Robe, rechts Harnisch, dazu glatte Silbermaske und ein ovaler Spiegelrahmen im Rücken.
Stoff und Farben: Silber, Puder, Tusche. Der Rahmen bekommt Schnitzwerk und Splitter ringsum, die Naht in der Mitte wird zur Leiste aus Edelmetall; himmelsgewebt zeigt der Spiegel einen anderen Himmel.
Zwei Teile: Abwehr wirft 30 % des Schadens zurück. Vier Teile: Eine Sekunde nach jeder Fertigkeit macht dein Spiegelbild sie nach, mit 45 % der Stärke.

### 20 Kleid der Finsternis (Eclipse, Stufe 92, Gesicht bedeckt)
Idee und Form: Der Augenblick, in dem der Mond passt. Schwarze Scheibe mit Lichtkranz um das Haupt, schmales Kleid mit Schleppe, Mondsicheln schweben über den Schultern.
Stoff und Farben: Schwarz, Kronenweiss, sehr wenig Mondgrau. Der Kranz bekommt Strahlen, die Sicheln verdoppeln sich, im Schwarz erscheinen Sterne; himmelsgewebt wogt die Krone.
Zwei Teile: 12 % mehr Schaden, solange du unverletzt bist. Vier Teile: Alle 20 s tritt für 5 s eine Finsternis ein: Nichts trifft dich aus der Ferne, und jeder Hieb zieht einen Lichtkranz nach sich, der noch einmal trifft.

### 21 Urgewebe (Der Riss, Stufe 100, Gesicht frei)
Idee und Form: Das erste Tuch, noch auf dem Webstuhl. Über den Schultern schwebt ein Kettbaum, von ihm hängen lose Fäden als unfertiger Umhang, um den Leib gewickelte Leinenbahnen, vor den Schläfen ein Schleier aus Fäden.
Stoff und Farben: rohes Leinen, Schwarz, ein einziger roter Faden, der alles zusammenhält. Mit jeder Seltenheit ist mehr gewoben: aus Fäden werden Bahnen, aus Bahnen Muster; himmelsgewebt webt es weiter, während man zusieht.
Zwei Teile: Jeder Treffer näht einen Stich. Zehn Stiche heilen ein halbes Licht. Vier Teile: Stirbst du, hält der rote Faden: Einmal je Kampf stehst du mit halbem Leben wieder auf, und alle Stiche, die du genäht hast, reissen beim Gegner auf.
