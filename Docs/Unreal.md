# AETHERIA in Unreal Engine

Seit dem 23. Dezember 2026 baut und startet das Projekt in **Unreal Engine 5.9** (Windows, Editor-Ziel, Development). Gesehen sind bisher Titelbild, Menüs, Mühlenhaus, Dorfplatz im Regen, Dorf bei Nacht, Grotte, Elysara, Umbrael, die Klinge und der Anfang des Kampfs gegen Nyxar. Alles andere ist nur gegen den Nachbau der Schnittstellen geprüft; der Abschnitt «Stand der Prüfung» führt darüber Buch.

## Einrichten

Empfohlen sind Windows 11, 32 GB Arbeitsspeicher und eine Grafikkarte mit DirectX 12 und mindestens 8 GB. Für Unreal, Visual Studio und das Projekt grob geschätzt 150 bis 200 GB freihalten.

1. **Visual Studio 2026** (Community genügt) oder 2022 ab Version 17.14. Im Installer anwählen:
   - «Desktop development with C++» und «Game development with C++»
   - «.NET desktop development» und «.NET Multi-platform App UI development»
   - unter «Individual components» bei Visual Studio 2026 den Compiler **MSVC 14.50** (14.51 geht laut Epic nicht) und das Windows SDK 10.0.26100
2. **Unreal Engine** über den Epic Games Launcher. Das Projekt ist auf **5.9** eingetragen und damit übersetzt (MSVC 14.44, Windows SDK 10.0.26100).
3. **Git for Windows**, dann in PowerShell:

```bat
git clone https://github.com/linusnexus/AETHERIA-Das-Tal-der-schlafenden-Winde.git C:\Aetheria
```

4. `Aetheria.uproject` doppelklicken und die Module bauen lassen. Bei einem Übersetzungsfehler zeigt dieser Aufruf die Meldungen lesbar an:

```bat
"C:\Program Files\Epic Games\UE_5.9\Engine\Build\BatchFiles\Build.bat" AetheriaEditor Win64 Development -Project="C:\Aetheria\Aetheria.uproject" -WaitMutex
```

### Claude auf dem eigenen PC arbeiten lassen

So kann eine Sitzung aus der Cloud dort bauen und Fehler beheben:

1. Claude-Desktop-App installieren und mit demselben Konto anmelden.
2. Unter Settings > Code (oder «Claude Code») bei «Use Remote Control from your phone and other devices» **Continue and start new sessions** wählen und `C:\Aetheria` bei «Folders» hinzufügen.
3. App offen lassen, Energiesparen ausschalten, in der Sitzung «PC ist bereit» schreiben und die Anfrage bestätigen.

Fehlt die Einstellung: in PowerShell `irm https://claude.ai/install.ps1 | iex`, dann in `C:\Aetheria` den Befehl `claude remote-control` starten und das Fenster offen lassen.

## Erster Start

Es gibt keine Karte zu öffnen. Die ganze Welt entsteht im Code, geladen wird nur die leere Karte `/Engine/Maps/Entry`.

Beim Öffnen startet `Content/Python/init_unreal.py` zwei Schritte, die nur laufen, wenn etwas fehlt oder veraltet ist:

- **Materialien:** 34 Materialien entstehen aus den Shadern in `Shaders/` und liegen danach in `/Game/Aetheria/Materials`.
- **Welt backen:** rund 350 feste Netze werden als StaticMesh mit Distanzfeldern in `/Game/Aetheria/World` gespeichert.

Beides lässt sich im Menü **AETHERIA** des Editors von Hand auslösen. Ohne gebackene Netze läuft das Spiel auch; es baut sie dann beim Start selbst, was länger dauert und keine Distanzfelder liefert.

Bricht das Backen ab, versucht der Editor es nicht von selbst wieder. Der Merkzettel dafür liegt in `Saved/Aetheria/backen_laeuft.txt`; ein Klick auf «Welt backen» räumt ihn weg.

## Spielen

- **Play → Standalone Game** entspricht dem fertigen Spiel. Im Editorfenster beendet Escape das Spiel; das Menü öffnet dort `P`.
- Spielstände und Einstellungen liegen als Textdateien in `Saved/Aetheria`.
- `F10` öffnet die Konsole, `stat unit` zeigt Bildzeiten.

### Zu zweit bis zu viert

Im Editor: unter Play die Zahl der Spieler auf 2 stellen, «Run Under One Process» ausschalten und als Standalone starten. Ein Fenster öffnet unter «Gemeinsam spielen» sein Tal, das andere tritt mit `127.0.0.1` bei. Über das Netzwerk gilt die angezeigte Adresse; UDP-Port **7777** muss beim Gastgeber erreichbar sein. Die Welt des Gastgebers gilt für alle, Kräfte und Ausrüstung gehören jeder Person selbst.

## Kommandozeile und Packen

```bat
set UE="C:\Program Files\Epic Games\UE_5.9\Engine"
%UE%\Binaries\Win64\UnrealEditor-Cmd.exe C:\Pfad\Aetheria.uproject -run=pythonscript -script="import aether_editor; aether_editor.headless()" -AllowCommandletRendering
%UE%\Build\BatchFiles\RunUAT.bat BuildCookRun -project=C:\Pfad\Aetheria.uproject -platform=Win64 -clientconfig=Development -build -cook -stage -pak -archive -archivedirectory=C:\Pfad\Fertig
```

Zuerst die Materialien und Netze erzeugen, dann packen. Ohne `-AllowCommandletRendering` bricht das Übersetzen der Materialien ab. Der Packlauf selbst ändert keine Assets.

## Probefahrt: Bilder ohne Hände

Das Spiel kann sich selbst nach einem Zeitplan bedienen, Bilder speichern und sich beenden:

```bat
%UE%\Binaries\Win64\UnrealEditor.exe C:\Pfad\Aetheria.uproject -game -windowed -ResX=1920 -ResY=1080 "-AetherProbe=3:Bild=titel;4:Enter;12:+W;16:-W;17:Maus=600;19:Bild=blick"
```

Jeder Schritt heisst `Sekunde:Was`, gezählt ab fertiger Bühne: `Bild=name` speichert ein Bild, `+W` hält eine Taste, `-W` lässt sie los, `Maus=600` dreht, `Ort=x/y/z/Grad` versetzt die Figur (Meter wie im Kern), `Stunde=22` stellt und hält die Uhr, `Regen=1` lässt es regnen, `Merk=umbrael.offen` setzt einen Merker der Geschichte (`Merk=ich.klinge` einen der Figur), alles andere tippt die Taste an (Namen wie in Unreal). Drei Sekunden nach dem letzten Schritt endet das Spiel. Bilder und Spielstände landen in `Saved/Probefahrt`, echte Spielstände bleiben unberührt. Im Log steht zu jedem Schritt die Bildrate.

## Stand der Prüfung

| Was | Stand in Unreal 5.9 | Wo es steht |
| --- | --- | --- |
| Bau des Editor-Ziels | gut, keine eigene Warnung | `Source/` |
| Shader-Ordner `/Aetheria`, 34 Materialien | gut | `AetheriaCoreModule.cpp`, `aether_materials.py` |
| Seitenrichtung der Dreiecke | gut an Haus, Fels, Bäumen und Figur | `AetherConvert.cpp` |
| Text der Oberfläche | gut. Die Canvas zeichnet nur Schriften mit einem `UFont` dahinter, sonst fällt der Text lautlos weg | `AetherHud.cpp` |
| Helligkeit und Nebel | bei Tag, Nacht und Regen gut lesbar und wie in der Vorschau. Lichtfarben mit `bSRGB = true` setzen: Unreal liest sie immer als sRGB zurück | `AetherStage.cpp` |
| Tuschelinien und Farbstimmung | gut. `M_Grade` ersetzt Unreals Filmkurve mit derselben Funktion wie die Vorschau (`AeFinal`) | `Shaders/AetherPost.ush` |
| Leistung | 100 bis 300 Bilder je Sekunde bei 1080p in allen drei Welten, rund 150 im Bosskampf (RTX 5080, Development). Beim ersten Anzeigen eines Orts Hänger bis 0,4 s. 1440p nicht gemessen | `stat unit`, `stat gpu` |
| Muster der Oberflächen | gut, seit das Rauschen mit ganzen Zahlen rechnet. Unreals Compiler formt Kommarechnung um; Zufall aus `frac(x * 0.1031)` reisst dann an jeder Zellgrenze. Fugen über `AeSeam`, nie `AeLine(frac(…))`. Relief unter zwei Bildpunkten blendet `AeFine` aus | `AetherCommon.ush` |
| Klang, Koop, Nachtwesen, Packen | noch nicht geprüft | |

Fällt etwas auf, hilft für eine nächste Sitzung am meisten: der Text der Fehlermeldung aus `Saved/Logs/Aetheria.log` oder ein Bildschirmfoto.
