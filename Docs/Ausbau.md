# Ausbau: Hüter, Waffen, grössere Welt

Gesamtplan ab dem 24. Dezember 2026. Er setzt `Docs/Uebergabe.md` um und geht darüber hinaus. Für Stufen, Namen, Orte und gemeinsame Schnittstellen gilt diese Datei. Was hier nicht steht, entscheidet, wer es baut, im Geist dieser Datei.

## 1 Ziel

Das Spiel läuft im Browser, sieht aus wie ein gemalter Film und trägt monatelang: 37 Hüter mit eigener Gestalt, eigenen Zügen und eigenen Effekten, vierzehn Waffenarten, Beute in sechs Seltenheiten, acht neue Gebiete rund um das Tal, acht neue Dörfer, Landbesitz und viele Wege, stärker zu werden. Alles, was es schon gibt, bleibt: Tal, Dörfer, Handwerk, Bauen, Geschichte.

Grundsätze:

- **Können und Stufe zählen beide.** Auf passender Stufe entscheidet das Können. Zwanzig Stufen darunter ist ein Hüter nicht zu schlagen, auch nicht mit Geduld.
- **Jeder Hüter ist ein Ereignis.** Auftritt, mindestens drei Abschnitte, mindestens acht Züge, eigenes Ende, eigene Formensprache. Vorrang haben Gestalt, Animationen und Effekte; Musik teilen sich mehrere Hüter.
- **Jeder Sieg verändert die Welt sichtbar** und bringt bessere Beute als der vorige.
- **Nichts ist Kulisse.** Jedes Haus hat Tür, Innenraum und Weg.
- **Nichts wird still verschlechtert.** «Voll» ist die Vorgabe der Grafik.

## 2 Welt

Das Tal bleibt unverändert in der Mitte. Der alte Inselrand (Halbmesser 263 bis 306 m) geht in neues Land über, das bis rund 1190 m reicht; dahinter liegt wieder das Wolkenmeer. Höhen aussen zwischen +9 und 195 m. Osten ist +x, Norden ist +y.

| Kennung | Gebiet | Mitte | Grund | Stufen | Dorf | Zugang |
| --- | --- | --- | --- | --- | --- | --- |
| `nebel` | Nebelwald | -640, 560 | 44 | 6 bis 14 | Heimholz | Nordwestpass (140°), öffnet mit dem Sieg über Mahlgast |
| `kueste` | Versunkene Küste | -820, -20 | 13 | 10 bis 20 | Ebbe | Westtore (170° und 200°), ab `glocke.1` |
| `gras` | Grasmeer | -600, -620 | 30 | 14 bis 24 | Windhalm | von der Küste und vom Dornenwald, ab `glocke.1` |
| `dorn` | Dornenwald | 20, -820 | 40 | 20 bis 30 | Rosenried | Felsweg im Süden (270°), ab `glocke.3` |
| `glas` | Glasgrat | 600, 640 | 120 | 30 bis 40 | Siebenwimpel | vom Aschetor im Osten, ab Akt I |
| `frost` | Frostgipfel | -40, 820 | 100 | 36 bis 46 | Winterruh | Felsweg im Norden (90°), ab Akt I |
| `asche` | Aschelande | 760, 40 | 78 | 44 bis 54 | Aschbrunn | Osttor (345°), ab Akt II |
| `uhr` | Wüste der Uhren | 640, -600 | 60 | 50 bis 62 | Stundenbrunn | von den Aschelanden, ab Akt II |

Verschlossene Gebiete liegen hinter einer Wand aus Sturmwolken: Man sieht das Land dahinter als Schatten, der Gegenwind drückt sanft zurück, ein Wegstein nennt den Grund. Zwischen offenen Gebieten gibt es keine Mauer; wer zu früh weitergeht, merkt es an den Gegnern.

Dazu die Welten über und unter dem Tal und zwei Orte hinter Portalen:

| Kennung | Ort | Welt | Stufen |
| --- | --- | --- | --- |
| `sturmreich` | Sturmreich, Ring aus Gewitterinseln | Elysara, hoch über den Gärten | 60 bis 68 |
| `kristall` | Kristallabgrund | Umbrael | 64 bis 70 |
| `stadt` | Vergessene Stadt mit der Hohlen Kathedrale | Umbrael | 64 bis 74 |
| `spiegel` | Spiegelreich, das Tal seitenverkehrt und still | Portal am Spiegelsee | 74 bis 82 |
| `leere` | Die Leere, Fäden im Nichts | Portal, wo der Faden riss | 90 bis 100 |

Jedes Gebiet hat: eigene Geländeform, Pflanzen, Farben, Himmel, Wetter und Klang; ein Dorf mit mindestens sechs begehbaren Häusern und zehn Bewohnern mit Tagesablauf; mindestens drei Gegnerarten und vier Lager; Rastlichter; Schätze; einen Riss (Verlies); mindestens drei Hüter; eine eigene Rüstung.

## 3 Stufen und Zahlen

Höchste Stufe 100. Wachstum `g(L) = 1.05^(L-1)`: Stufe 10 ergibt 1.55, 30 ergibt 4.1, 50 ergibt 10.9, 100 ergibt 125.

- **Einheit im Kern bleibt das Licht.** Ein Licht sind im Bild 30 Lebenspunkte mal Wachstum der Figur. `FightState::light` bleibt der gespeicherte Wert (5 bis 11), alte Regeln und Tests gelten weiter. Roher Schaden 1 (erster Hieb der alten Klinge) sind 10 Punkte mal Wachstum.
- **Angriff** der Figur: `atk = g(Stufe)^.35 * g(Gegenstandsstufe)^.65 * Seltenheit * Verstärkung * Kraft`. Auf Stufe L mit passender blauer Waffe +3 gilt `atk = g(L)`. **Leben** entsprechend aus Stufe, Rüstung und Licht.
- **Schaden an einem Gegner der Stufe E**: `roh * atk / g(E) * deal(E - L)`. **Schaden an der Figur**: `Lichter * g(E) / hpf * take(E - L) * (1 - Schutz)`.
- **Stufenabstand d = E - L**: `deal = clamp(1 - .045 d, .08, 1.25)`, ab d = 15 zusätzlich fallend bis .02 bei d = 20; `take = clamp(1 + .09 d, .8, 3)`. Bei gleicher Stufe ist beides genau 1.
- Folge: Stufe 10 gegen Stufe 30 braucht über hundertmal so viele Treffer und fällt nach einem einzigen. Fünf Stufen darunter ist hart, aber mit Können möglich. Das prüfen Tests mit gespielten Kämpfen.
- **Biss** eines Zugs in Lichtern, gemessen an einer Figur gleicher Stufe mit fünf Lichtern: leicht .7, mittel 1.2, schwer 1.9, vernichtend 2.8. Drei bis fünf Treffer, dann liegt man.
- **Dauer** auf gleicher Stufe mit passender Ausrüstung bei gutem Spiel: Feldhüter 90 bis 150 s, Haupthüter 210 bis 330 s, Eclipse und Der Riss 420 bis 600 s.
- **Vier Werte**, drei Punkte je Stufe: Kraft (Schaden, Wucht), Licht (Leben, Fertigkeiten, Stab), Ausdauer (Ausdauer, Schutz, Traglast), Glück (kritische Treffer, Beute).
- **Erfahrung**: Ein Gegner der Stufe L gibt `10 (1 + .25 L)`, eine Stufe braucht `6 + .4 L` Gegner gleicher Stufe. Hüter geben das Zwölf- bis Fünfundzwanzigfache, beim ersten Sieg dreifach. Wer weit über dem Gegner steht, bekommt kaum etwas.
- **Ränge I bis V** für jeden Hüter, auch Nyxar und Aurelion: Rang r hebt die Stufe um `12 (r-1)` (höchstens 130), bringt neue Verknüpfungen von Zügen und bessere Beute.
- **Niederlage**: Funken bleiben am Ort liegen und warten dort bis zum nächsten Sturz. Vorrat und Ausrüstung gehen nie verloren. Der Hüter erholt sich ganz.

## 4 Die 37 Hüter

Die losen Flicken des Weltentuchs haben Hüter gerufen. Sie sind keine Bösewichte, sondern Vergessene, Verdorbene oder Treue am falschen Ort. Man erlöst oder befreit sie. Grundform und Farben sind verbindlich, damit keine zwei gleich wirken. Kein Hüter ausser Nyxar ist violett. Zinnoberrot tragen nur Siebenschnur (Drachen) und Der Riss (Faden).

| Kennung | Name | Stufe | Ort | Grösse | Grundform | Farben | Kernidee |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `mahlgast` | Mahlgast, der vergessene Mühlstein | 5 | Nordwestpass | 4 m | Kreis | Mehlweiss, Lärchenbraun, Laternengold | Wesen aus Mühlsteinen, Balken und Seil. Rollt, stampft, mahlt. Lehrt Ausweichen. |
| `saeumer` | Der letzte Säumer | 85 | `nebel`, alte Wechselstation | 15 m | Schlinge | Tau, Nebelgrau, Lampengelb | Ausgezehrter Riese, den seine Last an Seilen führt wie eine Puppe. Seil, Haken und Laterne. Lehrt Parieren. |
| `eldorn` | Eldorn, der Waldträger | 100 | `nebel`, Lichtung | 13 m | Verzweigung | Moosgrün, Nebelweiss, Bernstein | Verfaulter Waldgott mit Hirschschädel, auf dessen Geweih ein toter Wald wächst, aufrecht und auf allen vieren. Wurzeln, Ansturm, fallende Bäume. |
| `velune` | Velune, die Nachtschwärmerin | 92 | `nebel`, erloschener Leuchtturm, nur nachts | 11 m | Augenpaar | Creme, Oliv, Mondsilber | Vierarmiger Nachtdämon, auf dessen zerfetzten Schwingen sich zwei Augen öffnen. Staub, Blendung, Licht löschen und wieder entzünden. |
| `heimweh` | Heimweh, das wandernde Haus | 88 | `nebel`, Moor hinter Heimholz | 16 m | Viereck | dunkles Holz, Fensterlicht, Nebelblau | Ein Haus auf Wurzelbeinen, das heim will. Man kann es betreten und von innen treffen. |
| `ormund` | Ormund, der Glöckner der Ebbe | 96 | `kueste`, Glockenbank | 15 m | Kuppel | Muschelrosa, Grünspan, Schaumweiss | Ertrunkener Riese, durch dessen Rücken ein Glockenturm gewachsen ist, eine Zange aus Wrackteilen als Arm. Schall, Glockenflegel, Flut. |
| `glimmrachen` | Glimmrachen | 18 | `kueste`, Nebelbucht, nur nachts | 14 m | Lichtpunkt im Halbkreis | Tiefseeschwarz, Laternengrün, Zahnweiss | Tiefseedämon, fast nur Rachen, auf zwei Riesenarmen. Sein Licht lügt. |
| `thalassa` | Thalassa, die Herrin der Ebbe | 20 | `kueste`, Gezeitentempel | 20 m | Welle | Tiefes Türkis, Schaum, Perlmutt | Leib aus Wasser unter einer Krone aus Walknochen. Ebbe und Flut verändern die Arena. |
| `halmar` | Halmar, der Sturmläufer | 19 | `gras`, offene Steppe | 9 m | Streifen | Strohgold, Himmelblau, Weiss | Sechsgliedriger Steppendämon aus Knochen, Gras und Sturm mit Klingenarmen. Schnell, umkreist, reisst Schneisen. |
| `hortulan` | Graf Hortulan | 21 | `gras`, Kornkammer | 9 m | Kugel | Haselbraun, Messing, Korngelb | Fressdämon in gestohlener Rüstung, der Bauch ist das Maul. Rollt, erbricht Beute, stopft sich voll. |
| `strohkoenig` | Der Strohkönig | 24 | `gras`, Galgenhügel ohne Galgen | 12 m | Kreuz | Stroh, Krähenschwarz, Dämmerblau | Vogelscheuche mit zwei Sensen, die Krähen sind sein Mantel. |
| `unk` | Muhme Unk | 25 | `dorn`, Laternenteich | 10 m | Blase | Oliv, Laternengelb, Teichblau | Sumpfhexe, aufgequollen, mit Laternen im Rückenfleisch und einer Zunge wie ein Seil. Sprung, Blasen, Brut. |
| `hecke` | Der Heckenschneider | 27 | `dorn`, verwachsener Garten | 9 m | Schere | Buchsgrün, Stahl, Blütenweiss | Gärtner aus Hecke mit Riesenschere. Schneidet die Arena um, Hecken wachsen nach. |
| `ysra` | Ysra, die Mutter der Dornen | 29 | `dorn`, Rosenkessel | 17 m | Spirale | Rosenrosa, Dunkelgrün, Pollengold | Frau in einer Riesenrose. Ranken, Blütensturm, drei Knospen halten sie am Leben. |
| `nyxar` | Nyxar, Herrscher der Schatten | 31 | Umbrael, Thronhalle | 12 m | Ring | Violett, Gold, Schwarz | Besteht. Wird überarbeitet: Klingenspuren, Gegenfarbe, Zugketten, Ränge. |
| `aurelion` | Aurelion, Wächter Elysaras | 34 | Elysara, Sonnenrad | 14 m | Sonne | Weissgold, Himmelblau, Russ | Besteht. Wird überarbeitet: Effekte bei Tag, Trefferteile, Ränge. |
| `trommler` | Donnerbauch | 36 | `glas`, Trommelpass | 18 m | Trommelfell | Schieferblau, Kupfer, Blitzweiss | Bergriese, dessen Bauch eine Trommel ist. Schläge im Takt, der Takt ist die Ansage. |
| `siebenschnur` | Siebenschnur | 38 | `glas`, über dem Grat | 30 m lang | Rautenkette | Zinnoberrot, Papierweiss, Tusche | Die sieben Drachen des Dorfes, zu einem Leib verknotet. Kampf auch in der Luft. |
| `skerrin` | Skerrin, der Scherbenengel | 40 | `glas`, Gipfelnest | 14 m | Scherbe | Glasklar, Morgenrosa, Eisblau | Gefallener Engel aus Glas, gesichtslos, sechs Schwingen aus Scherben. Federn zerspringen und bleiben als Splitterwald stehen. |
| `reif` | Rauh und Reif | 42 | `frost`, gefrorener See | je 9 m | zwei Sicheln | Reifweiss, Nachtblau, Blassgold | Zwillingsdämonen aus Frost, gehörnt, ein Sichelarm links, einer rechts, einst ein Leib. Zwei Gegner, die sich abstimmen. Fällt einer, ändert sich der andere. |
| `frostine` | Frostine, die letzte Tänzerin | 44 | `frost`, Eistheater | 3.2 m | Schneestern | Klareis, Silber, Mitternachtsblau | Menschengross, sehr schnell. Pirouetten, Schlittschuhklingen, Spiegelboden. |
| `firnvater` | Firnvater | 47 | `frost`, Gletscherkessel | 24 m | Sechseck | Gletscherblau, Schneeweiss, Hornlicht | Frostriese mit Gletscherbart. Lawinen, Eiswände, der Boden bricht. |
| `schlacke` | Morr, der Schlackenwurm | 49 | `asche`, Glutsee | 28 m lang | Bogen | Schlackenschwarz, Glutorange, Schwefelgelb | Endloser Leib aus Schlackenplatten und verschmolzenen Toten, vorn ein ringförmiger Schlund mit Armen. Taucht, ringelt sich, seine Platten kühlen ab und brechen. |
| `aschenbraut` | Die Aschenbraut | 52 | `asche`, verbrannte Kapelle | 6 m | Schleier | Aschgrau, Glutsaum, Elfenbein | Schwebende Braut, deren Schleier brennt. Asche wird zu Gästen. |
| `vharok` | Vharok, die Esse | 55 | `asche`, Krater | 20 m | Amboss | Basalt, Glutorange, Weissglut | Schmiedetitan. Schmiedet im Kampf seine Waffen neu, jede Waffe eine andere Zugfolge. |
| `zeigerstich` | Zeigerstich | 57 | `uhr`, Sonnenuhr | 15 m | Zeiger | Bronze, Türkis, Sand | Uhrwerkdämon, Menschenrumpf aus Bronze auf acht Klingenbeinen, über ihm ein Uhrzeiger als Stachel. Die Arena ist das Zifferblatt. |
| `sandmann` | Der Sandmann | 59 | `uhr`, Oase bei Nacht | 4 m | Wirbel | Sand, Mondblau, Traumweiss | Menschengross. Schlaf, Trugbilder, die Arena wechselt zwischen Traum und Wüste. |
| `orun` | Orun, Hüter der letzten Stunde | 62 | `uhr`, Stundentempel | 18 m | Sanduhr | Sandgold, Lapis, Elfenbein | Gesichtsloser Koloss, dessen Leib eine Sanduhr ist, sechs Arme aus Uhrwerk. Hält die Zeit an, wiederholt vergangene Hiebe, dreht Treffer zurück. |
| `kaelis` | Kaelis, die Sturmreiterin | 64 | `sturmreich` | 11 m | Blitz | Sturmblau, Weiss, Kupfer | Lanzenreiterin, mit einem Wolkendämon aus Blitz und Rippen verwachsen. Reiterin und Ungeheuer sind zwei Ziele. |
| `kantor` | Der Kantor | 66 | `stadt`, Hohle Kathedrale | 17 m | Orgelpfeifen | Zinn, Kerzengelb, Nachtblau | Wesen aus Orgelpfeifen. Jede Tonhöhe ein Zug, Stille ist die Lücke. |
| `astrolab` | Astrolab | 68 | `sturmreich`, Rand des Himmels | 20 m | Ringe ineinander | Messing, Mitternachtsblau, Sternweiss | Himmelsuhrwerk. Planeten kreisen, Finsternisse und Schwerkraft verschieben den Kampf. |
| `prismahydra` | Prismahydra | 70 | `kristall` | 22 m | Dreieck | Klar, Schwarz, Regenbogenkanten | Kristallhydra mit fünf Hälsen. Jeder Kopf eine Farbe, zerschlagene Hälse brechen das Licht anders. |
| `koenig` | Der kopflose König | 74 | `stadt`, Thronplatz | 6 m | Senkrechte | Altgold, Knochenweiss, Tintenblau | Trägt seine Krone, wo der Kopf fehlt. Ritterduell mit Grossschwert, dann sein ganzer Hof. |
| `silber` | Meister Silber | 76 | `spiegel`, Werkstatt | 4 m | Rahmen | Silber, Puder, Tusche | Spiegelmacher. Springt durch Rahmen, greift aus Spiegeln an, zerschlagene Rahmen bleiben tot. |
| `doppel` | Der Doppelgänger | 78 | `spiegel`, gespiegelter Dorfplatz | 1.8 m | Achse | Umkehrung der eigenen Farben | Trägt Gestalt, Waffe und Fertigkeiten der Spielfigur und lernt mit. |
| `eclipse` | Eclipse | 81 | `leere`, über dem Riss | 30 m | schwarze Scheibe | Schwarz, Kronenweiss | Was sich berührte, als der Faden riss. Sonne und Nacht zugleich, vier Abschnitte. |
| `riss` | Der Riss | 84 | `leere`, geheim | Arena | Naht | Leinen, Schwarz, der rote Faden | Der Schnitt selbst. Man näht ihn zu, während er alles auftrennt. Alle Winde helfen. |

### Schutz: Leben allein genügt nicht

Ab Stufe 11 hat jeder Hüter mindestens einen Abschnitt, in dem er keinen Schaden nimmt, bis man seine Bedingung erfüllt. Haupthüter haben zwei, und nie zweimal dieselbe Art. Gleich ist überall nur die Sprache: Ein Treffer prallt sichtbar ab, das Spiel sagt in einem Satz, was fehlt, und wenn der Schutz bricht, steht der Hüter offen da und nimmt fast doppelten Schaden. Regeln: `WSeal`, `WAideDef` und `WGuard` in `Warden.h`.

| Art | So bricht man sie |
| --- | --- |
| `All` Diener | alle besiegen |
| `Pair` Zwillinge | alle fast zugleich besiegen, sonst stehen sie wieder auf |
| `Order` Reihenfolge | nur der leuchtende ist verwundbar, dann der nächste |
| `Decoy` Trugbilder | nur eines ist echt, die falschen platzen; das echte verrät sich durch eine Kleinigkeit |
| `Lure` eigene Kraft | den Hüter so locken, dass er seine Stützen selbst zerschlägt |
| `Stand` Siegel | auf Bodenzeichen stehen bleiben, während er angreift |
| `Parry` Panzer | seine Schläge abwehren, Geschosse zurückschlagen oder schwer ins Ausholen treffen |
| `Back` Schildwand | hinter ihn kommen |
| `Gap` Lücke | nur nach bestimmten Zügen offen, im Ausklang zuschlagen |
| `Own` eigene Regel | im Haken des Hüters, wenn seine Idee in keine Art passt |

| Hüter | Erster Schutz | Zweiter Schutz |
| --- | --- | --- |
| `eldorn` | Reifgänger (`All`) | die Wurzeln, die er selbst zerstampfen muss (`Lure`) |
| `velune` | drei umsponnene Laternen, in der Reihenfolge ihres Glimmens (`Order`) | |
| `heimweh` | Herdgeister (`All`), die aus der Tür kriechen. Wer sie vor die Tür lockt, wenn es einsaugt, lässt es seine eigenen fressen | die Tür steht nur offen, wenn es sich verausgabt (`Gap`) |
| `ormund` | Turm und Zange decken ihn vorn, das offene Rückgrat nicht (`Back`) | vier ertrunkene Glöckner, Ton für Ton (`Order`) |
| `glimmrachen` | falsche Lichter (`Decoy`) | |
| `halmar` | drei Windgänger, die zusammen fallen müssen (`Pair`) | |
| `thalassa` | drei Siegel des Tempels gegen die Flut (`Stand`) | Ertrunkene (`Pair`) |
| `hortulan` | seine Rüstung springt nur, wenn man ihn abwehrt (`Parry`) | |
| `strohkoenig` | Vogelscheuchen, eine ist er (`Decoy`) | Krähenmantel (`Back`) |
| `unk` | Sumpfbrut, die sie heilt (`All`) | |
| `hecke` | seine eigenen Hecken, die er mit der Schere fällen muss (`Lure`) | |
| `ysra` | drei Knospen in der Folge des Aufblühens (`Order`) | Dornendienerinnen (`Pair`) |
| `nyxar` | Schatten (`Pair`) | Spiegelbilder (`Decoy`) |
| `aurelion` | drei Sonnenspiegel, die sein Strahl zerschlagen muss (`Lure`) | Lichtsiegel (`Stand`) |
| `trommler` | der Panzer springt im Takt der Abwehr (`Parry`) | Trommelgeister im Takt (`Order`) |
| `siebenschnur` | sieben Knoten entlang des Leibs (`Order`) | |
| `skerrin` | Splitterwald, durch den er selbst stürzen muss (`Lure`) | Glashaut, offen nach dem Sturz (`Gap`) |
| `reif` | beide Zwillinge fast zugleich (`Pair`) | |
| `frostine` | Spiegeltänzerinnen (`Decoy`) | |
| `firnvater` | Eisriesen aus seinem Bart (`All`) | Gletscherpanzer, hinten geborsten (`Back`) |
| `schlacke` | Platten, die nur nach dem Auftauchen abkühlen (`Gap`) | |
| `aschenbraut` | Hochzeitsgäste, einer ist der Bräutigam (`Decoy`) | |
| `vharok` | drei Gesellen am Blasebalg (`All`) | die Ambosse, die sein Hammer treffen muss (`Lure`) |
| `zeigerstich` | Zahnradkäfer im Lauf der Stunden (`Order`) | |
| `sandmann` | Trugbilder (`Decoy`) | |
| `orun` | vier Stundensiegel (`Stand`) | er dreht Treffer zurück, bis man ihn abwehrt (`Parry`) |
| `kaelis` | der Wolkendämon deckt die Reiterin von vorn (`Back`) | |
| `kantor` | der Chor, in der Melodie (`Order`) | Stille zwischen den Tönen (`Gap`) |
| `astrolab` | drei Planetenbahnen als Siegel (`Stand`) | Planeten, die er selbst zerschlägt (`Lure`) |
| `prismahydra` | die Köpfe in der Folge der Farben (`Order`) | Lichtbrechung, ein Hals ist echt (`Decoy`) |
| `koenig` | Ritterduell: nur Abwehr öffnet den Harnisch (`Parry`) | sein Hof (`All`) |
| `silber` | Rahmen, in einem steht er (`Decoy`) | seine Spiegel, die er selbst treffen muss (`Lure`) |
| `doppel` | der eigene Schatten (`Own`): nur ein Zug, den man noch nicht benutzt hat, trifft | |
| `eclipse` | Sonne und Nacht (`Pair`) | Kronensiegel (`Stand`) |
| `riss` | alle Winde (`Stand`), dann er selbst (`Gap`) | alles Frühere im Wechsel (`Own`) |

Diener greifen höchstens zu zweit an, damit der Kampf lesbar bleibt. Je Mitspieler kommen mehr. Mahlgast kommt ohne Schutz aus, an ihm lernt man die Grundlagen. Der Säumer wird im zweiten Abschnitt zu Nebel (Schläge gehen durch ihn hindurch, bis man ihn ins Licht einer angezündeten Laterne lockt) und legt im dritten einen Seilharnisch an, den nur Parieren aufreisst.

### Freischaltung

Akt 0 (bis `faden.ende`): `mahlgast` ab der ersten Glocke; `glimmrachen` nach `mahlgast`; `thalassa` nach `glimmrachen`; `halmar`, `hortulan` ab `glocke.2`; `strohkoenig` nach beiden; `unk`, `hecke` ab `glocke.3`; `ysra` nach `thalassa`, `strohkoenig` und einem Sieg im Dornenwald. `nyxar` und `aurelion` öffnen wie bisher durch die Geschichte.
Akt I «Der Riss im Tuch»: `trommler`, `siebenschnur`, `reif`, `frostine`; dann `skerrin`, `firnvater`.
Akt II «Die losen Flicken» (nach `skerrin` und `firnvater`): `schlacke`, `aschenbraut`, `zeigerstich`, `sandmann`; dann `vharok`, `orun`.
Akt III «Oben und unten» (nach `vharok` und `orun`): `kaelis`, `kantor`; dann `astrolab`, `prismahydra`, `koenig`.
Akt IV «Hinter dem Spiegel» (nach `koenig` und `kaelis`): `silber`, dann `doppel`.
Akt V «Die Finsternis» (nach `doppel`): `eclipse`, dann `riss`.

**Die fünf Endbosse** (Entscheid des Besitzers vom 25. Dezember 2026): `saeumer` 85, `heimweh` 88, `velune` 92, `ormund` 96, `eldorn` 100. Sie stehen vom ersten Tag an sichtbar in den beiden ersten Gebieten und nehmen niemanden ernst, der zu früh kommt. `saeumer` öffnet nach `koenig`, `heimweh` nach `saeumer`, `velune` nach `saeumer` und `eclipse`, `ormund` nach `heimweh` und `eclipse`, `eldorn` nach `ormund`, `velune` und `riss`. Nur sie haben Schutzarten, Diener und Mechanik. Ihre Kämpfe dauern vier bis zehn Minuten und verlangen verstärkte Ausrüstung auf voller Stufe. Alle übrigen Bosse (ausser Mahlgast, Nyxar, Aurelion) entstehen aus dem Baukasten: gemeinsame Körper, Züge und Effekte, eigene Gestalt, Farbe und Zugfolge, kein Schutz. Die Tabelle der ersten und zweiten Schutzarten weiter oben gilt darum nur noch für diese fünf.
Ein Tor sagt immer, was fehlt. Alte Spielstände steigen dort ein, wo sie stehen: Alles wird aus den Fakten gerechnet.

### Was jeder Hüter haben muss

**Massstab ist Nyxar.** Jeder Hüter muss in Gestalt, Bewegung, Effekten und Klang mindestens so eindrücklich sein. Abnahme erst, wenn Bilder und Zugfolgen neben Nyxar bestehen; der Vergleich gehört in den Bericht.

1. **Grösse und Bosheit** (Vorgabe des Besitzers): mindestens 9 m hoch oder 12 m lang, Haupthüter mindestens 15 m, Menschengestalten mindestens 3 m. Kein Hüter und kein Diener ist ein Tier: Es sind Dämonen, verfluchte Riesen, Untote und Zusammengewachsenes, höchstens ein Rest (Schädel, Geweih, Schwinge) erinnert an eines. Etwas, vor dem man zurückweicht: Schädel, Zähne, offene Rippen, glühende Höhlen, lauernde Haltung.
   **Gestalt** mit unverwechselbarem Schattenriss, lesbar bei 160 Bildpunkten Breite in Grau. **Bedrohlich**: Man soll den Hüter fürchten, bevor er sich rührt. Tiefe Augen mit kaltem Licht, Zähne, Hörner oder Klingen, ein Leib, der über die Figur hinausragt und sie von oben ansieht. Komisch dürfen nur Hortulan und Unk sein, und auch sie werden im letzten Abschnitt böse. Drei Farben, ruhiger dunkler Leib, eine Gegenfarbe am Rand. Feine Teile: Stoff, Platten, Risse, Bewuchs, Gebrauchsspuren.
2. **Mindestens drei Abschnitte und acht Züge**, dazu Ketten, verzögerte Schläge und eine Antwort auf Dauerdruck, Weglaufen und Heilen. Jeder Zug kündigt sich über Haltung, Zeichen und Klang an und hat eine richtige Antwort.
3. **Sechs Schichten je Zug**: Ansage (.5 bis 1.2 s, Teilchen ziehen nach innen), Kante (.08 bis .15 s), Körper (.2 bis .4 s), Einschlag (Blitz, Trefferpause, Kamera), Folge (.4 bis 1.5 s), Nachhall (3 bis 8 s am Boden). Jeder Hüter hat eigene Zeichner für seine Grundform, keine umgefärbten Kopien.
4. **Warnzeichen** aus denselben Zahlen wie der Treffer, immer über allen Effekten sichtbar, in der Gegenfarbe der Arena. Gleiche Bedeutung überall: Reif heisst springen, Streifen heisst seitwärts, Fächer heisst dahinter, leerer Kreis heisst hinein.
5. **Auftritt** (4 bis 9 s, überspringbar), **Wechsel** der Abschnitte mit sichtbar veränderter Gestalt und Arena, **Ende** (6 bis 10 s), Beute als Licht.
6. **Klang**: eigene Stimme, Schritt, Ansage je Zug, Einschlag. Musik: wenige gemeinsame Kampfstücke mit Steigerung je Abschnitt, nur Geschichtshüter bekommen ein eigenes.
7. **Arena** mit eigenem Licht, begehbarem Weg, Rastlicht davor.
8. **Tests**: jeder Zug trifft, wer stehen bleibt, und lässt eine Antwort zu; der Kampf entgleist nicht; Koop; Klang vor dem Treffer; Kamera; gespielte Kämpfe auf passender Stufe und 20 Stufen darunter.
9. **Abnahme** als Bildfolge jedes Zugs bei Tag und Nacht: Ausholen, Treffer, Ausklang.

## 5 Waffen

Vierzehn Arten, jede mit eigener Haltung, eigenem Gang, eigenen Folgen (drei bis fünf leichte Hiebe, schwer, geladen, aus dem Sprint, aus der Luft, aus der Rolle) und drei Fertigkeiten. Ausdauer begrenzt, Glanz lädt Fertigkeiten.

| Kennung | Art | Tempo | Formensprache der Spur |
| --- | --- | --- | --- |
| `sword` | Schwert | mittel | Sichel aus Licht mit scharfer Vorderkante, Funkenregen, Lichtwelle |
| `great` | Zweihänder | langsam | breiter Keil, aufbrechende Erde in Hiebrichtung, Druckwand |
| `twin` | Doppelklingen | sehr schnell | feine Doppelschnitte, die stehen bleiben und nacheinander aufplatzen, Nachbilder |
| `spear` | Speer | mittel, weit | Nadel mit Ringen, die der Stich durchstösst, Luftspiralen |
| `hammer` | Hammer | langsam | Bodenriss, hochspringende Schollen, Säule aus Licht und Staub |
| `bow` | Bogen | fern | Lichtfaden mit Stern am Ziel, Pfeilregen, Windkanal |
| `staff` | Stab | fern | gewobene Muster aus Fäden, Kugeln, Kettenblitz, Runenkreise am Boden |
| `scythe` | Sense | mittel | voller Kreis mit dunklem Inneren, Ernte: gelöste Lichter fliegen zurück |
| `axe` | Streitaxt | langsam | breiter, schräger Hieb, dunkel unterlegt und nachglühend, der Boden klafft in zwei Hälften |
| `rings` | Mondringe | schnell, fern | zwei Ringe auf eigenen Bahnen, die zurück in die Hand finden, Mondsicheln |
| `crossbow` | Armbrust | langsam, fern | gerader Bolzen, Zahnrad beim Nachladen, Haftladung mit Zünder |
| `claws` | Klauen | sehr schnell, nah | drei Risse nebeneinander, Wunden, die gemeinsam aufbrechen |
| `chain` | Kettensichel | mittel, weit | Bogen aus Kettengliedern, am Ende ein helles Blatt, Haken und Zug |
| `shield` | Schwert und Schild | mittel | schmale Sichel, Sonnenscheibe beim Schildstoss, Bollwerk |

Eigenheiten der sechs neuen: Kerben (Axt, bis vier, der grosse Hieb schlägt sie heraus), Taktfenster beim Nachladen (Armbrust), Wunden (Klauen, bis zwölf), der Haken zieht Leichtes heran und die Figur zu Schwerem (Kettensichel), nach genauer Parade ein Gegenschlag (Schild). Regeln in `Private/Arms.cpp`, Zahlen in `Combat.h`, Gestalt in `ArmBodyNeu.cpp`, Licht in `VfxArmsNeu.cpp`, Spur in `RelicShow.cpp` (`spur`).

**Benannte Einzelwaffen** (`werk.<id>`, `Private/Werk.cpp`), je neue Art eine mit eigener Signatur statt der dritten Fertigkeit: Jahrring (Axt, Freundschaft in Heimholz), Schwalbenpaar (Ringe, Laden in Seraphina), Letzte Schicht (Armbrust, Laden in Valdoria), Katzengold (Klauen, Freundschaft in Rosenried), Ankerwacht (Kettensichel, auf dem Himmelswal), Burgfrieden (Schild, Freundschaft in Winterruh).

Seltenheit und Element färben die Spur, die Form bleibt die der Waffe. Elemente: Licht, Glut, Frost, Sturm, Dorn, Flut.

## 6 Beute und Rüstung

- **Seltenheiten**: Schlicht (grau), Solide (grün), Selten (blau), Kostbar (violett), Sagenhaft (gold), Himmelsgewebt (perlmutt). Eigenschaften je Stück: 0, 1, 2, 3, 4, 5.
- **Plätze**: zwei Waffen (Wechsel im Kampf), Kopf, Brust, Hände, Beine, zwei Talismane.
- **Funken** sind die Währung. **Verstärken** bis +10 mit Rohstoffen des Gebiets, ab +7 mit Resten von Hütern.
- **Beute steigt von Hüter zu Hüter**: Die Verteilung der Seltenheiten wächst mit der Stufe des Hüters. Stufe 5: grün mit etwas Blau. 30: blau und violett, selten gold. 60: violett und gold, sehr selten perlmutt. Ab 90: gold und perlmutt. Jeder Hüter hat eine eigene Waffe und ein Rüstungsteil mit eigenem Aussehen. Pech wird gezählt: Spätestens der fünfte Sieg bringt das eigene Stück.
- **Rüstungssätze** (vier Teile, Wirkung bei zwei und vier, am Körper sichtbar): Wanderleder (Tal, 1), Säumerkette (Valdoria, 8), Nebelloden (Nebelwald, 11), Steinplatte (Steinmahr, 14), Tangpanzer (Küste, 17), Falterseide (Dunkelfalter, 18), Grasläufer (Grasmeer, 21), Dornenkleid (Dornenwald, 27), Nachtstahl (Nyxar, 31), Gärtnerornat (Elysara, 32), Sonnenplatte (Aurelion, 34), Scherbenkleid (Glasgrat, 39), Firnpelz (Frostgipfel, 45), Schlackenpanzer (Aschelande, 53), Stundenrobe (Wüste, 60), Sturmgefieder (Kaelis, 64), Kristallpanzer (Umbrael, 69), Königswehr (König, 74), Spiegelkleid (Doppelgänger, 80), Kleid der Finsternis (Eclipse, 92), Urgewebe (Der Riss, 100).

## 7 Gegner in den Gebieten

Je Gebiet mindestens drei Arten mit eigenem Verhalten, dazu **Gezeichnete**: seltene, starke Fassungen mit Beinamen, Zusatzeigenschaft und sicherer Beute. Lager haben Schatz, Anführer und Wache und füllen sich nach einem Spieltag.

`nebel`: Wurzelwicht, Irrlaterne, Moosbär. `kueste`: Scherenknecht, Tangschlinge, Ertrunkener Fährmann. `gras`: Windhund, Grasschnitter, Krähenschwarm. `dorn`: Dornranke, Heckenwolf, Pollenkönigin. `glas`: Splitterfalke, Blitzbock, Klirrling. `frost`: Reifwolf, Eisträger, Schneeschrat. `asche`: Schlackling, Glutkrähe, Aschenritter. `uhr`: Sandläufer, Uhrwerkkäfer, Stundendieb. `sturmreich`: Sturmrochen, Wolkenwächter. `kristall`: Splitterspinne ohne Fäden, Lichtbrecher. `stadt`: Kronwache, Schreiberschatten. `spiegel`: Seitenverkehrte. `leere`: Fadenreste.

## 8 Wege, stärker zu werden

Lager räumen, Gezeichnete jagen, Kopfgelder am Anschlagbrett, Risse mit wechselnden Räumen, Turm der Winde (100 Stockwerke), Ränge der Hüter, Wellen am Lockfeuer, Angeln, Erz und Kristalle abbauen, Kräuter und Kochen, Drachenrennen durch Ringe, Schatzkarten, Frachtaufträge der Säumer, Ausgrabungen, nächtliche Überfälle, Aufträge der Dörfer, Landertrag, Weben und Schmieden auf Bestellung, Sternsamen, Sammelbuch der Tiere. Ziel ist, dass jede halbe Stunde etwas Sichtbares bringt. Ein Rechenlauf vergleicht den Ertrag je Stunde.

## 9 Geschichte, zweite Hälfte

Der Schnitt fiel während der Finsternis. Was sich da berührte, blieb als Riss zurück. Beide Enden der ersten Hälfte führen dorthin: Der geknüpfte Faden zieht am Riss, oder die erwachten Winde wehen die offene Naht auf. Abgerissene Stücke des Tuchs kehren als Gebiete zurück, jedes mit Hütern. Yuna ruft, Mira trägt Briefe aus Orten, die es gestern nicht gab. Der kopflose König löst den alten Widerspruch: Er war der König der versunkenen Stadt, Nyxar nur der Traum, der seine Krone trug. Im Spiegelreich begegnet man sich selbst. Eclipse ist, was Ylva sah, als sie schnitt. Der Riss lässt sich nicht erschlagen, nur nähen.

## 10 Figuren

Neuer Körper mit echtem Gesicht und Muskeln, vier Völker (Talleute, Himmelsgeborene, Tiefenvolk, Säumer), sechs Helden als Startvorlage mit eigener Waffe und Herkunft, freier Baukasten mit Reglern, mindestens zwölf Frisuren und sieben Bärte, sichtbare Rüstung und Waffen. Bewohner benutzen denselben Körper. Alte Spielstände öffnen den Baukasten einmal.

## Update 6: drei neue Welten (geplant, noch nichts gebaut)

Wunsch vom 30. Dezember 2026: neue Waffen und neue Welten mit neuen Bossen. Beginnt nach Update 5, weil jede Hüterwaffe eine der sechs neuen Waffenarten nutzt.

### Die Welten
Bewusst über das ganze Spiel verteilt, damit nicht alles erst nach Stufe 60 kommt. Jede hat eine eigene Spielregel, die man sofort spürt.

| Kennung | Ort | Eindruck | Eigene Regel | Tor | Stufen |
|---|---|---|---|---|---|
| `gerippe` | Das Gerippe | Im Leib eines toten Himmelswals: Rippen als Kirchenschiff, Moos und Knochenfarn, Sehnen als Seilbrücken, Amberseen, Licht fällt durch die Haut | Der tote Wal atmet noch: alle 40 s ein Luftstoss durchs Schiff, der den Drachen trägt oder von den Füssen reisst, angesagt durch Ton und wehende Fasern | Knochenrahmen im Grasmeer | 32 bis 38 |
| `archiv` | Das Tintenarchiv | Regalschluchten bis in den Nebel, Papierstürme, ein Meer aus Tinte, Lesepulte als Inseln, Bäume aus Buchseiten | Geschriebene Brücken: Wer an einem Pult einen Satz liest, lässt den Weg entstehen, der darin steht; nach zwei Minuten verblasst er | Lesezimmer in Stundenbrunn oder ein Buch im Uhrland | 52 bis 58 |
| `mond` | Der Mondgarten | Silberdünen, schwarzer Himmel mit der ganzen Insel als Erde darüber, Glasblumen, versteinerte Gärten, Krater mit Licht am Grund | Geringe Schwere: hohe, weite Sprünge, langsames Fallen, auch für Gegner und Wurfwaffen | Spiegelsee bei Vollmond | 78 bis 84 |

Jede Welt: Weg vom Tor zu beiden Kampfplätzen, zwei Rastlichter, drei Wahrzeichen, mindestens ein begehbarer Bau mit Einrichtung, sechs eigene Pflanzen oder Formen in drei Grössen, drei eigene Gegnerarten, drei Schätze, eine kurze Aufgabe mit einer Person vor Ort, eigene Luft, Himmel und Klang. Nichts zum Hinausfallen ohne Rettung.

### Die Hüter (Baukasten, keine Schutzmechanik)
Violett nur Nyxar, Zinnoberrot nur Drachen, Schnüre, Bänder.

| Kennung | Name | Stufe | Grösse | Grundform | Farben | Kernidee | Waffe (neue Art) |
|---|---|---|---|---|---|---|---|
| `gallrich` | Gallrich, der Untermieter | 34 | 15 m | Tropfen | Amber, Knochenweiss, Fleischrosa | Aufgeschwemmter Leichenfürst, der im Bauch des Wals wohnt. Haken, Säure, reisst sich Rippen als Keulen aus der Wand | Kettensichel «Darmsaite» |
| `rippmeister` | Der Rippenmeister | 38 | 19 m | Käfig | Elfenbein, Schwarzbraun, Moosgrün | Knochenbaumeister mit vier Armen, der Kampfplatz wächst und schliesst sich unter seinen Schlägen | Streitaxt «Letzte Rippe» |
| `zensor` | Der Zensor | 54 | 8 m | schwarzer Balken | Schwarz, Papierweiss, Siegelbraun | Gesicht durchgestrichen, schreitet. Was er streicht, verschwindet kurz: Bodenstücke, dann eine Fertigkeit der Figur | Schwert und Schild «Randnotiz» |
| `tintenmaul` | Mutter Tinte | 58 | 21 m | Fleck | Tintenblau, Schwarz, Gold | Riesin aus Tinte, aus der Arme, Mäuler und halbe Figuren aus allen Büchern steigen | Armbrust «Federkiel» |
| `selenar` | Selenar, der Steinpriester | 79 | 16 m | Halbmond | Mondstein, Nachtblau, Fahlgold | Versteinerter Priester, Sicheln aus Mondgestein kreisen um ihn, zieht die Schwere an und lässt los | Mondringe «Ab und Zu» |
| `hungermond` | Der Hungermond | 83 | 34 m | Kugel mit Maul | Kratergrau, Silber, Glutweiss im Schlund | Der Mond selbst öffnet ein Maul. Klauen aus dem Krater, frisst den Kampfplatz stückweise | Klauen «Gezeitenrisse» |

Stufe 83 bleibt unter den fünf Endhütern (85 bis 100). Freischaltung: `gallrich` nach `halmar`, `zensor` nach `orun` ist zu spät, also nach `aschenbraut`; `selenar` nach `silber`. Der jeweils zweite nach dem ersten. Mindeststufen, Beute und Erfahrung nach den vorhandenen Formeln, Seltenheit steigt mit der Stufe. Je Welt ein sichtbarer Rüstungssatz.
