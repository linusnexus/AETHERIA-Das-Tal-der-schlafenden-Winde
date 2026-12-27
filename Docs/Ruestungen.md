# Sichtbare Rüstungen

Was eine Figur in der Tasche anlegt, sieht man an ihrem Körper. 24 Sätze mit je vier Stücken (Kopf, Brust, Hände, Beine). Stufen, Namen, Wirkungen und Fundorte stehen allein in `setDefs()` (`Private/Items.cpp`), hier steht nur das Aussehen.

## Der Weg vom Anlegen zum Bild

1. `Pack::on` sagt, was getragen wird. Es gibt keinen zweiten Speicher für das Aussehen und nichts Zusätzliches im Netz: Die Taschen reisen im Abgleich mit.
2. `gearOn(pack, kleider)` (`Aether/Armor.h`) ersetzt die Kleider aus dem Baukasten Stück für Stück. Die vier Anfangsstücke (Stufe 1, `satz.wander`) lassen die gewählten Kleider stehen.
3. `gearStamp(pack)` ändert sich mit jedem sichtbaren Wechsel. Dann baut `HeroStage` die Figur in kleinen Schritten neu (`OutfitJob`), die alte bleibt so lange stehen.
4. `armorDef("satz.<id>.<teil>")` ist ein gewöhnliches Kleidungsstück. Gebaut wird es von `armorPiece` in `Private/Wear/Sets.cpp`.

## Dateien

| Datei | Inhalt |
| --- | --- |
| `Private/Wear/Armory.cpp` | Gewicht, Farben, Lagen und verdeckte Haut je Satz |
| `Private/Wear/Cut.cpp` | gemeinsame Grundschnitte: Stiefel, Schienen, Knie, Handschuh, Kürass, Lamellen, Schultern, Robe, Helm, Kapuze |
| `Private/Wear/Sets.cpp` | je Satz eine Funktion: Grundschnitt, Farben und die eigene Landmarke |
| `Private/Wear/Smith.cpp` | die Schmiede: Blech, Horn, Klinge, Reif, Drehkörper, Kristall, Fels, Pelz |
| `Web/bild/haut/ruestung.glsl` | sechzehn Werkstoffe, Muster und Bewegung, geladen zusammen mit `kleid.glsl` |

## Die Sätze

| Satz | Gewicht | Woran man ihn von weitem erkennt |
| --- | --- | --- |
| Wanderleder | Leder | Filzhut mit Feder, kurzer Schulterumhang, Deckenrolle |
| Säumerkette | Platte | Tragjoch mit hängenden Glocken über langem Ringhemd, Eisenhut |
| Nebelloden | Stoff | Spitzkapuze mit Geweihästen, Moosfransen, langer Mantel |
| Steinplatte | Platte | Findling links, Schieferlagen rechts, geklammerte Steinblöcke |
| Tangpanzer | Platte | Muschelfächer, Krebshelm mit Stielaugen, Tangstreifen |
| Falterseide | Stoff | Flügel mit Augenflecken, Flauschkragen, Farnfühler |
| Grasläufer | Leder | Lagen aus Stroh, hohe Halme am Rücken, Kamm aus Rosshaar |
| Dornenkleid | Leder | Dornenkranz mit Rose, Ranken, Blütenrock |
| Nachtstahl | Platte | aufrechte Sicheln, Hornhelm mit einem gebrochenen Horn, Ringkern |
| Gärtnerornat | Stoff | Spalierbogen hinter dem Kopf, Stola, Blütenkranz |
| Sonnenplatte | Platte | Strahlenrad, Flügelhelm, Federschurz |
| Scherbenkleid | Leder | bleiverglaste Brust, Glasmaske, Splitterschultern |
| Firnpelz | Leder | gewaltiger Pelzkragen, Schneebrille auf der Stirn |
| Schlackenpanzer | Platte | Ambosse auf den Schultern, zwei Kamine, Ofenrost, Glut in den Rissen |
| Stundenrobe | Stoff | Zifferblatt als Kragenscheibe, Turban mit Zeigern, Pendel |
| Sturmgefieder | Leder | zwei hohe Federrahmen, Flossen aus Kupfer |
| Kristallpanzer | Platte | Säulen aus Schultern und Rücken, Prismenhelm |
| Königswehr | Platte | sehr hoher Kragen, Krone auf einer Samtkappe, Hermelin, Umhang |
| Spiegelkleid | Platte | halb Robe, halb Harnisch, Silbermaske, ovaler Spiegel |
| Kleid der Finsternis | Stoff | schwarze Scheibe mit Lichtkranz, schwebende Sicheln, dunkles Gesicht |
| Urgewebe | Stoff | schwebender Kettbaum mit losen Fäden, einer davon rot |
| Mondmottenkleid | Stoff | blasse Flügel mit langen Schleppen, Mondsichel über der Stirn |
| Wehr der Glockentiefe | Platte | Glocken als Schultern und Helm, grün angelaufene Bronze |
| Krone des Waldträgers | Leder | Geweihkrone, Laubkragen, Rindenplatten, Mantel |

## Was die Seltenheit ändert

| Stufe | Sichtbar |
| --- | --- |
| Schlicht | Grundform mit Rändern aus rohem Eisen, die Landmarke in kleiner Fassung |
| Solide | hellere Ränder, Riemen, Schurzlappen, mehr Teile an der Landmarke |
| Selten | Ränder in der Farbe des Satzes, Muster auf den Platten, zweite Lage an Arm und Schenkel, Zierleisten |
| Kostbar | polierte Ränder, Einlagen mit schwachem Licht |
| Sagenhaft | Goldränder, in deren Nähten es ruhig glimmt, weitere Zierleisten, wenige Funken |
| Himmelsgewebt | helle Edelränder mit wanderndem Licht, bei den meisten Sätzen Perlmutt mit Lichtfäden auf den Nebenplatten, etwas mehr Funken |

Licht gibt es erst ab Kostbar. Zinnoberrot trägt nur der eine Faden im Urgewebe. Funken kommen aus `HeroStage.cpp` (`armorAura`): rund 17 in zehn Sekunden bei Sagenhaft, 34 bei Himmelsgewebt, auf «leicht» rund ein Drittel, mit «Weniger Bewegung» keine.

## Regeln für neue Stücke

- Beschrieben wird immer die linke Seite (y < 0), mit `zwei = true` entsteht die rechte dazu.
- Rahmen mit Haut, ohne Haar: 28 000 Dreiecke nah, 13 500 mittel, 4000 fern. Reicht es nicht, näht `OutfitJob` gröber; Teile, die dann zu klein sind, fallen weg.
- Brust mit Umhang, Flügeln oder Scheibe trägt in `armorLooks()` das Merkmal `back`: Dann hängt die Gleiterrolle schlank und quer hinten am Gurt (`packLow` in `HeroStage.cpp`), unter einem Umhang noch schmaler. Ohne das Merkmal liegt sie schräg auf dem Rücken (`packPlace`), und die Rückenzierde muss diesen Streifen freilassen. Das Segel beim Gleiten ist davon nicht berührt.
- Dunkle Sätze brauchen helle Grundfarben: Metall wird im Schatten viel dunkler als seine Farbe.
- Helme ab Lage 80 drücken das Haar an (`kUnderHelm`), offene Kronen liegen auf Lage 79 und lassen es frei.
- Tests: `aether_tests "Rüstung"` (Weg, Koop, alte Spielstände, alle 96 Stücke, Rahmen, Umriss, Seltenheit, Sitz). Bilder: Szenen `satz0` bis `satz23`, `satzprobe` mit `SAETZE=kopf,brust,haende,beine` für Rennen, Rolle, Gleiten und gemischte Sätze, Seltenheit mit `SELT=0..5`, Statur mit `STATUR=-1..1`, dazu `KOERPER=Source/AetheriaCore/Data/koerper.bin`.
