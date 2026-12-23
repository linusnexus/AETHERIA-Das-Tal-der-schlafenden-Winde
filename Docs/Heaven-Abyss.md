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
5. [ ] Elysara
6. [ ] Umbrael
7. [ ] Drei Orte: Valdoria, Seraphina, Nocthollow
8. [ ] Himmels- und Schattenmagie mit eigenen Bewegungen
9. [ ] Grosse Gegner und Hauptgeschichte
10. [ ] Nebenaufgaben, Geheimnisse, Langzeitziele
11. [ ] Grafik, Leistung, Koop-Abgleich
12. [ ] Gesamtprüfung aller Übergänge, Gebäude, Fähigkeiten und Aufgaben

## Umfang und Stand

| Bereich | Ziel | Stand |
| --- | --- | --- |
| Gebiete in Elysara | Himmlische Gärten, Sturmreich, Ewiger Palast, Rand des Himmels | 0 von 4. Von den Gärten steht die Landschaft: 22 Inseln, Tempel, Lichtbaum, See, Wurzelhalle. Aufgaben und Wesen fehlen |
| Gebiete in Umbrael | Vergessene Stadt, Schwarzer Wald, Kristallabgrund, Hohle Kathedrale, Bodenlose Tiefe | 0 von 5. Es steht die Ankunftshöhle mit Schwarzem See, Leuchtwald und Kristallfeldern |
| Wesen mit eigenem Verhalten | mindestens 60 | 3 (Nachtwesen im Tal) |
| Grosse Gegner | mindestens 12 | 0 |
| Fremde Orte | Valdoria (Bergdorf am See), Seraphina (Stadt auf Inseln), Nocthollow (Stadt in der Kristallhöhle) | 0 von 3 |
| Bewohner je Ort | mindestens 30, jeder mit Wohnung, Beruf, Tagesablauf, Beziehungen und eigener Aufgabe | 0 |
| Aufgaben | mindestens 150, mit bleibenden Folgen | 0 |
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

## Geschichte in groben Zügen

Nachdem die drei Türme gemeinsam geläutet haben, antwortet eine vierte Glocke aus dem Himmel und kurz darauf eine fünfte tief unter dem Fels. Himmel, Tal und Tiefe waren einmal ein einziges Land. In einem alten Lied steht eine Zeile, die niemand mehr mitsingt: «Und wer den Faden schnitt, der webte ihn auch.»

Weitere Wendungen stehen erst hier, wenn sie gebaut sind.
