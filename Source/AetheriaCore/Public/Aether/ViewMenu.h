// Inhalt der Menueseiten als JSON: Pause, Einstellungen, Tasten, gemeinsames Spiel und die Karte eines Spielstands. Zeigt nur, Befehle nimmt Session entgegen.
#pragma once
#include "Aether/Session.h"

namespace aether {
AETHERIACORE_API std::string viewPause(const Session& s);     // wo man ist, was ansteht, wann zuletzt gesichert wurde
AETHERIACORE_API std::string viewOptions(const Options& o);   // Regler und Schalter mit einem Satz Wirkung, Gruppe und Vorgabe
AETHERIACORE_API std::string viewKeys(const Options& o);      // alle Tasten in Gruppen, dazu die Masken, wann eine gilt
AETHERIACORE_API std::string viewCoop(const Session& s);
AETHERIACORE_API std::string viewCard(const std::string& text, const std::string& me); // {"karte":{…}} oder {"grund":"…"}
} // namespace aether
