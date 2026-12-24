// Zweite Haelfte der Geschichte: Freischaltung der 37 Hueter, Akt I bis V, Antworten mit Folgen, Hueterbuch.
// Alles wird aus den Fakten gerechnet. Fakten, die andere Teile setzen, immer nur der Gastgeber:
//   boss.<id>.gesehen   der Hueter ist aufgetreten       boss.<id>.besiegt   mindestens einmal besiegt; alt und weiter gueltig: nyxar.besiegt, aurelion.befreit
#pragma once
#include "Aether/Quest.h"

namespace aether {
// ------------------------------------------------------------------ Hueter: Verzeichnis und Freischaltung
constexpr int kWardens = 37, kActs = 5;
struct WardenInfo {
	const char *id, *name, *title;    // Name und Beiname, Beiname darf leer sein
	const char* call;                 // so nennt man ihn in einer Aufzaehlung: "der Firnvater"
	const char *land, *place;         // Gebiet oder Welt (nebel, stadt, …) und der Ort in Worten
	int level, akt;                   // akt 0: vor dem Ende der ersten Haelfte
	bool night;                       // tritt nur nachts auf
};
AETHERIACORE_API const std::vector<WardenInfo>& wardenInfos();                  // Reihenfolge des Plans
AETHERIACORE_API int wardenIndex(const std::string& id);                        // -1: gibt es nicht
AETHERIACORE_API std::string wardenName(int i);                                 // "Mahlgast, der vergessene Mühlstein"
AETHERIACORE_API bool wardenWon(const Facts& f, const std::string& id);
AETHERIACORE_API int wardensWon(const Facts& f, const std::string& land = "");  // land leer: alle
AETHERIACORE_API bool wardenOpen(const Facts& f, const std::string& id);
AETHERIACORE_API const char* wardenWhy(const Facts& f, const std::string& id);  // nullptr: offen, sonst in einem Satz, was fehlt. Gilt bis zum naechsten Aufruf fuer denselben Hueter
AETHERIACORE_API int sagaAct(const Facts& f);                                   // 0 bis faden.ende, dann 1 bis 5, 6: der Riss ist zu. Haengt nur an den Siegen
} // namespace aether
