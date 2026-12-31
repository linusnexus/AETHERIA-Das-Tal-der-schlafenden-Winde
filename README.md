# AETHERIA – Das Tal der schlafenden Winde

Ein 3D-Open-World-Spiel, das im Browser läuft (Kern in C++ als WebAssembly, gezeichnet mit three.js): ein Bergdorf, dessen Wind eingeschlafen ist, Naturmagie mit eigener Bewegungssprache, ein Tal, in dem man jeden sichtbaren Ort betreten kann, und dahinter ein weites Land mit Hütern, Beute und Stufen. Eine Fassung für Unreal Engine 5.9 liegt bei (Stand vom 23. Dezember 2026, siehe unten); sie ruht, seit der Browser das Ziel ist.

![Blick über Lärchenfall](Docs/Bilder/tal.jpg)

| Im Gleitflug über der Weberei | Die Weberei |
| --- | --- |
| ![Gleitflug](Docs/Bilder/gleiten.jpg) | ![Weberei](Docs/Bilder/weberei.jpg) |
| **Quellgrotte hinter dem Wasserfall** | **Nacht im Dorf** |
| ![Grotte](Docs/Bilder/grotte.jpg) | ![Nacht](Docs/Bilder/nacht.jpg) |
| **Lärchenturm auf der Nordkanzel** | **Klangturm auf der Südkanzel** |
| ![Lärchenturm](Docs/Bilder/nordturm.jpg) | ![Klangturm](Docs/Bilder/suedturm.jpg) |
| **Gleitflug über dem Himmelsband** | **Das Himmelsband nachts über dem Dorf** |
| ![Himmelsband am Tag](Docs/Bilder/himmelsband.jpg) | ![Himmelsband bei Nacht](Docs/Bilder/himmelsband-nacht.jpg) |
| **Zwei Frachtgondeln begegnen sich** | **Wurzelruf über den Dorfbach** |
| ![Frachtgondeln](Docs/Bilder/gondel.jpg) | ![Wurzelsteg](Docs/Bilder/wurzelsteg.jpg) |
| **Ilda an der Töpferscheibe** | **Rauch über dem Flaschenofen** |
| ![Töpferei](Docs/Bilder/toepferei.jpg) | ![Flaschenofen](Docs/Bilder/flaschenofen.jpg) |
| **Erdkeller mit Eistrog** | **Fest unter der Laube** |
| ![Erdkeller](Docs/Bilder/erdkeller.jpg) | ![Fest](Docs/Bilder/fest.jpg) |
| **Hängebrücke in der Seilkammer** | **Im Aufwind aus dem Schacht der Windkrone** |
| ![Seilkammer](Docs/Bilder/saeumerstollen.jpg) | ![Windkrone](Docs/Bilder/windkrone.jpg) |
| **Frachtpaket am Lichtfaden** | **Ein Paket aus dem Wolkenarchipel** |
| ![Frachtpaket am Lichtfaden](Docs/Bilder/frachtpaket.jpg) | ![Paket in den Händen](Docs/Bilder/frachtpaket-hand.jpg) |
| **Segelkranz auf der Windtenne** | **Banner an der Weberei** |
| ![Segelkranz](Docs/Bilder/segelkranz.jpg) | ![Banner](Docs/Bilder/banner.jpg) |
| **Hängebrücke am Wasserfall** | **Aurel auf der Seilerbahn** |
| ![Hängebrücke](Docs/Bilder/haengebruecke.jpg) | ![Seilerbahn](Docs/Bilder/seilerbahn.jpg) |
| **Hieb mit der Klinge der Nachtwache** | **Die Lichtwelle** |
| ![Hieb](Docs/Bilder/klinge-hieb.jpg) | ![Lichtwelle](Docs/Bilder/klinge-welle.jpg) |
| **Ein Steinmahr am Erlenrain** | **Lockfeuer: drei Wellen in einer Nacht** |
| ![Steinmahr](Docs/Bilder/steinmahr.jpg) | ![Lockfeuer](Docs/Bilder/lockfeuer.jpg) |
| **Talrutsche vom Plateau zum Töpferweiher** | **Ankunft im Weiher** |
| ![Talrutsche](Docs/Bilder/talrutsche.jpg) | ![Ankunft im Weiher](Docs/Bilder/talrutsche-weiher.jpg) |
| **Lichtkrüge auf der Wurfbahn** | **Warmbad mit Kachelboden** |
| ![Wurfbahn](Docs/Bilder/wurfbahn.jpg) | ![Badehaus](Docs/Bilder/badehaus.jpg) |
| **Die vierte Glocke: Inseln treten aus dem Dunst** | **Der Himmelsstrom steigt aus dem Bergsee** |
| ![Antwort](Docs/Bilder/antwort.jpg) | ![Himmelsstrom](Docs/Bilder/himmelsstrom.jpg) |
| **Elysara über den Wolken (im Bau)** | **Leuchtwald in Umbrael (im Bau)** |
| ![Elysara](Docs/Bilder/elysara.jpg) | ![Umbrael](Docs/Bilder/umbrael.jpg) |
| **Rotfuchs am Morgen vor dem Dorf** | **Der Nordlichtfuchs wartet in den Himmlischen Gärten** |
| ![Rotfuchs](Docs/Bilder/rotfuchs.jpg) | ![Nordlichtfuchs](Docs/Bilder/nordlichtfuchs.jpg) |

> Diese Bilder stammen aus dem Vorschau-Renderer dieses Repositorys. Er benutzt dieselbe Geometrie, dieselben Figuren und dieselben Shader wie die Unreal-Fassung, aber nicht deren Beleuchtung (Lumen, virtuelle Schatten). Bilder aus Unreal selbst folgen, sobald das Licht dort abgeglichen ist.

## Stand

Die erste spielbare Fassung ist im Spielkern vollständig und automatisch getestet: die Reise vom Balkon über den Wasserfall zum Glockenturm und zurück, acht Kräfte, Dorfleben, Bauen, Speichern und gemeinsames Spiel zu viert. Dazu kommen zwei weitere Glockentürme, Himmelsband, Frachtgondel, der Säumerstollen durch den Berg und Fracht am Drachen sowie drei verbundene Handwerke: Weben, Töpfern und Vorrat bis zum gemeinsamen Fest. Nachts wartet ausserhalb der Laternen der Kampf mit der Klinge gegen drei Arten von Nachtwesen, deren Beute zu Ausbauten wird.

Das Browserspiel wird mit `Web/spiel.sh` gebaut; Aufbau und Prüfbefehle stehen in [Docs/Web-Aufbau.md](Docs/Web-Aufbau.md). Daneben baut und startet der Stand vom 23. Dezember 2026 in Unreal Engine 5.9; was seither dazukam (weites Land, Hüter, Beute, Stufen), ist dort nicht angeschlossen. Gesehen sind in Unreal bisher alle drei Welten, Menüs, Klinge und der Anfang des Bosskampfs; der Rest der Unreal-Schicht ist gegen einen Nachbau der benutzten Schnittstellen geprüft. Den genauen Stand führt [Docs/Unreal.md](Docs/Unreal.md).

## Starten

Voraussetzungen: Windows 10/11, Unreal Engine 5.9, Visual Studio 2026 oder 2022 (ab 17.14) mit den C++-Paketen, eine Grafikkarte mit DirectX 12 und Shader Model 6. Die genaue Einrichtung steht Schritt für Schritt in [Docs/Unreal.md](Docs/Unreal.md).

1. Repository klonen und `Aetheria.uproject` doppelklicken. Die Frage nach dem Neubauen der Module mit «Ja» beantworten.
2. Beim ersten Start baut der Editor die Materialien und backt die Welt. Das dauert einige Minuten und geschieht nur einmal.
3. Auf «Play» drücken, am besten als **Standalone Game** (im Editorfenster beendet Escape das Spiel, statt das Menü zu öffnen; dort hilft `P`).

Ausführlich, mit Fehlersuche, Packen und Test zu zweit: [Docs/Unreal.md](Docs/Unreal.md).

## Steuerung

Alle Tasten lassen sich unter «Einstellungen» neu belegen.

| Handlung | Tastatur und Maus | Controller (Xbox) |
| --- | --- | --- |
| Laufen, Umsehen | `W` `A` `S` `D`, Maus | linker, rechter Stick |
| Springen | `Leertaste` | `A` |
| Gleiter öffnen und schliessen | `F` | `X` |
| Sprinten, Gehen | `Umschalt`, `Alt` | linker Stick gedrückt |
| Klettern | an die Wand springen, in Leitern hineinlaufen | ebenso |
| Loslassen (Wand), Tauchen (Wasser) | `C`, im Wasser auch `Strg` | `B`, rechter Stick gedrückt |
| Benutzen, Sprechen | `E` | `Y` |
| Hieb, gehalten: geladener Zug, in der Luft: Sturzangriff | linke Maustaste | `RB` |
| Schwerer Hieb, halten lädt ihn auf | `R` | `RT` |
| Block; kurz vor dem Treffer gedrückt: Parade | rechte Maustaste | `LB` |
| Windsprung (auch in der Luft), danach Hieb: Stich | `C` oder Daumentaste | `B` |
| Fertigkeiten der Waffe, sobald der Glanz reicht (ab Stufe 1, 6 und 12) | `1`, `2`, `3` | `LB` halten und `RB` oder `RT`, Steuerkreuz unten |
| Waffe wechseln | `X` | `LB` halten und Steuerkreuz links |
| Lichtkrug: halten zielt, loslassen wirft | `G` | rechter Stick gedrückt |
| Kraft wirken, Kraft wechseln | `V` oder zweite Daumentaste, `Q` / `Tab` oder Mausrad | `LT`, Steuerkreuz links |
| Baumodus | `B` | Steuerkreuz oben |
| Drehen, Rückgängig, Entfernen (Baumodus) | `R`, `Z`, `X` | `RB`, Steuerkreuz unten, `LB` |
| Tagebuch und Ausbau | `J` | Steuerkreuz rechts |
| Kompass; im Baumodus: Ansicht aus Augenhöhe | `K` | Ansicht |
| Menü | `Escape` oder `P` | Menü |

## Kürzester Testweg

1. «Neues Spiel». Nach knapp fünf Sekunden stehst du auf dem Balkon der Weberei.
2. Geh durchs Haus hinunter ins Dorf. Den Gleiter gibt es erst in Schritt 5.
3. Geh über den Wartungssteg oder die Beckensteine hinter den Wasserfall. In der Quellgrotte: Schnur lösen (`E`), Schütz aufkurbeln (`E` halten) oder mit der Wasserlenkung öffnen.
4. Folge dem Wasser ins Dorf bis zum Rad. Nimm im Lagerhaus das rote Garn, webe oben in der Weberei die Bespannung und repariere am Werktisch den Drachen.
5. Steig über Dachboden und Leiter aufs Dach, lass den Drachen steigen. Yuna schenkt dir ihren Gleiter: Spring vom Dach, öffne ihn (`F`) und flieg in den Aufwind.
6. Im Glockenturm: Seil freilegen, Zugband flicken, läuten. Auf der Galerie steht das Fernrohr mit Blick auf deinen Balkon.

7. Zwei weitere Türme stehen auf den Kanzeln über dem Dorf. Bergwege und Aufwinde führen hinauf. Im Lärchenturm (Norden) liegt der Klöppel zwischen den Wurzeln und gehört in die Glocke am Ast. Im Klangturm (Süden) lösen drei Klangsteine, von unten nach oben angeschlagen, den Riegel der Glocke.
8. Wenn alle drei Glocken geläutet haben, auf einer Galerie an die Webzunge zwischen den Messingpfosten treten und `E` drücken: Das Himmelsband webt sich zum anderen Turm. Darauf gehen, rennen, abspringen oder dicht darüber gleiten. Von jeder anderen Webzunge aus lässt es sich umleiten; das alte Band trägt, bis niemand mehr darauf steht. Ein Schlitten bringt Ware und nimmt Mitfahrer mit.
9. Mit Segel, Seil und Brettern lässt sich im Ausbau (`J`) die Frachtgondel bauen. Treppe am Dorfplatz hinauf, einsteigen, in gut einer Minute zur Turmgalerie fahren. «Gondel rufen» holt sie zurück.
10. Am Südufer steht ein kalter Flaschenofen. Lehm am Bach graben (`E`), in der Töpferei daneben Krüge und Ziegel drehen, auf dem Dachboden trocknen (ein Windstoss hilft), in den Ofen stellen, Holz nachlegen und mit Glutfaltern zünden. Der Rauch lockt Ilda ins Tal. Mit dem passenden Ausbau (`J`) führt sie die Werkstatt selbständig weiter.
11. Im Garten am Hang Gemüse ernten, im Erdkeller den Steintrog mit dem Frostpfad einfrieren und Vorrat einlegen. Mit Tisch, langer Tafel und drei Töpfen Vorrat lässt sich am Dorfplatz ein Fest ausrichten. Wurzelruf auf dem Platz lässt eine Laube darüber wachsen.
12. Am Felsfuss östlich der Töpferei liegt der verschüttete Säumerstollen. Steinhub auf die gesprungene Platte öffnet ihn. In der Seilkammer hängen vier Seile; der Echoblick zeigt, in welcher Reihenfolge sie gespannt wurden. Hinter der Brücke klemmt eine Wetterschleuse: Frostpfad lässt das Eisen schrumpfen. Dann trägt der Aufwind den Gleiter (`F`) durch den Treppenschacht aufs Plateau, oder du gehst die 253 Stufen.
13. Nach dem ersten Läuten kreist jeden Tag ab etwa 10.45 Uhr ein Kastendrachen mit einem Paket über dem Dorf, bis er um 18.30 Uhr heimfliegt. Beim ersten Mal ist er knapp zwei Spielstunden (zwei Minuten) nach der Glocke da, nach 16 Uhr erst am nächsten Tag. Stell dich auf den Dorfplatz, wähle den Lichtfaden (`Q`), ziele auf das Paket, bis ein goldener Ring erscheint, und klicke. Die Ware liegt danach im Lager, der Brief hängt dort an der Schnur.

14. Der Ausbau (`J`) zeigt sieben Zweige. In der Weberei folgen auf die zweite Spindel und Fenjas Lehre drei Meisterschaften, von denen du eine wählst: Windfeste Segel tragen später den Segelkranz auf der Windtenne nördlich der Weberei (hineinstellen, springen, `F`), Musterstoffe bringen Banner an jedes Haus (davor `E`, um das Muster zu wechseln), Brückenseile lassen Aurel auf der Seilerbahn arbeiten und spannen eine Hängebrücke über das Wasserfallbecken.

15. Tiere beobachten: Gämsen am Steilhang über dem Bergsee, Murmeltiere auf dem Hochplateau, Füchse in der Dämmerung, der Steinadler über dem See. Wer stehen bleibt, darf zusehen, wer rennt, vertreibt alle. Das Tagebuch füllt dabei die Seite «Naturbuch» (`J`), und wen man ganz kennt, der lässt einen näher heran. In Elysara leben Silberhasen, der Wolkenschleicher, der sein Revier verteidigt, und der Nordlichtfuchs, dem man folgen sollte.
16. Nachts (ab etwa 20.20 Uhr) kommen ausserhalb des Laternenlichts Wesen, die Licht fressen: hüpfende Russlinge, stürzende Dunkelfalter und der schwere Steinmahr. In der Zimmerei hängt an der Wand eine Klinge für jeden Mitspieler (`E`). Zuschlagen mit der linken Maustaste, mit der rechten blocken, im richtigen Moment mit `C` hindurchspringen; Treffer und knappes Ausweichen füllen den Glanz der Klinge für die Lichtwelle (`3`). Erlöste Wesen lassen Lichtsplitter, Schattenseide und Nachteisen fallen. Aurel macht daraus im Zweig «Nachtwache» (`J`) eine stärkere Klinge, einen zweiten Windsprung, zwei Lichter mehr und dann entweder Wachlaternen am ganzen Stollenweg oder ein Lockfeuer mit drei Wellen. Wer alle Lichter verliert, erwacht am Dorfplatz und verliert nichts aus dem Vorrat. Unter «Einstellungen» lassen sich friedliche Nächte wählen.

17. Die Töpferei gabelt sich ebenfalls. Mit Ilda im Tal wählst du eine von drei Meisterschaften: Glasierte Rinnen führen zur Talrutsche (oben an der Quelle in die Rinne laufen, `Umschalt` duckt, `S` bremst, gut 200 Meter bis in den Weiher). Lichtkrüge leuchten Wiesen aus und halten Nachtwesen fern, dazu kommt die Wurfbahn am Weiher. Kacheln wärmen den Trockenboden und führen zum Badehaus am Südweg: an den Beckenrand setzen (`E`), aufwärmen, danach klettert und läuft es sich leichter. Abends sitzen Ilda, Mira und Yuna dort.

Alle Türme sind auch zu Fuss erreichbar (450 bis 540 m vom Balkon), jede Reihenfolge führt zum Ziel.

## Prüfen

```bash
Tools/run_tests.sh          # Kern, Unreal-Schicht gegen den Nachbau, Materialien und Shader
Tools/run_tests.sh --asan   # dasselbe mit Speicher- und Verhaltenswächter
```

Benötigt CMake, Ninja, einen C++20-Compiler und Python 3 (für die Shaderprüfung zusätzlich `glslang-tools`). GitHub führt beides bei jedem Push aus, dazu den Kern unter Windows mit MSVC.

## Weiterlesen

- [Docs/Fortschritt.md](Docs/Fortschritt.md): was getestet, vorläufig und geplant ist
- [Docs/Heaven-Abyss.md](Docs/Heaven-Abyss.md): Erweiterung um Himmelswelt und Schattenwelt, Reihenfolge und Stand
- [Docs/Architektur.md](Docs/Architektur.md): Aufbau des Codes und Regeln für Änderungen
- [Docs/Unreal.md](Docs/Unreal.md): Einrichtung, erster Start, Fehlersuche
- [Docs/Verzeichnis.md](Docs/Verzeichnis.md): alle Gebäude, Räume, Eingänge und Aussichtspunkte

Schrift: Alegreya Sans, SIL Open Font License ([Content/Fonts/OFL.txt](Content/Fonts/OFL.txt)). Alle übrigen Inhalte entstehen aus dem Code dieses Repositorys.
