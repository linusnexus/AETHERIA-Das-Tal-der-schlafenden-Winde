# Übergabe: hier geht es weiter

## Aktuelle Übergabe an Claude – Browser, Aufgabe 1

Auf `claude/elegant-turing-jr0xcf` weiterarbeiten. Stand der Steuerung ist `788a535`. Unreal ruht. Die bisherigen Pläne für Aufgaben 2 bis 7 folgen weiter unten. Die neuesten Browser-Hinweise stehen auch am Ende dieser Datei.

**GitHub und Live-Seite unterscheiden sich.** https://aetheria-ecru.vercel.app/spiel/ zeigt die erste Testversion mit vorberechneter Umgebungsverdeckung. Die neue Touchsteuerung und die Angriffstasten sind auf GitHub, aber noch nicht auf Vercel. Ein Push aktualisiert Vercel nicht automatisch.

**Nächster Schritt:** Auf einem echten Handy den Start, Speicherverbrauch, Hoch- und Querformat und gleichzeitiges Laufen, Umsehen und Angreifen prüfen. Auf PC die Angriffe mit Klinge aus der Zimmerei und Lichtkrug im Spiel ausprobieren. Die aktuellen Tests decken Eingabe und Kern getrennt ab. Kein Nachweis für flüssigen Betrieb auf Mobilgeräten. Volle Grafik beibehalten, vor sichtbaren Abstrichen nachfragen. Für Login und Koop erst nach Rücksprache einen Dienst wählen.

**Reproduzieren:** Mit Emscripten 3.1.69, Node, CMake, Ninja und Playwright für Node mit Chromium im Projektordner ausführen.

```sh
(cd Tools/Preview && npm ci)
bash Web/bauen.sh
Web/spiel.sh
node Tests/kernzeit.mjs
node Tests/browser.mjs
AETHER_LAYER_JOBS=1 Tools/run_tests.sh
Web/paket.sh
```

`Web/bauen.sh` ersetzt das Ausgabeverzeichnis, daher immer vor `Web/spiel.sh` aufrufen. Für eine Freigabe das von `Web/paket.sh` ausgegebene Verzeichnis mit dem bestehenden Vercel-Projekt `aetheria` verbinden. Keine lokalen Zugangsdaten, Vercel-Konfigurationen mit Kontodaten oder generierten Ausgaben einchecken.

Stand 24. Dezember 2026. Zuletzt fertig: Nachklänge (Hauptgeschichte mit zwei Enden), davor zwanzig Bitten, vier Dörfer, Nyxar und Aurelion. Im Kern bestehen alle 294 Tests. Von den neueren Dingen (Dörfer, eigene Häuser, neuer Nyxar, Aurelion, Bitten, Nachklänge) wurde noch nichts in Unreal gebaut.

## Neue Richtung (wichtig)

Das Spiel soll mehr wie Elden Ring und Crimson Desert werden: ein Grund zum Grinden, Land kaufen, Rüstungen in vielen Seltenheiten, viele Bosse. Das hat Vorrang vor allem anderen Geplanten. Details so sorgfältig wie zu Beginn, keine schnellen Platzhalter.

**Alles Bestehende bleibt:** Landschaft, Dörfer, Geschichte, Bauen, Kräfte und alle übrigen Funktionen werden nicht ersetzt oder entfernt. Nur was neu dazukommt, geht in die neue Richtung. Geändert wird das Aussehen der Figuren.

## Einrichten

```
git clone https://github.com/linusnexus/AETHERIA-Das-Tal-der-schlafenden-Winde.git
cd AETHERIA-Das-Tal-der-schlafenden-Winde
git checkout claude/elegant-turing-jr0xcf
(cd Tools/Preview && npm ci)
Tools/run_tests.sh
```

Nötig: Linux, CMake, Ninja, ein C++20-Compiler, clang, Node, Chromium, Python 3 mit numpy und Pillow. Einzelne Tests: `Tools/run_tests.sh Koop`. Die ganze Reihe dauert je nach Rechner einige Minuten.

## Der Kern in Kürze

- `Source/AetheriaCore`: alle Regeln, C++20 ohne Engine, ohne Ausnahmen, Warnungen sind Fehler. Meter, +X vorn, +Y rechts, +Z oben. Neue `.cpp` werden von CMake selbst gefunden (danach `touch Tests/CMakeLists.txt`), neue Testdateien muss man dort eintragen.
- `Source/Aetheria`: dünne Unreal-Schicht, zeigt nur an.
- Zustand steht in `Facts` (`g.f.get/set/has/add`), je Figur unter `p.<id>.<name>`. Fakten werden gespeichert und an Gäste verteilt.
- Muster für eine neue Funktion: `Errand.cpp`/`VfxErrand.cpp` oder `Tale.cpp`/`VfxTale.cpp`. Haken: `...Interacts` und `...Use` in `Game.cpp`, `tick...` in `Game::tick`, `...Works` in `Build.cpp`, der Fakt in `structKey` (`Craft.cpp`), wenn er Gebautes ändert, Effekte in `Vfx.cpp` und `Show.cpp`, Klänge in `Synth.cpp`, Vorschauszenen in `Tests/tools/scene.cpp`.
- Netz: Änderungen am Paketaufbau brauchen eine höhere `kNetVersion` (`Net.h`, jetzt 16). Netzdaten immer prüfen.
- Speichern: `Save.cpp`, eine Zeile je Ding mit Kennbuchstaben. Frei ist zum Beispiel `u`. Unbekannte Zeilen werden übergangen, alte Stände in `Tests/saves` müssen sich immer laden lassen.
- Flüchtigen Zustand in `Game::load` zurücksetzen, sonst schlagen Tests unter Windows fehl.

## Aufgabe 1: Das Spiel im Browser (three.js)

Entscheid vom 24. Dezember 2026: AETHERIA wird direkt im Browser gespielt, ohne Download. **Unreal ruht**, `Source/Aetheria` bleibt im Repo, wird aber nicht weiterentwickelt. Wo `CLAUDE.md` und ältere Dokumente von Unreal als Ziel sprechen, gilt dieser Abschnitt.

**Kein Neuanfang.** Schon vorhanden:

- `Source/AetheriaCore`: alle Regeln, Welt, Figuren, Animationen, Effekte, Klangsynthese und Oberfläche, ohne Engine. Daraus wird mit Emscripten ein WebAssembly-Modul. Spielregeln nie in JavaScript nachbauen.
- `Tools/Preview/viewer.js`: zeigt Geometrie aus dem Kern mit three.js 0.188 und den Shadern aus `Shaders/*.ush`. So entstehen alle Vorschaubilder. Das ist die Vorlage für den Browser-Renderer, heute aber nur für Einzelbilder aus JSON-Dateien.
- `Source/Aetheria/Private`: zeigt, was eine Anzeigeschicht dem Kern übergeben und abholen muss (Eingabe, Bild, Klang, Speichern, Netz).

**Schritte**, jeder für sich fertig, getestet und gepusht:

1. Kern mit Emscripten bauen, die Kerntests zusätzlich in Node laufen lassen, auch in der CI. Threads (`eachCore`) brauchen einen Weg ohne Threads oder die nötigen Seitenköpfe.
2. Schmale Schnittstelle: Eingabe hinein, je Bild die geänderten Netze, Lichter, Kamera, Oberfläche und Klänge hinaus. Direkt aus dem Speicher lesen, kein JSON.
3. Echtzeit-Renderer in `Web/`: Landschaft in Kacheln, Gras und Bäume als Instanzen, Detailstufen, Schatten, Wasser, Himmel, Nachbearbeitung. Aussehen gegen die Vorschaubilder vergleichen.
4. Eingabe mit Maus, Tastatur und Controller, danach Berührung für das Handy. Menü, Pause, Vollbild.
5. Klang aus der Synthese über Web Audio, erst nach dem ersten Klick.
6. Speichern im Browser (IndexedDB), dazu Export und Import als Datei. Aufgabe 3 ergänzt das Konto.
7. Koop übers Internet. Heute gibt es nur LAN-Verbindungen, im Browser braucht es WebRTC oder WebSocket mit einem kleinen Vermittlungsserver. Dienst und Kosten vorher mit dem Besitzer klären.
8. Als Spielseite auf Vercel, die jetzige Bilderseite wird zur Startseite mit Knopf «Spielen».

**Ziele** auf einem normalen Laptop: 60 Bilder je Sekunde bei 1080p, nach höchstens 15 Sekunden spielbar, weniger als 50 MB bis zum Start. Einstellungen für schwächere und stärkere Geräte. Messen und die Werte in `Docs/Fortschritt.md` eintragen.

**An der Grafik wird nicht gespart** (ausdrücklicher Wunsch des Besitzers). Die Stufe «Voll» ist die Vorgabe und zeigt alles: volle Dichte bei Gras und Wald, weite Sicht, weiche Schatten, alle Effekte, Fell, Stoff und Haar, mindestens so gut wie die Vorschaubilder.

- Tempo kommt aus besserer Technik, nicht aus Weglassen: WebGPU mit WebGL 2 als Ersatz, Instanzen, Verdeckungsprüfung, Berechnung auf der Grafikkarte, zeitliche Kantenglättung und Hochrechnung, vorberechnetes Licht, Nachladen im Hintergrund.
- Detailstufen nur dort, wo man den Unterschied im direkten Bildvergleich nicht sieht.
- Niedrigere Stufen sind ein freiwilliges Angebot für schwache Geräte. Nie still herunterschalten, sondern fragen.
- Die Ziele oben zu Bildrate und Ladegrösse gelten für die Stufe «Mittel». «Voll» soll auf einem Spiele-PC mit 60 Bildern je Sekunde bei 1440p laufen. Reicht das nicht, zuerst optimieren und den Besitzer fragen, bevor etwas Sichtbares wegfällt.

**Massstab der Grafik:** Es zählen die Vorschaubilder in `Docs/Bilder`. Alles nur für Echtzeit in Unreal Geplante (Lumen, Nanite) wird durch vorberechnetes Licht, Umgebungsverdeckung und Detailstufen ersetzt. Als fertig gilt etwas erst, wenn es im Browser gelaufen und angesehen ist.

Zuerst ein kleiner spielbarer Abschnitt: Lärchenfall laden, herumlaufen, mit Yuna sprechen, speichern. Danach der Rest der Welt.

## Aufgabe 2: Neue Figuren, Helden und Figureneditor

Noch nicht gebaut. Vorbild ist ein klassisches Fantasy-Rollenspiel: erwachsene, natürliche Proportionen statt grosser Köpfe, ausgearbeitete Gesichter, Kleidung aus vielen Lagen (Schulterplatten, Armschienen, Gürtel, Fellkragen, Umhang, Stiefel mit Riemen).

**Aussehen.** Die Figur entsteht in `FigureMesh.cpp` (Netz), `FigurePose.cpp` (Haltungen) und wird über `Look` in `Figure.h` beschrieben. Verbessern: Körperbau, Hände mit Fingern, Gesicht (Nase, Lippen, Lider, Ohren, Brauen), Haar in Strähnen, Stoffdicke, Nähte, Schnallen. Auch die Dorfleute bekommen das neue Aussehen. Nahaufnahmen von Gesicht, Händen und Kleidung rendern und ansehen. Laufen, Klettern, Gleiten, Schwimmen und Kampf müssen ohne Durchdringen weiter funktionieren.

**Editor am Spielanfang** (neue Seite in `Hud.h` und `HudPages.cpp`, öffnet sich bei «Neues Spiel»): links die drehbare Figur gross im Bild, rechts die Auswahl.

| Bereich | Auswahl |
| --- | --- |
| Volk | Mensch, Elf, Zwerg, Ork, jeweils mit eigener Körperform, zwei bis drei Vorteilen und Startwerten |
| Held | mindestens sechs, zum Beispiel Klinge, Wächter, Jäger, Magier, Schattenläufer, Heiler, mit eigener Startkleidung, Waffe und Fähigkeit |
| Körper | männlich oder weiblich, Grösse, Statur |
| Gesicht | mehrere Grundformen, dazu Regler für Nase, Kinn, Wangen, Augen, Brauen |
| Farben | Haut, Haar, Augen, Kleidung |
| Haar und Bart | mindestens zwölf Frisuren, sieben Bärte |
| Besonderes | Narben, Bemalung, Schmuck |
| Name | frei, mit Zufallsknopf für alles |

Am Spiegel im eigenen Haus lässt sich das Aussehen später ändern. Volk und Held gelten für die Figur dauerhaft. Alles gehört in den Spielstand und ins Netz, damit Mitspielende einander richtig sehen. Alte Spielstände öffnen den Editor beim ersten Laden einmal und behalten ihren ganzen Fortschritt.

Tests: Grenzen aller Regler, Zufallsfiguren ohne kaputte Netze, Speichern und Laden, alte Stände, Koop, Anfang des Spiels mit jedem Helden.

## Aufgabe 3: Anmeldung und Speichern im Netz

Noch nicht gebaut. Heute liegt der Spielstand nur auf dem eigenen Rechner. Ziel: ein Konto mit E-Mail und Passwort, der Fortschritt ist auf jedem Gerät da. «Ohne Konto spielen» bleibt möglich, und ohne Internet läuft alles weiter.

- Einen fertigen Anmeldedienst mit Datenbank verwenden, keine eigene Passwortverwaltung schreiben. **Welcher Dienst es wird und wer das Konto dafür anlegt, entscheidet der Besitzer des Projekts. Vorher fragen**, mit Empfehlung und Kosten.
- Der Kern kennt nur eine Schnittstelle: anmelden, abmelden, Stände auflisten, hochladen, herunterladen. Dazu ein Nachbau für Tests. Die Verbindung selbst liegt in `Web/`.
- Immer zuerst auf dem Rechner speichern, dann hochladen. Bei zwei verschiedenen Ständen nie still überschreiben, sondern beide mit Datum und Spielzeit zeigen und wählen lassen. Ältere Stände im Netz aufbewahren.
- Jeder sieht nur seine eigenen Stände, geprüft auf dem Server. Passwort vergessen und Konto löschen gehören dazu.
- **Das Repo ist öffentlich:** keine Schlüssel, Passwörter oder E-Mail-Adressen einchecken.

Tests: Verbindung bricht ab, zwei Geräte, beschädigter Stand, abgelaufene Anmeldung, fremder Stand.

## Aufgabe 4: Beute, Rüstung, Funken, Stufen

Noch nichts davon ist gebaut. Vorschlag für `Gear.h`, `Gear.cpp`, `Tests/gear_tests.cpp`:

**Rüstung.** Vier Plätze: Kopf, Brust, Arme, Beine. Sechs Seltenheiten mit eigener Farbe: Gewöhnlich (grau), Gut (grün), Selten (blau), Episch (violett), Legendär (gold), Mythisch (perlmutt). Kein Rot, Zinnober bleibt den Drachen und Bändern vorbehalten.

**Acht Sätze** mit eigener Gestalt und Bonus ab zwei und vier Teilen: Wanderleder (Tal), Säumerkette (Valdoria), Steinplatte (vom Steinmahr), Falterseide (vom Dunkelfalter), Gärtnerornat (Elysara), Sonnenplatte (Aurelion), Kristallpanzer (Umbrael), Nachtstahl (Nyxar).

**Ein Teil** ist `{id, Besitzer, Satz, Platz, Seltenheit, Stufe, Zufallszahl, Verstärkung, angelegt}`. Werte entstehen immer gleich aus der Zufallszahl. Zusätzliche Eigenschaften je Seltenheit: 0, 1, 2, 3, 3, 4. Mögliche Eigenschaften: Schutz, mehr Lichter, Schlagkraft, schnellerer Glanz, Erholung, Fundglück, mehr Funken. Höchstens 40 Teile je Figur. Gespeichert als Zeile `u` im Spielstand und im Netzabbild, auch für Figuren, die gerade nicht mitspielen.

**Funken** sind die Währung aus Kämpfen (`p.<id>.funken`). Wer fällt, lässt sie am Ort liegen und kann sie einmal zurückholen, ein zweiter Sturz löscht sie.

**Stufen** steigen gegen Funken, nur im Schein eines Lichts (`refuge(p) > .5`). Vier Werte: Kraft, Licht, Ausdauer, Glück. Jede Stufe kostet etwa 13 Prozent mehr.

**Verstärken** bis +10 mit Funken, Lichtsplittern und Nachteisen, ebenfalls nur im Licht. Überzählige Teile zerlegen gibt Material zurück.

**Gegner** bekommen Stufe und die Kennung «Gezeichneter» (selten, viel mehr Leben, sichere Rüstung). Nahe am Dorf Stufe 1, weiter draussen höher. `spawnMob` bleibt auf Stufe 1, damit bestehende Tests gelten, `spawnNight` setzt die Stufe.

Wo ansetzen:

| Was | Stelle |
| --- | --- |
| Schaden austeilen | `Game::strikeHits`, `addCrescent`, `strikeMob` in `Combat.cpp`, dazu `hitNyx`, `hitAur` |
| Schaden nehmen, Sturz | `Game::wound`, `tickFighter` |
| Höchstzahl der Lichter | `maxLight()` in `Game.h` um eine Fassung je Figur ergänzen, Aufrufe in `Combat.cpp`, `Boss.cpp`, `Aurelion.cpp`, `HudFight.cpp` |
| Beute | `dropLoot`, `tickLoot`; `Loot::kind` hat heute die Arten 0 bis 2 und das Bit 128 für «aufgehoben» |
| Netz | Paket `Night` in `Net.cpp` prüft `kind < kLootKinds`, Gegner ohne Stufe |
| Lebensanteil | `Mob::wound()` rechnet mit `mobDef(kind).hp`, braucht das eigene Höchstleben |
| Befehle | neuer Eintrag in `enum class Ord`, geprüft in `Order.cpp`: anlegen, ablegen, verstärken, zerlegen, Stufe steigen |
| Seite | neuer Reiter «Ausrüstung» in `Hud::pageJournal`: Plätze, Tasche, Vergleich mit dem Angelegten, Werte, Stufe |
| Gestalt | `Figure::build` in `FigureMesh.cpp`, Teile an den Gelenken `Joints`. Jeder Satz muss an der Figur erkennbar sein, auch beim Laufen, Klettern und Gleiten ohne Durchdringen |
| Beute am Boden | `lootGeo` in `Beast.cpp`, Lichtsäule in der Farbe der Seltenheit in `VfxFight.cpp` |

Tests mindestens: Werte gleich bei gleicher Zufallszahl, Verteilung der Seltenheiten, höhere Seltenheit ist nie schlechter, Schutz senkt Schaden, Funken verlieren und zurückholen, Kosten der Stufen, Speichern und Laden, alte Stände, Koop mit Gast, unsinnige Netzbefehle.

## Aufgabe 5: Land kaufen

Rund zehn Parzellen im Tal, später auch in Elysara und Umbrael, mit Grenzsteinen und Schild. Kaufpreis in Funken, bei den besten muss zuerst ein Wächter fallen. Eigenes Land bringt täglich Ertrag je nach Art (Feld, Wald, Steinbruch, Kristallfeld, Uferland), lässt sich ausbauen und bebauen. Das Bauen gibt es schon: `Build.cpp`, `Folk.cpp` (Häuser nach Landschaft). Eine Karte oder Liste der Parzellen gehört ins Tagebuch.

## Aufgabe 6: Neue Biome, Dimensionen und starke Bosse

Noch nicht gebaut. Viele Bosskämpfe, die wirklich schwer sind, jeder in einem eigenen Biom, mit Effekten und Animationen auf höchstem Niveau. Das bestehende Tal bleibt, wie es ist: Neues kommt aussen dazu oder liegt hinter Portalen.

**Immer ein Biom samt Boss fertigstellen**, dann das nächste. Nie mehrere halb fertige nebeneinander.

| Biom | Ort | Boss (Vorschlag) | Kampfidee |
| --- | --- | --- | --- |
| Frostgipfel | Oberwelt, Norden | Eisriese Hrimgar | Brücken brechen, Lawinen, man klettert an ihm hoch |
| Aschelande | Oberwelt, Osten | Drache Vharok | Lavaströme, Sturzflüge, brennender Boden |
| Versunkene Küste | Oberwelt, Westen | Leviathan Thalassa | Flut steigt und fällt, Kampf auf Wrackteilen |
| Dornenwald | Oberwelt, Süden | Waldmutter Ysra | Ranken verändern die Arena, Wurzeln heilen sie |
| Wüste der Uhren | Dimension | Zeitwächter Orun | wiederholt eigene Züge als Echo, verlangsamte Zonen |
| Spiegelreich | Dimension | Der Doppelgänger | kämpft mit den Fähigkeiten und der Rüstung des Spielers |
| Sturmreich | Elysara | Sturmkönigin Kaelis | Kampf auf fliegenden Trümmern, Blitze mit Vorwarnung |
| Kristallabgrund | Umbrael | Prismahydra | jeder Kopf ein Element, gebrochene Lichtstrahlen |
| Vergessene Stadt | Umbrael | Der kopflose König | Ritterduell, Paraden, ruft seine Garde |
| Leere zwischen den Welten | Dimension | Eclipse | geheimer letzter Boss, vereint Züge aller anderen |

**Jedes Biom** braucht eigenes Gelände, Pflanzen, Licht, Wetter, Klang, mindestens drei eigene Gegnerarten, ein Lager oder einen Rastplatz, Schätze, Wege bis zur Arena und eigene Rüstung. Alles ist begehbar, keine Kulissen.

**Schwierigkeit**

- Jeder Boss hat eine empfohlene Stufe, sichtbar am Eingang. Man darf früher hinein, bekommt aber keine Hilfe.
- Mindestens drei Phasen und acht Züge je Boss, dazu Kombinationen und verzögerte Schläge, die zu frühes Ausweichen bestrafen.
- Schwer durch Muster und Entscheidungen, nicht nur durch viel Leben. Jeder Zug ist an Haltung, Klang oder Bodenzeichen erkennbar und lässt sich vermeiden.
- Ränge I bis V: Besiegte Bosse lassen sich stärker erneut fordern. Je Rang mehr Leben und Schaden, ab III neue Züge, ab V eine verborgene Phase. Die besten Seltenheiten gibt es nur in hohen Rängen.
- Nyxar und Aurelion bekommen dieselben Ränge. Im Koop wächst die Stärke mit der Zahl der Mitspielenden.

**Animation und Effekte**

- Eigenes Skelett mit Gewicht: ausholen, zuschlagen, nachschwingen. Füsse rutschen nicht, der Körper reagiert auf Treffer.
- Eigene Szene für Auftritt, jeden Phasenwechsel und das Ende.
- Eigene Formensprache je Boss für Spuren, Einschläge, Licht, Boden und Luft. Die Arena verändert sich sichtbar.
- Treffer mit kurzem Innehalten, Kamerastoss, Funken und passendem Klang.
- Effekte dürfen Angriffe nie verdecken. Die Einstellung für ruhigere Effekte wird beachtet.
- Jeden Zug als Bildfolge rendern (Ausholen, Treffer, Ausklang) und ansehen, dann nachbessern.

**Technik**

- Bossmuster: `Boss.cpp`, `NyxarGeo.cpp`, `VfxBoss.cpp` und `Aurelion.cpp`, `AurelionGeo.cpp`, `VfxAurelion.cpp`. Vor dem dritten Boss das Gemeinsame (Phasen, Standfestigkeit, Leiste, Ränge, Beute, Netz) herausziehen.
- Welten trennt heute `Realm.h` nach der Höhe. Dafür braucht es eine saubere Erweiterung für neue Räume, mit eigener Luft wie in `airAt`.
- Das Gelände der Oberwelt endet bei rund 290 m um die Mitte. Beim Erweitern bleiben die Höhen und der Wald im heutigen Tal unverändert (Test dafür schreiben), und alte Spielstände laden weiter. Reichweiten prüfen: `mobSpot` in `Combat.cpp`, Wiese und Wald in `World.cpp`, `qv(…, 700)` in `Net.cpp`.
- Weit entfernte Biome nicht dauernd rechnen und zeichnen. Bildzeit und Ladezeit vor und nach jedem Biom messen.

Tests je Boss: jeder Zug lässt sich vermeiden, ein geübter Ablauf gewinnt, stures Zuschlagen verliert, alle Phasen und Ränge, Sturz und Rückkehr, Beute, Koop, Speichern mitten im Kampf, kein Weg aus der Arena.

## Aufgabe 7: Viele Wege zum Grinden

Noch nicht gebaut. Man soll immer etwas zu tun haben, das sich lohnt, auch nach hundert Stunden. Aufgabe 4 (Beute, Funken, Stufen) ist die Grundlage.

| Weg | Was man tut | Was es bringt |
| --- | --- | --- |
| Gegnerlager | in jedem Biom, füllen sich täglich neu | Funken, Rüstung |
| Gezeichnete | seltene starke Gegner mit Namen und eigenen Eigenschaften | sichere Rüstung, Trophäen |
| Bossränge | Bosse in Rang I bis V wiederholen | beste Seltenheiten |
| Risse | zufällig zusammengesetzte Dungeons mit wählbarer Stufe ohne Obergrenze und wechselnden Regeln | Rüstung, seltene Steine |
| Turm der Winde | Wellen, Stockwerk um Stockwerk | feste Belohnung alle zehn Stockwerke |
| Kopfgelder | täglich und wöchentlich wechselnde Aufträge am Dorfplatz | Funken, Ruf |
| Weltereignisse | Karawane schützen, Überfall abwehren, Riese zieht durchs Tal | Kisten, Ruf |
| Berufe | Bergbau, Holz, Kräuter, Fischen, Jagd, Schmieden, Weben, Kochen, jeder mit eigener Stufe | Material, eigene Ausrüstung, Speisen mit Wirkung |
| Waffenmeisterschaft | jede Waffenart steigt beim Benutzen | neue Züge |
| Begleiter und Reittiere | zähmen, aufziehen, trainieren | Hilfe im Kampf, schneller reisen |
| Ruf der Dörfer | helfen, liefern, verteidigen | Händler, Häuser, eigene Rüstung |
| Land und Höfe | ausbauen, Leute einstellen, handeln | täglicher Ertrag |
| Sammlungen | Rüstungen, Tiere, Trophäen, Schriften | dauerhafte kleine Vorteile, Titel |
| Neues Spiel+ | nach dem Ende stärker von vorn | Seltenheit Mythisch, neue Gegner |

Regeln dafür:

- Jeder Weg führt zu etwas, das man auf einem anderen brauchen kann. Keiner ist Pflicht, keiner klar der beste.
- Belohnung passt zu Zeit und Risiko. Mit einem kleinen Rechenlauf im Test prüfen: Funken und Beute je Stunde für jeden Weg, bei Stufe 1, 20 und 50.
- Fortschritt ist in jeder Viertelstunde spürbar. Schutz vor Pech: Bleibt gute Beute lange aus, steigt die Chance.
- Kein Echtgeld, keine Strafe für verpasste Tage. Die Tageszeit im Spiel zählt, nicht die Uhr des Rechners.
- Abwechslung statt blosser Wiederholung: wechselnde Regeln, Gegner und Orte.

Zuerst Gegnerlager, Gezeichnete und Kopfgelder, dann Berufe, Risse, Ruf und der Rest. Jeder Weg einzeln fertig, getestet und gepusht.

## Danach

- Sternsamen (`Heaven-Abyss.md`, Punkt 5): Hat der Lichtbaum geblüht, liegen sieben Samen auf den Inseln, dazu Tafeln der Gärtner mit Hinweisen auf sieben Beete im Tal. Man pflanzt sie und singt ihnen nachts vor. Die Blumen leuchten nachts, halten Nachtwesen fern und haben einen sanften Aufwind. Geprüfte freie Plätze für Beete: 79.6/13.8, 152.6/32.6, 156.5/-129, 46/12, -77.4/202.4, -77.6/-182.6, -10.5/44. Für Samen (Insel: x/y): 1: 373.5/74 und 349.7/120.9, 19: 331.4/6.5, 20: 447.5/196, 21: 297.5/164, 10: 299.1/230.8, 6: 261.1/-56.8. Die Plätze nicht über `folkSite` sperren, das verschiebt den ganzen Wald.
- Himmelswal mit begehbarem Rücken, zweiter Sitz auf dem Sonnengreif
- übrige Gebiete von Elysara und Umbrael, mehr Wesen (10 von 60), mehr Bewohner, 13 Magiefähigkeiten

## Unreal (ruht)

Der Umstieg auf Unreal 5.9 liegt im Branch `claude/unreal-5.9`. Dort fehlen Dörfer, Aurelion, Bitten und Nachklänge. Nur weiterführen, wenn der Besitzer es ausdrücklich will.

## Webseite

https://aetheria-ecru.vercel.app zeigt den Stand in Bildern. Quelle `Web/index.html`. Vercel ist nicht mit GitHub verbunden, ein Push ändert die Seite also nicht von selbst.

## Fortsetzung von Aufgabe 1 – Lärchenfall

Der erste Browserabschnitt liegt unter `/spiel/`. Für den lokalen Bau mit Emscripten 3.1.69, CMake, Ninja und Node im Projektordner ausführen.

```sh
(cd Tools/Preview && npm ci)
bash Web/bauen.sh
Web/spiel.sh
node Tests/browser.mjs
python3 -m http.server 8000 --bind 127.0.0.1 --directory out/web
```

Der Browser-Test `Tests/browser.mjs` benötigt Playwright für Node und Chromium (Aufbau und Aufrufe: `Docs/Web-Aufbau.md`, Abschnitt 8). `Web/bauen.sh` ersetzt das Ausgabeverzeichnis, daher das Spiel danach bauen. Der bisherige Vercel-Befehl baut weiterhin nur die Bilderseite.

Die Seite läuft auf derselben Sitzung wie die Unreal-Fassung: Titelbild, Menüs, Bauen, Gespräche, Spielstände. Ein Klick ins Bild fängt die Maus, Esc gibt sie frei und öffnet das Menü. Belegung wie in den Einstellungen des Spiels, dazu Controller und Finger. Gesichert wird von selbst in IndexedDB, auch wenn der Reiter in den Hintergrund geht. Den Stand nicht mit einem Cloud-Konto verwechseln.

Zuerst den Echtzeitbetrieb des Abschnitts absichern. Kamera, Tür, Dialog und Speichern noch mit echter Tastatur auf einer GPU prüfen. Volle Dichte und Lichtqualität beibehalten. Dann Aufgabe 1 mit der vollständigen Sitzung, Menü, Eingaben, Dateiaustausch und den weiteren Schritten oben fortsetzen. Kein Dienst für Koop oder Anmeldung gewählt. Vor der Wahl nachfragen. Aufgaben 2 bis 7 bleiben offen. Die Referenz Everfall war in der Cloud mit HTTP 403 gesperrt.

Auf dem Cloud-Rechner für den vollständigen Linux-Test `AETHER_LAYER_JOBS=1 Tools/run_tests.sh` verwenden. So bleibt der Bildzeittest der Unreal-Testschicht von parallelen Lastspitzen dieser Gruppe verschont. Der Kern läuft weiter parallel. Die WebAssembly-Prüfungen zusätzlich mit `Tools/run_wasm_tests.sh` ausführen.

### Aufgabe 1 – Stand nach der Lichtvorbereitung

`Web/spiel.sh` erzeugt mit `Web/licht.mjs` zusätzlich `licht.bin` und `licht.json`. Immer den gesamten Ordner `out/web/spiel` aus demselben Build verwenden. Vergleich beider Startwege mit `node Tests/licht.mjs`, Funktionstest mit `node Tests/browser.mjs`. Als Nächstes verbleibenden Weltaufbau und pro Bild neu erzeugte Geometrie getrennt messen. Die volle Darstellung bleibt Vorgabe.

Everfall war inzwischen erreichbar. Im Gastmodus wurden die Kontoauswahl und der Editor angesehen. Für Aufgabe 2 sind die grosse Figurenansicht neben der Auswahl, sichtbare Volkswerte und die Farbwahl interessant. Keine Modelle oder Quelltexte übernommen. Kein Konto angelegt und kein Dienst gewählt.

Der Besitzer möchte zuerst den Browser-Port des gesamten bisherigen Spiels abschliessen, dann auf Vercel starten und weitere Inhalte als Updates liefern. Vor der Veröffentlichung die vollständige Spielbarkeit, Speicherstände und Leistung prüfen und den Besitzer über den Stand informieren.

### Vercel-Paket für die Testversion

Nach dem vollständigen Bau mit `bash Web/bauen.sh` und `Web/spiel.sh` erzeugt `Web/paket.sh` ein eigenes Verzeichnis unter `out/` und gibt dessen Pfad aus. Nur dieses Verzeichnis mit dem bestehenden Vercel-Projekt verbinden und veröffentlichen. Es enthält die Bilderseite mit dem Einstieg «Lärchenfall spielen», die Testversion unter `/spiel/` und die statische Konfiguration. Der Bau der Bilderseite allein bleibt unverändert. Vor dem produktiven Einsatz das Ziel `aetheria-ecru.vercel.app` prüfen.

### Veröffentlichung der Testversion

Auf Wunsch des Besitzers ist der erste Abschnitt bereits auf https://aetheria-ecru.vercel.app/spiel/ live. Das bestehende Vercel-Projekt heisst aetheria. Bei Updates ein frisches Paket mit Web/paket.sh erzeugen und nur dieses veröffentlichen. Die vollständige Portierung bleibt offen.
