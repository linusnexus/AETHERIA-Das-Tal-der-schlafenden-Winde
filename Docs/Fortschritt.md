# Fortschritt

## Stand 25. Dezember 2026, abends: Weg zum ersten Launch

Ziel ist der Browser (three.js, Kern als WebAssembly). Die Unreal-Schicht ruht. Der Besitzer will zuerst einen Launch im Umfang «offene Welt, Stufen, Beute mit Seltenheiten, Waffen, eine Kette von Bossen»; danach kommen Updates.

- **Entscheide des Besitzers vom 25. Dezember:** Nur fünf Hüter behalten Schutzmechaniken und werden die Endbosse (`saeumer` 85, `heimweh` 88, `velune` 92, `ormund` 96, `eldorn` 100), sehr schwer, mit langer Vorbereitung. Alle übrigen Hüter kommen aus dem Baukasten (`Private/Wardens/Baukasten.h`, `Bau*.cpp`): gemeinsame Körper, Züge und Effekte, eigener Kopf, Farbe, Grösse, Waffe. Tempo geht bei Bossen vor Feinschliff. Der neue Charakter mit Editor kommt nach dem Launch.
- **Im gemeinsamen Stand (`w/vereint`):** Stufen bis 100, Beute und 24 Rüstungssätze, Handel und Läden, Nebelwald und Küste als Land mit dem Weiler Heimholz, die Hüter Mahlgast und Eldorn, sechs Baukasten-Hüter (Halmar, Glimmrachen, Hortulan, Strohkönig, Unk, Hecke), Titel, Spielstände, Pause, Einstellungen, Anzeige und Klang im Browser. Nyxar (31) und Aurelion (34) bestehen unverändert.
- **Noch in eigenen Zweigen:** die vier weiteren Endbosse (`w/boss-<id>`), sechs weitere Baukasten-Hüter (`w/bau-leib`). Angehalten und gesichert als `sicherung/<name>`: neuer Körper, Kleidung, Haare, Rüstungen am Körper, Helden (`koerper schneider haare regung ruestung held`), Oberfläche Runde 2 (`ui-tasche ui-karte ui-gespraech webpruefung`), `weltdateien`, `saga`.
- **Vor dem Launch offen:** alle Hüterzweige einmischen, volle Tests, Browserproben auf dem neuen Bau, auf den Hauptzweig schieben, auf Vercel stellen.
- **Neuester Entscheid (25. Dezember, nachts): «also eigentlich kannst du alles doch vor dem launch machen».** Der Launch wartet, bis das Geplante gebaut ist; wo unten «nach dem Launch» steht, ist jetzt die Reihenfolge der Arbeit davor gemeint: Natur aller Gebiete und einzigartige Boss-Waffen (laufen), neuer Charakter mit Editor, Dörfer der sechs Gebiete und zweite Hälfte der Geschichte, restliche Hüter samt den Welten hinter den Portalen, Landkauf, Anmeldung und gemeinsames Spiel (Dienst noch nicht gewählt, den Besitzer fragen). Kleine Extras (Sternsamen, Sonnengreif, Himmelswal) bleiben Updates.
- **Stand 26. Dezember, 23:20 UTC:** Zweite Geschichtshälfte eingemischt (Akt I und II ganz, Akt III bis Schritt drei; der Rest wartet auf die Portalwelten). Volle Reihe des Kerns: 529 von 529 grün. `out/web` ist noch der Bau davor, im Browser ist die neue Geschichte also nicht angesehen. Befund zur Landschaft: Mit höchstens 50 Moostannen je Hektar ist der Nebelwald kein Wald. Dichte Bepflanzung aller Gebiete läuft auf `w/wald`, raue Böden auf `w/boden`.
- **Stand 27. Dezember, 01:40 UTC:** Erster Lauf der Heldenwahl im echten Browserspiel: Seite, Wechsel, Editor, Frisur und Rückgängig gehen. Befunde und Ursachen: Der Balkon blieb bei der ersten Ansicht leer, weil `heizeVor` in `Web/spiel.js` nur Tiere und Hüter vorbereitete, die Menschen kommen jetzt zuerst; die Figur war morgens dunkel, weil der Hügel vor der Sonne stand (Bühne jetzt 9.2 Uhr mit Fülllicht); helle Punkte waren gemerkte Geländerlinien, die durch die Figur schienen (`glatt.glsl`). «Losgehen» führt beim ersten Druck absichtlich zum Namen. Die drei Korrekturen sind im neuen Bau noch zu sehen. Eingemischt: Geschichte (`w/saga`), dichte Wälder in Nebelwald, Dornenwald, Glasgrat und Haine der Uhrenwüste (`w/wald`, Last je Güte in `Web/bild/pflanzen/last.js`), Held (`w/held2`), Aschelande (`w/asche`). Noch in eigenen Zweigen: Landkauf (`w/grund`, 14 Grundstücke mit Stufen, im Zeichner gesehen), Sturmreich mit den Hütern Kaelis und Astrolab (`w/portale`; ferne Orte sollen erst beim Betreten gebaut und danach freigegeben werden). Es fehlen vier Portalwelten, sieben Hüter und Akt III bis V der Geschichte ab dem ersten Portal. Volle Kerntests laufen auf 7d6a26e.
- **Stand 27. Dezember, 00:40 UTC:** Neuer Held eingemischt (`w/held2`): neue Figur, sechs Helden, Seite «held» mit Baukasten, 39 Kleider, Aussehen im Spielstand und im Netz (Fassung 15). Dazu die Aschelande (`w/asche`). Volle Reihe des Kerns: 573 von 574 im Lauf grün; der eine (Bauzeit einer Garderobe) mass die Wanduhr auf überlastetem Rechner, misst jetzt Rechenzeit und ist einzeln grün. Strenge Prüfung mit Clang und `Tests/unreal/check.sh` ohne Fehler. Im gebauten Browserspiel sind Held und Baukasten noch nicht angesehen, `out/web` ist älter. Offen am Helden: Ruhehaltung im Spiel, Knie durch den Mantel, Pelzkragen, Stirnfransen, sichtbare Rüstungen.
- **Stand 26. Dezember, 22:20 UTC:** Hauptzweig mit 513 grünen Kerntests (seither nur Proben und Tests dazu). Neue Browserprobe `Tests/browser.mjs frueher`: Funktionen aus der Unreal-Zeit an ihrem Ort mit echten Tasten (Gleiten, Klettern, Schwimmen, Drachen, Weben, Glocke, Talrutsche, Bad, Gondel, Windsprung, Nebenaufgaben, alle 34 Läden, Fadensteine, Lichtbaum, Aurelion, Nyxar). `node Tests/web/trocken.mjs` lässt denselben Abschnitt in zwei Minuten am echten Kern ohne Bild laufen (grün); der Lauf mit Bild steht aus. Neue Kerntests: E öffnet jeden Laden wirklich, niemand bleibt am Kopf der Talrutsche hängen.
  Speicher im frei laufenden Spiel gemessen (Software-Grafik, 640x360, zwei Runden durch Tal, Nebelwald, Asche, Südosten): Seite 2,7 bis 3,1 GB, in der zweiten Runde nicht gewachsen. Frühere Abstürze beim Fotografieren kamen vom Schritt-für-Schritt-Betrieb und vom Speicherwächter der Maschine.
  In Arbeit: `w/asche` (Steilwände, Moos), `w/held2`, `w/saga`, `w/portale` (Sturmreich zuerst), `w/grund` (Landkauf). Nächste: Bilder aller Gebiete im laufenden Spiel ansehen, glatte Böden (Nebelwald sicher) nach dem Muster der Aschelande rauer machen.
- **Stand 26. Dezember, 21:00 UTC:** `Tests/browser.mjs spiel` läuft auf dem Bau von 18:15 UTC ganz grün; das Spiel startet, lädt und speichert im Browser ohne Meldung. Thalassa und Skerrin sind an ihrem Kampfplatz im laufenden Spiel gesehen. Gerichtet: violetter Streifen in Elysara (Schweif des Polarlichttiers, im Zeichner geprüft), Schachbrett im Sand-Teilchen (`teilchen.glsl`, im Bild noch nicht geprüft). `w/asche` ist eingemischt; strenge Clang-Prüfung, `Tests/unreal/check.sh` und Hautprüfung ohne Meldung, volle Kerntests und neuer Browserbau laufen. Kleider fertig (39 Stücke, 16 Trachten, `w/kleid`), sie kommen mit `w/held2`.
  Offen: Rosenried im laufenden Spiel ansehen (im Zeichner war vermutlich nur das Fernmodell zu sehen), Kampfbilder in Bewegung ohne übersprungene Bilder, ferner die Punkte unten zu `nacht.uhr`.
- **Wälder und dichte Pflanzen (Zweig `w/wald`, 27. Dezember):** Bäume je Hektar: Nebelwald 40 → 467, Küste 84 → 264, Grasmeer 24 → 76, Dornenwald 145 → 600, Glasgrat 180 → 732, Frostgipfel 238 → 630, Uhrenwüste 60 → 200. Neu sind unter anderem Eistannen, Glasfichten, Dattelpalmen, Kaktus- und Trümmerfelder, Baumreihen auf Feldhecken. Dornicht und Scherbenkämme stehen als Gestalt genau dort, wo `dornAt` und `scherbAt` verletzen. Last je Güte in `Web/bild/pflanzen/last.js`: «mittel» und «leicht» zeichnen in allen gerechneten Ansichten weniger Dreiecke als vor der Verdichtung. Rosa Wolkenschatten in `luft.js` gerichtet. Pflanzentests 6 von 6.
  Offen: Im echten Zeichner ist nur der Nebelwald gesehen, die übrigen Länder erst als Skizze. Im Frost zeichnet `siebeFest` in `pflanzen.js` Eis und Schnee bis in mehrere hundert Meter in voller Auflösung, das ist der teuerste Posten. Elysara und Umbrael nicht geprüft.
- **Rauer Boden in allen Gebieten (Zweig `w/boden`, 27. Dezember):** Dornenwald (Erde, Laub, Dornicht, das sticht), Glasgrat (Platten, Splitter, stehende Scherben, die schneiden), Küste, Uhrenwüste und Grasmeer haben eigene Böden und Geländeformen. Winterruh: Schneehaufen und Dachschnee mit dem Schneestoff des Bodens, runde Stammenden mit Jahrringen. Angesehen nur in der schnellen Vorschau ohne Pflanzen; im Browserspiel und in Winterruh noch nicht.
- **Rauer Boden in Frost und Nebelwald (Zweig `w/boden`, 26. Dezember):** Frostgipfel mit Schneewehen, Windgangeln, gebrochenem Harsch, blauen Eisplatten, Felsrippen und Gletscherspalten, in die man einbricht (halbes Licht je Sekunde, Hinauswurf; Wege, Dörfer, Rastlichter und Plätze frei). Nebelwald mit Steilstufen, Wurzelsträngen, Moos, Laub, Nadeln, Schlamm und rund zwanzig schwarzen Tümpeln, tags etwas dichterer Bodennebel. Prüfung: `Tests/boden_tests.cpp`. Als Nächstes Glas, Dorn, Küste, Grasmeer, Uhr. Bepflanzung liegt bei `w/wald`.
- **Aschelande rauer und gefährlich (Zweig `w/asche`, 26. Dezember):** Boden aus gebrochenen Schollen, Aschewehen mit Rippen und Fährten, Glutspalten mit Tiefe, Schein und langsamem Puls; Rauchdecke statt Wolken, Funken, Rauchsäulen, flimmernde Luft; Basaltnadeln, Riesenstämme, Gerippe, verbrannte Wagen und Rüstungen; Stein, Aschebelag und Knochen mit eigener Zeichnung (Bänke, Risse, Poren, Glutadern); der Feuerberg (Gipfel 1085, 148, 233 m) als Wahrzeichen. Wer in einer glühenden Spalte steht, verliert je Sekunde ein halbes Licht und wird hinausgeworfen; Wege, Dörfer, Rastlichter, Lager und Kampfplätze sind frei davon (`Tests/asche_tests.cpp`). Aufbau siehe `Docs/Web-Aufbau.md`, «Boden und Luft je Gebiet». Moos meidet verkohlte Rinde (`bewuchs` in `Web/bild/pflanzen/programme.js`, Grenzen geprüft in `asche_rinde`). Der Bodenton unter den Halmen (`Web/bild/glsl/wiese.glsl`) kennt die Asche, in den übrigen Gebieten ist er noch das Wiesengrün des Tals. Offen: ferne kahle Stämme haben einen grünen Rand (Füllfarbe `[.2, .3, .15]` in `Web/bild/pflanzen/tafeln.js`, wenn ein Baum kein Laub hat), Klang der Glut, Bild der Verletzung im Spiel noch nicht angesehen.
- **Zweite Hälfte der Geschichte (26. Dezember, `w/saga`):** Akt I und II sind spielbar, dazu die drei ersten Schritte von Akt III (23 von 46 Schritten). Alles ab dem ersten Portal ist geschrieben, aber gesperrt, bis `portalBuilt()` wahr ist und der Hüter dort steht; bis dahin nennt der Schritt «Zwischen zwei Seiten», was kommt, und führt zu den gebauten Hütern, die noch wachen. Hüterbuch mit 37 Seiten in drei Stufen im Tagebuch (Reiter «Hüter»), Fragen mit Antworten am Ende jeder Szene, sichtbare Folgen am Rahmen vor dem Lagerhaus. Überblick: `Docs/Saga.md`, Tests: `Tools/run_tests.sh Saga` und `Hüterbuch`.
  Seit dem 27. Dezember zeichnet der Browser Gespräch, Tagebuch und Hüterbuch als eigene Seiten (`Web/ui/gespraech.js`, `tagebuch.js`, `hueterbuch.js`) und das Loch in der Sonne, die Finsternis und die Naht am Himmel (`rissbild` in `himmelsbild.glsl`). Die Pause führt auch ins Tagebuch.
  Offen: Seiten und Himmel sind auf den Probeseiten gesehen, noch nicht im laufenden Spiel. Spiegelleute haben noch keine Figuren.
- **Stand 26. Dezember, 18:55 UTC:** Auf dem Hauptzweig: alle acht Dörfer der Gebiete (volle Kerntests einmal gelaufen, sechs Fehler gerichtet und einzeln grün, seither kein voller Lauf), zwanzig Nachtwesen (`Nightfolk.h`, zwei je Gebiet, nach aussen stärker; Tests grün, im Zeichner gesehen, im laufenden Spiel noch nicht). Gerichtet: Aurelions Haut übersetzte im Browser nicht (der Name `HIMMEL` ist ein Schalter in `glsl/himmel.glsl`); `Tests/web/haut.mjs` und `Tests/web/namen.mjs` prüfen alle Häute ohne Browser.
  **Noch nicht bewiesen:** Das Browserspiel mit dem neuen Stand. Der erste Lauf von `Tests/browser.mjs spiel` brach beim Laden ab («Target crashed»); zur selben Zeit beendete das System Browser wegen Speichermangels, weil drei zugleich liefen. Immer nur einen Browser laufen lassen und den Lauf wiederholen. Der Bau in `out/web` ist älter als die Nachtwesen, darum danach `Web/spiel.sh` neu.
  Offen: greller violetter Doppelstreifen am Boden in Elysara bei (300, 96), Bild `nacht.elysara`; Rosenrieds gedämpfte Laternen (`dorf.rosenried.nacht`) ansehen; kachelige Lichtflecken im Himmel von `nacht.uhr` nach dem Einmischen neu prüfen.
  In Arbeit, noch nicht eingemischt (Zweige auch als `sicherung/<name>`): `asche` (rauer Boden, Lava, Rauch; ferne Berge noch zu hell), `kleid` (23 Stücke fertig, 16 weitere und acht Trachten im Rohschnitt), `held2` (Held und Baukasten samt Seite im Browser), `saga` (zweite Hälfte der Geschichte, eben begonnen). Danach: einmischen, volle Tests, Browserbau, alle Browserproben, dann Portalwelten mit den neun übrigen Hütern, Landkauf, Login und Koop-Verbindung (Dienst wählt der Besitzer), Vercel.
- **Stand 26. Dezember, 16:55 UTC:** In `w/vereint` eingemischt: Boss-Waffen Welle 6 (alle 37 Hüter haben eine eigene Waffe mit Signatur), Frisuren, Bärte und Brauen, die sieben fehlenden Dörfer (Ebbe, Windhalm, Rosenried, Siebenwimpel, Winterruh, Aschbrunn, Stundenbrunn; jedes Haus begehbar, je Dorf Läden und Leute) und der Pflanzenvorrat. **Der Körper ist im Browser angeschlossen** (`koerperOeffnen` in `Web/spiel.cpp`, `koerper.bin` über `Web/licht.mjs`, `start.js`, `paket.sh`), aber noch nicht im Browser erprobt; sichtbar wird er erst mit Kleidern.
  In Arbeit, je eigener Zweig: Kleider (`w/kleid`), Held und Baukasten (`w/held2`), Nachtwesen (`w/nachtwesen`), Aschelande (`w/asche`). Danach ein Browserbau mit allem und die Browserproben.
- **Stand 26. Dezember, 15:50 UTC:** Die zwei Runden der Baukasten-Bosse sind eingemischt (`w/bau-regeln`, `w/bau-leib`): zehn Effektpakete (Glut, Asche, Frost, Zeit, Sand, Flut, Dorn, Stroh, Sturm, Glas), Warnzonen im Ton des Hüters, schwere Treffer mit Blitz, Staubring und Kamerastoss, dazu lesbare Gesichter und mehr Kleinteile. Alle 476 Tests im Kern grün (in zwei Hälften mit `--teil`), strenge Clang-Prüfung und `Tests/unreal/check.sh` ohne Meldung. Nicht geprüft: Browserbau, Bildzeit und ein Kampf im laufenden Browserspiel. Bekannt rau: Hortulan staubt zu dicht und gelb, Skerrins Scherben grau, Siebenschnurs Schwung dünn, Aschenbrauts Feuerwand sehr voll. Die Hängergrenze je Test liegt neu bei 900 s, weil der Hütertest unter Last 480 s braucht.
  In Arbeit, je eigener Zweig: Dörfer (`w/doerfer`, `w/doerfer-ost`), Nachtwesen (`w/nachtwesen`), Frisuren (`w/haare2`), Boss-Waffen Welle 6 (`w/relikte`), Speicher und Startzeit der Pflanzen (`w/pflanzenlast`), Aschelande rau und gefährlich (`w/asche`).
- **Pflanzen im Browser (26. Dezember, `w/pflanzenlast`):** Die Pflanzen der acht Gebiete werden erst geladen, wenn ihre Kachel sie braucht, Fernbilder haben eine feste Obergrenze, und was niemand mehr braucht, wird frei (`Docs/Web-Aufbau.md`, Pflanzenvorrat). **Kahles Land bei der Ankunft geklärt:** Nach einem Sprung brach die Schleife in `land.js` beim ersten fernen Bodenstück ab, elf Pflanzenkacheln ab rund 60 m fehlten zunächst; und der Sprung ging verloren, wenn sein Schritt nicht gezeichnet wurde. Jetzt steht alles bis 260 m im ersten Bild. Auch gerichtet: Mit dem Fernrohr und bei engem Blickwinkel fehlten die Bäume ab 165 m, bis ihr Fernbild griff.
- **Stand 26. Dezember, 10:30 UTC:** Neuer Körper der Menschen ist eingemischt (`Body.h`, `koerper.bin`, `figur.glsl`, 12 Körpertests grün), im Browser aber noch nicht angeschlossen (`koerperOeffnen` in `Web/spiel.cpp`, Datei in `start.js`, `paket.sh`, `spiel.sh` fehlen); Köpfe noch kahl, Frisuren laufen als Auftrag `haare` (`w/haare2`). **Dörfer:** Von den acht Gebieten hat nur der Nebelwald sein Dorf (Heimholz); die anderen sieben sind leere Hüllen (`Private/Hamlets/<Dorf>Bau.cpp`, `Private/Folk/<Dorf>.cpp`) und werden jetzt gebaut: Auftrag `doerfer` (`w/doerfer`: Aschbrunn, Stundenbrunn, Siebenwimpel, Winterruh) und `doerfer-ost` (`w/doerfer-ost`: Ebbe, Windhalm, Rosenried). **Nachtwesen:** Wunsch des Besitzers vom 26. Dezember: je Gebiet mindestens zwei eigene, einfache Nachtwesen, nach aussen hin stärker und zäher; Auftrag `nachtwesen` (`w/nachtwesen`). **Bilder aus dem laufenden Spiel in den Gebieten:** Die gestreiften «Vorhänge» um die Figur waren kein Fehler, sondern die Sturmwand um gesperrte Gebiete (`RegionStage.cpp`, `shutLands`); wer für ein Bild mit `bildOrt` hinter die Sperre springt, muss vorher die Tore öffnen (`merke("tor.<gebiet>", 1)`). `bildOrt` nimmt Gier und Neigung im Bogenmass. Offen bleibt der Speicher: im Gebiet braucht der Browser hier 5 bis 7 GB über alle Prozesse (grösster 2,3 GB) bei Güte leicht, weil alle Pflanzenarten aller Gebiete beim Start geladen werden und nur die Nahstufe ausgeführt wird.
- **Stand 26. Dezember, 09:15 UTC:** Boss-Waffen (Gerüst und fünf Wellen: eigene Gestalt, eigene Spur, Signatur-Fertigkeit je Hüter) sind aus `w/relikte` eingemischt; alle Kerntests laufen durch (467). Die Browserprobe (`Tests/browser.mjs`) läuft mit allen Teilen durch. Gefunden und gerichtet: dritter Fertigkeitsknopf am Handy überdeckte den zweiten; nach dem Neuladen meldete das Spiel «anderswo offen», weil die alte Seite die Sperre noch hielt (`Web/speicher.js` wartet jetzt bis vier Sekunden); «zurück» am Controller schloss das Pausenmenü nicht, solange darüber eine Meldung stand (`Web/ui/ui.js`). Zwei Prüfungen waren selbst veraltet: die Selbstsicherung liegt seit dem Speicherumbau unter `plaetze`/`staende`, nicht mehr unter `datei:auto`, und während des sechs Sekunden langen Vorspanns sichert das Spiel absichtlich nicht. Offen: Bilder der bepflanzten Gebiete aus dem laufenden Spiel und Bildrate dort; sechste Welle der Waffen (Portal-Hüter); `Tests/unreal/check.sh` und die übrigen Web-Proben auf diesem Stand.
- **Stand 26. Dezember, 00:20 UTC:** Pflanzen aller acht Gebiete sind in `w/vereint` (Küste 22 Arten, Grasmeer 19, Asche 23, Dorn 14, Uhr 17, Glas 19, Frost 18; dicht, mit Wäldern, weil der Besitzer die Welt «nicht so karg» und «viele bäume» will). `Tests/flora_tests.cpp` prüft Mindestmengen und Dreiecksgrenzen je Art; Ginster, Tamariske, Weissdorn, Mangrove und die Halmdichte im Grasmeer wurden dafür nachgestellt. Im laufenden Browserspiel sind die neuen Pflanzen noch nicht angesehen und die Bildrate dort ist nicht gemessen. Am Handy erscheinen die Griffe jetzt bei jedem Antippen (auch wenn der erste Finger eine Tafel trifft); die Browserprobe setzte die Klinge vor dem Spielbeginn vom Titel aus und verlor sie, das ist in `Tests/browser.mjs` gerichtet. Boss-Waffen: Gerüst und drei Wellen in `w/relikte`, noch nicht eingemischt.
- **Stand 25. Dezember, 22:40 UTC:** In `w/vereint` sind alle fünf Endbosse und 18 Baukasten-Hüter eingemischt (dazu Mahlgast, Nyxar, Aurelion: 26 gebaut). Der Besitzer nimmt die Baukasten-Hüter im Aussehen noch nicht an («nur das modell ohne details»): Detailrunde läuft in `w/bau-leib` (Haut, Kleinteile, Umgebungsleben) und `w/bau-regeln` (eigene Effekte je Hüter, Warnflächen in Hüterfarbe). Bilder für den Besitzer nur aus dem echten Zeichner (`bossbild.sh`, höchstens drei je Aufruf), nie Rasterskizzen. Eldorn: nur noch Browserbilder der neuen Züge offen. Der Test «jeder Zug trifft» ist in vier Teile geteilt, weil er mit 23 Hütern auf belegtem Rechner über die Zeit lief. Laufend: `w/relikte` (Boss-Waffen), `w/pflanzen-rest` (Asche, Dorn, Uhr, Standorte Glas und Frost, Test), `w/pflanzen-kueste` (Küste, Grasmeer).
- **Kahle Gebiete (25. Dezember, spät):** Der Besitzer sah einen leeren braunen Hang der Aschelande. Ursache: `Private/Flora/Asche.cpp`, `Dorn.cpp`, `Uhr.cpp`, `Kueste.cpp`, `Gras.cpp` sind leere Hüllen, nur Nebelwald, Glasgrat und Frostgipfel haben Pflanzen und Felsen. Vor dem Launch bekommt jedes der fünf eine einfache, aber volle Ausstattung (`w/pflanzen-rest`, Test `Tests/flora_tests.cpp`).
- **Boss-Waffen (25. Dezember, spät):** Der Besitzer will sie vor dem Launch einzigartig, «mit den besten vfx animationen», auch wenn sich der Launch verschiebt: je Waffe eigene Gestalt, eigene Spur, eine Signatur-Fertigkeit (`w/relikte`, Auftrag und Reihenfolge der Wellen im Merkzettel der Sitzung; heute haben sie nur Namen und Werte, `relicDefs()` in `Items.cpp`).
- **Nach dem Launch, in dieser Reihenfolge (Entscheide des Besitzers vom 25. Dezember; der späteste: «bosse sind dann weniger wichtig als natur»):** zuerst die Natur aller Gebiete auf den Stand von Nebelwald, Elysara und Umbrael (volle Artenzahl, Wahrzeichen, Bodendetails, keine kahle Fläche), dann der neue Charakter mit Editor, dann die halbfertigen Hüter (was beim Launch noch in `w/boss-<id>` oder als Platzhalter steht), danach Anmeldung (Dienst noch nicht gewählt), Landkauf, Dörfer der übrigen sechs Gebiete, restliche Hüter, zweite Hälfte der Geschichte. Der Launch wartet nicht auf unfertige Hüter: hinein kommt, was fertig ist.

Gemessen am 25. Dezember (Software-Grafik in der Cloud, Güte `leicht`, 640 × 360): Das frei laufende Spiel (`?sofort=1`) braucht im Tal und im Nebelwald mit offenen Toren rund 0,9 GB im Seitenprozess, alle Land- und Waldkacheln geladen, ohne Wachstum. Wer dagegen mit `?probe=1` jedes Bild einzeln über Playwright auslöst, bläht Browser- und Seitenprozess um mehrere GB auf; das ist eine Eigenheit dieser Messart, kein Fehler des Spiels. Bilder von Orten holt man darum aus dem frei laufenden Spiel: hinstellen (`bildOrt`), warten, Bildschirmfoto.

Behoben am 25. Dezember: Der Klangvorrat zählt jetzt mit, was im Eingang liegt (`node Tests/klang_vorrat.mjs`); die Ortstafel wartet, bis ein grosser Moment vorbei ist (noch nicht im Browser angesehen).

## Neuer Körper der Menschen (Zweig `w/koerper`, Stand 26. Dezember 2026)

Grundlage für die neue Spielfigur mit Baukasten; Kleidung, Haare, Rüstung, Held und Regung bauen darauf. Die alte Figur bleibt, bis `bodyReady()` wahr ist.

- **Daten:** `Tools/koerper/netz.py` rechnet aus dem Grundnetz hm08 (CC0, `Tools/koerper/LIZENZ.txt`) die Datei `Source/AetheriaCore/Data/koerper.bin` (2,3 MB, gepackt 1,2 MB): 13 380 Hautpunkte, 112 Formen, 53 Knochen plus 14 Helfer und 22 Gesichtsknochen, 14 Mimikkanäle, drei Stufen, schlichtes Unterkleid, Masken und eine Gesichtskarte in Metern.
- **Kern (`Public/Aether/Body.h`, nur erweitert):** `loadBody` liest die Datei (kaputte Daten werden abgelehnt), `bodyFit` mischt einen Körper aus 51 Reglern und vier Völkern (rund 2,5 ms), `bodyRig`/`bodyPose`/`bodyStance` liefern Knochen, Mimik und zwölf feste Haltungen, `bodyMesh` das Netz in drei Stufen mit verdeckbaren Zonen, `skinRay`/`skinNear`/`skinRound`/`spotWeights` Orte auf der Haut für alles, was darauf sitzt. Neu in `BodyLook`: `hair`, `browInk`, `crop`, `stubble`; neu in `BodyFit`: `end`, `inner`, `extra`, `faceScale`, `lidGain`, `jaw`, `lidEdge`.
- **Zeichner:** `Web/bild/haut/figur.glsl` malt Haut, Augen, Mund, Wimpern, Nägel und Unterkleid; Brauen, geschorenes Haar, Bartschatten, Sommersprossen, drei Narben, vier Bemalungen, Altersfalten und die Zeichen der Völker entstehen auf der Gesichtskarte.
- **Geprüft:** `Tests/body_tests.cpp` (9 Tests, `Tools/run_tests.sh Koerper`). Bilder aus dem echten Zeichner mit `out/cc/aether_koerper bild …` und `Tools/Preview/probe.mjs` (Aufruf im Kopf von `Tests/tools/koerper.cpp`); Bogen in `Docs/Bilder/koerper.jpg`.
- **Offen:** `koerper.bin` wird im Browser noch nicht geladen (`Web/start.js`, `Web/spiel.cpp`, `Web/paket.sh`, `Web/licht.mjs`: holen, `loadBody` rufen), darum zeigt das Spiel noch die alte Figur. Stufe 1 hat rund 6100 statt 4500 Ecken. Bei ganz gehobenen Armen dehnen sich hinten an der Achsel einzelne Kanten bis zum Fünf- bis Achtfachen. Köpfe sind kahl oder geschoren, bis die Haare eingemischt sind. In Unreal nicht angeschlossen.

## Boss-Waffen: 37 einzigartige Stücke (Zweig `w/relikte`, 26. Dezember)

- Jede der 37 Boss-Waffen (`relicDefs` in `Items.cpp`, `enum Relik`) hat eine eigene Gestalt mit beweglichem Teil (`RelicBody.cpp`), eine eigene Spur und eigene Treffer sowie eine benannte Signatur, die die dritte Fertigkeit ihrer Art ersetzt (`Arms::signature` in `Relics.cpp`, Bühne in `RelicShow.cpp`). Name und ein Satz zur Signatur stehen am Gegenstand. Aufbau in `Docs/Architektur.md`, Zeile «Boss-Waffen».
- Regeln im Kern: Felder können wandern, wachsen, drehen, einem Ziel folgen und am Ende Splitter werfen; Feldarten 0 bis 9 in `Arms.h` (neu am 26. Dezember: Chor, Linie, Kern). Stärke jeder Signatur zwischen 0,7 und 1,3 der ersetzten Fertigkeit, gemessen an der Übungspuppe.
- Geprüft: `./out/cc/aether_tests "Waffen"` 16 von 16, `"Beute"` 14 von 14, `"Kampf"` 23 von 23 (nativ). Tests `relikt_*` in `Tests/arms_tests.cpp`: Tafel, Mass und Muster jeder Signatur, Bühne (Formen, Stücke, Stoss, Spurpaare), Kernregeln der sechsten Welle, gemeinsames Spiel, alter Spielstand.
- Als Bild angesehen (neuer Zeichner, Szenen `gestalt<boss>`, `hieb<boss>`, `signatur<boss>` in `Tests/tools/scene.cpp`): siehe Bericht der Sitzung. Nicht geprüft: Browser und WebAssembly (kein Bau in diesem Zweig), `Web/ui/laden.js` zeigt den Signaturnamen ungesehen, die Unreal-Schicht zeichnet Boss-Waffen nur mit den Effekten ihrer Art in den Farben der Waffe.
- Lesbarkeit: Bei fünf Signaturen verdeckte der Effekt Figur oder Gegner; nachgebessert sind Sturmritt (Staub nur noch ein dünner Kranz von 0,4 s statt einer Wolke, weniger Nachlicht), Krönung (Krone schwebt über dem Kopf), Schattenfechten (Schatten durchscheinend und mit Abstand), Die Naht (Licht aus dem Spalt nur hüfthoch) und Lichtraub (kleiner Schein bei der Rückkehr).
- Offen: Der Boden leuchtet beim Sturmritt noch rund zwei Sekunden grell gelbgrün, die Steinwesen wirken darin blass (lesbar, aber nicht schön).
- Offen: Ormund (Ebbe und Flut) und Eldorn (Drei Jahreszeiten) hat noch niemand als Bild gesehen. Vharoks zweite und dritte Schmiedeform sind nicht gerendert, ebenso das längere Nachspiel von Kahlschnitt, Stunde um Stunde und Drachensteigen.

## Haare, Bärte und Brauen (Zweig `w/haare2`, Stand 26. Dezember 2026)

Sitzt auf dem neuen Körper und wird mit ihm zusammen im Browser sichtbar; im Spiel noch nicht angeschlossen.

- **Kern (`Public/Aether/Hair.h`):** 20 Frisuren (samt kahl und Stoppeln), 9 Bärte (samt ohne und Stoppeln), sechs Brauenformen, zwölf Farbtöne je Volk. `hairMesh` baut ein Netz auf der echten Kopfhaut in drei Stufen (nah 6000 bis 14 000 Dreiecke), `hairSkin` malt passend geschorenes Haar und Bartschatten auf die Haut, `kUnderHelm` legt jede Frisur flach an.
- **Bewegung (`HairSim`):** Ketten aus Zusatzknochen, gerechnet im Rahmen des Kopfs. Der Kopf ist eine Karte aus Abständen, Hals, Schultern und Rücken sind Kapseln. Im Stand ohne Wind schläft die Rechnung ein (rund 0,002 ms), in Bewegung rund 0,02 bis 0,03 ms je Figur.
- **Zeichner:** `Web/bild/haut/haar.glsl` malt Bündel und einzelne Haare, helle Züge, graue Haare, spitze Enden und zwei Glanzbänder.
- **Geprüft:** `Tests/hair_tests.cpp` (9 Tests, `Tools/run_tests.sh Haar`), Bilder aus dem echten Zeichner mit `out/cc/aether_haare bild …` (Aufruf im Kopf von `Tests/tools/haare.cpp`).
- **Offen:** Stoppelkorn auf geschorenen Seiten, weicher Rand der Vollbärte an den Wangen, Wölbung über den Ohren bei offenem Haar, zwei Zöpfe knicken im Gegenwind auf der Schulter. Noch nicht im Bild geprüft: unter Helm, grobe Stufen, Bewegung im laufenden Spiel.

## Held und Baukasten (Zweig `w/held2`, Stand 27. Dezember 2026)

Neues Spiel: sechs Helden stehen auf dem Balkon der Weberei (Seline, Risch, Zora, Elio, Aita, Melk). Man geht mit einem davon los, gestaltet ihn um oder beginnt frei. Danach kommt der gewohnte Vorspann.

- **Baukasten:** Volk, Körper, Gesicht, Haar, Farbe, Kleidung, Name; dazu Stimme, erste Waffe und Startwerte. Drehen, Näherkommen, drei Lichter, Zufall je Bereich, Rückgängig, Vergleichen. Maus, Tasten, Controller, Finger.
- **Haltung:** in der Wahl steht jeder Held anders (Hüfte, Gürtel, verschränkt, gefaltet, Hand am Kragen), die fünf anderen versetzt dahinter.
- **Figur im Spiel:** alle Menschen tragen den neuen Körper mit Haar und echten Kleidern. Die Bewohner der acht Dörfer um das Tal tragen ihre Tracht. Ohne Körperdatei bleibt die alte Figur.
- **Spielstände und Netz:** Aussehen in `p.<id>.aus.*`. Alte Stände fragen beim ersten Laden einmal, «Später» lässt alles beim Alten. `kNetVersion` ist 15.
- **Aufwand:** nah höchstens 28 000 Dreiecke für Haut und Kleid, dazu 8600 bis 18 500 Haar; ab 9 m rund 9000 bis 11 300 und 3500 bis 7600; ab 32 m unter 4000 und 900 bis 2000.
- **27. Dezember, Arbeit am Helden ruht:** Ruhehaltung, Mantel, Rolle, Haar und Fell gerichtet. «Morgen» auf der Bühne ist 9.2 Uhr (vorher stand der Hügel vor der Sonne) mit weichem Fülllicht; gemerkte Linien der Kantenglättung scheinen nicht mehr durch Figuren; die Auswahlnaht folgt der einfahrenden Seite. Diese drei sind gebaut, im Bild aber noch nicht geprüft: beim nächsten Spielbau Heldenwahl und Baukasten ansehen. Sichtbare Rüstungen sind nicht angefangen, Vorarbeit in `w/ruestung` (`Docs/Ruestungen.md`), Haken in `Hero.cpp`.
- **Offen:** Browserprobe mit den Behebungen vom 27. Dezember (die Heldenwahl selbst lief im echten Spiel, davor). Der Spiegel im eigenen Haus, an dem man das Aussehen später ändert, fehlt. Eigene Kostüme für jeden Dorfmenschen stehen noch aus. Neue Hosenfalten und der neue Pelzkragen sind gebaut, aber noch nicht im echten Zeichner angesehen.

## Kleider auf dem neuen Körper (Zweig `w/kleid`, Stand 26. Dezember 2026)

Zweite Runde. Die Brücke von der Figur zu den 53 Knochen liegt in `w/held2` (`HeroStage.h`), dieser Zweig enthält sie nicht.

- **Kern (`Public/Aether/Wear.h`, `Private/Wear/`):** 39 Stücke. `outfitMesh` schneidert sie auf die Haut des jeweiligen Körpers (Dicke, Saum, Naht, Falten, drei Stufen) und nennt in `hides` die Hautzonen, die `bodyMesh` weglassen darf. `WearSim` bewegt Schoss, Rock, Umhang und Schal über Ketten, im Stand schlafen sie; `wearRest` ist die starre Form für ferne Figuren.
- **Arme und weite Röcke:** `wearClear(kleid, pose, arme)` spreizt die Arme so weit, dass die Hände neben dem Stoff hängen. Aufruf nach der Haltung und vor `bodyPose`; einen Arm, der etwas hält, über `arme` ausnehmen.
- **Stücke der zweiten Runde (`More.cpp`):** Bluse, Weste, Lederkoller, Fischerjacke, langer Mantel, kurzer Rock, Bergstiefel, Fellstiefel, Sandalen, Fingerlinge, Armriemen, breiter Gürtel, kurzer Umhang, Schulterumhang, Pelzkragen, Stirnband.
- **Trachten:** `regionWear(gebiet, art, samen)` kleidet die Dorfleute der acht Gebiete (0 nebel bis 7 uhr, Art 0 Rock oder Robe, 1 Hose) mit eigenen Farben, eigenem Webmuster am Saum und ein bis zwei Kleinteilen. Noch von niemandem aufgerufen.
- **Zeichner:** `Web/bild/haut/kleid.glsl` malt Gewebe, Leder, Wolle und Filz.
- **Geprüft:** `Tests/wear_tests.cpp` (`Tools/run_tests.sh Kleidung`, `Tools/run_tests.sh Bewegung:`). Bilder aus dem echten Zeichner mit `out/cc/aether_kleid bild …` (Aufruf im Kopf von `Tests/tools/kleid.cpp`, Szenen `stuecke1`, `stuecke2`, `tracht1` bis `tracht4`).
- **Grenze:** Die 28 000 Dreiecke nah gelten für Haut und Kleid. Das Haar kommt mit 13 000 bis 19 000 dazu. Wer blosse Hände und blosse Füsse zugleich zeigt und viel trägt, kann knapp darüber liegen.
- **Offen:** In der tiefen Hocke berühren die Oberschenkel die Ärmel. Die Robe ist zum Tragen über dem Hemd geschnitten, allein getragen scheint an der Schulter Haut durch. Sandalen reichen 8 mm unter die Fusssohle. Auf der Schürze bleiben ein, zwei dunkle Punkte. Die Borte am Schulterumhang ist vorn an der Ecke unsauber. Die Trachten sind erst im Stand gezeichnet, nicht in Bewegung. Die volle Testreihe lief auf diesem Zweig nie zu Ende (Speicher)

## Browserspiel: Kern, Takt und Steuerung

- `Web/spiel.cpp` und `Web/spiel.js` laufen auf `Session` und `Frame`: Titel, Menüs, Reden, Bauen, Kampf, Sichern und Laden gehen im Browser durch dieselben Regeln wie überall. Der neue Zeichner `Web/bild` ist der Normalfall, der alte Betrachter kommt nur mit `?bild=alt`. Anzeige (`Web/ui`) und Klang (`Web/klang`) sind angeschlossen. Aufbau in `Docs/Web-Aufbau.md`, Abschnitte 7 bis 9.
- Steuerung: Tastatur und Maus, Controller, Touch. Ziel erfassen mit T (Kern: `Lock.h`), wechseln mit Mausschwung oder rechtem Knüppel. Eine Taste, die innerhalb eines Bildes gedrückt und losgelassen wird, geht nicht verloren.
- Start: Die Welt entsteht in zehn Teilen (`World::buildPart`), wartende Häute liegen fertig in `vorrat.bin`. Wer der Welt etwas hinzufügt, reiht es in `buildPart` ein. Nach dem Bauen gibt die Welt ihre Reserven frei: `Geo::col` ist danach leer, die Dreiecke liegen nur noch in `World::col`.
- Prüfen: `Web/spiel.sh` baut nach `out/web/spiel`, danach `node Tests/browser.mjs [spiel menue finger pad laden alt stoerung]` (echte Seite in Chromium, `BILDER=ordner` legt Bilder ab), `node Tests/kernzeit.mjs` (Rechenzeit des Kerns je Bild) und `node Tests/web/oberflaeche.mjs`. Bau und Browser nie zugleich, beide brauchen viel Speicher.
- Offen: echte Geräte und echte Grafikkarten. In der Cloud zeichnet der Prozessor, Bildraten von dort sagen nichts über einen PC. Die Live-Seite ist unverändert.

## Titel, Spielstände, Pause und Einstellungen im Browser

- Neue Seiten in `Web/ui`: Titelseite, Spielstände, Pause, Einstellungen, Mitwirkende, gemeinsames Spiel. `Web/speicher.js` hält acht Plätze, Schnellstand und Selbstsicherung mit je zwei Vorgängern, der alte Browserstand zieht ohne Verlust um. Aufbau und Prüfbefehle in `Docs/Web-Aufbau.md`, Abschnitt 7.
- Angeschlossen an `Web/spiel.js` und `Web/spiel.cpp`. Ein neues Spiel verdrängt kein anderes mehr, Weggeräumtes bleibt 14 Tage im Korb, Bildqualität und Bewegungsunschärfe wirken hinter dem offenen Menü, jede Seite steht auch hochkant (390 × 844).
- @@GEPRUEFT@@
- Offen: Für Konto und gemeinsames Spiel ist noch kein Dienst gewählt, die Seiten sagen das offen. Nichts davon ist auf einem echten Telefon oder mit einem echten Controller gesehen.

## Oberfläche im Browser, Grundlage

- `Web/ui` enthält die Bausteine und die Anzeige im Spiel und im Kampf (Vertrag in `Docs/Web-Aufbau.md`, Abschnitt 7), `HudData` im Kern liefert die Daten. Geprüft mit `Tests/uidata_tests.cpp` und `Tests/web/oberflaeche.mjs`, Bilder über echten Spielszenen angesehen.
- Nach der Abnahme nachgebessert: Schadenszahl gleich wirklicher Schaden, Bündel mit Grenze, Zielzeichen ohne Sprung, Fortschritt beim Halten und Laden, ein Satz Griffe für Finger, Papier antippbar, Gespräch und Untertitel liegen auf nichts, eigene Farbwahl für Blauschwäche, Beere statt Rot für Gegner, Papier ohne sichtbare Kacheln.
- Angeschlossen an `Web/spiel.cpp` und im laufenden Spiel geprüft. Offen: echte Geräte. Bis eine Seite ihren Ersatz hat, zeichnet sie der Kern weiter selbst.

**Wer hier weiterarbeitet, liest zuerst `Docs/Uebergabe.md`.** Neue Richtung seit dem 24. Dezember 2026: neue Figuren mit Editor und Helden, Anmeldung, Beute und Rüstungen, Landkauf, viele Bosse.

Letzter Stand: 25. Dezember 2026. Diese Datei zuerst lesen, wenn die Arbeit weitergeht, und am Ende jeder Sitzung nachführen.

## Vorgaben in Kürze

Verbindlich ist der Masterprompt des Projekts (liegt nicht im Repository, weil dieses öffentlich ist; für neue Sitzungen bitte anhängen). Die wichtigsten Punkte:

- Ziel ist seit dem 24. Dezember 2026 der Browser (three.js, Kern als WebAssembly), spielbar mit Maus und Tastatur, Controller und Fingern. Die Unreal-Schicht ruht: Der Stand vom 23. Dezember 2026 baut und startet in Unreal 5.9 (`Docs/Unreal.md`), alles Spätere ist dort nicht angeschlossen und nie gesehen.
- Jeder sichtbare Ort ist erreichbar, jedes Haus von innen begehbar. Keine Kulissen.
- Vorrang bei Zeitkonflikten: Erreichbarkeit, dann Bewegung und Magie, dann Folgen im Dorf, zuletzt Bildkomposition. Neue Flächen erst, wenn das erste Tal diese Ziele erfüllt.
- Alpine Landschaft, Manga-Linie, Licht eines gemalten Anime-Films. Gletscherblau im Schatten, Honiglicht auf Holz, Salbei auf den Wiesen, Zinnober nur für Drachen, Schnüre, Wimpel.
- Deutsche Oberfläche in Schweizer Schreibung, nur eigene oder frei nutzbare Inhalte.

## Was geprüft ist

Zeichen: **T** automatischer Test, **B** Bild aus dem Vorschau-Renderer angesehen, **N** Probelauf gegen den Nachbau der Engine. In der echten Engine (5.9) gesehen sind bisher Titelbild, Menüs, Mühlenhaus, Dorf bei Regen und Nacht, Grotte, Elysara, Umbrael, Klinge und der Anfang des Bosskampfs; die Spalte «Unreal» ändert sich erst, wenn ein Punkt dort durchgespielt ist.

| Abnahmepunkt | Kern | Unreal |
| --- | --- | --- |
| Vom Balkon jeden Bau erreichen, jedes Geschoss besuchen, zurück | T: jeder Ort wird mit der Figur hin und zurück gelaufen | N |
| Wasserfall auf beiden Wegen, Schütz mit beiden Methoden, Turm zuerst | T: beide Wege, beide Methoden, alle 2560 Auftragszustände enden lösbar | N |
| Kette Schütz, Rinne, Rad, Webstuhl und wieder Stillstand | T, B, Klang gemessen | N |
| Sprung, Windtritt, Gleiter, Landung, Dachluke; Schwung bleibt | T bei 30 bis 240 Hz, B | N |
| Anbauen, einrichten, speichern, laden; Wege der Bewohner stimmen | T | N |
| Jede Kraft hat Haltung, Wirkung und Reaktion | T für die Wirkung, B für die Haltung | N |
| Lärchenturm und Klangturm: jeder Raum zu Fuss erreichbar, eigene Aufgabe, jede Reihenfolge möglich | T, B | N |
| Himmelsband: zu Fuss überqueren, von unten ansehen, nach dem Laden wieder benutzen | T: alle drei Strecken hin und zurück, Umleiten, Schlitten, Koop mit Gästen; B bei Tag, Nacht, von unten | N |
| Frachtgondel: zu Fuss einsteigen, zum Turm fahren, auf die Galerie gehen, zurück; zwei Gondeln weichen aus | T bei 30 und 120 Hz, B | N |
| Alle acht Kräfte ausserhalb ihrer Aufgabe: Hauswand, Bach, fahrende Gondel, Innenräume, 39 Laternen, Freunde im Weg | T, dazu 2520 zufällige Einsätze; B für Ranke und Faden | N |
| Töpfern, Garten, Vorrat, Fest: jeder Schritt selbst, dann durch Bewohner; volle Lager halten an; nichts blockiert für immer | T, dazu zufällige Abläufe; B | N |
| Säumerstollen: Verbruch heben (Steinhub), Seile in der richtigen Reihenfolge spannen (Echoblick hilft), Wetterschleuse öffnen (Frostpfad), im Aufwind durch den Schacht oder über 253 Stufen zur Windkrone; danach Laternen und Tausch durch die Bewohner | T von beiden Seiten, alle 24 Reihenfolgen, Sturz in Kluft und Schacht, Koop durch einen Gast; B | N |
| Frachtpaket: kommt nach der ersten Glocke täglich am Kastendrachen, wird mit dem Lichtfaden herangezogen oder im Gleitflug gegriffen; Ware im Lager, Brief an der Schnur im Lagerhaus | T: freie Bahn den ganzen Tag, jeder Inhalt, loslassen, Hindernis, Laden mitten im Zug, Koop mit zwei Gästen zugleich; B | N |
| Zweig Weberei: zweite Spindel, Fenja webt, dann eine von drei Meisterschaften mit eigener Folge. Windfeste Segel → Segelkranz mit Aufwind auf der Windtenne; Musterstoffe → Banner an jedem Haus, Muster vor Ort wählbar; Brückenseile → Seilerbahn und Hängebrücke am Wasserfall | T: Kauf, Ausschluss, Wirkung auf den Gleiter, jede neue Fläche zu Fuss, Banner neben Wegen und Türen, Speichern; B | N |
| Zweig Töpferei: Ilda, dann eine von drei Meisterschaften mit eigener Folge. Glasierte Rinnen → Talrutsche vom Plateau in den Töpferweiher; Lichtkrüge → Wurfbahn mit drehendem Scheibenrad; Kacheln → Badehaus mit eingelassenem Becken, neun Sitzplätzen und Wärme, die nachwirkt | T: Kauf, Ausschluss, freie Bahn, Fahrt und Bestzeit, Wurfbahn und Treffer, Licht gegen Nachtwesen, jeder Raum zu Fuss, Hinsetzen und Aufstehen auf jedem Platz, Trocknen, Heizen, Abend der Bewohner, Koop mit zwei Gästen, Speichern; B; Klänge gemessen | N |
| Nachtwache: Klinge aus der Zimmerei, Dreierfolge, Lichtstich, Sonnenwirbel, Sturzklinge, Lichtwelle, Windsprung; Russling, Dunkelfalter, Steinmahr; Beute wird zu fünf Ausbauten mit Gabelung (Wachlaternen oder Lockfeuer) | T: jeder Hieb, jede Wesenart, Ansage vor jedem Angriff, Laternen schützen, Niederlage nimmt nichts, drei Wellen am Lockfeuer, Koop mit zwei Gästen; B für Hiebe, Wesen, Feuer, Anzeige; Klänge gemessen | N |
| Tagebuch zeigt den Ausbau nach sieben Zweigen, der rote Faden gabelt sich bei den Meisterschaften | T in drei Bildformaten, jeder Eintrag mit Tasten erreichbar; B | N |
| Drei Welten: mit dem Himmelsstrom hinauf, vom Inselrand zurück ins Tal springen, durch den Schlund hinab und im Aufwind zurück; alle Wege oben und unten zu Fuss; kein Bauen ausserhalb des Tals | T: jeder Übergang mit normaler Eingabe, geschlossene Netze, Strahlen gegen langsame Suche, Rand der Welt, Speichern in jeder Welt, Koop mit drei Personen in drei Welten; B | N |
| Auftakt der Geschichte: nach dem Himmelsband antworten zwei fremde Glocken, die Inseln treten aus dem Dunst; Drachen am Siegelstein, Lied der Kristalle; Himmel oder Tiefe zuerst | T: beide Reihenfolgen, Abbruch in jeder Szene, fünf alte Spielstände, falsche Töne, Wege zu Fuss, Koop mit drei Gästen und einem Nachzügler; B bei Tag und Nacht | N |
| Der schlafende Lichtbaum: Linse, drei Spiegel, drei verborgene Kristalle, Erwachen, Lichtwege | T: Sichtlinien und Spiegelgesetz, ganzer Ablauf, Wege zu Fuss und im Aufwind, Speichern, Koop mit Gast am Spiegel, Darstellung ohne Sprünge; B bei Tag, Abend und Nacht | N |
| Bosskampf Nyxar: Gang vom Rosenfeld in die Thronhalle, 19 schwebende Pfeiler, drei Stufen, elf Züge mit Ansage am Boden, über elf Meter hohes Wesen mit festen Tritten, eigene Musik, Sieg mit Beute und einem Licht mehr | T: Weg zu Fuss, jeder Zug trifft und lässt eine Antwort zu, Klingen zurückschlagen, Sturz, Einschlafen, Sieg, ganzer Kampf mit Zufallsfigur, alle Zustände ohne ungültige Punkte, Füsse rutschen nicht, Musik im Takt, Koop mit Gast; B die wichtigsten Züge als Bildfolge; Klänge nur gerechnet, nicht gehört; Schwierigkeit nicht von Menschen gespielt | N |
| Bosskampf Aurelion: Stiege zum Sonnenrad, Scheibe aus 19 Stücken, die in Stufe 2 zerbricht, neun Züge, Sonnenfinsternis, drei Himmelssiegel zur Befreiung, weiss-goldener Drache mit sechs Schwingen und schwebender Krone, eigene Musik | T: Weg zu Fuss, Züge treffen und lassen eine Antwort zu, Stufen, Siegel, ganzer Kampf mit Zufallsfigur, alle Zustände ohne ungültige Punkte, Klang und Takt, Koop; V: alle Stufen. Klang nicht gehört |
| Tiere: sieben Arten mit Muskeln, Haut und Fell, dazu Tageslauf, Warnruf, Flucht, Jagd und Revier; Naturbuch im Tagebuch; der Nordlichtfuchs führt zur Wurzelhalle | T: zwei Tage Leben jeder Art, Boden und Wasser, jede Haltung, stehende Füsse, geschlossene Haut, Koop mit zwei Gästen; B für alle Arten und das Naturbuch; Klänge nur gemessen | N für das Netz bei Nacht |
| Vier Dörfer (Valdoria am See, Dreistegen am Bach, Seraphina in Elysara, Nocthollow in Umbrael): je vier begehbare Häuser im Baustil der Landschaft, fünf Leute mit eigenem Tagesplan und eigenen Gesprächen | T: jede Tür, jedes Bett und jeder Arbeitsplatz zu Fuss, je ein ganzer Tag ohne Sprünge, jede Antwort verschieden, Rauch genau aus den Kaminen, Koop; B aussen, innen und aus der Nähe | – |
| Bitten (Nebenquests): jede der zwanzig Personen in den vier Dörfern hat eine eigene Aufgabe, die etwas Sichtbares hinterlässt (Netz, Gedenkstein, Hängematte zum Hineinsetzen, Segelboot, Mühle, Windharfe, Laternen, Chronik …). Seite «Bitten» im Tagebuch, goldener Knoten im Kompass, Freundschaft mit einem Dorf nach fünf Bitten, ab zwei Dörfern ein Licht mehr | T: alle zwanzig vollständig gespielt, jede Stelle zu Fuss erreichbar, Speichern, Koop; B: `valdoria.fund`, `valdoria.dank` und so für jedes Dorf, `ui bitten` | N |
| Nachklänge: sechs begehbare Erinnerungen, Wahl am Webstuhl, Reise am Faden oder vier Aufwinde | T: Sätze und Lesezeit, freie Wege der Figuren, Reihenfolge, Abbruch, Laden mittendrin, beide Enden, Koop mit Gast; B für alle Szenen; Klänge nur gemessen | – |
| Lärchenfall wächst: Kleines Haus, Wohnhaus und Werkhaus im Baumodus, fertig eingerichtet; bis zu sechs neue Leute ziehen zu Fuss ein, das Werkhaus liefert Bretter | T: Bau, Einzug, Schlaf im eigenen Bett, Speichern, Abriss; B | – |
| Bewohner stehen auf dem Boden, wo immer sie arbeiten | T | N |
| Koop: gleicher Zustand für alle, später Beitritt, Abriss | T mit vier Instanzen und Paketverlust | N mit zwei Instanzen |

Dazu: Tagesabläufe aller Bewohner zu Fuss, Regen und Reparatur des Stegs, Kamera in engen Räumen, Fussgleiten, Stoff bei Sturm, alle Menüs mit Tasten und Steuerkreuz in sechs Bildformaten, kaputte Spielstände und Netzpakete, Speicher- und Verhaltenswächter.

## Was vorläufig ist

- **Unreal-Schicht:** baut und startet in 5.9. Was dort schon gesehen ist und was nicht, steht in [Unreal.md](Unreal.md).
- **Licht in Unreal:** in allen drei Welten gesehen, Farben und Belichtung stimmen mit der Vorschau überein. Vergleichsbilder liegen in `Docs/Bilder`.
- **Leistung in Unreal:** 100 bis 300 Bilder je Sekunde bei 1080p (RTX 5080), 1440p nicht gemessen. Rund 2,4 Mio. feste Dreiecke (mit den Dörfern jetzt 2,9 Mio., dort noch nicht gemessen), 265 000 Pflanzen (zusammen etwa 29 Mio. Dreiecke), 30 Lampen, kein Nanite. Was in einer anderen Welt liegt, wird ausgeblendet.
- **Klang und Musik:** vollständig synthetisch, nach Pegel und Spektrum geprüft, noch von niemandem gehört.
- **Figuren, Häuser, Pflanzen:** aus dem Code erzeugt. Sie sind die Endfassung dieser Version, könnten aber später durch modellierte Assets ersetzt werden.
- **Kleine Bildfehler:** Der Mantel wirft beim Windtritt am Saum noch vereinzelt eine harte Falte, und das Knie sticht in rund 2 % der Bilder durch den Stoff (Test «Figur: der Mantel klappt …» misst beides).

## Was noch fehlt

Hier geht es weiter (Stand 24. Dezember 2026, Wunsch: zuerst rasch die spielbare Fassung, dabei die Details nicht vergessen):

1. Detailrunde für die vier Dörfer und die selbst gebauten Häuser: im Kern umgesetzt und geprüft (24. Dezember 2026), in Unreal noch nicht gebaut. Möblierte Stuben je Landschaft, Dächer mit Moos oder Steinen, Brunnen mit Winde, Trog mit laufendem Wasser, Geräte und Gärten um den Platz, Rauch aus jedem Kamin, Klang von Wasser und Feuer. Nahaufnahmen: Szenen `valdoria.nah`, `dreistegen.nah`, `seraphina.nah`, `nocthollow.nah`, `zuzug`.
2. Auf den PC übernehmen, in Unreal 5.9 bauen, Welt neu backen (`aether_editor.headless()`) und ansehen: neuer Nyxar, Aurelion, Dörfer, Häuser. Der Branch `claude/unreal-5.9` enthält beides noch nicht.
3. Nach der spielbaren Fassung: Sternsamen und Tafeln, Sonnengreif, Himmelswal, Rest von Umbrael (`Docs/Heaven-Abyss.md`).


Erste Fassung:

- [x] Projekt in Unreal 5.9 bauen, Übersetzungsfehler beheben, starten
- [ ] In Unreal weiter prüfen: Türme, Nachtwesen, Tiere, ganzer Bosskampf, Klang, Koop, Bildzeiten bei 1440p, packen
- [x] Bauvorschau: Kosten, echter Fussweg der Bewohner, Ansicht aus Augenhöhe vor der Tür und im Raum (`K`)

Zweite Fassung:

- [x] Glockentürme auf Nordkanzel und Südkanzel, begehbar, je mit eigener Aufgabe (Klöppel einhängen, drei Klangsteine anschlagen)
- [x] Himmelsband: begehbarer Lichtweg zwischen zwei Türmen, sechs Sekunden Inszenierung, umleitbar, Handelsschlitten, bleibt nach dem Laden
- [x] Fahrt mit der Frachtgondel von Station zu Station, mit Steg an der Turmgalerie und Ausweiche für die zweite Gondel
- [x] Alle sechs späteren Kräfte: Abnahme ausserhalb ihrer vorgesehenen Aufgabe
- [x] Töpferei mit Flaschenofen (Glutfalter), Garten, Erdkeller mit Eistrog (Frostpfad), Fest an der langen Tafel, Laube über dem Platz (Wurzelruf), neue Bewohnerin Ilda
- [x] Säumerstollen vom Talboden aufs Plateau: verschütteter Gang (Steinhub), Spuren alter Hände an den Seilen (Echoblick), klemmende Wetterschleuse (Frostpfad), Aufwind im Treppenschacht
- [x] Frachtpaket am Drachen mit dem Lichtfaden heranziehen, Post aus vier fernen Regionen
- [x] Nächte mit Wesen, Klinge und Windsprung; Beute wird zu Ausbauten, auf Wunsch friedliche Nächte
- [x] Alte Spielstände: fünf echte Stände aus früheren Fassungen in `Tests/saves`, jeder Lauf lädt sie und spielt eine Minute weiter
- [x] Fundament für drei Welten: Elysara über und Umbrael unter dem Tal im selben Raum, Übergänge ohne Ladebild, Koop über die Welten hinweg. Erreichbar durch den Auftakt der Geschichte
- [x] Bosskampf Umbrael: Nyxar, der Herrscher der Schatten, in der Thronhalle. Regeln `Boss.cpp`, Halle `Throne.cpp`, Gestalt `NyxarGeo.cpp`, Effekte `VfxBoss.cpp`, Musik `Show::bossTune`, Koop-Paket `Lord` (Netzversion 6)
- [ ] Bitten der Dorfleute: im Kern umgesetzt und geprüft (24. Dezember 2026), in Unreal noch nicht gebaut. Als Nächstes: Gebiete, Wesen, Gegner und Magie nach [Heaven-Abyss.md](Heaven-Abyss.md)
- [ ] Hauptgeschichte: Nachklänge der drei Weber und zwei Enden, im Kern umgesetzt und geprüft (24. Dezember 2026), in Unreal noch nicht gebaut
- [ ] Bosskampf Elysara: Aurelion über dem Sonnenrad, im Kern umgesetzt und geprüft, in Unreal noch nicht gebaut. Regeln `Aurelion.cpp`, Ort `Crown.cpp`, Gestalt `AurelionGeo.cpp`, Effekte und Musik `VfxAurelion.cpp`, Koop-Paket `Sun`
- [x] Auftakt der Erweiterung: die vierte und die fünfte Glocke, Yunas Zeichen, Siegelstein und Himmelsstrom, das Lied der Kristalle
- [x] Erste sieben Tierarten mit eigenem Verhalten und das Naturbuch
- [x] Tiere neu gebaut: Körperbau nach echten Vorbildern, Fell und Gefieder, Gesichter, Gang
- [x] Elysara, erste Aufgabe: der schlafende Lichtbaum mit Spiegeln, verborgenen Kristallen und Lichtwegen zwischen den Inseln
- [ ] Erweiterung «Heaven & Abyss»: Himmelswelt und Schattenwelt, Reihenfolge und Stand in [Heaven-Abyss.md](Heaven-Abyss.md)
- [x] Ein vollständiger Entwicklungszweig (Weberei) mit Entscheidung, neuer Tätigkeit und räumlicher Veränderung je Meilenstein, als Muster für alle weiteren

Danach: weitere Produktionszweige, mehr Ausbaustufen (heute 32 von mindestens 1000, geordnet in sieben Zweigen; Weberei, Töpferei und Nachtwache haben eine Gabelung, offen sind Garten, Lager, Gondeln und Dorfplatz), Chronik, Regionen Nebelwald, Spiegelsee, Glasgrat, Wolkenarchipel.

## Protokoll

| Datum | Ergebnis |
| --- | --- |
| 22.12.2026 | Fundament, Welt, Bewegung, Spielsysteme, Figuren, Effekte, Klang, Oberfläche, gemeinsames Spiel, Unreal-Schicht mit Probelauf, automatische Prüfung, Dokumentation |
| 23.12.2026 | Gondelfahrt, Abnahme der Kräfte, Wasser ohne Verzerrung; Töpferei, Garten, Erdkeller, Fest, Laube, Ringpflaster auf dem Dorfplatz; Säumerstollen mit Seilkammer, Treppenschacht und Windkrone; Frachtpaket am Kastendrachen, Briefe im Lagerhaus; Mantel ohne umgeklappte Ecken, Bergdohlen und farbiger Schatten am Himmelsband; Zweig Weberei vollständig (Seilerbahn, Hängebrücke, Windtenne mit Segelkranz, wählbare Banner, zweite Spindel), Tagebuch nach Zweigen, Takt doppelt so schnell; Nachtwache: Klinge mit sieben Hieben, Windsprung, drei Nachtwesen, Beute, fünf Ausbauten, Lockfeuer, Koop-Protokoll 2; Zweig Töpferei vollständig (Talrutsche, Lichtkrüge und Wurfbahn, Kachelofen und Badehaus), Hinsetzen als eigene Bewegung, Fenster von innen nachts durchsichtig, Kamera bleibt vor der Scheibe; sieben Tierarten mit eigenem Verhalten, Naturbuch, Kurbel im Koop hält auch bei verspäteten Paketen; alle Tiere neu gebaut (Muskeln, Haut, Fell, Gefieder, Lider, Gang), neuer Werkstoff `Fur`; Elysara: der schlafende Lichtbaum mit Linse, drei Spiegeln, drei verborgenen Kristallen, Erwachen und fünf Lichtwegen |
| 24.12.2026 | Vier Dörfer mit Einrichtung je Landschaft, eigene Häuser im Dorf, Nyxar neu, Aurelion, zwanzig Bitten, Nachklänge mit zwei Enden, Webseite |

Webseite: https://aetheria-ecru.vercel.app zeigt den Stand als Bilder, das Spiel läuft dort nicht. Sie wird noch nicht bei jedem Push neu gebaut, weil Vercel nicht mit GitHub verbunden ist.

Erkenntnisse, die Zeit sparen:

- Neuer flüchtiger Zustand in `Game` muss in `Game::load` zurückgesetzt werden. Unter Windows laufen alle Tests im selben Prozess, dort fällt es auf, unter Linux nicht.
- Ein Aufwind ohne `swirl` wirft den Gleiter vorn hinaus. `swirl` lässt ihn um die Achse kreisen.

- Ein neuer Ausbau braucht: Zeile in `upgradeDefs()` (mit Zweig, Eltern vor Kindern), Bau in `rebuild()` oder `restock()`, bei eigenem Zustand einen Eintrag in `stockKey`, eine Zeile Gespräch in `talk` und einen Test. Das Tagebuch ordnet ihn von selbst ein.
- Geometrie mit `k.collide = false` trägt niemanden. Dächer, Platten und Tische, auf denen man landen kann, brauchen ein eigenes `colBox`.
- Von Hand gebaute Stoffnetze: Umlaufsinn und Normale müssen zusammenpassen (Test «Stoff: Umlaufsinn …»). Sonst wird die falsche Seite beleuchtet, was nur im Gegenlicht auffällt.
- `Mat::Grass` und `Mat::Foliage` bewegt der Wind, auch im Haus. Flachs und Bündel in Räumen aus `Mat::Rope` bauen.
- `World::waterAt` wird in jedem Teilschritt jeder Figur gefragt. Darum das grobe Raster `Terrain::streamNear`; ohne es kostete die Suche am Bach die halbe Rechenzeit.
- Tests, die mehrere Spieltage rechnen, brauchen mit Speicherwächter auf GitHub bis zum Dreissigfachen. Die Grenze je Test liegt bei 400 s: lieber aufteilen, die Teile laufen nebeneinander.
- Während `Tools/run_tests.sh` baut, keine Kopfdateien ändern. Ein Objekt mit alter Klassengrösse führt zu Abstürzen, die wie Speicherfehler aussehen. Das Skript baut inzwischen nach, wenn es eine solche Änderung bemerkt.
- Nie Zeit mit einem örtlich verschiedenen Tempo multiplizieren. Das Muster zerrt sich dann mit jeder Spielminute stärker; der steile Bach flimmerte nach 30 Minuten nur noch. Wasserflächen tragen darum die Laufzeit des Wassers in `uv.x` (`waterSpeed` in `World.h`). Szene `bachlang` zeigt den Zustand nach 30 Minuten.
- Muster auf Fels und Gelände aus räumlichem Rauschen (`AeNoise3`) bilden. Ein harter Wechsel zwischen zwei Projektionen ergibt senkrechte Nähte.
- Vor dem Hochladen `Tools/run_tests.sh --asan` laufen lassen. Ein Zugriff vor den Listenanfang in `Vfx.cpp` blieb im normalen Lauf unbemerkt und fiel erst auf GitHub auf.
- Alles, was fährt oder vergeht (Gondel, Schlitten, Eis, Steine, Wurzeln), trägt `kTriMoving`. Dort merkt sich die Figur keinen Rückkehrpunkt, und Wurzeln und Steine halten sich nicht daran fest.
- Kräfte zielen mit `Game::aimRay`: Der Strahl geht durch Geländer, aber nicht durch Türen, Fenster und Fahrzeuge. `ray(..., true)` ist nur für die Kamera.
- Wer eine Figur mit einem Fahrzeug bewegt, benutzt `Mover::ride`. Sonst bleiben die Standfüsse in der Welt zurück.
- Tagespläne geben für stehende Bewohner nur Ort und Blickrichtung vor. Die Höhe holt `Game::npcStand` aus der Welt. Vorher standen drei Leute am Platz in der Luft, und Nilo und Fenja steckten beim Drachenhängen im Hang.
- Bei `Mat::Cloth` steuert der Alphawert der Farbe, wie stark der Wind den Punkt bewegt. `hex()` liefert 1. Was fest sitzen soll (Siegel, Bündel, Zeichen), braucht 0 oder denselben Wert wie sein Untergrund.
- Mantel: Biegesteife (`stiff`) gegen umgeklappte Ecken, `legWas` nimmt den Stoff mit, bevor ein schnelles Knie ihn in einem Bild überspringt, und die Tasche wird nach der Rechnung aussen auf den Stoff gelegt. Mehr seitliches Ausweichen am Schenkel senkt die Durchstiche, lässt die Ecke aber wie ein Brett abstehen.
- Volle Farbflächen in der Effektschicht: allen Ecken dieselbe uv geben (Mitte von `Fx::Chip`), so entstehen Silhouetten wie die Bergdohlen ohne neuen Shader.
- Unter Linux hat jeder Test einen eigenen Prozess, unter Windows laufen alle nacheinander im selben. Was ein Test an `Game` verstellt und nicht im Spielstand steht, muss `fresh()` in `Tests/spiel.h` zurücksetzen. Nachstellen: `out/build/aether_tests` ohne `--parallel` (3 Minuten).
- `Desk::play` hält in den Tests die Uhr des Gastgebers an. Wer im Koop-Test etwas prüft, das von der Uhrzeit abhängt, setzt `hoursPerSec` wieder auf den Wert der Gäste.
- Neue Wege heben das Gelände bis etwa drei Meter neben ihrer Mitte an. Ein Weg neben der Lehmgrube hatte Ilda bis zur Hüfte eingegraben.
- Am Felsfuss kann das Felsrauschen unter dem Boden Spalten öffnen. Wo ein Gang beginnt, in `Terrain::density` zuerst auffüllen, dann aushöhlen.
- Das Himmelsband trägt erst, wenn es sichtbar geschlossen ist. Der Zeitplan steht an einer Stelle (`bandTimes` in `Band.h`); Regeln, Pose, Kamera, Klang und Effekte lesen ihn dort.
- `lastSafe` wird auf dem Band nicht gesetzt. Sonst käme man nach einem Sturz dort zurück, wo nach dem Umleiten nichts mehr ist.
- HLSL reserviert `line`, und ein Parameter namens `View` stösst mit Unreals eigenem `View` zusammen. Beides fiel erst bei der Prüfung mit glslang auf.
- Beim Verlassen eines gemeinsamen Spiels muss der Gast als «geht» markiert sein, bis die Karte wechselt, sonst tritt er sofort wieder bei.
- Bergwege mit Kehren brauchen die gewichtete Höhe aus `trailZ()` in `Terrain.cpp`, sonst entstehen zwischen zwei Wegschenkeln Klippen, an denen Bewohner hängen bleiben.
- `Tools/preview.sh` zeigt nur frische Bilder. Nach Änderungen an der Geometrie `-w` setzen.
- Flächen von Hand (`Mesh::quad`): Umlauf `a, b, c` muss mit `cross(b-a, c-a)` zur Normalen passen. Die Schwertscheide war verkehrt gewickelt; man sah durch die Vorderwand die blanke Klinge. Der Test «Figur: Klinge, Scheide und Nachtwesen …» zählt verkehrte Flächen.
- Bilder von Ausbauten mit Lampen: Die Weltdatei der Vorschau kennt nur die ursprünglichen Laternen, `shot.h` gibt darum die gebauten mit.
- Tests der Unreal-Schicht mit `--parallel` starten (so macht es `run_tests.sh`): Nur dann steht die Welt vorab bereit. Einzeln gestartet baut jeder Test sie selbst, unter dem Speicherwächter dauert das über 20 Sekunden.
- Wege, die erst ein Ausbau öffnet: alle Verbindungen in `navGates` eintragen, nicht nur die erste. Untereinander verbundene Punkte ohne Anschluss ziehen Bewohner und die Wegsuche für Anbauten in eine Sackgasse.
- Sitzplätze stehen in `World::seats`. Wer sitzt, meldet im Netz nur den Ort; Blickrichtung und Wasser ergeben sich beim Empfänger aus dem nächsten Platz (`Net::follow`).
- Fensterscheiben tragen in der Farbe die Richtung nach draussen (`glassOut`). Der Shader zeigt das warme Nachtlicht nur von aussen.
- Ereignisse der Figur (`Mover::events`) leert `Session`, nicht `Game::tick`. Tests, die `Show` von Hand treiben, müssen sie jedes Bild selbst leeren, sonst wiederholen sich Effekte.
- Eine unsichtbare Marmorscheibe verschloss den Himmelsquell: `Kit::lathe` legt um runde Teile einen vollen Kasten, auch bei Ringen. Seither gibt es `colSeg`, und der Test «Himmelstempel» vergleicht Stufen, Umgang und Kuppelauge mit dem Bild.
- Gänge mit Knick aus einem Dichtefeld: Die Bodenhöhe aus allen Wegstücken weich mitteln. Nimmt man nur das nächste, entsteht an der Innenseite jeder Kehre eine Stufe, an der man hängen bleibt.
- Szenen der Geschichte laufen nach einer eigenen Uhr je Rechner (`StoryState`). Der Gastgeber setzt die Fakten, ein `Effect`-Ereignis startet die Uhr der Gäste. Wer später beitritt, sieht nur das Ergebnis aus den Fakten.
- Durchscheinende Effekte dürfen nicht durch die Dunstdecke der Inseln (`AeHidden`), sonst verschwinden Ring und Lichtstrahlen vor dem Himmel. In der Vorschau gibt es dafür `fogv`.
- Fehler im Shader zeigt `Tools/preview.sh` nicht als Abbruch. Bleibt ein Bild unverändert, in `out/shoot1.log` und `out/shoot2.log` nachsehen.
- Aufwinde stehen in `g.updrafts` nur bis zum nächsten `tick`, dort werden sie neu aufgebaut. Nie Zeiger darauf behalten. Schmale Säulen halten einen Gleiter nur mit Drall (`swirl`).
- Blütenblätter und Kristalle teilen sich `Mat::Crystal`. Ab `uv.x` 4 zeichnet der Shader ein seidiges Blatt statt eines dunklen Kerns.
- Farbige Drehkörper mit `Kit::lathe` haben je Ring eine Farbe und sehen aus wie eine Zielscheibe. Für weiche Verläufe das Netz mit Farbe je Ecke selbst legen (`lensGeo`).
- Ein Spiegel, der fast in Lichtrichtung steht, kippt bei gleicher Drehung schneller. Das ist richtig so, kein Sprung.
- Bodensuche mit einem Strahl von weit oben trifft unter einer Decke den Boden darüber. Der Nordlichtfuchs blieb deshalb im Wurzelgang stehen. `Game::pad` prüft jetzt erst nach oben.
- Fell aus Karten: Beginnt ein Büschel mit einer geraden Kante, sieht das Tier geschuppt aus. Die Strähnen treten darum versetzt aus der Haut, und aus der Ferne werden sie zu wenigen Locken statt zu einem Keil.
- Eine neue Sorte in `aether_materials.py` muss auch in der Liste von `build()` stehen, sonst entsteht ein leeres Material. `materials_test.py` meldet das als «ohne Ausgang».
- Verhaltenstests laufen unter Linux immer mit denselben Zufallszahlen und finden darum nur, was bei dieser einen Folge passiert. `Game::faunaSeed` nach `bornFauna` setzen (vorher wird es überschrieben) und mehrere Folgen prüfen. So fanden sich: Rucke an Kanten, Hasen, die nach der Flucht nie mehr heimfanden, und Gämsen, die unter einer schrägen Wand steckten.
- `World::ground` kennt im Tal nur das Gelände, nicht die Felsen darauf. Wer wissen will, worauf jemand steht, nimmt einen Strahl gegen `world.col`.
- Im Netz können Bewegungspakete älter sein als die Handlung, die sie überholt. Ein Gast verlor so die Kurbel gleich nach dem Zugreifen; seither hält der Gastgeber den Griff 0,3 s fest (`Peer::grip`).
- Die Welt mit Umgebungsverdeckung zu bauen dauert 8 s, ohne 1 s. Tests benutzen die Fassung ohne, der Probelauf baut sie einmal vor dem Aufteilen.

### Silberhasen auf dem Heimweg

Mit Saat 10 blieb Hase 17 auf dem nächtlichen Rückweg ständig zum Horchen stehen und schlief während der Messung gar nicht. Auf dem Heimweg unterbricht schwache Unruhe den Lauf jetzt nachts nicht mehr. Fluchtauslöser bleiben wirksam. Beide bestehenden Langzeittests «gehetzte Hasen» bestehen nativ (Saat 10 und 28).

### WebAssembly – Testprogramm

`Tools/run_wasm_tests.sh` baut mit Emscripten, CMake und Ninja und startet die Kerntests in Node. Die CI verteilt sie auf vier Teile mit `--teil I/4`. Node liest die Originaldateien über NODERAWFS. Der Speicher wächst bei Bedarf bis 4 GiB, da insbesondere Netztests mehrere Weltkopien halten. Ein einzelner Test mit Gastgeber und zwei Gästen besteht. Der erste Lauf mit 2 GiB brach beim Klangvorrat ab. Vollständige Prüfung läuft noch.

### Speicher der Node-Tests

Die vier langen Node-Läufe brachen nach 42, 73, 49 und 34 bestandenen Prüfungen ab. Jede Gruppe läuft nun in einem eigenen Node-Prozess mit höchstens zwölf Prüfungen. Die Auswahl über `--teil` und Textfilter erfolgt vor der Gruppierung. Der zuvor abgebrochene Test «Koop: alle erleben die Antwort zugleich» besteht in einer frischen Gruppe. Ein leerer Filtertreffer zählt als Fehler.

### Lärchenfall im Browser – erster Abschnitt

`Web/spiel.sh` baut den C++20-Kern mit Emscripten als ES-Modul und übernimmt three.js aus dem Lockfile der Vorschau. `Web/spiel.cpp` übergibt Geometrie, Instanzen, Lichter, Figuren und Kamera direkt aus dem Speicher. Die WebGL-2-Ansicht nutzt die vorhandenen Shader, beide Schattenkarten, Umgebungsverdeckung und Nachbearbeitung. Die Bildervorschau bleibt separat nutzbar.

(Früherer Stand, `Tests/browser.py` ist durch `Tests/browser.mjs` ersetzt.) `python3 Tests/browser.py` hat in Chromium die Welt geladen, die Figur von der Mühle zu Yuna bewegt, ihren Dialog ausgelöst, in IndexedDB gespeichert, die Figur wegbewegt und nach dem Laden ihre Rückkehr geprüft. Der Test prüft die Kernaufrufe und den Browser-Speicher. Er simuliert keine Tastendrücke. Separat wurde das erste Bild der Spielseite bei 860 × 520 in Chromium gerendert und angesehen. Die Figur steht vor der offenen Tür auf dem Mühlenbalkon, Yuna ist drinnen zu sehen.

Die vier Node-Läufe lieferten zunächst 198 bestandene Tests. Die restlichen 96 bestanden in frischen Gruppen. Die Protokolle enthalten insgesamt 294 verschiedene erfolgreiche Testnamen. Keine Aussage zum Stand der GitHub-Actions-Läufe.

Leistung offen. Das unkomprimierte Spielmodul ist rund 3,7 MiB gross. In der Cloud ohne GPU dauerte die Einzelbildprüfung mit SwiftShader unter gleichzeitiger Testlast rund 16 Minuten samt Weltaufbau. Der interaktive Versuch überschritt das Zeitlimit. Keine belastbare Bildrate oder Startzeit für einen Spiele-PC. Noch kein Echtzeitnachweis. Derzeit entstehen Welt und Umgebungsverdeckung beim Start. Bewegte Geometrie wird pro Bild neu aufgebaut. Als Nächstes Licht vorberechnen und die Geometrie über Änderungen aktualisieren. Die Grafikvorgaben bleiben bestehen.

### Abschliessender Linux-Lauf

`AETHER_LAYER_JOBS=1 Tools/run_tests.sh` lief in der Cloud mit Status 0 durch. 294 von 294 Kerntests und 9 von 9 Tests der Unreal-Schicht bestanden. 34 Materialien geprüft, alle 39 Shader mit glslang übersetzt. Beim parallelen Lauf mit fünf Prozessen und einem CPU-Kontingent von vier Kernen überschritt der Bildzeittest zeitweise sein Limit. Die neue optionale Variable regelt ausschliesslich die Prozesszahl dieser Testschicht. Sämtliche Grenzwerte und Prüfungen bleiben unverändert. Unreal selbst ruht.

### Lärchenfall – vorberechnete Umgebungsverdeckung

Beim Web-Build berechnet dasselbe WebAssembly-Modul die Verdeckung mit allen bisherigen Strahlen und speichert die Alpha-Werte in der Genauigkeit des Renderers. Der Browser prüft die Prüfsummen von Kern und Lichtdaten. Bei fehlenden, veralteten oder beschädigten Daten bleibt die vollständige lokale Berechnung verfügbar.

Ein Vergleichslauf ohne gleichzeitiges Rendering in der Cloud ergab 51,722 s mit lokaler Berechnung und 23,724 s mit vorberechneten Daten (rund 54 % kürzer). Gemessen wurde der Kernstart in Node einschliesslich Übergabe und Prüfsummenbildung über die Renderdaten. Download, Kompilierung und Zeichnen fehlen in dieser Messung. Hinzu kommen rund 3,8 MiB unkomprimierte Lichtdaten. Das 15-Sekunden-Ziel ist offen.

`node Tests/licht.mjs` bestätigte identische Ausgaben für 890 Netze samt Instanzen und Lichtquellen. Der Chromium-Test bestand mit den vorberechneten Daten einschliesslich Yunas Dialog und IndexedDB. Das erste Bild wurde bei 860 × 520 in Chromium mit SwiftShader gerendert und angesehen. Der Einzelbildlauf dauerte rund acht Minuten. Keine Aussage zur Bildrate mit einer Hardware-GPU.

Linux-Prüfung der Lichtvorbereitung mit `AETHER_LAYER_JOBS=1 Tools/run_tests.sh` ergab 294/294 Kerntests, 39 übersetzte Shader und 8/9 Tests der Unreal-Schicht. Der Bildzeittest überschritt mit 252,5 ms die Grenze von 120 ms und verfehlte sie isoliert mit drei CPUs knapp. Auf eine CPU gebunden bestand derselbe Test mit 91,1 ms. Keine Änderung an Testgrenzen oder Unreal-Code.

### Paket für Vercel

`Web/paket.sh` stellt die Bilderseite und die Browser-Testversion zusammen. Lokal in Chromium wurde der Einstieg auf der Startseite geprüft. Die Dateien wurden per HTTP abgerufen und mit dem Paket verglichen. Die Prüfsummen für Kern und Licht stimmen. Das Erstellen des Pakets veröffentlicht die Seite noch nicht.

### Erste öffentliche Browser-Testversion

Die Bilderseite und der Einstieg «Lärchenfall spielen» sind auf https://aetheria-ecru.vercel.app/ veröffentlicht. Alle 32 Dateien stimmten beim Abruf mit dem Paket überein. Der Chromium-Test des ausgelieferten Spielkerns bestand mit Bewegung, Yunas Dialog und Speichern und Laden über IndexedDB. Die Echtzeitleistung ist noch offen.
