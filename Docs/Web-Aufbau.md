# Aufbau der Browserfassung

Verbindlich für alles unter `Web/` und für die Kopfdateien `Frame.h`, `Stage.h`, `Skin.h`, `FxKit.h`. Der Kern (C++ als WebAssembly) rechnet Regeln, Haltung, Klangereignisse. JavaScript zeichnet, spielt Klang, zeigt die Oberfläche und speichert. Regeln stehen nie in JavaScript.

Technik: three.js 0.188 mit `WebGLRenderer` (WebGL2) und eigenen GLSL-Programmen (`RawShaderMaterial`). WebGPU ist möglich, sobald es die eigenen Programme trägt; darum sind Durchgänge und Daten ohne three-Klassen beschrieben.

## 1 Ordner

```
Web/
  spiel.cpp            Ausgänge des Kerns für den Browser (Session, Frame, Oberfläche)
  spiel.html start.js  Laden, Fortschritt, Fehlerseite
  spiel.js             Takt: Eingabe → Kern → Bild, Klang, Oberfläche
  steuerung.js         Tastatur, Maus, Controller, Finger → InputState
  speicher.js          IndexedDB, Ausfuhr, Einfuhr
  bild/                Zeichner (Abschnitt 3 bis 6)
  bild/glsl/           gemeinsame Bausteine
  bild/fx/<satz>.glsl  Zeichnungen der Effekte: allgemein, je Hüter, je Waffe, wesen, beute, gebiete
  bild/haut/<name>.glsl Oberflächen von Körpern
  ui/                  Oberfläche (Abschnitt 7)
  klang.cpp klang/     Klang (eigenes kleines WebAssembly im Worker)
  welt/                gebackene Weltdateien entstehen beim Bau, nicht im Repo
```

Module sind ES-Module ohne Bauschritt. `Web/spiel.sh` baut, `Web/paket.sh` legt alles unter `out/web/spiel` ab. Texte und Bilder werden über `B.adresse('bild/fx/vharok.glsl')` geholt, nie über feste Pfade.

## 2 Ein Bild vom Kern

`Frame` (`Public/Aether/Frame.h`) füllt nach jedem Schritt einen Kopf aus Zahlen und eine Tabelle flacher Listen. `frameLayout()` beschreibt beides als JSON: Feldname, Byte, Art, Zahl. `Web/bild/quelle.js` macht daraus:

```js
quelle.kopf.eye            // Float32Array-Sicht, 3 Werte; Einzelwerte: quelle.kopf.exposure[0]
quelle.liste('spark')      // { n, stride, u8, f32, u32, feld: { p: [0,'f32',3], ... } }, gilt nur bis zum nächsten Bild
quelle.netz('skin', platz, stufe)  // { id, skin, upTo, v: Uint8Array, i: Uint32Array, teile: [[mat, first, count, look]], bones }
quelle.netzstand('skin', platz)    // rev; steigt, wenn neu geladen werden muss. Arten: skin, prop, geo
quelle.saetze quelle.stoffe        // Namen der Effektsätze und Stoffe
```

Der Speicher des Kerns kann mitten im Bild wachsen, ein neues Netz genügt; der Browser entwertet dann alle alten Sichten. Die Listen aus `ausKern` holen sich danach selbst neu, Teilstücke (`subarray`) nicht: wer Netze holt, holt zuerst alle und liest dann (`koerper.js`). Probe: `node Tests/web/quelle.mjs`. Fällt ein Teil des Zeichners fünfmal, schaltet `kette.js` ihn ab.

Dazu `quelle.welt` (feste Netze der laufenden Welt: `{ name, mat, v, nv, i, ni, inst, n }`, 28 Byte je Ecke, bis die gebackenen Kacheln kommen), `quelle.lampenFest` (neun Zahlen je Licht) und `quelle.verborgen` (Menge von Netznamen, die gerade unsichtbar sind). Ausgänge des Kerns dafür stehen in `Web/bild_aus.h` (`_bildAufbau`, `_bildKopf`, `_bildListen`, `_bildPlaetze`, `_bildNetzstand`, `_bildNetz`); `Web/spiel.cpp` bindet die Datei ein, zeichnet nichts selbst.

Quellen mit gleicher Schnittstelle: `ausKern(core)` für das laufende Spiel (WASM-Speicher), `ausDatei(ort)` für eine Datei aus `writeFrame` (Studio), `ausVorschau(ordner)` für die alten Vorschaudateien samt Auftrag von `window.shot`, `leer()` für Probeseiten. Aufbau der Datei: `AEF1`, `u32 Fassung`, dann Abschnitte `{4 Zeichen, u32 a, u32 b, u32 Bytes, Inhalt auf 4 aufgefüllt}` mit `LAYO` (JSON), `INFO` (JSON, frei), `HEAD`, `LIST` (a = Nummer, b = Schrittweite), `SKIN`, `PROP`, `GEOM` (a = Platz, b = Stufe; innen `NAME`, `VERT`, `INDX`).

Achsen: Kern +X vorn, +Y rechts, +Z oben, Meter. Der Zeichner rechnet in Kernkoordinaten und dreht erst in der Ansichtsmatrix. Farben kommen als Wurzel (`rgba`), im Shader quadrieren.

## 3 Teile des Zeichners

Jede Datei `Web/bild/<teil>.js` liefert eine Fabrik:

```js
export default function teil(B) {
  return {
    name: 'schatten',
    async laden(melde) {},     // Programme und Texturen; melde(0..1)
    groesse(b, h, B, H) {},    // innere Bildgrösse in Pixeln, B x H: Leinwand
    vorab(F) {},               // vor der Kamera: B.versatz.x/y (Glättung, in Pixeln) setzen
    bild(F) {},                // einmal je Bild vor dem Zeichnen: Daten übernehmen, sieben, hochladen
    // Schritte. Reihenfolge und Ziel bestimmt kette.js, gerufen wird nur, was es gibt:
    schatten(P) {}, tiefe(P) {}, fest(P) {}, aufkleber(P) {}, wasser(P) {}, effekte(P) {}, verzerrung(P) {}, zeichen(P) {},
    frei() {},
    // Nur je ein Teil:
    karten(F, werfer) {},      // schatten.js: richtet jede Kaskade und ruft werfer(P), damit alle Teile hineinzeichnen
    tafel(F) {}, hintergrund(P) {}, // himmel.js: Tafeln vor dem Festen; Himmel danach, nur wo nichts davor steht
    schluss(F) {},             // nach.js: Glättung bis Schlussbild, zeichnet auf den Schirm
  };
}
```

`B` (gemeinsam): `THREE`, `renderer`, `gl`, `quelle`, `adresse(pfad)`, `text(pfad)`, `baustein(name)` (weiteren GLSL-Baustein laden), `guete` (Abschnitt 6), `u` (gemeinsame Uniforms, dieselben Objekte in jedem Programm; eigene in der Fabrik anmelden: `B.u.uName = { value }`), `ziel` (siehe unten), `groesse`, `versatz`, `teile` (alle Teile nach Namen), `mess.an(name)`/`mess.aus()` (Zeit je Durchgang).

| Hilfe | Zweck |
|---|---|
| `B.stoff(beschreibung)` | eigenes Programm, siehe «Stoffe» |
| `B.weltstoff(nummer, { art, instanz, ecke, bewegt, blende, defines })` | Oberfläche aus `Shaders/Aether*.ush`, je Stoff ein Programm; `art`: `farbe`, `tiefe`, `schatten`; `ecke`: eigener Text für `#include <ecke>` (anderes Eckformat) |
| `B.weltstoffe.set(nummer, opt => stoff)` | einen Weltstoff ersetzen (Wasser 15, Wasserfall 100, alte Effekte 23 …); `undefined` heisst Vorgabe |
| `B.uebersetze(stoffe, melde)` | Programme vor dem ersten Bild übersetzen, ohne den Reiter anzuhalten |
| `B.zeichne(szene, kamera)`, `B.quad(stoff, ziel)` | `quad` ohne Ziel zeichnet in das laufende |
| `B.bild(b, h, { art, format, filter, tiefe, zahl })` | Zeichenziel, Vorgabe RGBA16F linear |
| `B.tiefenbild(b, h, vergleich)` | nur Tiefe, ohne Farbbild: `{ rt, tiefe }`, mit `vergleich` als `sampler2DShadow`; Atlasfelder über `rt.viewport` |
| `B.kopiere(von, nach, bits)` | Blit zwischen Zielen gleicher Grösse |
| `B.sichtAus(matrix)` | Siebung für eine eigene Kamera |
| `B.netze` | `netz(geo, stoff)`, `szene(...)`, `reihe(geo, stoff)` (viele Bereiche in einem Aufruf), `puffer`, `indexpuffer`, `sicht`, `feld`, `ecken28`: eigene GL-Puffer ohne Kopie in three |

`F` (je Bild): `kopf`, `liste(name)`, `dt`, `zeit`, `nr`, `kamera` (`THREE.PerspectiveCamera` in Kernkoordinaten), `sicht(mitte, radius)` und `sicht.xyz(x, y, z, radius)` (Blickkegel), `sprung` (Kamera gesprungen).

`P` (je Schritt): `kamera`, `sicht`, `art` (`'schatten' | 'tiefe' | 'farbe'`), bei Schatten `kaskade` und `ruhend`: `true` nur Unbewegtes, `false` nur Bewegtes, `undefined` alles.

`renderer.sortObjects` ist aus: gezeichnet wird in der Reihenfolge des Baums. three siebt nicht, jeder Teil siebt selbst mit `sicht`. Einen Stoff nie zugleich für `reihe` und gewöhnliche Netze benutzen (three wechselt sonst je Aufruf das Programm).

Die Ansicht spiegelt (Kern: +Y rechts). `seite: 'vorn'` ist die Seite, von der die Ecken im Kern gegen den Uhrzeiger laufen (wie in three üblich); im Shader heisst sie `VORN`, nie `gl_FrontFacing` benutzen.

`Web/bild/einfach/` hält je Teil die Grundfassung mit dem Aussehen von heute. Sie dient als Massstab und als Ersatz, solange ein Teil fehlt; wer einen Teil baut, ersetzt `Web/bild/<teil>.js` ganz.

**Boden und Luft je Gebiet.** Die Ecken des Landes tragen `uv.x = 1000 + art`: 0 Wiese, 1 Sand oder Schnee, 2 Asche, 2 bis 3 Asche mit offenen Glutspalten. Die Zahl je Gebiet steht in `landSkin` (`Private/Outland.cpp`), gezeichnet wird sie in `AeSurface` (`T == 0`). Muster, die Gelände, Bild und Spielregel gleich sehen müssen, stehen doppelt mit denselben Zahlen: `AePlates`, `AeAshCover`, `AeRift` in `AetherCommon.ush` und `scholle`, `ascheDecke`, `ader` in `Private/Land/Formen.cpp`; wer das eine ändert, ändert das andere. `glutAt(x, y)` sagt, wo es glüht. Himmel und Wetter sind die Zeilen `air[0..3]` und die Wetterfunktion in `Private/Regions/<Gebiet>.cpp` (`cloud` über 1 schliesst die Decke), Rauchsäulen die Liste `saeulen()` in `Private/RegionStage.cpp`. Steine der Aschelande sind Stoff `Leather` mit einer Marke in `uv.x`: um 100 Gestein, um 300 Aschebelag, um 500 Knochen (`art()` in `Private/Flora/Asche.cpp`, gezeichnet in `AeSurface`, `T == 24`).

**Eigene Böden je Gebiet.** `AeLand(p)` (`AetherCommon.ush`) sagt je Bildpunkt das nächste Gebiet und sein Gewicht, gleich gerechnet wie `landMix`. Danach zeichnet je Gebiet eine Funktion in `AetherSurface.ush`: `AeFrostGround` (Wehen, Windgangeln, Harsch, Eisplatten, Gletscherspalten) `AeNebelGround` (Laub, Nadeln, Moos, Wurzeln, Schlamm, Pfützen), `AeDornGround` (Krume, Fallaub, Ranken), `AeGlasGround` (Platten, Splitter, Scherben), `AeKuesteGround` (Rippelfelder, Spülsaum, Felsbänke mit Tümpeln, Dünenabbrüche), `AeUhrGround` (Salz, Trockenrisse, Bodenzahnräder) und `AeGrasGround` (Horste, Trampelpfade, Sümpfe, Steinrücken); Bausteine: `AeRipple`, `AePebbles`, `AeTufts`, `AeLeaves`, `AeBanked`. Rückgabe Farbe und Höhe in Metern. Neue Funktionen in `stoffe.js` und `glsl/rauschen.glsl` einbinden. Das Gelände dazu steht in `relief()` (`Private/Outland.cpp`) und `<gebiet>Relief` (`Private/Land/Formen.cpp`). `uv.y` trägt bis 2.2 den Abstand zum Weg, darüber `2.2 + 10 × freiland`: 0 an Wegen, Plätzen, Dörfern und Grundstücken, 1 im offenen Land. Muster, die Bild und Regel teilen, brauchen im Rauschen höchstens 0.1 je Meter, sonst wiederholt sich die Rauschtafel bei Güte leicht und mittel. Bodenschaden: Tabelle `kGefahr` in `Private/Combat.cpp` (`glutAt`, `spaltAt`). Höhen im Zeichner flach halten (unter etwa 0.3 m je Meter), steile Stufen kippen die Normale und werden zu dunklen Strichen. Die schwarzen Tümpel des Nebelwalds sind Seen (`lakes()`, Netz `land.tuempel`).

Probeseite: `Web/bild/probe.html?teil=<name>` (Boden, Kugel, Wand, Wasser, Laterne, Regler), `?welt=1&teil=alle` mit der Vorschauwelt, `?garten=1` mit Wiese, Wald und Himmelsbäumen ohne Kerndaten, `?datei=` mit einer Datei des Studios. Aufnahme: `node Tools/Preview/probe.mjs 'bild/probe.html?teil=schatten' out/x.png '{"hour":10}'`.

Dateien und Zuständige: `kette.js`, `quelle.js`, `stoffe.js`, `fluss.js` (bleibende und verformte Netze) Bildkern; `schatten.js`; `pflanzen.js`; `lampen.js`; `nach.js`; `funken.js`, `formen.js`, `spuren.js`, `zeichen.js` Effekte; `koerper.js`; `himmel.js`, `wasser.js`; `welt.js` Kacheln.

**Pflanzenvorrat.** `pflanzen.js` hält die Sorten des Tals ab dem Laden bereit. Alles, was um das Tal herum wächst, kommt erst mit seiner Kachel: `land.js` ruft `kachel(name, orte)` und `nah(name, an)`, `pflanzen.js` holt fehlende Sorten mit `quelle.land.sorte(id)` (je Bild höchstens 4 ms), Netze nur für nahe Kacheln. Zwölf Sekunden nachdem keine Kachel eine Sorte mehr braucht, werden ihre Netze und Stoffe frei. Fernbilder liegen in einer Reihe mit fester Zahl von Lagen (64 bei Güte leicht und mittel, sonst 72, mindestens die Bäume des Tals und 32 dazu). Wer welche bekommt, rechnet `pflanzen/lagen.js`: zuerst jede Art ein Bild, dann die übrigen Gestalten nach Entfernung; wer leer ausgeht, steht mit dem Bild einer Schwester da, nie als Loch. Nach Laden, Portal oder Sprung (`F.sprung`) holt `land.js` alles bis 260 m auf einmal, bevor gezeichnet wird, der Rest folgt in den nächsten Bildern. `B.teile.pflanzen.lager()` zeigt, was gerade liegt. Proben: `node Tests/pflanzennetz.mjs` (ohne Browser), `node Tests/bild.mjs Pflanzen`.

**Beiwerk.** Neues Grün im Tal, auf Elysara und in Umbrael liegt in `World::beiwerk` (`Private/Flora/Beiwerk.cpp`, eigener Zufall), nie in `inst` oder `grass`: Der alte Bestand und seine Prüfsummen bleiben. Die Vorlagen heissen `neu.tal.*`, `neu.himmel.*`, `neu.tiefe.*`; am Namen erkennt `pflanzen.js` das Reich (`weltVon`) und die Last der Stauden (`LAST.kraut`). Eine Vorlage `<name>~mittel` direkt danach ist die Fassung für die Ferne und den Schatten. Neue Arten der Gebiete tragen `Habit::neu` und werden in einem eigenen letzten Durchgang gesetzt (`Neu.cpp`). Jede Staude ist ein Aufruf (ein Netz für alle Standorte, das volle erst, wenn die nächste unter 14 m steht, auf Mittel und Leicht unter 9 m) und wirft keinen Schatten. Der Fernwald ist je Quadrat von 256 m ein Aufruf, unabhängig von der Zahl der Arten.

**Netze der Pflanzen lesen.** `netz.js` unterscheidet im Laub: Karte (uv + 10, Bild aus `karten.js`), Blatt oder Blüte mit eigener Form (`BLATTNETZ`, echte uv: bekommt Rippe und Adern) und Ballen im Kroneninnern (`KERN`, alle uv 0). Wer ein geschlossenes Netz baut (Kaktus, Pilz), gibt ihm darum uv ungleich 0. Im Gras: Halm (uv quer 0/1, Spitze auch einzeln mit .5), Blüte (bekommt einen Stiel mit Mindestbreite) und Rispe (alle uv .5). `Leafage.locker` streut die Karten vom Ballen weg und lässt Lücken in der Krone.

**Höhe im Bodenstoff.** `s.Height` in `AetherSurface.ush` wird aus Unterschieden zwischen Bildpunkten zum Relief. Nur stetige Werte hineingeben: Kanten (Halme, Pinselstriche) ergeben dort schwarze Punkte.

**Last der Pflanzen je Güte.** `pflanzen/last.js` sagt je Güte, welcher Anteil von Kraut und Büschen in welcher Entfernung steht und wo Kleinpflanzen enden. Die Auswahl hängt nur am Standort (`rang(x, y)`), darum flackert nichts. Bäume bleiben auf allen Stufen. Die mittlere Fassung einer Landsorte kommt aus dem Kern (`quelle.land.sorte(id, 1)`), nicht aus dem ausgedünnten nahen Netz.

**Voller Umkreis.** `GUETE.nah` (`kette.js`) gibt an, bis zu welcher Entfernung vom Auge jede Pflanze in voller Dichte und mit den feinsten Modellen steht: 50 m, «leicht» 30 m, Notstufe 15 m. Die Kürzung durch `weite` und `gras` beginnt erst dahinter. Prozessor und Eckenshader rechnen gleich (`reich.hin`, `reich.her`, `wiese` in `pflanzen.js`; `NAH_VOLL`, `NAH_DANN` in den Programmen); wer eine Seite ändert, ändert beide. `Tests/pflanzennetz.mjs` prüft, dass nah alles steht und an der Grenze nichts springt.

### Ziele und Reihenfolge

`B.ziel`: `farbe` (RGBA16F, linear, vormultipliziert), `geo` (RGBA8: Normale oktaedrisch in xy, Stoff/255 in z, Merkmale in w: 1 bewegt, 2 keine Tusche, 4 leuchtet), `tempo` (RG16F, nur bei zeitlicher Glättung), `tiefe` (D24, zugleich `B.u.uTiefe`), `kopie` (Farbe mit Tusche, vor Wasser und Effekten), `warp` (RG16F, ein Viertel), `halb`.

Rahmen: `ziel.fest` (Farbe, geo, tempo, Tiefe), `ziel.schein` (dieselbe Farbe und Tiefe, ohne geo). `uTiefe` ist eine Kopie nach dem Festen, sie darf beim Zeichnen gelesen werden; `uGeo` und `uKopie` ebenso (nicht im Schritt `fest`).

Schatten → Himmelstafel → Tiefe vorab → fest (`farbe` + `geo` + `tempo`) → Himmel → Aufkleber (Risse, Brand, Zeichen am Boden, lesen Tiefe und Normale) → Tusche → `kopie` → Wasser → Effekte (Formen, Teilchen, Spuren, nach Tiefe sortierte Gruppen) → Bodenzeichen → Verzerrung → Glättung → Lichthof → Schlussbild (Verzerrung, Belichtung, Tonwert, Stimmung, Blitz, Randabdunklung, Schärfe) → Oberfläche (HTML darüber).

### Stoffe

`B.stoff({ name, ecken, farbe, uniforms, defines, mischung, seite, tiefe, bausteine })` setzt den gemeinsamen Vorspann davor und löst `#include <name>` auf: Bausteine aus `Web/bild/glsl/`, einzelne Funktionen aus `Shaders/Aether*.ush` (`#include <AeInk>`) oder eigene Texte (`bausteine: { name: text }`), jeder höchstens einmal je Programm. Stoffe erst ab `laden` anlegen.

`mischung`: `'fest'` (Ausgang nur über `fest(c, n, stoff, merkmal)`, mit `defines: { BEWEGT: 1 }` im Eckenprogramm `weg(jetzt, vorher)` rufen), `'schein'` (vormultipliziert: `ONE, ONE_MINUS_SRC_ALPHA`; Alpha 0 leuchtet nur, Alpha 1 deckt), `'zusatz'`, `'verzerrung'`, `'aufkleber'`, `'mal'`, `'tiefe'` (kein Farbausgang), `'voll'` (Vollbild). Ausser bei `fest` heisst der Ausgang `o`. Ohne `ecken` entsteht ein Vollbild mit `in vec2 q` (0..1). `seite`: `vorn`, `hinten`, `beide`. `tiefe`: `schreiben`, `lesen`, `gleich`, `aus`.

Im Eckenprogramm immer `gl_Position = clip(ort)`: stimmt in jedem Durchgang, auch im Schatten.

Bausteine: `kopf` (Genauigkeit, gemeinsame Uniforms), `rauschen`, `himmel`, `nebel` (`vec3 nebel(vec3 c, vec3 ort)`), `licht` (`struct Surf`, `vec3 beleuchte(Surf s, vec3 ort, vec3 blick)`), `tiefe` (`float szene(vec2 uv)` Abstand, `vec3 szenenOrt(vec2 uv)`), `stoffbuch` (Oberflächen für Körper), `pinsel` (Zeichnungen für Effekte). Vom Teil `pflanzen`: `wind` (`boe(ort, zeit)` wie `Wind::gust` im Kern, `wiesenboe` mit schmalen Fronten, `druckwelle(ort, vor)`, `tritt(ort)`, `halmwind`, `baumwind`: für alles, was weht oder liegt, auch Staub und Tuch) und `wiese` (`bodenton(ort)`, `wuchs(ort)`).

Gemeinsame Uniforms (`B.u`): `uSicht`, `uProj`, `uSichtProj`, `uProjSichtUm`, `uVorSichtProj`, `uAuge`, `uVorn`, `uGroesse` (b, h, 1/b, 1/h), `uUhr`, `uZeit`, `uDt`, `uSonne`, `uSonneC`, `uNebelC`, `uNebelK`, `uNacht`, `uRegen`, `uNass`, `uWolken`, `uLicht` (Richtung zu Sonne oder Mond), `uWelt` (x Himmel, y Tiefe, z Wolkendecke, w Aufklaren 0..3, wie `uWorld` in den `.ush`), `uWind`, `uTiefe`, `uGeo`, `uKopie`, `uUnter`, `uBelichtung`, `uSchatten…`, `uLampen…`, `uHimmelTafel`, `uDruck[8]`, `uTon…` (Stimmung aus `SkyTone`), `uKoerper`, `uSchneise`.

```glsl
struct Surf { vec3 c; vec3 n; float rau; float metall; vec3 glut; float ao; float haut; float fell; float klar; vec3 schimmer; float a; float glanz; vec3 durch; };
Surf s = surf(); // immer so anfangen: es können Felder dazukommen
```

`c` Grundfarbe linear, `glut` eigenes Leuchten (HDR), `haut` Streulicht, `fell` weicher Rand, `klar` durchscheinend, `durch` dessen Farbe, `glanz` Spiegelanteil nichtmetallischer Stoffe.

Einstiege je Baustein: `schatten.glsl` `float schatten(vec3 ort, vec3 n)`; `lampen.glsl` `vec3 lampen(Surf s, vec3 ort, vec3 blick)`, `streulicht(ort, n, ao)`, `spiegelwelt(ort, R, himmel)`; `himmel.glsl` `vec3 himmelWeich(vec3 richtung, float rau)`, `vec3 dunstfarbe(vec3 richtung)`; `nebel.glsl` `vec3 nebel(vec3 c, vec3 ort)` und `nebelNur` für Effekte; `licht.glsl` `beleuchte`, `beleuchteMit(s, ort, blick, sonne)`, `umgebung(oben)`; `tiefe.glsl` `szene`, `szenenOrt`, `szenenNormale`, `abstand`, `weich(ort, breite)`.

### Programme unter Windows

Im Eckenshader nie `textureLod` oder `textureGrad` auf eine Schattenkarte (`sampler2DShadow`), nur `texture`: Direct3D 11 kann es dort nicht übersetzen, und Chrome verliert beim ersten Zeichnen die Grafikkarte. Im Bildpunktshader umgekehrt `textureLod(…, 0.)`, sonst dauert das Übersetzen rund zehnmal so lang. Prüfen: `node Tests/web/stoffe.mjs` und auf GitHub `.github/workflows/windows.yml` (startet bei Änderungen an `Web/bild`, spielt das Paket aus `sicherung/paket` mit den neuen Seitendateien in echtem Chrome und legt Bilder ab).

Chrome und Edge übersetzen unter Windows jedes Programm nach HLSL und geben es dem Übersetzer von Microsoft (FXC). Er ist langsam, und seine Zeit wächst viel schneller als die Länge des Programms. Dauert es zu lange, bricht der Browser die Grafikkarte ab, und es gibt kein Bild. Hier unter Linux merkt man davon nichts. Darum gilt:

- **Festes hat genau ein Ziel** (`oFest`, `uvec4`, gepackt in `fest()` in `kopf.glsl`; `teiler` in `kette.js` verteilt danach). Mit zwei oder drei Zielen übersetzt ANGLE jedes Programm beim ersten Zeichnen noch einmal, mitten im Bild.
- **Der Boden ist geteilt** (`gebiete.js`): ein Grundprogramm für das Tal und je Gebiet eines (`B.weltstoff(0, { gebiet: n })`, 1 bis 10). Das Grundprogramm steht vor dem ersten Bild, die anderen kommen im Hintergrund nach, das nächste zuerst. Solange eines fehlt, zeigt das Grundprogramm dort den schlichten Boden. Alle zehn Böden in einem Programm brauchten über fünf Minuten. Ein neues Gebiet bekommt seinen Boden in `AetherSurface.ush` als `if (gebiet == n)` und einen Eintrag in `GEBIETSBODEN` (`stoffe.js`).
- **Schleifen mit fester Länge und schwerem Inhalt** laufen bis `min(4, uViel)`: `uViel` ist immer 99, aber FXC weiss das nicht und rollt die Schleife nicht aus.
- `B.uebersetze` gibt höchstens acht Programme zugleich in Auftrag.

Messen: `Tools/Windows/probe.cpp` (mit `x86_64-w64-mingw32-g++ -O1 -std=gnu++17 -static` bauen, unter Wine neben `libGLESv2.dll` und `d3dcompiler_47.dll` eines Chrome für Windows starten) übersetzt und zeichnet jedes Programm eines Ordners und schreibt die Zeiten. Richtwert auf einem langsamen Rechner: kein Programm über 35 s, das erste Zeichnen unter 1 s.

### Lampen, Streulicht, Verdeckung

Alles Licht ausser Sonne und Mond ordnet der Kern (`LightRig` in `Frame`). `beleuchte` rechnet es überall mit, ein Teil muss dafür nichts tun. Wer eigene Lampen will, legt sie als `GlowLight` in `Stage::lights`: Sie erhellen Boden, Wände und Figuren in ihrem Umkreis, bekommen im Dunst einen Hof und klingen beim Verschwinden in einer Zehntelsekunde aus.

| Datei | Aufgabe |
|---|---|
| `Cluster.h` | Raster 16 × 9 × 24, je Zelle höchstens 16 Lampen nach Beitrag, 512 im Bild; der Rest geht als Summe ein |
| `Rooms.h` | Räume aus den Wänden der Welt: Innenlampen bleiben hinter Wand, Boden und Decke; Fensterscheiben je Raum |
| `Glints.h` | Pilze, Kristalle, Runen: kleine Lichter aus den Netzen `Glow` und `Crystal`, ohne Eintrag in der Welt |
| `Ambient.h` | Streulicht aus sechs Richtungen je 8-m-Zelle und je Raum, langsam nachgeführt |
| `LightRig.h` | sammelt alles je Bild: Flackern, Fensterschein (nachts hinaus, am Tag Himmelslicht hinein), weiches Ein- und Ausblenden |
| `Occlude.h` | Tiefenkarte 256 × 144 aus Gelände, Fels, grossen Wänden und dem Land ausserhalb des Tals |

Listen: `light` (Kopf, 16 vec4), `lamprow` (8 vec4 je Lampe), `roomrow` (16 je Raum), `cell` und `cellitem` (Raster), `ambient` (RGB9E5, 16 × 16 × 54). `lampen.js` lädt sie unverändert in Texturen, gelesen werden sie nur in `glsl/lampen.glsl`. `lamp` bleibt die einfache Liste aller Lichter für andere Teile, die Orte sind dieselben.

Der Schattenteil liefert `float lampenSchatten(vec3 lampe, vec3 ort, vec3 n)`; fehlt sie, wirft keine Lampe Schatten. Art und Sprossen eines Fensters stehen in `LampTex` (`kind`, `bars`).

Verdeckung: `quelle.verdeckung?.(kaesten)` einmal mit festen Kästen rufen (sechs Zahlen je Kasten), danach steht je Bild in `an[k]`, ob etwas davon zu sehen sein kann. Für Kacheln, Häuser und Baumgruppen, nie für den Schattendurchgang. Im Zweifel heisst die Antwort «sichtbar».

Für Bewegtes und Einzelnes gibt es `quelle.sieht?.(x0, y0, z0, x1, y1, z1)`: eine Frage je Kasten und Bild (rund 40 ns). So fragen das Gras (je Quadrat von 16 m, ab 6 m), Bäume (ab 18 m), Felsen (ab 10 m), Figuren und Tiere (ab 8 m). Ferne Wälder, Dörfer und nahe Landkacheln fragen mit ihrem ganzen Kasten. Was verdeckt ist, wirft weiter Schatten.

Das Land ausserhalb des Tals steht als grobes Netz in der Tiefenkarte (20 m bis 420 m weit, dahinter 40 m). Jedes Feld behält die *tiefste* Höhe seines Gebiets, damit ein Berg nie mehr verdeckt, als er wirklich tut. `land(auge, 24)` füllt das Netz je Bild ein Stück weiter, die nächsten Felder zuerst; nach rund elf Sekunden ist alles da. Bis dahin gilt das Fehlende als offen. Zum Vergleichen schaltet `B.ohneVerdeckung = true` das Ganze aus. Die Bilder müssen gleich bleiben (Test «Verdeckung: Berge des Landes …»).

Gras steht bis 48 m voll, wird bis 112 m dünner und endet bei 122 m (`WEITEN` in `pflanzen/programme.js`). Dahinter trägt der Boden die Farbe der Wiese.

## 4 Effekte: eigene Zeichnungen

Teilchen, Formen und Bänder tragen `kind = Form | Bild << 8 | Satz << 16 | Saat << 24` (Teilchen: Bild und Satz an derselben Stelle). Satz 0 ist `allgemein.glsl` mit den Bildern `Mote` und `Paint` aus `Stage.h`. Jeder Hüter und jede Waffe hat einen eigenen Satz `Web/bild/fx/<kennung>.glsl`, der erst geladen wird, wenn er in der Nähe gebraucht wird, und dies liefert:

```glsl
struct FxIn {
  vec2 uv;     // Karte, Ebene, Aufkleber: -1..1. Band, Strahl, Sichel: x 0..1 längs, y -1..1 quer. Ring, Welle: x 0..1 Winkel, y -1..1 Breite. Kugel, Kuppel, Wand: x Umfang 0..1, y Höhe 0..1
  float t;     // 0..1 Alter im Leben (live-Formen: 0)
  float age, life, seed, glow, now;
  vec4 c0, c1; // Farben linear, Deckung gerade
  vec4 arg;    // frei, aus Shape.arg oder StripDraw.arg
  vec3 wp, n, v; // Ort, Normale, Blick zum Auge
  float weich; // 0..1 Abstand zur Szene dahinter, schon eingerechnet, hier nur zur Kenntnis
  vec2 mass;   // wahre Grösse in Metern, längs oder Umfang und quer oder Höhe: damit Borsten und Maschen bei jeder Grösse gleich fein bleiben
  int form;    // F_CARD, F_RING … F_STRIP, F_MOTE: auf welchem Netz gezeichnet wird
  vec3 tx, ty; // Richtungen von uv.x und uv.y in der Welt
  vec3 tag;    // Licht der Szene an dieser Stelle (kLit, kLitShape), sonst 1
};
vec4 look(int id, FxIn f);          // Formen und Bänder: rgb Licht (HDR, vormultipliziert), a Deckung
vec4 mote(int id, FxIn f);          // eigene Teilchen
#define FX_BEND                     // nur wenn vorhanden:
vec2 bend(int id, FxIn f);          // Verzerrung in Bildanteilen (Formen mit kWarpPass)
#define FX_LIFT
vec3 lift(int id, vec3 p, FxIn f);  // Eckenversatz im Raum
```

Hilfen aus `pinsel`: Rauschen, Kanten, Tusche, Pinselriss, Flamme, Blitz mit Ästen, Fäden, Webmuster, Runen, Risse mit Abkühlung, Kaustik, Frostfächer, Ranken, Rauchvolumen. Grenzen: Leuchtstärke im Kern höchstens 12, Fläche mit mehr als 4 höchstens 6 % des Bildes, damit nichts weiss ausbrennt. Jede Zeichnung hat mindestens zwei Grössenordnungen (Umriss und Binnenform) und eine Bewegung in sich.

Bodenzeichen (`SignDraw`) haben eigene Zeichnungen im Zeichner, für alle Gegner gleich, und liegen über allen Effekten.

### Einen eigenen Satz anlegen

1. `Web/bild/fx/muster.glsl` nach `Web/bild/fx/<kennung>.glsl` kopieren. Die Kennungen stehen in `fxPacks()` (`Private/Stage.cpp`), alle Hüter und Waffen sind schon eingetragen; neue nur hinten anhängen. Fehlt eine Datei, springt `allgemein` ein, und die Konsole meldet es einmal.
2. Zeichnungen schreiben, eine Funktion je Bild, mit eigenem Kürzel im Namen (`msKreis`), damit nichts mit `pinsel.glsl` oder `bilder.glsl` zusammenstösst. Jede Funktion beginnt am Zeilenanfang, sonst findet der Lader sie nicht. `look` und `mote` verteilen mit einem einzigen `switch (id)`: Daraus baut der Zeichner je Bild und Form ein kleines Programm mit nur dem, was die Zeichnung ruft. Darum kostet ein langer Satz nichts, was nicht gezeigt wird. Auch die `mal…`-Zeichnungen aus `bilder.glsl` dürfen gerufen werden.
3. Ansehen: `Web/bild/effekte.html?schau=satz&satz=<kennung>`. Die Zeile `// schau: 0 Decal 2.2, 1 Dome 1.1, 2 Strip, mote 0` im Satz sagt, auf welcher Form und wie gross. Tempo, Zeit und Licht (Tag, Abend, Nacht, Nebel, Tiefe, Himmel) stehen links, die Leertaste hält an, die Pfeile gehen ein Bild weiter. Fehler im GLSL stehen in der Konsole und in `B.fx.fehler`.
4. Im Kern rufen, meist aus `StageActor::draw` oder bei einem Ereignis:

```cpp
fx.pack = fxPack("mahlgast");                                               // ab hier zeichnen own() und Burst.mote aus dem eigenen Satz
const V3 at = fx.onGround(p); const Pal c = pal::glut();
fx.own(Form::Decal, 0, at, 3, 3, 5, c.dark, c.main, 1.6f).flags = kStay;     // geboren: lebt 5 s von allein, danach kalte Spur
fx.after(.08f, [=](FxKit& f) { f.own(Form::Dome, 1, at, .6f, 3.2f, .5f, c.main, c.cold, 1.4f); });
fx.hold(Form::Ring, 3, fx.pack, at, 2, age01, c.main);                      // gehalten: nur dieses Bild, in jedem Bild neu rufen, solange etwas dauert
Burst b; b.mote = 0; b.pack = fx.pack; b.c0 = c.hot; b.c1 = c.main; b.glow = 2; b.size = .12f; fx.burst(at + kUp, kUp, 30, b); // kUp = {0, 0, 1}
klinge.add(griff, spitze, fx.st.clock); klinge.draw(fx, c.hot, c.main, 2.2f, Paint::Slash);   // FxTrail; eigene Zeichnung: Paint(2) und den Satz als letztes Argument
fx.warp(at + kUp, .5f, 4, .35f); fx.kick(.5f, dir, 3); fx.stop(.06f); fx.push(at, 9);     // Verzerrung, Kamera, Innehalten, Gras und Stoff
```

Fertige Abläufe zum Abschauen oder Rufen stehen in `FxRecipes.h` (`recipe::impact`, `crescent`, `lightning`, `breath`, `frostField`, `thorns`, `stormWall`, `wave` und weitere). Aufnahmen davon für den Schauraum: `FX_OUT=<Ordner>` beim Testlauf «Effekte: Aufnahmen», dann `?schau=aufnahme&was=wucht&ordner=<Ordner>`. Eigene Abläufe lassen sich in `Tests/effekt_tests.cpp` bei `takes()` anhängen.

Was sich bewährt hat:

- Zuerst Grund, dann Licht: `ueber(glimmen(farbe, mass, f.glow), deckung(tusche(farbe), flaeche))`. `glimmen` und `glut` decken ihren Grund mit ab und behalten die Farbe auch vor hellem Himmel. Reines `licht()` nur für Höfe und haarfeine Kerne, denn am Tag frisst der Himmel es auf, und übereinander brennt es weiss aus.
- Bewegung aus `f.now` (läuft immer) und `f.age` (seit der Geburt); Wachstum am Boden mit `wuchs(f, tempo)`, das auch bei `hold` stimmt. Zeit nie in `zufall()` geben, das flimmert.
- Zahlen, die einen Umfang teilen (`f.uv.x * 14.`), ganz halten, sonst sieht man die Naht. Rauschen über einen Umfang nahtlos: `f.uv.x` mal ein Vielfaches von 4 in `rausch`, `wolke` und `ballen`.
- `lift` versetzt nur vorhandene Ecken: gut für Wellen und Zacken, nicht für Haarfeines. Ohne `FX_BEND` verzerrt ein Satz mit der allgemeinen Druckwelle.
- Was trifft, sagt das Bodenzeichen (`SignDraw`), nicht der Effekt. Der Effekt darf den Rand des Zeichens nie überdecken und ist nach dem Treffer in einer halben Sekunde wieder durchsichtig.

## 5 Körper

`SkinMesh` und `PropMesh` liegen einmal auf der Grafikkarte, je Bild gehen nur Knochen hinüber (`bone`, 3 × vec4 je Knochen, Textur). Eigene Oberfläche `Web/bild/haut/<name>.glsl`:

```glsl
struct SkinIn { vec3 p; vec3 wp; vec3 n; vec3 v; vec2 uv; vec4 c; int look; vec4 arg; float zeit; vec3 pn; }; // p, pn: Ort und Normale in Ruhelage, wandern nicht mit der Bewegung
void look(inout Surf s, in SkinIn i);
#define SKIN_LIFT
vec3 lift(vec3 p, vec3 n, vec4 c, int look, vec4 arg, float zeit); // Eckenversatz in Ruhelage: Atmen, Wabern
```

Weitere Felder in `SkinIn` (`mat`, `dreh`, `kante`, `px`, `saat`), die Schalter `SKIN_DUAL`, `SKIN_LOCH`, `SKIN_DOPPELT`, `SKIN_FELL` und alle Flächen mit Musteraufruf stehen in `Docs/Oberflaechen.md`.

`s` ist aus dem Stoff (`Mat`) vorbelegt. `stoffbuch` liefert: Haut, Fell, Federn, Schuppen, Horn, Knochen, Stein, Holz, Rinde, Metall, Rost, Leder, Tuch, Kristall, Eis, Glas, Glut und Adern, Auge, Membran, Sand, Tinte. `BodyFx` (Trefferblitz, Frost, Brand, Nässe, Auflösen, Saum, Leuchten) rechnet der Zeichner danach für alle gleich.

### Ein neuer Hüter bekommt seinen Körper

Drei Stücke: das Netz mit Knochen (einmal), die Lagen (je Bild), die Hautdatei. Das Beispiel übersetzt und läuft so (`Tests/hueterkoerper_tests.cpp`).

```cpp
#include "Aether/PeltSkin.h"
std::shared_ptr<const SkinMesh> wurzelriese() {                     // einmal gebaut, danach nur noch Lagen
	static const auto M = [] {
		SkinMaker W("wurzelriese", "wurzelriese");                 // Kennung, Hautdatei haut/wurzelriese.glsl
		const int leib = W.bone("leib", -1, {{0, 0, 2}, {}}), arm = W.bone("arm.r", leib, {{0, 1, 3}, {}}), herz = W.bone("herz", leib, {{.7f, 0, 2.6f}, {}});
		for (int st = 0; st < 3; ++st) {                           // nah, mittel, fern
			W.stage(st == 0 ? 30.f : st == 1 ? 90.f : 1e9f); const int seg = st == 0 ? 40 : st == 1 ? 18 : 8;
			Geo g; { Kit k(g, {}, 7); k.collide = false; k.sphere(Mat::Bark, {0, 0, 2}, {.9f, .8f, 1.6f}, seg); }
			W.add(g, 1, [=](size_t, const Vertex&) { return onBone(leib); });
			Geo a; { Kit k(a, {}, 7); k.collide = false; k.path(Mat::Bark, {{0, .6f, 3}, {0, 1.1f, 3}, {.1f, 1.8f, 2.4f}, {.2f, 2.2f, 1.2f}}, .28f, seg / 2, {}, .16f); }
			W.add(a, 1, [=](size_t, const Vertex& q) { return twoBones(leib, arm, smooth(.7f, 1.3f, q.p.y)); }); // Schulter: weicher Uebergang
			Geo h; { Kit k(h, {}, 7); k.collide = false; k.sphere(Mat::Glow, {.7f, 0, 2.6f}, {.22f, .22f, .22f}, seg / 2); }
			W.add(h, 2, [=](size_t, const Vertex&) { return onBone(herz); });
		}
		return W.done(); }();
	return M;
}
void wurzelrieseZeichnen(Xf ort, float heben, float puls, float treffer, uint32_t key, Handed& out) { // je Bild
	BodyCall c; c.mesh = wurzelriese(); c.key = key; const Xf leib{ort.at({0, 0, 2}), ort.q};
	c.pose = {leib, {leib.at({0, 1, 1}), (leib.q * qRoll(heben)).normalized()}, {leib.at({.7f, 0, .6f}), leib.q}}; const float g = 1 + .1f * puls; c.scale = {{1, 1, 1}, {1, 1, 1}, {g, g, g}};
	c.f.arg[0] = puls; c.f.flash = treffer; c.f.rim = .5f; c.f.rimC = {.4f, .9f, .5f, 1}; out.body.push_back(std::move(c));
}
```

`Web/bild/haut/wurzelriese.glsl`, der Name steht als zweite Angabe im `SkinMaker`:

```glsl
#define SKIN_DUAL
void look(inout Surf s, in SkinIn i) { // arg.x Herzschlag 0..1
	if (i.look == 2) { float nv = satt(dot(i.n, i.v)); s.c = ton(0x2a1a08); s.glut = vec3(1.0, 0.55, 0.12) * (0.4 + 1.2 * i.arg.x) * (0.4 + 0.8 * nv); return; }
	s.c = ton(0x5a4632); stoffRinde(s, i, vec3(0.0, 0.0, 1.0), 0.06, 0.5);
	s.c = mix(s.c, ton(0x4c6a34), stufe(0.52, 0.66, wolke(i.p * 1.6).w) * satt(i.pn.z + 0.4) * 0.7); // Moos, wo Regen liegt
}
```

Wer eine `Stage` in der Hand hat, ruft statt `out.body.push_back` gleich `stage.body(mesh, pose, fx, key, &scale)`. Starre Teile (Waffe, Geschoss, Dorn) sind ein `PropMesh` und gehen als `PropCall` hinüber.

Darauf kommt es an:

- `rest` und `pose` sind Lagen im Raum (Körper, Welt), nicht zum Elternknochen. Die Reihenfolge von `pose` ist die der `bone`-Aufrufe, `scale` ist gleich lang. Grösse 0 blendet ein Teil aus.
- `key` bleibt für denselben Hüter immer gleich und kommt kein zweites Mal vor, sonst stimmen Bewegung und Nachbilder nicht.
- Höchstens 160 Knochen je Netz. Grosse Flächen (Tücher, Schwingen) bekommen ein eigenes Netz mit eigenem `key`.
- Stufen: nah bis rund 30 m, mittel bis rund 90 m, dann fern. Fern bleibt der Schattenriss gleich, Schmuck fällt weg.
- `uv`, die der Kern nur als Zahl mitgibt (Weg, Dicke), für jeden Punkt setzen. `Kit` füllt sonst eigene Werte ein, und `lift` bläst das Teil auf.
- Tuch und Papier drehen ihre Normale von selbst zum Blick, alle anderen Stoffe brauchen Dreiecke mit richtiger Aussenseite.
- `BodyCall::bend` darf stauchen und scheren, auch mit `SKIN_DUAL`.
- Dunkler Körper, helle Zeichnung: `stoffMetall` spiegelt Himmel und Boden. Sollen grosse Flächen ihre Farbe behalten, danach `s.metall` senken.

Ansehen: `mesh->fault()` muss `nullptr` geben, dann eine Szene in `Tests/tools/scene.cpp` aufnehmen und nah, mittel und im Gegenlicht prüfen (Ablauf am Ende von `Docs/Oberflaechen.md`).

## 6 Güte und Zeit

Beim ersten Start wählt `stufe.js` nach der Grafikkarte: starke Karten «voll», übliche «hoch», schwache «mittel» oder «leicht». Setzt die Karte aus, merkt sich `spiel.js` das unter `aetheria.grafik.3` und startet vorsichtiger. War ein Fehler im Spiel selbst der Grund, muss der Name des Eintrags mit der Behebung weiterzählen und der alte in `ALT_MERK` stehen, sonst bleibt jeder Betroffene für immer auf der Notstufe.

Stufen `voll` (Voreinstellung), `hoch`, `mittel`, `leicht`. Der Zeichner senkt nie von selbst still die Qualität: Reicht die Zeit nicht, schlägt er einmal eine Stufe vor. Ziel für `voll` bei 2560 × 1440 auf einer aktuellen Karte: 60 Bilder je Sekunde, im Kern höchstens 5 ms, im Zeichner höchstens 4 ms Rechenzeit. Die Messseite `Web/bild/messen.html` zeigt die Zeit je Durchgang.

Felder für die Nachbearbeitung, sonst aus der Stufe: `feld` (Tiefenunschärfe), `zug` (Bewegungsunschärfe), `scheiben` und `schritte` (Verdeckung), `licht` (Stufen des Lichthofs bei 1080 Zeilen), `smaa: false` (ohne `glaettung` auch keine Kantenglättung).

Nachbearbeitung steuern: `B.teile.nach.wunsch`, Werte gleiten von selbst dorthin.

| Feld | Bedeutung |
|---|---|
| `feld` | `null` oder `{ art, abstand, staerke }`. `art`: `gespraech`, `held`, `aussicht`, `fahrt`. `abstand` in m, 0 misst die Bildmitte |
| `wunde`, `traum` | 0..1. Gibt es im Kopf die Felder `wound` und `dream`, gelten diese |
| `zug`, `felder` | Einstellungen der Spielenden: Bewegungs- und Tiefenunschärfe erlaubt |
| `lichthof`, `schweif`, `schaerfe` | Stärke, Vorgabe 1 |

Damit nichts flimmert: Bewegtes braucht `BEWEGT` und `weg(jetzt, vorher)`, jeder Schnitt `cut` im Kopf. Leuchtfarben dürfen bis 12 gehen, die Tonwertkurve hält den Farbton; negative Werte gibt es nicht. In `geo.a` sind die Bits 3 bis 5 (Anteil Himmelslicht) und 6 bis 7 (Anteil Sonne) frei nutzbar, 0 heisst unbekannt. Prüflauf: `node Tests/nachbild.mjs [Teil des Titels]`.

`window.shot(auftrag)` und `window.ready` bleiben die Schnittstelle für Bilder (Werkzeuge, Tests).

## 7 Oberfläche

HTML über dem Bild, kein Rahmenwerk. Drei Kanäle aus dem Kern (`Private/HudData.cpp`, `Private/View<Seite>.cpp`): `uiFest()` einmal (Kataloge, Tasten, Texte), `uiBild()` je Bild (Leben, Ausdauer, Ziele, Meldungen, Bodenpunkte in Bildanteilen, Ereignisse), `uiSeite(name)` beim Öffnen und nach Änderung. Zurück: `uiAuftrag(text)` (Textform von `Order`), `uiBefehl(name, wert)` für alles, was keine Spielregel ist.

Seiten: `Web/ui/<seite>.js`

```js
export default { id: 'tasche', titel: 'Tasche', aufbau(wurzel, api) {}, neu(daten) {}, taste(name) { return false; }, zu() {} };
```

`api`: `auftrag(text)`, `befehl(name, wert)`, `klang(id)`, `hinweis(text)`, `figur(auftrag)` (Figur im Bild zeigen), `fokus(element)`, `zu()`. Jede Seite ist mit Maus, Tasten, Controller und Finger bedienbar; der Fokus ist immer sichtbar. Nur `textContent`, nie `innerHTML` mit Daten.

### Menüseiten und Spielstände

| Datei | Aufgabe |
|---|---|
| `ui/titel.js`, `stick.js`, `leine.js` | Titelseite: gestickter Schriftzug, Faden, Drachen |
| `ui/staende.js`, `standbild.js` | Spielstände an der Leine, laden, sichern, Datei, frühere Stände, Rettung |
| `ui/pause.js`, `einstellungen.js`, `mitwirkende.js`, `koop.js` | Pause, Einstellungen, Mitwirkende, gemeinsames Spiel |
| `ui/gespraech.js`, `tagebuch.js`, `hueterbuch.js`, `abspann.js`, `saga.css` | Antworten am Ende einer Szene, Abspann der Geschichte, Tagebuch (Akte und Schritte, Bitten, Vorrat, Ausbau, Kräfte, Naturbuch), alle 37 Hüter. Daten: `Private/ViewSaga.cpp`, Beispiele für die Prüfung: `Tests/web/saga_daten.json` |
| `ui/held.js` | neun Helden, sieben Völker und Baukasten vor dem neuen Spiel, siehe unten |
| `ui/wechsel.js` | fragt und räumt, bevor ein Spiel ein anderes ablöst |
| `ui/wahl.js` | was nur der Browser kennt: Bild im Einzelnen, Zeichen des Controllers, Lage der Fingerknöpfe |
| `ui/dienste.js` | Anschluss für das gemeinsame Spiel. Solange keiner eingetragen ist, sagt die Seite das |
| `konto.js`, `supabase.js`, `dienst.js`, `ui/konto.js` | Abgleich der Stände, Anschluss an Supabase, Adresse und öffentlicher Schlüssel, Seite. Leere Adresse: kein Knopf |
| `speicher.js` | Stände in IndexedDB: acht Plätze, Schnellstand, Selbstsicherung, je zwei Vorgänger, Vorschaubild |
| `ui/anschluss.js` | verbindet alles mit `spiel.js`, die Aufrufe stehen im Kopf der Datei |

Reihenfolge in `spiel.js`: `fotograf()`, `verbinde(ausKern(core, foto.bitte))`, `speicher()`, dann Oberfläche und `anschluss()`. Der Kern muss `Web/stand_aus.h` einbinden und beim Start `stand::quelle(session, tabelle)` rufen.

**Durchgänge.** Jedes neue Spiel ist ein eigener Durchgang (`lauf`), jeder Stand trägt den seinen. Selbstsicherung und Schnellstand überschreibt das Spiel ungefragt. Bevor dort ein anderer Durchgang verdrängt würde, legt `bewahre()` dessen jüngsten Stand auf einen freien eigenen Platz, und die Oberfläche sagt wohin. Ist keiner frei, fragt sie. `spiel.js` ruft beim Laden `geladen(platz)` und beim neuen Spiel `neuerLauf()`.

**Weggeräumt.** «Wegräumen» legt den ganzen Platz samt Vorgängern und Bildern für 14 Tage in den Korb (`korb()`, `stelleHer(id)`), höchstens zwölf Plätze.

**Hinweise** suchen sich auf offenen Seiten die Stelle, an der sie keinen Knopf und möglichst wenig Text verdecken (`stelle()` in `ui.js`).

**Einstellungen, die der Zeichner liest.** `anschluss()` hört auf `uiBefehl`: Bildqualität baut den Zeichner auch hinter dem offenen Menü neu, das alte Bild bleibt bis zum neuen stehen. Bewegungsunschärfe geht an `nach.wunsch.zug` und zeigt sich ab «Hoch», darunter ist der Regler matt und sagt das.

Regler, Schalter und Tasten kommen als Daten aus `Private/ViewMenu.cpp`. Ein neuer Regler im Kern erscheint von selbst, sobald er dort Satz und Gruppe hat (ein Test besteht darauf). Dass ihn auch jemand liest, prüft `menue.mjs schalter`.

### Helden und Baukasten (`ui/held.js`, `held.css`)

Der Kern hält den ganzen Zustand (`HeroStudio.h`), zeichnet die Figuren auf dem Balkon und führt die Kamera. Die Seite liest `held` (Zustand, bei jeder Änderung) und `heldkatalog` (alles zur Auswahl, einmal) aus `Private/ViewHero.cpp` und schickt Befehle `held.<was>`:

- `platz "x0 y0 x1 y1"` (0..1): der Teil des Bildes, den die Seite freilässt. Der Kern stellt die Figur dorthin. `dreh <rad>`, `naehe <±>`, `licht morgen|mittag|nacht`, `titel`.
- Wahl: `waehle i`, `nimm` (umgestalten), `eigen`, `gleich` (losgehen wie sie ist).
- Bau: `teil <bereich>`, `setz <schlüssel>=<wert>`, `wuerfel [bereich]`, `zurueck`, `vor`, `vergleich 0|1`, `name <text>`, `fertig`, `helden`, bei alten Ständen `spaeter`.

Die Schlüssel in `w` der Seite `held` sind dieselben wie bei `held.setz`. Ein neuer Regler in `shapeDefs()`, eine neue Frisur oder ein neues Kleid in `wearDefs()` erscheint von selbst; hat ein Kleid mehrere Macharten, steht ihre Zahl in `wearCuts()`.

Die Seite öffnet sich nur, wenn der Kern sie kennt (`AUSSEN` in `spiel.js`) und Körper und Kleider geladen sind, sonst beginnt das Spiel wie früher mit der alten Figur. Alte Spielstände fragen beim ersten Laden genau einmal. Bilder: `node Tools/Preview/oberflaeche.mjs ziel.png 'seite=held&dazu=../../out/held.json&hinter=…'`, die Daten schreibt `HELD_AUS=out/held.json out/cc/aether_tests "Baukasten: Zustand"`.

Prüfen: `node Tests/web/stoffe.mjs` (jedes Weltprogramm enthält nur seinen Stoff und übersetzt; `else if (T == n)` in `AetherSurface.ush` nie mit weiteren Bedingungen mischen), `stand.mjs` (Spielstände), `konto.mjs` (Abgleich), `stufe.mjs` (erste Bildqualität je Grafikkarte), `konto_dienst.mjs` (Anschluss und Rechte gegen ein frisches PostgreSQL, braucht `initdb`), `menue.mjs` (Tastatur, Controller, Finger, Masse in fünf Grössen, Leser jedes Reglers), `kern.sh` (echter Kern als WebAssembly: alle alten Stände, dann `rundgang.mjs` durch jede Menüseite), Bilder mit `menue_bilder.mjs`. Im gebauten Spiel: `node Tests/browser.mjs menue`.

Gestaltung: gewobenes Papier und Messing aus dem Spiel, Schrift Alegreya Sans, keine Grossbuchstaben-Titel, Farben der Seltenheiten: grau, grün, blau, violett, gold, perlmutt.

### Karte (`ui/karte.js`, `kartenblatt.js`, `kartenarbeiter.js`)

- **Blätter:** 0 Land, 1 Elysara, 2 Umbrael, 3 Sturmreich, 4 Kristallabgrund, 5 Vergessene Stadt, 6 Spiegelreich, 7 Leere (`MapLeaf` in `MapPaint.h`). Jedes misst 2560 m, oben ist +X (dort geht die Sonne auf), rechts +Y. Ein Blatt ausser dem Land erscheint erst, wenn man dort war.
- **Bild:** `mapTile` (`MapPaint.cpp`) stickt Kacheln zu 256 Punkten aus der echten Höhenfunktion, Stufe 0 bis 6. Im Browser läuft das in einem eigenen Faden mit einem eigenen kleinen WebAssembly (`Web/karte.cpp`, gebaut von `Web/karte.sh`, 272 KB). `Web/spiel.sh` ruft es auf. Fehlt es, bleiben Tuch, Wege und Zeichen, die Seite geht trotzdem. Die Höhen der Portalwelten kommen vom Kern (`kartenplan.3` bis `.7`), denn der kleine Zeichner kennt nur Tal, Elysara und Umbrael.
- **Nebel:** 64 × 64 Zellen zu 40 m, `kennt` ist ein Zeichen je Zelle: 0 Tuch, 1 vorgezeichnet, 2 gestickt. Wo man geht, merkt sich der Kern in Zellen zu 80 m (`trailMark`, Fakten `spur.<Blatt>.<Zeile>.<Hälfte>`).
- **Marke:** Auftrag `0 <Blatt> <x> <y> 0 0 marke`, weg mit `0 0 0 0 0 0 marke.weg`. Sie gehört der eigenen Figur, steht im Spielstand, erscheint als `marke {m, w, h}` in `uiBild()` und löst sich beim Ankommen (unter 7 m).
- **Reise:** nur am brennenden Rastlicht zu einem anderen brennenden (`reise.<rastlicht>`); die Karte zeigt, was `restUse` erlaubt, und sagt sonst `nein`.
- **Prüfen:** `Tools/run_tests.sh Karte`; `bash Web/karte.sh out/karte`, dann `node Tests/web/karte.mjs [bild.png]`. Die Daten `Tests/web/karte_daten.json` schreibt «Karte als Seite» mit `UI_AUS=<Ordner>`.

### Minikarte und Wegweiser (`ui/minikarte.js`)

Der Kern sucht den Weg (`Wegweiser.cpp`): ein Netz je Blatt aus allen Wegen, Lücken zwischen Strassenenden bis 45 m sind überbrückt, gesperrte Gebiete und Querfeldein kosten mehr. `wegJetzt` merkt sich den Zug und sucht erst nach vier Metern, neuem Ziel oder geöffnetem Tor neu.
Die Seite `wegweiser` liefert Ziel, Namen, Länge und die Punkte; `quer` zählt auf, welche Stücke keinen Weg haben (gepunktet). `uiBild` liefert im Feld `karte` Blatt, Ort, Blick und Kamera; fehlt es (Turm, Riss), ist die Minikarte weg.
Gemalt wird mit dem Kartenblatt der grossen Karte, darum wollen beide gehört werden, wenn ein Stück fertig ist: `K.neu(f)` meldet an, `K.neu(null)` räumt alle ab. Neue Anzeigen oben rechts müssen unter die Karte (`.mit-karte`). Auf dem Handy steht sie quer neben den Waffen und hochkant unter den Knöpfen.

### Dateien

| Datei | Aufgabe |
| --- | --- |
| `Web/ui/ui.js` | Rahmen: Seiten öffnen und schliessen, Fokus, Geräte (Maus, Tasten, Controller, Finger), Einstellungen, Takt |
| `bausteine.js`, `zeichen.js`, `zeichen-kunst.js`, `gewebe.js` | Knöpfe, Regler, Karten, Tastenbilder; Tuschezeichen als Pfade; Gewebe, Messing und Papier, beim Start gewoben und als `--g-…` abgelegt |
| `momente.js` | Grosse Augenblicke: Siegerband, Niederlage, Stufe, Meilenstein |
| `anzeige.js`, `anzeige.css` | Anzeige im Spiel und im Kampf, dazu die Griffe für Finger |
| `lagen.js`, `probe.html` | Ein Beispiel für jeden Zustand der Anzeige. `probe.html?lage=hueter` zeigt eines, `&geraet=pad`, `&text=1.5`, `&immer=1`, `&farben=stark` stellen um |
| `Web/ui_aus.h` | Ausgänge des Kerns. Genau einmal einbinden (`Web/spiel.cpp`) und nach dem Anlegen der Sitzung `ui::quelle(session)` rufen. Die Zeiger gelten bis zum nächsten Aufruf desselben Ausgangs |

Schriften sucht die Oberfläche unter `Web/ui/schrift/` (im fertigen Paket beim Bauen hinkopieren), sonst in `Content/Fonts/`. Die Einheit ist `rem`: 16 px bei 1080 Zeilen, mal Schriftgrösse aus den Einstellungen (80 bis 150 %, am Handy höchstens 110 %).

### Was `uiBild()` liefert

Ein Feld fehlt, wenn es nichts zu zeigen gibt. Orte sind Anteile des Bildes von 0 bis 1, Winkel im Bogenmass gegen die Blickrichtung.

| Feld | Inhalt |
| --- | --- |
| `rev`, `welt`, `seite`, `wert`, `alt`, `vorhang`, `pad`, `an` | Stand von `uiFest` (bei Änderung neu holen), Zähler der Welt, offene Seite des Kerns, Sicht des Kerns (`bauen`, `fernrohr`, `vorspann`, siehe unten), Abblende, Controller, Anzeige sichtbar |
| `ich` | `l` Leben, `lv` höchstes Leben, `a` Ausdauer, `atem`, `g` Glanz, `k` Kampf, `wund` Sekunden seit dem Treffer, `ab` am Boden, `st` Stufe, `xp`, `pkt` offene Punkte, `funken`, `laden` 0 bis 1 beim schweren Hieb und beim Bogen, `wo` (`luft`, `gleiter`, `wand`, `wasser`; fehlt am Boden) |
| `hand`, `kunst`, `kraft`, `krug`, `zustand` | Waffe und zweite Waffe, drei Fertigkeiten (`ab` = erst ab dieser Stufe), gewählte Kraft, Krüge (`frei` = Übungskrüge auf der Wurfbahn, zählen nicht), Zustände |
| `ziel`, `bitte`, `kompass`, `punkte` | Auftrag mit Entfernung `m` und Winkel `w`, Nebenaufgabe, Kompass, Zeichen in der Welt. Hat ein Zeichen `rand`, liegt das Ziel ausserhalb des Bildes und `rand` ist die Richtung dorthin. Im Hüterkampf fehlen die Auftragszeichen |
| `gegner`, `fest`, `hueter`, `droht`, `zahlen`, `welle` | Balken über Köpfen (`stark` ab acht Stufen Abstand), festgehaltenes Ziel, Balken des Hüters, drohende Hiebe, Schadenszahlen (wirklicher Schaden nach allen Faktoren; Treffer verschmelzen höchstens 0,45 s ab dem ersten und höchstens vier), Wellen am Lockfeuer |
| `tat`, `rede`, `klang`, `hinweis`, `toene`, `freunde`, `bahn` | Handlung mit Taste (`haelt` = halten, `k` = Fortschritt 0 bis 1, ohne `k` hat das Halten kein Ende), Gespräch, Untertitel, Hinweis, Töne als Text, Mitspieler, Wurfbahn |
| `ereignis` | Liste, wird mit jedem Aufruf geleert: `meldung moment wort ware fund stufe bricht sieg lohn niederlage ort getroffen`. Höchstens sechzig, die ältesten fallen weg. Bei `an` = 0 (Titel, Vorspann) kommen nur `meldung` |

`uiBild()` darf deshalb nur von einer Stelle und einmal je Bild gerufen werden.

Jede Meldung geht durch `Hud::toast`, auch die aus dem Spielablauf (`EvKind::Toast`). Von dort kommt sie genau einmal als `meldung` an.

### Grosse Momente

`ui.moment({ art, titel, text, … })` reiht einen Moment ein. `sofort` stellt ihn nach vorn, der unterbrochene und die wartenden kommen danach; `allein` verwirft alles andere (Niederlage). Im laufenden Spiel laufen Momente aus, denn dort ist jeder Klick ein Hieb. Wegtippen geht nur über einer offenen Seite oder wenn die Art `haelt`, und erst, wenn sie fertig aufgebaut ist.

### Eine Seite dazustellen

1. `Private/View<Seite>.cpp` mit einer Funktion, die ihr JSON schreibt, und eine Zeile in `kUiPages` (`HudData.cpp`).
2. `Web/ui/<seite>.js` nach dem Muster oben.
3. Fehlt eine Seite, zeichnet der Kern sie weiter selbst. Nichts fällt weg, bevor der Ersatz steht.

Was nicht passt, rollt in `.inhalt`; Kopf und Fuss einer Seite bleiben frei.

### Wer wann zeichnet

Nach jedem `ui.takt()` sagt `ui.alt`, was der Kern selbst zeigen muss. Leer heisst: die Oberfläche zeigt alles, der Kern zeichnet keine Tafeln.

| `ui.alt` | Kern | Oberfläche |
| --- | --- | --- |
| `''` | nur die Welt | Anzeige oder Seite |
| Name einer Seite | diese Seite | nichts |
| `bauen` | Baumodus mit Leiste und Meldungen, nur wenn `aussen` das Wort `bauen` nicht enthält | sonst kommt statt `alt` das Feld `bauen` (`Private/ViewBauen.cpp`), und `ui/bauleiste.js` zeichnet; die Knöpfe für Finger stehen in `Web/finger.js` |
| `fernrohr` | Blende, Text und Meldungen | am Handy die Griffe `benutzen` und `pause` |
| `vorspann` | Kamerafahrt | am Handy der Griff `pause`, er überspringt |

Eine offene Seite der Oberfläche deckt alles zu, dann ist `ui.alt` wieder leer.

### Tasten und Griffe

In Texten und bei `taste()` meint `:kraft` die Belegung im Spiel und `vor` das Blättern in der Oberfläche. Für Finger gibt es einen einzigen Satz Griffe. Alle Knöpfe im Spiel stehen in `anzeige.js`; `Web/finger.js` macht nur Knüppel, Umsehen, kurzes Tippen (`benutzen`), Sprint (Knüppel über den Rand schieben) und die Knöpfe des Baumodus. Griffe rufen `druck(handlung, an)` mit dem Schlüssel der Belegung, die Brücke macht daraus die Taste `Finger_<handlung>`.

| Wann | Griffe |
| --- | --- |
| immer | `hieb springen windsprung kompass pause` |
| am Boden | `block`, im Kampf dazu `schwer` |
| in der Luft, am Gleiter | `gleiter` statt `block` |
| an der Wand, am Gleiter | `loslassen` statt `windsprung` |
| im Wasser | `tauchen` statt `windsprung` |
| ausserhalb des Kampfs | `tagebuch bauen` |
| wenn etwas zu tun ist | `benutzen`; im Gespräch blättert auch ein Tipp aufs Papier |
| wenn sie zu sehen sind | `fertigkeit1 fertigkeit2 lichtwelle waffenwechsel wurf kraft`, mit zwei Kräften `kraft.vor` |
| wenn der Kern die Handlung kennt | `ziel` |

Ein Griff reagiert nur, solange er zu sehen ist. Verschwindet die Anzeige unter dem Finger, gilt er als losgelassen. Die Probe tippt jede Lage ab, sichtbar und antippbar müssen übereinstimmen.

### Farben

Zinnober gehört Drachen, Schnüren, Wimpeln und Bändern. Gegner und Gefahr sind beerenfarben. Jede Farbwahl (`rotgruen`, `blau`, `stark`) hat eigene Werte für `--not`, `--ziel`, `--warn` (`anzeige.css`) und `--s0` bis `--s5` (`ui.css`); `faerben()` in `gewebe.js` webt daraus Balken der Gegner (`--g-feind`) und Webkanten neu.

### Prüfen

`node Tests/web/oberflaeche.mjs` öffnet jede Lage in acht Formaten und meldet Fehler, Teile ausserhalb des Bildes und Überdeckungen, dazu Griffe, Einstellungen, DOM-Änderungen bei ruhendem Bild und Zeit je Bild. Die Daten prüft `Tests/uidata_tests.cpp`. Bilder mit echten Daten schreibt `aether_scene_ui`.

## 8 Klang

Der Kern entscheidet alles Hörbare, der Browser baut nur Knoten. `Hear.h` macht aus `Show::cues` und `Show::loops` je Bild flache Listen: Ort im Ohrraum, Pegel, Tiefpass, Hallanteil, Bus und Zeit sind fertig gerechnet. Der Mischer für Unreal benutzt dieselben Formeln.

| Datei | Aufgabe |
|---|---|
| `Source/…/Hear.h`, `Hear.cpp` | Ohr, Wände und Türen (Strahl je Klang), ertasteter Raum, Absenken der Musik, höchstens 64 Stimmen, Reihenfolge des Bedarfs |
| `Web/klang_aus.h` | Ausgänge: `klang::quelle`, `klang::schritt` nach jedem `Show::tick`, `klangBild` je Bild, `klangEnde`, `klangSpiel`, `klangRegler` |
| `Web/klang.cpp`, `klang.sh` | Klangrechner: eigenes WebAssembly (210 KB) nur mit den Rezepten aus `Synth.cpp`, dazu die zwei Räume für den Faltungshall |
| `Web/klang/arbeiter.js` | rechnet in ein bis drei Workern und legt alles als 16 Bit in IndexedDB ab (`aetheria-klang`); eine neue Fassung der Rezepte räumt die alte Ablage weg |
| `Web/klang/vorrat.js` | verteilt die Arbeit nach `HearRank`, hält höchstens 144 MB (kleine Geräte 80 MB, davon rund 50 MB Grundstock) und wirft lange nicht Gebrauchtes weg |
| `Web/klang/klang.js` | Pult: Stimme → Tiefpass → Pegel → Ort → Bus → Begrenzer, quer dazu der Hall |

```js
const klang = new Klang();              // gleich beim Laden der Seite, rechnet schon, während die Welt entsteht
klang.verbinde(ausKern(core));          // sobald der Kern steht
klang.bild(still);                      // je Bild nach den Rechenschritten; still: das Spiel hält an, die Welt tritt zurück
klang.spiel('ui.ok');                   // Oberfläche: ui.auf bereit fund fund.gross moment nein niederlage ok ort regler reiter schalter sieg stufe waehlen zu zurueck
klang.regler('musik', .5);              // laut, musik, klang, stimmen, oberflaeche: schreibt in dieselben Options wie die Einstellungen
klang.stand();                          // für Anzeige und Fehlerbericht
```

Regeln:

- Ein neuer Klang braucht nur sein Rezept in `Synth.cpp` und einen Ruf im Kern. Klänge eines Hüters oder Gebiets tragen dessen Kennung als Vorsilbe; mit einem Eintrag in `soundPlaces()` liegen sie bereit, bevor man dort ankommt. Ohne Eintrag zieht der erste Klang einer Familie die übrigen nach.
- Die Vorsilbe bestimmt den Bus: `ton.` Musik, `ui.` Oberfläche, Endung `.stimme .ruf .schmerz .raunt .stirbt .wach` Stimmen, alles andere Geräusche.
- Den Grundstock und seine Reihenfolge nennt `soundEarly()` in `Synth.cpp`: Schritte, Klinge, Türen und Kampf zuerst, das Getier und die langen Klänge der Oberfläche zuletzt. Klänge einer Werkstatt bekommen einen Eintrag in `soundPlaces()` mit `away = HearRank::Common`.
- Musik weicht, solange `Show::chat` gesetzt ist. Das setzt der Aufrufer vor jedem `Show::tick`: `Session` nach `Hud::lines()`, `Web/spiel.cpp` nach dem offenen Text. Eine neue Gesprächsseite muss dort mitzählen, bis sie zugeht.
- Einschläge, denen die Musik weicht, kennzeichnet `heavy()` in `Synth.cpp` nach dem letzten Teil der Kennung (`.einschlag .wucht .tritt .sturz .bricht .faellt .prallt .stoss .pranke`). Schritte, Glocken, Kristalle und das Himmelsband gehören nicht dazu.
- Musik wird .16 s im Voraus geplant (`Cue::at`). `klang.js` bildet die Musikuhr des Kerns auf die Tonuhr ab, darum hört man Bildstocken nicht.
- Ton gibt es erst nach der ersten Berührung. Was vorher einsetzt, verfällt; Dauerklänge beginnen sofort.
- Im Hintergrund hält das Pult an und macht danach an derselben Stelle weiter. Steht die Tonuhr länger als 1.5 s, etwa weil ein Kopfhörer abgezogen wurde, entsteht das Pult neu. Die alten Stimmen werden dabei sofort gelöst, denn ein geschlossenes Pult meldet kein Ende mehr.
- Lädt `rechner.wasm` nicht, versucht es jeder Arbeiter fünfmal in rund acht Sekunden. Fallen alle aus, kommen nach vier Sekunden neue, dann immer seltener, und sofort, wenn das Netz zurück ist. Solange steht `klang.stand().stumm` auf wahr, und die Seite sagt es.
- Entstand die Welt gerade, liegen die fertigen Klänge noch im Eingang des Vorrats. Wird einer davon gebraucht, holt ihn `hole()` sofort heraus, auch ausser der Reihe.
- Ist der Browserspeicher voll, wird der Grundstock trotzdem fertig gerechnet, nur nicht mehr aufgehoben.
- Die zwei Faltungsräume sind je Frequenzband am Hall des Mischers geeicht, Ausklingen und erste Würfe getrennt. Nach der Gesamtkraft allein klang die Grotte viel zu hell. Wer `Hall.h` ändert, passt `kRooms` in `Web/klang.cpp` an.
- Schleifen laufen unhörbar weiter (`LoopOut::at`), damit nicht jeder Tauchgang mit demselben Blubbern beginnt.
- Chromium lädt die Kopfmessungen für `HRTF` erst beim ersten solchen Knoten, bis dahin schweigt er. Darum legt das Pult gleich einen an.

Prüfen: `aether_sound out/klang szenen` nimmt fünf Szenen auf (Listen und Ton des Mischers), `node Tests/klang_vorrat.mjs` prüft ohne Browser, dass der Vorrat seine Grenze auch hält, wenn kein Bild den Eingang leert (verdecktes Fenster, sehr langsame Grafik). `node Tests/klang.mjs` spielt sie durch das echte Pult und vergleicht Pegel, Verlauf, Spitzen, Sprünge und Rechenzeit. `node Tests/klang_spiel.mjs` öffnet das gebaute Spiel: erste Berührung, Musik im Gespräch, Hintergrund, stehende Ausgabe, Regler, zweiter Besuch aus der Ablage. `klang.mjs` spielt ausserdem in Echtzeit: `kalt` (erster Besuch), `wechsel` (Pult dreimal neu), `stoerung` (Klangrechner lädt nicht), `voll` (Browserspeicher reicht nicht). Alles zusammen: `Tools/run_web_tests.sh`; `Tools/run_tests.sh` ruft es auf, sobald `Web/spiel.sh` gelaufen ist, und meldet sonst, dass der Klang ungeprüft blieb.

Die Zeit im Hauptfaden zeigt `klang.aufwand(30)` getrennt nach Kern, Pult und je begonnener Stimme, dazu `ms60`: umgerechnet auf 60 Bilder und 30 neue Stimmen je Sekunde.

## 9 Kern, Takt und Steuerung

`Web/spiel.cpp` ist die Brücke: Sie hält eine `Session` und einen `Frame` (dieselben wie Unreal) und hat keine eigenen Spielregeln.

| Richtung | Ausgang | Wofür |
| --- | --- | --- |
| hinein | `tasten(gedrückt, losgelassen)`, `tippen(text)`, `verloren()` | Tastennamen von Unreal, Finger melden `Finger_<Schlüssel>` |
| hinein | `schritt(dt, maus, zeiger, knüppel, bits)` | höchstens drei Kernschritte, gibt den Stand als Bits zurück (`STAND` in `steuerung.js`) |
| hinein | `uiBefehl(name, wert)`, `uiAuftrag(text)` | zuerst `HudData.cpp`, was dort fehlt `SessionCommand.cpp`: `seite zurueck neu titel ende laden sichern gastgeber verlassen beitreten regler schalter taste tasten belegen name aussen bauen bauen.wahl` |
| heraus | `bild_aus.h` | Listen und Netze für `Web/bild` |
| heraus | `tafel()` | Oberfläche des Kerns als Dreiecke und Texte, gezeichnet von `tafel.js` |
| heraus | `klang_aus.h`, `ui_aus.h` | Abschnitte 7 und 8. `stand_aus.h` (Spielstände mit Karten) kommt von selbst dazu, sobald es die Datei gibt |
| Dateien | `datei`, `dateiText`, `Module.sichern(name, text)` | `speicher.js` legt Spielstände in IndexedDB `aetheria` als Stände auf Plätze (Läden `staende`, `bilder`, `plaetze`), alles andere, etwa `optionen`, in den Laden `spiel`. Frühere Einträge `datei:<name>` ziehen beim ersten Start um |

**Laden.** `start.js` nennt jeden Abschnitt beim Namen, `baue()` gibt dazwischen den Faden frei. Die Welt entsteht in zehn Teilen (`World::buildPart`). Die Reihenfolge, damit möglichst viel nebeneinander läuft:

1. Kern, Licht und Menschenkörper laden. Der Kern übersetzt sich schon beim Herunterladen (`uebersetzer()`), nur so darf der Browser den fertigen Code für den nächsten Start behalten. Daneben kommen die Dateien des Zeichners, und ein eigener Faden rechnet die Rauschtafeln (`bild/rechner.js`, `rechenarbeiter.js`; ohne Arbeiter rechnet der Hauptfaden wie früher).
2. Der Zeichner beginnt **vor** der Welt (`richte(..., { spaeter, angestossen, heize })` in `spiel.js`, `kette.js`): Er stösst das Übersetzen der Programme an, die Grafikkarte arbeitet, während der Kern die Welt rechnet. Teile, die die Welt lesen (`NACH_WELT` in `kette.js`: Welt, Pflanzen, Wasser), haben dafür `frueh()` (Programme und Tafeln) und warten mit `laden()` auf `spaeter`. Die Güte wird aus den gesicherten Einstellungen vorhergesagt; will der Kern eine andere, wird danach neu gebaut.
3. Welt, `start`, Zeichner fertig, Menschen (müssen vor «bereit» stehen), erstes Bild, «bereit».
4. Erst hinter dem fertigen Bild entstehen Tiere, Nyxar und Aurelion (`fuelleVorrat`, `Larder.h`), je Bild höchstens ein Stück. Wer früher gebraucht wird, baut sich beim ersten Anblick selbst. Ihre Häute rechnet `Web/licht.mjs` beim Bau aus und packt sie in `vorrat.bin` (`PeltFile.cpp`); die Datei lädt neben dem Weltbau und liegt vor dem ersten Bild im Kern. Der Schlüssel jeder Haut ist ihr Körperbau. Ändert er sich ohne neuen Bau, wächst die Haut wie früher, nur langsamer. Die Häute dieser Stücke vergisst der Kern nach Gebrauch, die der Hüter bleiben liegen (rund 26 MB).
5. **Hüter** gehören nicht zum Vorrat: Alle 35 zugleich wären 420 MB. `WardenActor::vorbau` baut den nächsten ab 220 m Abstand (oder am Ziel eines Portals, solange das Bild schwarz ist), je Bild 6 bis 16 ms, und vergisst ihn jenseits von 260 m. Zu sehen ist er ab 130 m; fehlt dann noch etwas (Laden, Rastreise: neben 27 der 38 Rastlichter ruht einer), kommt er im Browser ein paar Bilder später, statt das Spiel anzuhalten. Nur wer schon kämpft, wird am Stück fertig; Kerntests und Vorschau bauen immer am Stück, sie zeigen oft nur ein Bild. Die Netze sind Coroutinen (`Wardens/Netzbau.h`): Ein neuer Hüter mit eigenem Netz gibt einen `Netzbau` zurück, setzt `co_yield 0;` zwischen seine Teile, holt das Netz mit `gemeinsam(name, bau)` und hält es im Feld `haut_`. Nie ein `static` darum legen, sonst wird es nie frei. Der Kerntest «Ladezeit: wer auf einen Hüter zugeht» prüft, dass er rechtzeitig fertig ist und alle zusammen unter 72 MB bleiben.

**Feste Ecken gepackt.** `start` ruft gleich nach dem Licht `World::packen()`: Die Ecken der festen Netze liegen danach nur noch so im Kern, wie die Grafikkarte sie bekommt (`Ecke28`, 28 statt 48 Byte), `geos[i].m[k].v` ist leer. Wer im Browser feste Ecken liest, fragt zuerst `World::gepackt(i, k)` (Beispiel: `Occlude::sync`). Voll bleiben Leuchten, Kristall und Glas (`Glints`, `Rooms`), die Vorlagen des Spiegelreichs (`spiegelVorlage`) und Orte hinter den Portalen. Kerntests und Unreal packen nicht.

Zwei Listen halten das Vorab-Übersetzen aktuell: `VORAUS` in `bild/welt.js` (Stoffe der festen Welt, geprüft vom Kerntest «Ladezeit») und `BEWEGT` in `bild/fluss.js` (Stoffe bewegter Teile). Fehlt dort ein Stoff, stimmt das Bild trotzdem, sein Programm entsteht dann beim ersten Zeichnen und hält es an.

**Ladezeit messen.** `aether_ladezeit [vorrat.bin] [tief] [profil=datei]` (Ziel in `Tests/CMakeLists.txt`) misst jeden Teil in Prozessorzeit und gibt Prüfsummen über Welt, Kollision, Netze und Spielstand aus. Vor jeder Beschleunigung aufschreiben, danach vergleichen: Im Koop muss jeder dieselbe Welt haben. `Tests/tools/profil.py` liest das Profil. Beim Start fragen Strahlen mit `fest = true` nur Boden und Bauten: So wachsen die Pflanzen des Landes nicht schon für ein paar Lampen und Sitzplätze.

**Wer zeichnet was.** Anzeige, Rede und Hinweise kommen aus `Web/ui`. `Web/spiel.sh` schreibt nach `ui/da.js`, welche Seiten es gibt. Für jede davon schaltet `spiel.js` mit `aussen` die Zeichnung im Kern ab, alle übrigen Seiten sowie das Fernrohr zeichnet der Kern in die Tafel. Die Leiste des Baumodus kommt aus `ui/bauleiste.js`, die Vorschau im Tal und alle Regeln bleiben im Kern; `uiBefehl('bauen.wahl', n)` wählt ein Teil. Die Musterwahl ist die Seite `ui/muster.js`. Solange eine HTML-Seite offen ist (`ui.faengt`), bekommt der Kern keine Eingaben.

**Finger.** Die Griffe im Spiel stehen in `ui/anzeige.js` und melden sich über `druck`. Knüppel unter dem linken Daumen, Wischen für den Blick, Tippen auf Seiten des Kerns und die Knöpfe im Baumodus macht `finger.js`.

**Takt.** `spiel.js` rechnet je Bild höchstens drei Schritte und verwirft den Rest. Das Innehalten nach einem Treffer hält nur das Bild an (höchstens 70 ms), Eingaben sammeln sich. Ein verdeckter Reiter sichert und ruht, ein Gastgeber läuft mit der Uhr eines Arbeiters weiter.

**Ziel festhalten.** `Lock.h`: greift bis 26 m (grosse Hüter weiter) in einem Kegel von 40 Grad, löst sich ab 32 m oder wenn das Ziel 0,9 s verdeckt ist. Ein Ruck mit Maus oder rechtem Knüppel wechselt.

**Figuren.** `Frame::flux` wandelt die verformten Netze im Browser in Vierergruppen um. Ab 14 m wechseln Figuren die Haltung nur jedes zweite, ab 34 m jedes dritte Bild, ihre Stelle in jedem.

**Adresse.** `?guete=voll|hoch|mittel|leicht`, `?rate=1` zeigt die Bildrate, `?sofort=1` beginnt ohne Klick, `?bild=alt` nimmt den alten Zeichner, `?probe=1` läuft nur auf Abruf (Tests).

**Prüfen.** Nach `Web/spiel.sh`:

```sh
node Tests/kernzeit.mjs            # Rechenzeit des Kerns je Bild, «streng» macht verfehlte Ziele zum Fehler
node Tests/browser.mjs             # spiel menue finger pad laden alt stoerung, auch einzeln; BILDER=ordner legt Bilder ab
```
