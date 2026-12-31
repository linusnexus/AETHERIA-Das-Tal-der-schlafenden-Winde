// Ein Hueter je Datei: Satz aus Daten und Haken. Neue hier eintragen.
#pragma once
#include "Aether/Game.h"

namespace aether {
// Verzeichnis: je Hueter liegt <Name>.cpp (Regeln), <Name>Body.cpp (Gestalt und Effekte), <Name>Platz.cpp (Kampfplatz) daneben. Solange kit nullptr liefert, gibt es ihn im Spiel nicht
#define HUETER(X) X(mahlgast) X(eldorn) X(saeumer) X(velune) X(heimweh) X(ormund) X(glimmrachen) X(thalassa) X(halmar) X(hortulan) X(strohkoenig) X(unk) X(hecke) X(ysra) X(trommler) X(siebenschnur) X(skerrin) X(reif) X(frostine) X(firnvater) X(schlacke) X(aschenbraut) X(vharok) X(zeigerstich) X(sandmann) X(orun) X(kaelis) X(kantor) X(astrolab) X(prismahydra) X(koenig) X(silber) X(doppel) X(eclipse) X(riss) X(gallrich) X(rippmeister) X(zensor) X(tintenmaul) X(selenar) X(hungermond)
struct ArenaDef; struct World;
#define HUETER_X(id) const WKit* id##Kit(); bool id##Arena(ArenaDef& a); void id##Platz(World& w);
HUETER(HUETER_X)
#undef HUETER_X
inline std::vector<const WKit*> wardenKits() { std::vector<const WKit*> o; for (const WKit* k : {
#define HUETER_X(id) id##Kit(),
	HUETER(HUETER_X)
#undef HUETER_X
	}) if (k) o.push_back(k); return o; }
} // namespace aether
