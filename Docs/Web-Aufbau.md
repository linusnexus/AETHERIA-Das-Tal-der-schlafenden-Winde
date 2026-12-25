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
  speicher.js          IndexedDB, Ausfuhr, Einfuhr, später Konto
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

Zwei Quellen mit gleicher Schnittstelle: das laufende Spiel (WASM-Speicher) und eine Datei aus `writeFrame` für das Studio. Aufbau der Datei: `AEF1`, `u32 Fassung`, dann Abschnitte `{4 Zeichen, u32 a, u32 b, u32 Bytes, Inhalt auf 4 aufgefüllt}` mit `LAYO` (JSON), `INFO` (JSON, frei), `HEAD`, `LIST` (a = Nummer, b = Schrittweite), `SKIN`, `PROP`, `GEOM` (a = Platz, b = Stufe; innen `NAME`, `VERT`, `INDX`).

Achsen: Kern +X vorn, +Y rechts, +Z oben, Meter. Der Zeichner rechnet in Kernkoordinaten und dreht erst in der Ansichtsmatrix. Farben kommen als Wurzel (`rgba`), im Shader quadrieren.

## 3 Teile des Zeichners

Jede Datei `Web/bild/<teil>.js` liefert eine Fabrik:

```js
export default function teil(B) {
  return {
    name: 'schatten',
    async laden(melde) {},     // Programme und Texturen; melde(0..1)
    groesse(b, h) {},          // innere Bildgrösse in Pixeln
    bild(F) {},                // einmal je Bild vor dem Zeichnen: Daten übernehmen, sieben, hochladen
    // Schritte. Reihenfolge und Ziel bestimmt kette.js, gerufen wird nur, was es gibt:
    schatten(P) {}, tiefe(P) {}, fest(P) {}, aufkleber(P) {}, wasser(P) {}, effekte(P) {}, verzerrung(P) {}, zeichen(P) {},
    frei() {},
  };
}
```

`B` (gemeinsam): `THREE`, `renderer`, `gl`, `quelle`, `adresse(pfad)`, `text(pfad)`, `guete` (Abschnitt 6), `u` (gemeinsame Uniforms, dieselben Objekte in jedem Programm), `ziel` (siehe unten), `teile` (alle Teile nach Namen), `stoff(beschreibung)` und `quad(stoff, ziel)`.

`F` (je Bild): `kopf`, `liste(name)`, `dt`, `zeit`, `kamera` (`THREE.PerspectiveCamera` in Kernkoordinaten), `sicht(mitte, radius)` (Blickkegel), `sprung` (Kamera gesprungen).

`P` (je Schritt): `kamera`, `art` (`'schatten' | 'tiefe' | 'farbe'`), bei Schatten `kaskade` und `sicht`.

Dateien und Zuständige: `kette.js`, `quelle.js`, `stoffe.js`, `fluss.js` (bleibende und verformte Netze) Bildkern; `schatten.js`; `pflanzen.js`; `lampen.js`; `nach.js`; `funken.js`, `formen.js`, `spuren.js`, `zeichen.js` Effekte; `koerper.js`; `himmel.js`, `wasser.js`; `welt.js` Kacheln.

### Ziele und Reihenfolge

`B.ziel`: `farbe` (RGBA16F, linear, vormultipliziert), `geo` (RGBA8: Normale oktaedrisch in xy, Stoff/255 in z, Merkmale in w: 1 bewegt, 2 keine Tusche, 4 leuchtet), `tempo` (RG16F, nur bei zeitlicher Glättung), `tiefe` (D24, zugleich `B.u.uTiefe`), `kopie` (Farbe mit Tusche, vor Wasser und Effekten), `warp` (RG16F, ein Viertel), `halb`.

Schatten → Himmelstafel → Tiefe vorab → fest (`farbe` + `geo` + `tempo`) → Aufkleber (Risse, Brand, Zeichen am Boden, lesen Tiefe und Normale) → Tusche → `kopie` → Wasser → Effekte (Formen, Teilchen, Spuren, nach Tiefe sortierte Gruppen) → Bodenzeichen → Verzerrung → Glättung → Lichthof → Schlussbild (Verzerrung, Belichtung, Tonwert, Stimmung, Blitz, Randabdunklung, Schärfe) → Oberfläche (HTML darüber).

### Stoffe

`B.stoff({ name, ecken, farbe, uniforms, defines, mischung, seite, tiefe })` setzt den gemeinsamen Vorspann davor und löst `#include <name>` aus `Web/bild/glsl/` auf. `mischung`: `'fest'`, `'schein'` (vormultipliziert: `ONE, ONE_MINUS_SRC_ALPHA`; Alpha 0 leuchtet nur, Alpha 1 deckt), `'zusatz'`, `'verzerrung'`, `'aufkleber'`.

Bausteine: `kopf` (Genauigkeit, gemeinsame Uniforms), `rauschen`, `himmel`, `nebel` (`vec3 nebel(vec3 c, vec3 ort)`), `licht` (`struct Surf`, `vec3 beleuchte(Surf s, vec3 ort, vec3 blick)`), `tiefe` (`float szene(vec2 uv)` Abstand, `vec3 szenenOrt(vec2 uv)`), `stoffbuch` (Oberflächen für Körper), `pinsel` (Zeichnungen für Effekte).

Gemeinsame Uniforms (`B.u`): `uSicht`, `uProj`, `uSichtProj`, `uProjSichtUm`, `uVorSichtProj`, `uAuge`, `uVorn`, `uGroesse` (b, h, 1/b, 1/h), `uUhr`, `uZeit`, `uDt`, `uSonne`, `uSonneC`, `uNebelC`, `uNebelK`, `uNacht`, `uRegen`, `uNass`, `uWolken`, `uWelt` (Tal, Himmel, Tiefe), `uWind`, `uTiefe`, `uSchatten…`, `uLampen…`, `uHimmelTafel`, `uDruck[8]`, `uTon…` (Stimmung aus `SkyTone`), `uKoerper`, `uSchneise`.

```glsl
struct Surf { vec3 c; vec3 n; float rau; float metall; vec3 glut; float ao; float haut; float fell; float klar; vec3 schimmer; float a; };
```

`c` Grundfarbe linear, `glut` eigenes Leuchten (HDR), `haut` Streulicht, `fell` weicher Rand, `klar` durchscheinend.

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

## 5 Körper

`SkinMesh` und `PropMesh` liegen einmal auf der Grafikkarte, je Bild gehen nur Knochen hinüber (`bone`, 3 × vec4 je Knochen, Textur). Eigene Oberfläche `Web/bild/haut/<name>.glsl`:

```glsl
struct SkinIn { vec3 p; vec3 wp; vec3 n; vec3 v; vec2 uv; vec4 c; int look; vec4 arg; float zeit; vec3 pn; }; // p, pn: Ort und Normale in Ruhelage, wandern nicht mit der Bewegung
void look(inout Surf s, in SkinIn i);
#define SKIN_LIFT
vec3 lift(vec3 p, vec3 n, vec4 c, int look, vec4 arg, float zeit); // Eckenversatz in Ruhelage: Atmen, Wabern
```

`s` ist aus dem Stoff (`Mat`) vorbelegt. `stoffbuch` liefert: Haut, Fell, Federn, Schuppen, Horn, Knochen, Stein, Holz, Rinde, Metall, Rost, Leder, Tuch, Kristall, Eis, Glas, Glut und Adern, Auge, Membran, Sand, Tinte. `BodyFx` (Trefferblitz, Frost, Brand, Nässe, Auflösen, Saum, Leuchten) rechnet der Zeichner danach für alle gleich.

## 6 Güte und Zeit

Stufen `voll` (Voreinstellung), `hoch`, `mittel`, `leicht`. Der Zeichner senkt nie von selbst still die Qualität: Reicht die Zeit nicht, schlägt er einmal eine Stufe vor. Ziel für `voll` bei 2560 × 1440 auf einer aktuellen Karte: 60 Bilder je Sekunde, im Kern höchstens 5 ms, im Zeichner höchstens 4 ms Rechenzeit. Die Messseite `Web/bild/messen.html` zeigt die Zeit je Durchgang.

`window.shot(auftrag)` und `window.ready` bleiben die Schnittstelle für Bilder (Werkzeuge, Tests).

## 7 Oberfläche

HTML über dem Bild, kein Rahmenwerk. Drei Kanäle aus dem Kern (`Private/HudData.cpp`, `Private/View<Seite>.cpp`): `uiFest()` einmal (Kataloge, Tasten, Texte), `uiBild()` je Bild (Leben, Ausdauer, Ziele, Meldungen, Bodenpunkte in Bildanteilen, Ereignisse), `uiSeite(name)` beim Öffnen und nach Änderung. Zurück: `uiAuftrag(text)` (Textform von `Order`), `uiBefehl(name, wert)` für alles, was keine Spielregel ist.

Seiten: `Web/ui/<seite>.js`

```js
export default { id: 'tasche', titel: 'Tasche', aufbau(wurzel, api) {}, neu(daten) {}, taste(name) { return false; }, zu() {} };
```

`api`: `auftrag(text)`, `befehl(name, wert)`, `klang(id)`, `hinweis(text)`, `figur(auftrag)` (Figur im Bild zeigen), `fokus(element)`, `zu()`. Jede Seite ist mit Maus, Tasten, Controller und Finger bedienbar; der Fokus ist immer sichtbar. Nur `textContent`, nie `innerHTML` mit Daten.

Gestaltung: gewobenes Papier und Messing aus dem Spiel, Schrift Alegreya Sans, keine Grossbuchstaben-Titel, Farben der Seltenheiten: grau, grün, blau, violett, gold, perlmutt.

## 8 Dateien, Fehler, Proben

**Dateien.** Alles, was zur Laufzeit geholt wird, geht über `Web/ablage.js`; niemand ruft `fetch` für eigene Dateien selbst und niemand baut Adressen von Hand. Pfade sind immer die unter `Web/` (`bild/fx/vharok.glsl`, `welt/tal.bin`, `schrift/AlegreyaSans-Medium.ttf`).

```js
import {adresse, hole, text, json, wasm, modul, leitung, vorrat, wacht, fassung} from './ablage.js';
await hole('welt/tal.bin', {melde: (geholt, gesamt) => {}, signal, eilig: false});   // Uint8Array, setzt nach einem Abriss selbst fort
adresse('schrift/AlegreyaSans-Medium.ttf');                                          // für FontFace, Bilder, Arbeiter
```

Im Paket liegen Code und alles Kleine in einem Ordner je Fassung (`/spiel/f/<kennung>/`, relative Importe und `new URL('./x.js', import.meta.url)` gelten also weiter), alles Grosse mit Prüfsumme im Namen in `/spiel/lager/`. Wer eine grosse Datei an `ablage.js` vorbei anspricht, bekommt im Paket 404. `url(…)` in CSS schreibt `Web/paket.mjs` um. Module, die erst später gebraucht werden, holt `modul(pfad)`, nicht `import()`.

**Neue Dateien** unter `Web/` (js, css, html, glsl, json, Bilder) kommen von selbst mit, es gibt keine Listen zum Nachtragen. Gebautes legt `Web/spiel.sh` nach `out/web/spiel`.

**Fehler.** `Web/anlauf.js` fängt ab der ersten Zeile, `Web/bericht.js` erklärt und lässt weiterspielen oder sichern. Teile, die jedes Bild laufen, stecken in `bericht.wache('zeichner', f)`; ein einzelner Fehler kostet dann ein Bild und nicht das Spiel. `bericht.anbinden({sichern, rette, datei, weiter, lage, kern})` sagt, was das Spiel beiträgt.

**Proben.** `Tools/web_test.sh [Titelteil]` lässt alle `Tests/web/*.probe.mjs` in einem Browser laufen, Muster und Hilfen stehen in `Tests/web/rahmen.mjs`. Mit `?probe` in der Adresse zeichnet das Spiel nicht von selbst und stellt `window.spiel` bereit, damit eine Probe ohne Grafikkarte rechnen kann, ohne zu warten:

```js
window.spiel = {
  bereit,                 // Promise: Titel (oder ohne Titel das Spiel) steht, Eingaben wirken
  takt(sekunden),         // rechnet so viel Spielzeit in 60steln, ohne zu zeichnen; gehaltene Tasten und Finger gelten
  zeichne(),              // Promise: genau ein Bild, danach ist die Leinwand gültig
  stand(),                // {titel, seite, ort: [x, y, z], leben, stunde, zeit, meldung, hinweis}
  kern,                   // das WebAssembly-Modul
}
```
