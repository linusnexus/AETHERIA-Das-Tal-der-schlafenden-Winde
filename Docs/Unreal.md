# AETHERIA in Unreal Engine

Dieser Teil des Projekts ist geschrieben und gegen einen Nachbau der benutzten Schnittstellen geprüft, aber **noch nie mit der echten Engine gelaufen**. Wer ihn zum ersten Mal öffnet, sollte mit kleinen Korrekturen rechnen. Der Abschnitt «Beim ersten Mal prüfen» nennt die unsicheren Stellen in der Reihenfolge, in der sie auffallen würden.

## Einrichten

Empfohlen sind Windows 11, 32 GB Arbeitsspeicher und eine Grafikkarte mit DirectX 12 und mindestens 8 GB. Für Unreal, Visual Studio und das Projekt grob geschätzt 150 bis 200 GB freihalten.

1. **Visual Studio 2026** (Community genügt) oder 2022 ab Version 17.14. Im Installer anwählen:
   - «Desktop development with C++» und «Game development with C++»
   - «.NET desktop development» und «.NET Multi-platform App UI development»
   - unter «Individual components» bei Visual Studio 2026 den Compiler **MSVC 14.50** (14.51 geht laut Epic nicht) und das Windows SDK 10.0.26100
2. **Unreal Engine** über den Epic Games Launcher. Das Projekt ist auf 5.8 eingetragen. Mit 5.9: Rechtsklick auf `Aetheria.uproject`, «Switch Unreal Engine version». Was 5.9 an Einstellungen umbenannt hat, kommt hier nicht vor. Übersetzt wurde das Projekt noch mit keiner von beiden.
3. **Git for Windows**, dann in PowerShell:

```bat
git clone https://github.com/linusnexus/AETHERIA-Das-Tal-der-schlafenden-Winde.git C:\Aetheria
```

4. `Aetheria.uproject` doppelklicken und die Module bauen lassen. Bei einem Übersetzungsfehler zeigt dieser Aufruf die Meldungen lesbar an (bei 5.9 den Ordner anpassen):

```bat
"C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat" AetheriaEditor Win64 Development -Project="C:\Aetheria\Aetheria.uproject" -WaitMutex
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

- **Materialien:** 33 Materialien entstehen aus den Shadern in `Shaders/` und liegen danach in `/Game/Aetheria/Materials`.
- **Welt backen:** 261 feste Netze werden als StaticMesh mit Distanzfeldern in `/Game/Aetheria/World` gespeichert.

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
set UE="C:\Program Files\Epic Games\UE_5.8\Engine"
%UE%\Binaries\Win64\UnrealEditor-Cmd.exe C:\Pfad\Aetheria.uproject -run=pythonscript -script="import aether_editor; aether_editor.headless()"
%UE%\Build\BatchFiles\RunUAT.bat BuildCookRun -project=C:\Pfad\Aetheria.uproject -platform=Win64 -clientconfig=Development -build -cook -stage -pak -archive -archivedirectory=C:\Pfad\Fertig
```

Zuerst die Materialien und Netze erzeugen, dann packen. Der Packlauf selbst ändert keine Assets.

## Beim ersten Mal prüfen

| Was | Woran man es merkt | Wo es steht |
| --- | --- | --- |
| Include-Pfade und Signaturen der Engine | Der Bau bricht ab | `Source/Aetheria/Private` |
| Anmeldung des Shader-Ordners `/Aetheria` | Materialien melden, dass `/Aetheria/AetherUnreal.ush` fehlt | `AetheriaCoreModule.cpp` |
| Seitenrichtung der Dreiecke | Häuser sind von innen statt von aussen sichtbar. Die Schicht misst die Richtung beim Start an einem Würfel | `AetherConvert.cpp` |
| Helligkeit | Bild zu hell oder zu dunkel. Sonne in Lux, Lampen in Candela, feste Belichtung | `AetherStage.cpp` |
| Nebeldichte | Berge verschwinden oder wirken wie ausgeschnitten | `AetherStage.cpp`, `SetFogDensity` |
| Tuschelinien und Farbstimmung | Kanten fehlen oder flimmern mit TSR | `Shaders/AetherPost.ush` |
| Schlüssel in `Config/*.ini` | Eine Einstellung bleibt ohne Wirkung | `Config/` |
| Leistung | Ziel sind 60 Bilder je Sekunde bei 1440p. **Noch nicht gemessen** | `stat unit`, `stat gpu` |

Fällt etwas auf, hilft für eine nächste Sitzung am meisten: der Text der Fehlermeldung aus `Saved/Logs/Aetheria.log` oder ein Bildschirmfoto.
