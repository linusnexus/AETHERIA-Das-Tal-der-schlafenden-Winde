# Aufbau

## Zwei Module

```
Source/AetheriaCore   Spielkern: Welt, Bewegung, Kräfte, Quest, Dorf, Bauen, Figuren, Effekte, Klang, Oberfläche, Netz.
                      Reines C++20 ohne Engine. Läuft überall und wird überall getestet.
Source/Aetheria       Unreal-Schicht: zeigt, was der Kern berechnet, und reicht Eingaben, Dateien und Pakete durch.
Shaders               Gemeinsame Shader. Unreal und der Vorschau-Renderer benutzen dieselben Dateien.
Content/Python        Erzeugt Materialien und gebackene Netze im Editor.
Tests                 Tests des Kerns; Tests/unreal prüft die Schicht gegen einen Nachbau der Engine.
Tools                 Testlauf, Vorschaubilder, Ortsverzeichnis.
```

**Regel:** Alles, was eine Spielregel ist oder was man testen will, gehört in den Kern. Die Unreal-Schicht enthält keine Entscheidungen über das Spiel.

## Ein Bild

`Session::frame` nimmt Eingaben entgegen und liefert ein fertiges `Show` (Kamera, Licht, Wetter, bewegte Teile, Figurennetze, Effekte, Klänge) und eine Liste von Zeichenbefehlen der Oberfläche.

1. `AAetherController` liest rohe Tasten und ruft `UAetherSubsystem::Frame`.
2. Das Subsystem füttert die Session und erledigt ihre Wünsche (`HostReq`: speichern, beitreten, beenden …).
3. `AAetherStage` setzt Licht, Nebel, bewegte Teile, Figuren und Effekte nach `Show`.
4. `AAetherHud` malt die Zeichenbefehle, `UAetherSynth` holt Klang aus dem Mischer des Kerns.

## Wo was steht (`Source/AetheriaCore`)

| Thema | Datei |
| --- | --- |
| Massgebliche Orte | `Public/Aether/Layout.h` |
| Gelände, Grotte, Bach | `Terrain.cpp` |
| Häuser, Anbauten | `House.cpp`, `World.cpp` |
| Lärchenturm, Klangturm, Webzungen | `Towers.cpp` |
| Kollision, Laufen, Klettern, Gleiten, Schwimmen | `Collision.cpp`, `Mover.cpp` |
| Kräfte und Kombinationen | `Powers.cpp` |
| Auftrag, Dialoge, Ausbaustufen, Kosten | `Quest.cpp` |
| Entwicklungszweige und Gabelungen | `upgradeBranches`, `upgradeDefs`, `branchTotal` in `Quest.cpp`; Baumansicht `Hud::pageBuild` in `HudPages.cpp` |
| Töpfern, Garten, Vorrat, Fest: Regeln | `Craft.h`, `Craft.cpp` |
| Töpferei, Flaschenofen, Erdkeller, Garten, Tafel, Laube: Aussehen | `Pottery.cpp` |
| Zweig Töpferei: Rinnen, Talrutsche | `Chute.h`, `Chute.cpp`; Bewegung `Mover::slideOn` |
| Zweig Töpferei: Lichtkrüge, Wurfbahn | `Toss.h`, `Toss.cpp`, `VfxToss.cpp` |
| Zweig Töpferei: Kachelofen, Badehaus, Sitzplätze, Wärme | `Bath.h`, `Bath.cpp`, `VfxBath.cpp`; Bewegung `Mover::sitOn` |
| Drei Welten: Höhenstufen, Luft je Welt | `Realm.h`, `Realm.cpp`; Himmel, Dunst und Licht in `AetherPost.ush` (Vektor `world`: Himmel, Tiefe, Wolkendecke) |
| Elysara: Inseln, Tempel, Lichtbaum, Wurzelhalle, Himmelsstrom | `Isles.h`, `Isles.cpp` |
| Auftakt der Geschichte: Glocken, Siegelstein, Lied | `Story.h`, `Story.cpp`; Bild und Klang in `VfxStory.cpp`; die vierte Zahl im Vektor `world` ist `Game::skyOpen` (0 verborgen, 1 Inseln sichtbar, 2 Himmelsstrom steht, bis 3 Lichtbaum erwacht) |
| Sonnengreif: Horst, Zutrauen, Rufen, Verbote, Reiten und Fliegen | `Greif.h`, `Greif.cpp` (Regeln, wohin er nicht folgt), `Ritt.cpp` (Bewegung im Sattel, `Move::Ride`; zweiter Sitz: `Mover::rideHinten`, `Greif::mitreiter` setzt ihn auf jedem Rechner auf die Lage des Lenkers), `GreifGeo.cpp` (Horst, geglättete Haltung), Gestalt `GreifBau.h` und `gryphon` in `FaunaRig.cpp`, Haut `Web/bild/haut/greif.glsl`, Lichtstaub und Stimme `VfxGreif.cpp`, Tests `greif_tests.cpp` |
| Himmelswal: Bahn aus der Spielzeit, tragender Rücken, Unterstand, Blasloch, Perle | `Fahrt.h`/`Fahrt.cpp` (bewegtes Land: Dreiecke in Ruhelage, starre Lage, stückweise gerade Biegung; `Mover::mit` und `Mover::trag` nehmen mit), `Wal.h`, `Wal.cpp` (Regeln, Zeile `z wal` im Spielstand), `WalBahn.cpp` und `WalPunkte.inl` (Bahn, Form), `WalBau.cpp` (Aufbauten und festes Netz), Bild `WalGeo.cpp` (Knochen biegen wie `Fahrt::hub`), Bühne `WalShow.cpp`, Haut `Web/bild/haut/wal.glsl` und `walbau.glsl`, Tests `wal_tests.cpp`, Szenen `wal.*` |
| Sternsamen und Sternblumen: Samen, Tafeln, Beete, Vorsingen, Wachsen, Schutz, Aufwind | `Samen.h`, `Samen.cpp` (Regeln, Fakten `samen.*`), `SamenGeo.cpp` (Beete, Tafeln, sieben Blumen), `SamenBuehne.cpp` (Licht, Welle, Lied, was nach allen sieben bleibt), Haut `Web/bild/haut/sternblume.glsl`, Seiten in `ViewSaga.cpp` und `ViewKarte.cpp`, Tests `samen_tests.cpp`. Beete sperren nichts über `folkSite`: Gras wird nachträglich gemäht und steht in `World::gemaeht`, damit die alte Prüfsumme der Wiese prüfbar bleibt |
| Kopfgelder am Dorfbrett: Zettel, Gesuchte, Rudel, Nachtlager, Hüter, Lieferung, Ruf je Dorf | `Kopfgeld.h`, `Kopfgeld.cpp` (Regeln, Fakten `kopf.*` und `ruf.<dorf>`), `KopfgeldDaten.cpp` (Gesuchte, Züge, Reviere), `KopfgeldGeo.cpp` (Brett, Zettel, Paket), `KopfgeldBuehne.cpp` (Fährte, Zeichen, Auftritt, Schutz, Fall), Seite `ViewBrett.cpp` und `Web/ui/brett.js`, Tests `kopfgeld_tests.cpp` und `Tests/web/brett.mjs`. Ein Gesuchter ist ein gewöhnliches Wesen mit `Mob::mark`, seine Züge laufen über dieselben Flächen wie bei den Hütern. |
| Angeln und Kochen: acht Gewässer mit je drei Fischen, Drill, Springstellen, Kräuter, Speisen, Rezepte, Verkauf, Fischbuch | `Angeln.h`, `Angeln.cpp` (Regeln, eigene Zeilen im Spielstand, Netz), `AngelnDaten.*` (Fische, Kräuter, Speisen), `AngelnGeo.cpp` (Rute, Fische, Topf), `AngelnBuehne.cpp` (Schnur, Pose, Spritzer), Seite `ViewAngeln.cpp` mit `Web/ui/kochen.js` und `fisch.js`, Fischbuch im Tagebuch, Tests `angeln_tests.cpp` |
| Schatzkarten: Karte finden oder kaufen, Ort wiedererkennen, graben, Wächter, Truhe, Sammlung | `Schatz.h`, `Schatz.cpp` (Regeln, Ortswahl `schatzOrt`, Fakten `schatz.*`), `SchatzDaten.cpp` (32 Funde, Sätze, Verse), `SchatzBlatt.cpp` (die Gegend als Zeichnung: Höhen, Wasser, Wege, Zeichen), `SchatzGeo.cpp` (Truhen, Spaten, Loch, Rolle), `SchatzBuehne.cpp` (Effekte), Seite `ViewSchatz.cpp`, `Web/ui/schatz.js`, gemalt von `Web/ui/schatzblatt.js`, Tests `schatz_tests.cpp` und `Tests/web/schatz.mjs`. Der Ort steht nur im Kern und nie in Karte, Anzeige oder Tagebuch. Wächter tragen `kMalSchatz` und vergehen nicht am Tag. |
| Tiere: Arten, Tageslauf, Angst, Jagd, Führung | `Fauna.h`, `Fauna.cpp`; Muskeln, Fellfarben und Masse je Art `FaunaRig.cpp`, Haltung, Gang, Augen und Federn `FaunaGeo.cpp`, Haut und Fell allgemein `Pelt.h`, Spuren `VfxFauna.cpp`, Naturbuch `Hud::pageNature`, Netz `Net::wild` |
| Menschenkörper: Formen mischen, Knochen, Mimik, Haltungen, Netz, Orte auf der Haut | `Body.h`; Datei lesen und mischen `Body.cpp`, Regler, Völker und Zufall `BodyLook.cpp`, Knochen, Mimik und Haltungen `BodyRig.cpp`, Netz mit Unterkleid `BodyMesh.cpp`; Daten `Data/koerper.bin` aus `Tools/koerper/netz.py`; Oberfläche `Web/bild/haut/figur.glsl` |
| Haar, Bart und Brauen: Frisuren, Netz auf der Kopfhaut, Bewegung | `Hair.h`; Tabellen, Zusammenbau, Speicher und Bewegung `Hair.cpp`, Kopfkarte, Wachstum, Bänder, Zöpfe und Ketten `HairGrow.cpp`, Frisuren, Bärte und Brauen `HairStyle.cpp`; Oberfläche `Web/bild/haut/haar.glsl` |
| Lichtbaum: Linse, Spiegel, Lichtbahn, Kristalle, Erwachen, Lichtwege | `Grove.h`, `Grove.cpp`; Bild, Klang und fliegende Blätter in `VfxGrove.cpp`; `AeSleep` in `AetherPost.ush` liest `world.w` von 2 (schläft) bis 3 (wach) |
| Umbrael: Kristallkammer, Schlund, Höhle, Leuchtwald | `Hollow.h`, `Hollow.cpp`; Hohlraum im Talfels in `Terrain::density` |
| Netze aus Dichtefeldern für Inseln und Höhlen | `Nets.h`; Umgebungsverdeckung mit kurzen Strahlen in `Occlusion.h` |
| Handlungen an Orten, Wasserkette, Wetter | `Game.cpp` |
| Bewohner, Tagesabläufe | `Village.cpp` |
| Bauen, Möbel, Prüfung | `Build.cpp` |
| Häuser nach Landschaft, Dörfer, Dorfleute und Zugezogene | `Folk.h`, `Folk.cpp`; Leute und ihre Sätze `FolkWords.cpp`; Einrichtung, Geräte und Schmuck je Landschaft `FolkDetail.cpp` |
| Bitten der Dorfleute: 44 Aufgaben als Daten, eine je Person in den vier alten Dörfern, drei je Dorf in den acht neuen (`Private/Errands/<Dorf>.cpp`, samt Gestalt der Dinge). Schritte Finden, Reden, Geben, Vertreiben, Handeln, Warten; dazu Reihenfolge, Tag oder Nacht, Wahl der Stelle. Lohn nach Stufe des Gebiets, bei der dritten ein Beutestück. Stand in `bitte.<id>` und `bitte.<id>.m`, dazu `.rat.n` (vertriebene Nachtwesen) und `.w` (gewählte Stelle), verfolgte Bitte in `bitte.folgen` | `Errand.h`, `Errand.cpp`; Fundstücke und Dank `sightGeo` (Enum `Relic`) in `FolkDetail.cpp`; Effekte und Klang `VfxErrand.cpp`; Seite «Bitten» `Hud::pageAsks`; `errandSite` hält die Plätze frei |
| Nachklänge: Szenen als Daten (Figuren mit Wegpunkten, Sätze mit Zeiten), Wahl, Fadensteine, Winde. Zeit läuft beim Gastgeber (`Game::tale`) | `Tale.h`, `Tale.cpp`; durchscheinende Figuren `Show::tale` und Effekte `VfxTale.cpp`, gezeichnet als `Vfx::shades` |
| Webseite zum Stand (statisch, Vercel) | `Web/index.html`, `Web/bauen.sh`, `vercel.json` |
| Figur: Skelett und Netz, Haltungen | `FigureMesh.cpp`, `FigurePose.cpp` |
| Wasserflächen und Fliessmuster | `buildWater` in `World.cpp`, `Show::water`, `AeWater` in `AetherSurface.ush` |
| Frachtgondel: Seil, Stationen, Fahrt | `gondelLine` in `World.cpp`, `rebuild` in `Build.cpp`, `tickGondola` in `Game.cpp` |
| Zweig Weberei: Seilerbahn, Hängebrücke, Windtenne, Segelkranz, Banner, Spindeln | `Weave.h`, `Weave.cpp`; Bewegtes in `Show::ropeWalk`, `Show::sailRing` |
| Säumerstollen: Bau, Sperren, Regeln, Treppe, Brücke | `Adit.h`, `Adit.cpp`; Hohlräume in `Terrain::density` |
| Nachtwache: Hiebe, Lichter, Glanz, Nachtwesen, Beute, Schutz durch Licht | `Combat.h`, `Combat.cpp`; Windsprung in `Mover.cpp`; Wachlaternen und Lockfeuer in `Watch.cpp` |
| Nachtwesen der Gebiete: je Gebiet zwei Arten aus einem Baukasten (neun Körperpläne, zwölf Köpfe, neun Arten Behang, dazu höchstens ein prägender Zug wie Schneckenhaus oder Strahlenkranz), eine Art ist eine Zeile, Körperplan und Kopf gibt es zusammen nur einmal; Stufe nach dem Abstand von der Weltmitte | `Nightfolk.h`, `Private/Nightfolk.cpp` (Zeilen, Gebiet, Stufe, Sperrorte), `Private/NightfolkGeo.cpp` (Gestalt); Werte und Kampfart (`MobWay`) in `Combat.cpp` |
| Nachtwache: Aussehen | Klinge `Blade.cpp`, Haltungen `FigureFight.cpp`, Wesen und Beute `Beast.cpp`, Licht und Spuren `VfxFight.cpp`, Anzeige `HudFight.cpp` |
| Frachtpaket: Fahrplan, Bahn, Zug am Lichtfaden, Inhalt, Briefe, Aussehen | `Parcel.h`, `Parcel.cpp`; Haltung in `FigurePose.cpp` (`haul`, `carry`), Pendeln in `Show::parcel` |
| Himmelsband: Verlauf, Zeitplan, Umleiten, Schlitten | `Band.h`, `Band.cpp`; Darstellung in `VfxBand.cpp` |
| Kamera, Inszenierung, Effekte | `Camera.cpp`, `Show.cpp`, `Vfx.cpp` |
| Klang und Mischer; Musikuhr: `Cue::at` auf `Show::now` | `Synth.cpp` |
| Oberfläche | `Ui.cpp`, `Hud.cpp`, `HudPages.cpp` |
| Bosskampf Nyxar: Halle, Pfeiler, Züge, Stufen, Sieg | `Boss.h`, `Boss.cpp`; Halle in `Throne.cpp`, Gestalt in `NyxarGeo.cpp`, Effekte und Bodenzeichen in `VfxBoss.cpp`, Balken in `HudFight.cpp` |
| Bosskampf Aurelion: Sonnenrad, Züge, Stufen, Siegel | `Aurelion.h`, `Aurelion.cpp`; Ort in `Crown.cpp`, Gestalt in `AurelionGeo.cpp`, Effekte, Klang und Musik in `VfxAurelion.cpp`, Finsternis über `Game::eclipse`, Koop-Paket `Sun` |
| Boss-Waffen: 37 Stück, je eigene Gestalt, Spur, Treffer und Signatur (ersetzt die dritte Fertigkeit ihrer Art) | Tafel `relicDefs`, `enum Relik` in `Items.h`/`Items.cpp`; Regeln `Arms::signature` in `Relics.cpp`, Feldarten 0 bis 9 und Geschosse in `Arms.h`/`Arms.cpp`; Gestalt `relicGeo`, `relicMove` in `RelicBody.cpp`; Bühne `relicActor` in `RelicShow.cpp` (je Waffe ein Namensraum mit `klinge`, `treffer`, `los`, `feld`, `schuss`, `beruehrt`, `schluss`); Tests `relikt_*` in `Tests/arms_tests.cpp`; Bilder über die Szenen `gestalt<boss>`, `hieb<boss>`, `signatur<boss>` in `Tests/tools/scene.cpp` |
| Eingaben, Spielstände, gemeinsames Spiel | `Session.cpp`, `Order.cpp`, `Save.cpp`, `Net.cpp` |

### Held und Figur auf der Bühne

- `Hero.h` (`Hero.cpp`, `HeroFolk.cpp`, `HeroDice.cpp`): `HeroLook` ist das ganze Aussehen (Körper, Haar, Kleider je `Peg`, Farben, Stimme), dazu Startwaffe und Startwerte. Neun Vorlagen, Zufall mit Geschmack (`heroDice`), Ablage in Fakten `p.<id>.aus.*`, kurzer Text fürs Netz. `clampHero` prüft alles, was von aussen kommt. `folkHero` und `folkWear` geben jedem Bewohner Gesicht und Kleider, in den acht Dörfern um das Tal die Tracht des Gebiets.
- `BodyVolk.cpp`: was Elfen, Orks und Zwerge vom Grundkörper trennt (Verhältnisse, Ohren, Hauer, Kiefer, Hände). `Volk` wächst nur hinten. `Heroes.h` hält die `Gabe` je Volk, jede wirkt auf genau einem Feld neben dem Kampf (Test `gabe_*`). Trachten der drei Völker in `Wear/Volk.cpp`, Bewohner in `Folk/Volk.cpp`, ihre Häuser in `Hamlets/Volkshaus.cpp`. Neue Kleider an allen Völkern prüfen: Tests «Völker:», «Kleidung sitzt» und «Rüstung sitzt».
- `HeroStage.h` (`HeroPose.cpp`, `HeroStage.cpp`): überträgt die Haltung von `Figure` auf den neuen Körper und zeichnet Haut, Haar und Stoff. Gebaut wird in kleinen Schritten, höchstens einer je Bild. Fehlen Körperdatei oder Kleider, zeichnet `Figure` sich selbst weiter.
- `HeroCalm` (in `HeroStage.h`, `HeroCalm.cpp`): ruhige Haltung je Held mit Gewicht auf einem Bein. Hände am Gürtel, an der Hüfte oder am Kragen liegen auf dem Stoff, der Ort wird je Körper und Kleid einmal gesucht. Nur im Baukasten, im Spiel führt weiter `Figure`.
- `HeroStudio.h` (`HeroStudio.cpp`, `HeroScene.cpp`, `ViewHero.cpp`): Wahl und Baukasten am Spielanfang, Kamera, Licht, Rückgängig.

## Vereinbarungen

- Meter, +X vorn, +Y rechts, +Z oben. Unreal: Position × 100, Quaternionen unverändert.
- Der gesamte Fortschritt steht in `Facts` (Name → Zahl). Persönliches beginnt mit `p.<Spieler>.`. Daraus entstehen Spielstand und Netzabbild; ein neuer Fakt braucht dort keinen eigenen Code.
- Handlungen, die die Welt ändern, laufen über `Order`. Nur so gelten sie auch für Gäste.
- Alles Bewegte und Veränderliche hat eine stabile Kennung (`wohnhaus.tuer`, `mill.wheel`).
- Kein `rand`, keine Uhrzeit im Kern: gleiche Eingaben ergeben dieselbe Welt.
- Keine Exceptions, kein RTTI, keine Warnungen. Namen aus Unreal-Makros (`check`, `PI`, `DELTA` …) sind tabu; der Nachbau definiert sie, damit ein Verstoss auffällt.
- Versperrte Wege: `navGates()` nennt Fakt und Wegstück. `Game::rebuild` verbindet sie, sobald der Fakt gilt. Orte dahinter tragen `Place::gated`; der Test «Begehbarkeit» lässt sie aus, der Test «Säumerstollen» läuft sie offen ab.
- Dörfer: Lage, Häuser und Plätze stehen in `villages()`, die Leute in `folkDefs()`. Der Tagesplan entsteht daraus (`folkDay`) und wird nicht gespeichert. Wer weiter als 130 m von allen Spielern entfernt ist, wird nicht gerechnet, sondern nach der Uhr gestellt (`npcByClock`); im Netz geht nur mit, wer nahe beim Gast ist. Wer nach Lärchenfall zieht, folgt aus den fertigen Häusern (`Game::settle`).
- Baustil: `biomeAt` bestimmt die Landschaft, `dress` Wand, Balken und Dach. Jedes neue Haus geht durch `dress`, auch selbst gebaute.
- Handwerk: Jeder Arbeitsschritt steht einmal in der Tabelle in `Craft.cpp` (Bedingung, Wirkung, warum es nicht geht). Spieler und Bewohner benutzen dieselben Einträge. Bewohner arbeiten nur, wenn sie wirklich an ihrem Platz angekommen sind (`Game::craftWork`).
- Kein Lager darf eine Kette für immer versperren. Sind die Regale voll, lässt sich Ware am Regal zu Schamotte stossen.
- Sichtbare Vorräte: `structKey` und `stockKey` entscheiden, wann neu gebaut wird. Neue Fakten, die man sehen soll, dort eintragen.
- Gebogene Stränge (Seile, Wurzeln, Rohre) mit `Kit::path` bauen. Das ergibt eine durchgehende Hülle ohne Fugen.
- Wer sitzt oder etwas anfasst: Füsse finden den Boden selbst, Hände bekommen ihr Ziel über `FigureInput::reachAt`.
- Kampf: Nur der Gastgeber rechnet Treffer, Wesen und Beute (`authority`). Jeder Rechner führt die Hiebe seiner eigenen Figur; über das Netz geht die Hiebzahl, und der Gastgeber beginnt denselben Hieb ohne Schwung. Wesen und Beute reisen in einem eigenen Paket (`Net::night`), solange welche da sind.
- Tiere: Eine neue Art braucht eine Zeile in `kinDef`, Gelenke, Muskeln, Fellstrich und Farben als eigene Funktion in `FaunaRig.cpp`, Plätze in `bornFauna`, eine Spur in `pageNature` und eine Szene. Tiere stehen nicht im Spielstand, `bornFauna` stellt sie nach dem Laden passend zur Stunde auf. Gerechnet wird beim Gastgeber, jeder Gast bekommt zehnmal je Sekunde die nächsten vierzehn.
- Haut und Fell (`Pelt`): Eine `Anatomy` besteht aus Gelenken und Muskeln (Kapseln an einem Knochen). `growPelt` zieht darüber eine geschlossene Haut in drei Feinheiten, verteilt die Bewegung auf bis zu vier Knochen und pflanzt Haarbüschel, die dem Fellstrich folgen. Das geschieht einmal je Art (`growBeasts`, im Ladebild), danach wird nur noch bewegt. Alles liegt im Werkstoff `Mat::Fur`; das Feld in `uv` sagt dem Shader, ob es Büschel, Haut, Horn, Nässe, Auge oder Feder ist (`FurUv`). Büschel werfen keinen Schatten, sonst fleckt sich das Fell selbst.
- Menschenkörper (`Body`): Der Kern liest keine Dateien, das Programm reicht `koerper.bin` mit `loadBody` herein; solange `bodyReady()` falsch ist, gilt die alte Figur. Links ist −Y, Knochen 0..52 wie in `BodyBone`, dahinter 14 Helfer und 22 Gesichtsknochen; jedes Netz, das auf dem Körper sitzt, beginnt seine Knochenliste mit `bodyRig`. Kleidung meldet verdeckte Zonen an `bodyMesh` (`zoneBit`, `kNoUnder`), statt Haut durchscheinen zu lassen. Die Haut trägt in `uv` eine Gesichtskarte in Metern (x Bogen um den Kopf, y Höhe über der Augenlinie): alles Gemalte im Gesicht rechnet darin und wandert mit jedem Regler und jeder Miene mit. Zahlen für die Hautdatei packt `bodyFx` als ganze Zahlen unter 2^24.
- Bewegte Netze (Tiere, Nachtwesen): In jedem Bild dieselben Dreiecke in derselben Reihenfolge ausgeben. Ändert sich die Liste, legt Unreal das Netz neu an, statt es nur zu verschieben.
- Neue Art von Nachtwesen: hinten an `MobKind` anhängen (die Nummer geht durchs Netz), eine Zeile in `mobDef` (Werte, `MobWay`) und eine in `nightLook`. Kein Code fragt nach der Art, nur nach `way()`, `flies()`, `heavy()`. Die Stufe steht ab Geburt im Wesen (`Mob::lvl`, aus `nightLevel`), Leben und Biss kommen aus `full()` und `harm()`, nie direkt aus `mobDef`.
- Stoffe bewegter Netze: `Mat::Rock`, `Terrain` und `Stone` taugen nicht für Wesen. Der Zeichner liest deren Eckenfarbe als Mischung aus Fels, Pfad und Schnee oder mauert Fugen. `Crystal` leuchtet nach Alpha, `Cloth` weht nach Alpha.
- `world.lights` hält Nachtwesen fern (`Game::refuge`). Ein Licht, das nicht schützen soll, gehört nach `Show`/`Vfx::lights`, so wie das Lockfeuer.
- Die Welt eines Punkts ergibt sich nur aus seiner Höhe (`realmAt`). Bodenhöhe immer mit `World::ground(p)` holen, nie mit `terrain.height`: Über und unter dem Tal gibt es weitere Böden. Regen und Nässe gelten nur im Tal (`Game::rainAt`, `wetAt`).
- Aufwinde sagen mit `Updraft::who`, wen sie tragen: alle, nur den Gleiter oder nur den freien Fall.
- `Kit::lathe` gibt runden Teilen als Kollision nur einen Kasten. Ringe, Kuppeln, runde Stufen und alles, worauf man steht oder wo man hindurch soll, brauchen `colSeg`.
- Die Reihenfolge von `Fx` und `Mat` ist ein Vertrag mit den Shadern.
- Zinnoberrot gehört Drachen, Schnüren und Wimpeln und weist den Weg. Sonst nirgends verwenden.

## Tests

`Tools/run_tests.sh [Text …]` baut und prüft alles, mit Text nur passende Tests. Jeder Test läuft in einem eigenen Prozess auf einer Kopie derselben Welt.

`Tests/unreal` besteht aus einem Nachbau der benutzten Engine-Klassen (`shim/`), einem kleinen Header-Werkzeug (`uht.py`), dem Probelauf (`layer_tests.cpp`) und der Prüfung des Material-Skripts samt Shaderübersetzung mit glslang (`materials_test.py`). Der Nachbau stellt Signaturen nach der Epic-Dokumentation dar. Er beweist, dass die Schicht in sich stimmt, nicht, dass die echte Engine sie annimmt.

## Vorschaubilder

```bash
cd Tools/Preview && npm ci && cd ../..
Tools/run_tests.sh Netz                             # baut alle Werkzeuge
Tools/preview.sh -w out/bild.png gleiten grotte     # -w: Welt neu schreiben (nötig nach Änderungen an der Geometrie)
Tools/ui.sh out/ui.png titel spiel baumodus         # Oberfläche über der Szene
Tools/verzeichnis.sh                                # Docs/Verzeichnis.md neu schreiben
```

Szenen stehen in `Tests/tools/scene.cpp`, Oberflächenbilder in `Tests/tools/ui.cpp`. Benötigt Playwright mit Chromium.
