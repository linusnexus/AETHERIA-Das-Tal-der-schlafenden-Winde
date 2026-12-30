# Erweiterung «Heaven & Abyss»

Über Lärchenfall liegt Elysara, die Himmelswelt. Darunter liegt Umbrael, die Schattenwelt. Alle drei Welten stehen senkrecht übereinander in einem einzigen Raum: Wer oben von der Kante springt, landet unten im Tal. Dieses Dokument hält fest, was gebaut wird, in welcher Reihenfolge und was davon steht.

Das Dorf bleibt der Mittelpunkt. Beide Welten sind freiwillig, nichts im Tal hängt davon ab, sie zu betreten, und ein begonnenes Dorf wird nie zurückgesetzt.

## Entscheidungen

| Frage | Entscheidung | Grund |
| --- | --- | --- |
| Wie hängen die Welten zusammen? | Ein Koordinatenraum, Trennung nur nach Höhe (`Realm.h`) | Übergänge ohne Ladebildschirm, Spielstand und Koop brauchen kein neues Feld: die Höhe sagt, in welcher Welt jemand ist |
| Weg nach oben | Himmelsstrom: über dem See auf dem Hochplateau fällt Wasser nach oben, der Gleiter steigt darin durch die Wolkendecke | benutzt Aufwind und Gleiter, die man schon kennt |
| Weg nach unten | Kristallschlund: hinter dem Wasserfall öffnet sich der Boden der Grotte | die Grotte ist der Ort, an dem das Spiel seine erste Aufgabe stellt |
| Rückweg | aus Elysara jederzeit durch einen Sprung von der Kante, aus Umbrael durch den Aufwind im Schlund | niemand sitzt fest |
| Absturz | Elysara: Fall durch die Wolken ins Tal, mit Gleiter jederzeit abzufangen. Umbrael: Rückholung an den letzten sicheren Ort | der Sturz vom Himmel ist ein Erlebnis, keine Strafe |
| Bauen | nur im Tal. In den drei fremden Orten lässt sich nichts bauen, abreissen oder versetzen | die Orte gehören ihren Bewohnern |
| Boden | Inseln und Höhlen sind echte 3D-Körper mit Ober- und Unterseite, keine Höhenkarten | jede Insel ist rundum begehbar oder anfliegbar |
| Lesbarkeit im Dunkeln | jede Fläche in Umbrael bekommt Randlicht und Leuchtpflanzen, geprüft an gemessener Helligkeit | dunkel, aber nie blind |

## Reihenfolge

Die Reihenfolge steht fest. Ein Schritt gilt erst als fertig, wenn er Tests hat, als Bild angesehen wurde und hier abgehakt ist.

1. [x] Bisherige Arbeiten abschliessen: Zweig Töpferei mit allen drei Meisterschaften
2. [x] Alte Spielstände sichern: `Tests/saves` enthält Stände aus fünf früheren Fassungen, jeder Lauf lädt sie alle
3. [x] Fundament für drei Welten: Höhenstufen, Kollision, Licht und Nebel je Welt, Übergänge, Begrenzung, Koop
   - [x] Auftakt der Geschichte: vierte und fünfte Glocke, Siegelstein, Lied der Kristalle. Damit sind beide Welten im normalen Spiel erreichbar
4. [ ] Kampf und Verhalten: Wesen mit Tagesablauf, Revier, Jagd, Flucht und Verständigung
   - [x] Gerüst und erste sieben Arten: Gämse, Murmeltier, Rotfuchs, Steinadler, Silberhase, Nordlichtfuchs, Wolkenschleicher
   - [ ] Wesen, gegen die man kämpft und die sich wehren wie ein Rudel, dazu Reittiere (Sonnengreif)
5. [ ] Elysara
   - [x] Der schlafende Lichtbaum: Linse, drei drehbare Spiegel, drei verborgene Kristalle, Erwachen, Lichtwege zwischen den Inseln
   - [x] Sternsamen und Sternblumen im Tal, Tafeln der Gärtner (`Samen.h`)
   - [x] Sonnengreif als Reittier (`Greif.h`; im Koop sitzt ein Zweiter hinten)
   - [x] Himmelswal mit begehbarem Rücken (`Wal.h`; im gebauten Browserspiel noch nicht gelaufen)
6. [ ] Umbrael
7. [x] Vier Orte: Valdoria, Dreistegen, Seraphina, Nocthollow (erste Fassung im Kern: Häuser, Leute, Gespräche; in Unreal noch nicht gebaut)
8. [ ] Himmels- und Schattenmagie mit eigenen Bewegungen
9. [ ] Grosse Gegner und Hauptgeschichte
10. [ ] Nebenaufgaben, Geheimnisse, Langzeitziele
11. [ ] Grafik, Leistung, Koop-Abgleich
12. [ ] Gesamtprüfung aller Übergänge, Gebäude, Fähigkeiten und Aufgaben

## Umfang und Stand

| Bereich | Ziel | Stand |
| --- | --- | --- |
| Gebiete in Elysara | Himmlische Gärten, Sturmreich, Ewiger Palast, Rand des Himmels | 0 von 4 vollständig. Himmlische Gärten: 22 Inseln, Tempel, See, Wurzelhalle, erste Aufgabe (Lichtbaum), drei Himmelstiere |
| Gebiete in Umbrael | Vergessene Stadt, Schwarzer Wald, Kristallabgrund, Hohle Kathedrale, Bodenlose Tiefe | 0 von 5. Es steht die Ankunftshöhle mit Schwarzem See, Leuchtwald und Kristallfeldern |
| Wesen mit eigenem Verhalten | mindestens 60 | 10: sieben Tierarten, drei Nachtwesen im Tal |
| Grosse Gegner | mindestens 12 | 2: Nyxar in Umbrael, Aurelion in Elysara |
| Fremde Orte | Valdoria (Bergdorf am See), Seraphina (auf der Garteninsel), Nocthollow (an der Weggabel in der Kristallhöhle), dazu Dreistegen (Bachaue) | 4 von 4, je vier Häuser und fünf Leute |
| Bewohner je Ort | mindestens 30, jeder mit Wohnung, Beruf, Tagesablauf, Beziehungen und eigener Aufgabe | 5 je Dorf, alle zwanzig mit eigener Aufgabe |
| Aufgaben | mindestens 150, mit bleibenden Folgen | 44 Bitten der Dorfleute (`Errand.cpp`, `Private/Errands/`), jede mit bleibender Folge; mehr ist vor dem Launch nicht geplant, Wiederholbares liefert das Brett. Dazu die Hauptaufgabe bis zum Ende der Nachklänge |
| Magie | sechs Himmels-, sechs Schattenfähigkeiten, eine verborgene Verbindung beider | 0 von 13 |

## Das Fundament

| Was | Wo im Raum | Datei |
| --- | --- | --- |
| Welt nach Höhe, Luft (Sonne, Dunst, Wind) stufenlos zwischen den Welten | Wolkendecke bei 236 m, Umbrael unter −60 m | `Realm.h`, `Realm.cpp` |
| Elysara: Inseln, Tempel, Lichtbaum, Wurzelhalle, Himmelsstrom | 262 bis 440 m, 600 m um die Mitte | `Isles.h`, `Isles.cpp` |
| Umbrael: Kristallkammer, Schlund, Ankunftshöhle | Schlund ab der Grotte, Höhlenboden um −396 m | `Hollow.h`, `Hollow.cpp` |

Zwei Einträge im Fortschritt öffnen die Übergänge: `himmel.offen` (Trittsteine und Himmelsstrom über dem Bergsee) und `umbrael.offen` (Kristalle vor der Kammer weichen). Gesetzt werden sie durch den Auftakt der Geschichte (nächster Abschnitt), in beliebiger Reihenfolge.

Gemessen: Aufstieg im Himmelsstrom rund 27 s, Fall durch den Schlund 19 s, Rückweg im Aufwind 31 s.

## Der Auftakt

Regeln und Zeitpläne in `Story.h` und `Story.cpp`, Bild und Klang in `VfxStory.cpp`.

| Schritt | Was geschieht | Auslöser |
| --- | --- | --- |
| Die Antwort | Ein heller Glockenton von oben, der Dunst zieht auseinander und gibt die Inseln frei. Neun Sekunden später eine tiefe Glocke unter dem Fels, hinter dem Wasserfall glüht es violett. 17 Sekunden, man bleibt beweglich | Himmelsband gewebt, danach acht Sekunden im Freien |
| Das alte Zeichen | Der Drachen hängt wieder in der Webstube, auf dem Tuch ein Ring, zwei Bögen und ein Faden. Yuna erzählt von zwei verschwundenen Reichen | Gespräch mit Yuna |
| Himmel | Yunas Drachen steigt am Siegelstein auf, das Wasser des Bergsees folgt der Schnur bis zur Quellinsel, Trittsteine tauchen auf | Siegelstein am Bergsee |
| Tiefe | Drei Kristalle singen eine Folge vor: erst drei Töne, dann fünf. Wer sie nachspielt, bricht die Sperre | Kristalle in der Grotte, der Echoblick ruft das Lied sofort herbei |

Das Lied hängt vom Tal ab, jeder Spielstand hat ein eigenes. Bricht das Spiel mitten in einer Szene ab, beginnt sie beim nächsten Mal von vorn. Vor der Antwort sind die Inseln unsichtbar, darum verrät ein neues Spiel nichts.

## Der schlafende Lichtbaum

Erste Aufgabe in Elysara. Regeln, Geometrie und Zeitplan in `Grove.h` und `Grove.cpp`, Bild und Klang in `VfxGrove.cpp`, das Schlafen und Erwachen der Oberflächen in `AeSleep` (`AetherPost.ush`).

| Schritt | Was geschieht | Auslöser |
| --- | --- | --- |
| Der Baum schläft | Rinde grau, Laub fahl, nur der Kern atmet schwach. In der Wurzelhalle liegt die Linse der Gärtner vor einem Wandbild, das den Weg des Lichts zeigt | Elysara betreten |
| Ein Auge für den Tempel | Die Linse in der Fassung fängt das Licht aus der Kuppel und wirft es auf den ersten Spiegel | Linse im Tempel einsetzen |
| Drei Spiegel | Spiegel festhalten und dorthin schauen, wohin das Licht soll. Es gilt das echte Spiegelgesetz, nahe am Ziel rastet er ein. Vom Tempelhügel zum See, vom See auf den Fels, vom Fels zur Knospe | Taste halten |
| Drei schlafende Kristalle | Jeder Spiegel kann auch auf einen dunklen Kristall zielen. Er erwacht, erzählt auf einer Stele ein Stück der Geschichte der Gärtner und öffnet einen neuen Aufwind. Freiwillig, auch später noch möglich | Licht 1,6 s auf dem Kristall |
| Das Erwachen | 19 Sekunden: Licht steigt durch den Stamm, die Krone wird farbig, die Knospe öffnet sich und läutet. Sie ist die vierte Glocke. Blütenblätter fliegen aus und legen sich zu fünf Lichtwegen zusammen | Licht auf der Knospe |
| Danach | Zu Fuss von Insel zu Insel über die Lichtwege, zwei Lichtströme mehr im Garten, neue Gespräche im Dorf, vom Tal aus sieht man die Lichtwege zwischen den Inseln | bleibt so |

Fakten: `garten.linse` (1 in der Tasche, 2 eingesetzt), `spiegel.0` bis `spiegel.2` (Richtung + 10), `kristall.wach.0` bis `.2`, `garten.blueht`. Im Koop dreht jeder an jedem freien Spiegel, alle sehen dieselbe Bahn.

## Die Tiere

Regeln in `Fauna.h` und `Fauna.cpp`, Körperbau in `FaunaRig.cpp`, Haltung und Gang in `FaunaGeo.cpp`, Spuren in `VfxFauna.cpp`. 23 Tiere leben auch dann weiter, wenn niemand zusieht.

Jedes Tier hat ein Skelett mit den echten Gelenken seiner Art, Muskeln darüber, eine Haut und ein Fell aus rund 5000 Büscheln, der Adler ein Gefieder aus einzelnen Schwung-, Deck- und Steuerfedern. Lider schliessen sich beim Blinzeln und Schlafen, Ohren drehen sich zum Geräusch, und im Galopp streckt und sammelt sich der Rücken.

| Art | Wo | Was sie tut |
| --- | --- | --- |
| Gämse (6) | Steilhang über dem Bergsee | äst und ruht im Rudel, pfeift bei Gefahr, alle fliehen bergauf |
| Murmeltier (6) | Hochplateau, vier Baue | hält Wache, spielt, verschwindet beim Pfiff im Bau und kommt nach einer Weile zurück. Auch Gämsen hören auf den Pfiff |
| Rotfuchs (2) | Waldrand im Tal | schläft am Tag, lauscht nach Mäusen und springt im Bogen, jagt bei Hunger Murmeltiere |
| Steinadler (1) | Horst am Gipfel | kreist über dem See, stösst herab, sitzt nachts auf dem Horst |
| Silberhase (6) | Himmlische Gärten | grast, spielt, flieht vor dem Wolkenschleicher |
| Nordlichtfuchs (1) | Himmlische Gärten | führt vom Himmelsstrom zur Halle unter der Wurzel, wartet und ruft, wenn man zurückbleibt |
| Wolkenschleicher (1) | hinterer Teil der Gärten | droht erst, springt nur, wer bleibt. Nach einigen Hieben zerfliesst er bis zum nächsten Abend. Bei friedlichen Nächten springt er nie |

Vereinbarungen: Die Jagd geht selten gut aus, nie fehlen zwei Tiere einer Art zugleich, Junge werden nie geholt, und am nächsten Morgen sind alle wieder da. Tiere meiden Dorf, Grotte und Tempel. Das Naturbuch im Tagebuch hält je Art drei Beobachtungen fest (`tier.<Art>.0` bis `.2`).

## Geschichte in groben Zügen

Nachdem die drei Türme gemeinsam geläutet haben, antwortet eine vierte Glocke aus dem Himmel und kurz darauf eine fünfte tief unter dem Fels. Himmel, Tal und Tiefe waren einmal ein einziges Land. In einem alten Lied steht eine Zeile, die niemand mehr mitsingt: «Und wer den Faden schnitt, der webte ihn auch.»

### Nachklänge (im Kern umgesetzt und geprüft, in Unreal noch nicht gebaut)

Drei Geschwister haben am ersten Webstuhl die Welten verknüpft: Ylva (Gründerin des Dorfes, Yunas Vorfahrin), Sunna (ging hinauf) und Toras (ging hinab, Nyxar war sein Traum). Ylva schnitt den Faden in der Finsternis selbst durch. Sind Nyxar besiegt und Aurelion befreit, ruft Yuna, und an sechs Orten stehen Knoten aus Licht. Wer einen weckt, steht mitten in der Erinnerung.

| Szene | Ort | Frei ab |
| --- | --- | --- |
| 0 | Webstube | Yuna gesprochen |
| 1 bis 3 | Wiese, Tempel in Elysara, Vorplatz des Throns in Umbrael | nach 0, in beliebiger Reihenfolge |
| 4 | Siegelstein, mit Sonnenfinsternis und Schnitt | nach 1 bis 3 |
| 5 | Klangturm | nach 4 |

Danach die Entscheidung am Webstuhl, zweimal anfassen zum Bestätigen, kein Zurück:

- **Knüpfen** (`faden.ende` 1): Fadensteine in allen drei Welten, man reist am Faden. Die Linie ist von der Wiese bis in den Himmel zu sehen.
- **Offen lassen** (`faden.ende` 2): vier alte Winde wachen im Tal auf und tragen den Gleiter dauerhaft 70 m hoch.

Beide Enden geben ein Licht mehr. Fakten: `faden`, `nk.0` bis `nk.5`, `faden.ende`. Regeln, Texte und Zeitpläne in `Tale.h` und `Tale.cpp`, Bild und Klang in `VfxTale.cpp`, Untertitel in `Hud.cpp`. Verlassen alle den Ort, verblasst die Szene und lässt sich neu wecken. Szenen in der Vorschau: `nk0` bis `nk7`, `knoten`, `faden`, `winde`.

Weitere Wendungen (Eclipse) stehen erst hier, wenn sie gebaut sind.

## Aurelion (Bosskampf Elysara; im Kern umgesetzt und geprüft, in Unreal noch nicht gebaut)

Blüht der Lichtbaum, wächst hinter dem Tempel eine Stiege zum Sonnenrad (`kCrown`, Vorplatz `kCrownFore`): eine schwebende Scheibe aus neunzehn Stücken, darüber eine Krone ohne Träger. Wer eine Klinge trägt, weckt dort Aurelion. Ohne Gegner schläft er wieder ein, die erreichte Stufe bleibt im Merker `aurelion.stufe`.

| Stufe | Züge | Sonnenrad |
| --- | --- | --- |
| 1 | Pranke, Schweif, Himmelsstrahl, Sturzflug, Schwingenschlag, Blitzsturm | ganze Scheibe |
| 2 | dazu Federsturm und Kronenfall | zerbricht in schwebende Stücke, Aufwind trägt dazwischen |
| 3 | dazu das Sonnenrad aus drei Lichtspeichen | Sonnenfinsternis, alle sechs Schwingen offen, Gewitter |

- Er stirbt nicht. Ist in Stufe 3 seine Kraft gebrochen, fesseln ihn Lichtketten, und drei Himmelssiegel auf den äusseren Stücken lösen die Verderbnis. Reicht die Zeit nicht, reisst er sich los.
- Jeder Schlag zeigt vorher am Boden, wo er trifft (dunkles Blau, weil helle Zeichen auf Marmor verschwinden). Ringe überspringt man, Federn lassen sich zurückschlagen.
- Lohn: ein Licht mehr (`maxLight`), Beute, Merker `aurelion.befreit`.

## Nyxar (Bosskampf Umbrael; grosse Fassung im Kern geprüft, in Unreal noch nicht gesehen)

Hinter dem Rosenfeld führt ein Gang nach Norden zur Thronhalle (`kThrone`, Vorplatz `kThroneFore`). Wer eine Klinge trägt, weckt dort die zerbrochene Krone. Ohne Gegner schläft Nyxar nach gut drei Sekunden wieder ein, die erreichte Stufe bleibt im Merker `nyxar.stufe`.

| Stufe | Züge | Halle |
| --- | --- | --- |
| 1 | Sensenhieb und Rückhand, Schattenfall mit Druckwelle, Schattenklingen, Griff des Schattens, Tritt | ganzer Boden |
| 2 | dazu Leerschritt, Spiegelbild, Finsternis, Pfeilersturz | einzelne Pfeiler stürzen und kehren zurück |
| 3 | dazu der Strahl | Pfeiler auf verschiedener Höhe, geringere Schwere |

- Jeder Schlag zeigt vorher am Boden, wo er trifft. Druckwellen überspringt man, in der Finsternis schützen drei Lichtkreise, Schattenklingen lassen sich zurückschlagen.
- Treffer füllen die Wucht. Ist sie voll, liegt der Kern offen und Schaden zählt mehr als doppelt.
- Ein Zug wird wahrscheinlicher, je länger er nicht kam (`NyxState::wait`). So sieht man in jedem Kampf alles.
- Lohn: ein Licht mehr (`maxLight`), Beute, Merker `nyxar.besiegt`. Danach kann man ihn erneut wecken.
- Grösse: `kNyxZ` ist die Körperhöhe bis zum Scheitel (6,6 m), mit Hörnern und Krone über 11 m. Fast alle Masse in `NyxarGeo.cpp` hängen daran, Reichweiten der Züge stehen in `nyxDef`.
- Bewegung: `want()` gibt je Zug die Zielhaltung, Federn führen den Körper dorthin. Die Füsse plant `nyxShow`: einer steht fest, der andere macht den Schritt. Jede Landung steht in `NyxView::stomps`; Staub, Kamerastoss und Schrittklang hängen daran.
- Tritt: nur wenn jemand näher als gut 5 m steht. Wer sofort losläuft, entkommt.
- Klang: Kehle, Einschlag, Schwung und Halle sind Bausteine in `Synth.cpp` (`throat`, `sub`, `swing`, `rubble`, `hall`). Klänge zur Bewegung löst `Show::nyxSound` aus, die Musik plant `Show::bossTune` im Voraus (`Cue::at`), der Mischer setzt sie auf die Abtastung genau.
- Hörprobe eines ganzen Kampfs: `out/build/aether_sound out/klang kampf` schreibt `_kampf.wav`, `_kampf_ohne_musik.wav` und die Liste `_kampf.txt`.
- Koop: der Gastgeber rechnet, Gäste bekommen das Paket `Lord` zwanzigmal je Sekunde.

Werte stehen in `Boss.h` und `nyxDef`. Sie sind gerechnet und mit einer Zufallsfigur geprüft, aber noch nicht von Menschen gespielt.
