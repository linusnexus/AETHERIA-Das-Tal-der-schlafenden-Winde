// Was im Wasser lebt und was am Feuer daraus wird: Fische, Speisen, Kraeuter. Getrennt vom Modul (Angeln.h), damit neue Eintraege nicht das ganze Spiel neu uebersetzen
#pragma once
#include "Aether/Angeln.h"

namespace aether {
enum class Gewaesser : uint8_t { Weiher, Bach /* und Becken im Tal */, Bergsee, Fluss, See, Kueste, Glut, Mond, Count };
AETHERIACORE_API const char* gewaesserName(Gewaesser w); AETHERIACORE_API const char* gewaesserKey(Gewaesser w);
enum class Fischmuster : uint8_t { Glatt, Binden /* quer */, Tupfen, Band /* laengs */, Marmor };
struct FischBau { // Gestalt in Laengen des Fischs; +X zum Maul
	float hoch, dick, bauch /* Lage der dicksten Stelle, 0 Maul .. 1 Schwanz */, schwanz /* Hoehe der Schwanzflosse */, gabel /* 0 rund .. 1 tief gegabelt */, ruecken /* Hoehe der Rueckenflosse */, maul /* 0 spitz .. 1 breit */, bart /* Laenge der Barteln, 0 keine */;
	uint32_t oben, seite, unten, flosse; Fischmuster muster; uint32_t zeichnung; float licht /* eigenes Licht, 0 keines */; uint32_t schein;
};
struct FischArt { const char *id, *name, *text; Gewaesser wo; int selten; /* 0 haeufig, 1 nicht jeden Tag, 2 selten */ float cm0, cm1; float wucht /* so hart zieht er, 0..1 */, aus /* Sekunden bis er muede ist */, tempo /* m/s auf der Flucht */, wert /* in gewoehnlichen Gegnern */; float von, bis; /* beste Stunden, gleich: immer */ FischBau bau; };
AETHERIACORE_API const std::vector<FischArt>& fische(); AETHERIACORE_API int fischNo(const std::string& id); // -1: gibt es nicht

struct Kraut { const char *id, *name, *text; std::vector<const char*> pflanzen; /* Arten aus Flora.h; «laerche»: die Baeume im Tal */ };
AETHERIACORE_API const std::vector<Kraut>& kraeuterBuch(); AETHERIACORE_API int krautNo(const std::string& id);
struct Zutat { const char* id; /* Fisch, Kraut, «fisch»: irgendeiner, «gross»: ein seltener */ int n; };
struct Speise { const char *id, *name, *text; std::vector<Zutat> aus; Boon b; float k, dauer; bool bekannt; /* von Anfang an */ const char* fund; /* Hinweis im Buch */ const char* quelle; /* fang.<fisch>, fang.gross, kraut.<id>, kraeuter.<anzahl>, rast (irgendein Rasthaus), rast.<dorf> */ };
AETHERIACORE_API const std::vector<Speise>& speisen(); AETHERIACORE_API int speiseNo(const std::string& id);
} // namespace aether
