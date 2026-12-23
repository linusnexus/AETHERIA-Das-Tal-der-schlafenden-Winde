# AETHERIA

3D-Open-World-Aufbauspiel in Unreal Engine 5.9. Zuerst `Docs/Fortschritt.md` lesen (Stand, offene Punkte), dann `Docs/Architektur.md` (Aufbau, Vereinbarungen) und `Docs/Heaven-Abyss.md` (laufende Erweiterung).

## Befehle

- `Tools/run_tests.sh` baut und prüft alles (rund 1 Minute), `Tools/run_tests.sh Koop` nur passende Tests, `--asan` als erstes Argument mit Speicherwächter
- `Tools/preview.sh [-w] out/bild.png gleiten grotte` rendert Szenen, `Tools/ui.sh out/ui.png titel` die Oberfläche. Vorher einmal `npm ci` in `Tools/Preview`
- `Tools/verzeichnis.sh` nach jeder Änderung an Orten oder Wegen
- `Tests/unreal/check.sh` prüft nur die Unreal-Schicht mit Clang

## Regeln

- Spielregeln gehören in `Source/AetheriaCore` (ohne Engine) und bekommen einen Test. `Source/Aetheria` zeigt nur an.
- Hier läuft kein Unreal. Die Schicht ist gegen einen Nachbau geprüft (`Tests/unreal/shim`). Neue Engine-Aufrufe zuerst in der Epic-Dokumentation nachschlagen, dann im Nachbau ergänzen. Nie behaupten, etwas laufe in Unreal, bevor es jemand dort gesehen hat.
- Sichtbares immer als Bild rendern und ansehen, bevor es als fertig gilt.
- Texte im Spiel: Deutsch in Schweizer Schreibung (ss statt ß, «Guillemets»), keine Grossbuchstaben-Titel. Kommentare im Code deutsch ohne Umlaute.
- Jeder sichtbare Bau braucht Innenraum, Eingang und Weg. Keine Kulissen.
- Zinnoberrot nur für Drachen, Schnüre, Wimpel und Bänder.
- `Tests/saves` sind echte alte Spielstände. Nie ändern, sie müssen sich immer laden lassen.
- Am Ende einer Sitzung `Docs/Fortschritt.md` nachführen.
