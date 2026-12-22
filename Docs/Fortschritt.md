# Fortschritt

Letzter Stand: 22. Dezember 2026. Diese Datei zuerst lesen, wenn die Arbeit weitergeht, und am Ende jeder Sitzung nachführen.

## Vorgaben in Kürze

Verbindlich ist der Masterprompt des Projekts (liegt nicht im Repository, weil dieses öffentlich ist; für neue Sitzungen bitte anhängen). Die wichtigsten Punkte:

- Unreal Engine 5, Windows-PC, Maus, Tastatur, Controller. Kein Webspiel; der Browser-Renderer dient nur der Prüfung.
- Jeder sichtbare Ort ist erreichbar, jedes Haus von innen begehbar. Keine Kulissen.
- Vorrang bei Zeitkonflikten: Erreichbarkeit, dann Bewegung und Magie, dann Folgen im Dorf, zuletzt Bildkomposition. Neue Flächen erst, wenn das erste Tal diese Ziele erfüllt.
- Alpine Landschaft, Manga-Linie, Licht eines gemalten Anime-Films. Gletscherblau im Schatten, Honiglicht auf Holz, Salbei auf den Wiesen, Zinnober nur für Drachen, Schnüre, Wimpel.
- Deutsche Oberfläche in Schweizer Schreibung, nur eigene oder frei nutzbare Inhalte.

## Was geprüft ist

Zeichen: **T** automatischer Test, **B** Bild aus dem Vorschau-Renderer angesehen, **N** Probelauf gegen den Nachbau der Engine. In der echten Engine geprüft ist bisher **nichts**.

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
| Koop: gleicher Zustand für alle, später Beitritt, Abriss | T mit vier Instanzen und Paketverlust | N mit zwei Instanzen |

Dazu: Tagesabläufe aller Bewohner zu Fuss, Regen und Reparatur des Stegs, Kamera in engen Räumen, Fussgleiten, Stoff bei Sturm, alle Menüs mit Tasten und Steuerkreuz in sechs Bildformaten, kaputte Spielstände und Netzpakete, Speicher- und Verhaltenswächter.

## Was vorläufig ist

- **Unreal-Schicht:** nie mit der Engine übersetzt. Unsichere Stellen in [Unreal.md](Unreal.md).
- **Licht in Unreal:** gerechnet, nicht gesehen. Vergleichsbilder liegen in `Docs/Bilder`.
- **Leistung in Unreal:** nicht gemessen. Rund 1 Mio. feste Dreiecke, 193 000 Pflanzen (zusammen etwa 21 Mio. Dreiecke), 30 Lampen, kein Nanite.
- **Klang und Musik:** vollständig synthetisch, nach Pegel und Spektrum geprüft, noch von niemandem gehört.
- **Figuren, Häuser, Pflanzen:** aus dem Code erzeugt. Sie sind die Endfassung dieser Version, könnten aber später durch modellierte Assets ersetzt werden.
- **Kleine Bildfehler:** Mantelfutter blitzt beim Windtritt am Saum, die Felswand wirkt etwas gemauert, der Fuss des Wasserfalls schneidet hart ins Becken, das Titelfeld im Reiter «Weg» des Tagebuchs ist recht leer.

## Was noch fehlt

Erste Fassung:

- [ ] Projekt in Unreal 5.8 öffnen, Übersetzungsfehler beheben, Licht abgleichen, Bildzeiten messen
- [x] Bauvorschau: Kosten, echter Fussweg der Bewohner, Ansicht aus Augenhöhe vor der Tür und im Raum (`K`)

Zweite Fassung:

- [x] Glockentürme auf Nordkanzel und Südkanzel, begehbar, je mit eigener Aufgabe (Klöppel einhängen, drei Klangsteine anschlagen)
- [x] Himmelsband: begehbarer Lichtweg zwischen zwei Türmen, sechs Sekunden Inszenierung, umleitbar, Handelsschlitten, bleibt nach dem Laden
- [ ] Fahrt mit der Frachtgondel als Test von Station zu Station (die Gondel fährt und trägt Fracht)
- [ ] Alle sechs späteren Kräfte: Abnahme ausserhalb ihrer vorgesehenen Aufgabe

Danach: weitere Produktionszweige, mehr Ausbaustufen (heute 12 von mindestens 1000), Feste und Chronik, Regionen Nebelwald, Spiegelsee, Glasgrat, Wolkenarchipel.

## Protokoll

| Datum | Ergebnis |
| --- | --- |
| 22.12.2026 | Fundament, Welt, Bewegung, Spielsysteme, Figuren, Effekte, Klang, Oberfläche, gemeinsames Spiel, Unreal-Schicht mit Probelauf, automatische Prüfung, Dokumentation |

Erkenntnisse, die Zeit sparen:

- Das Himmelsband trägt erst, wenn es sichtbar geschlossen ist. Der Zeitplan steht an einer Stelle (`bandTimes` in `Band.h`); Regeln, Pose, Kamera, Klang und Effekte lesen ihn dort.
- `lastSafe` wird auf dem Band nicht gesetzt. Sonst käme man nach einem Sturz dort zurück, wo nach dem Umleiten nichts mehr ist.
- HLSL reserviert `line`, und ein Parameter namens `View` stösst mit Unreals eigenem `View` zusammen. Beides fiel erst bei der Prüfung mit glslang auf.
- Beim Verlassen eines gemeinsamen Spiels muss der Gast als «geht» markiert sein, bis die Karte wechselt, sonst tritt er sofort wieder bei.
- Bergwege mit Kehren brauchen die gewichtete Höhe aus `trailZ()` in `Terrain.cpp`, sonst entstehen zwischen zwei Wegschenkeln Klippen, an denen Bewohner hängen bleiben.
- `Tools/preview.sh` zeigt nur frische Bilder. Nach Änderungen an der Geometrie `-w` setzen.
- Die Welt mit Umgebungsverdeckung zu bauen dauert 8 s, ohne 1 s. Tests benutzen die Fassung ohne, der Probelauf baut sie einmal vor dem Aufteilen.
