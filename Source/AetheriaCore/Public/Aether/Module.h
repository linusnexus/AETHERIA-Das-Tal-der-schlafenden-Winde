// Alle Regelmodule, eine Zeile je Modul. Neue hinten anhaengen: die Reihenfolge ist zugleich ihre Nummer im Netz.
// Wie ein Modul aussieht, steht in Modul.h; das kleinste vollstaendige Beispiel ist Drill.h mit Drill.cpp.
#pragma once
#include "Aether/Angeln.h"
#include "Aether/Arms.h"
#include "Aether/Camps.h"
#include "Aether/Drill.h"
#include "Aether/Fernland.h"
#include "Aether/Greif.h"
#include "Aether/Grube.h"
#include "Aether/Grund.h"
#include "Aether/Heroes.h"
#include "Aether/Items.h"
#include "Aether/Kopfgeld.h"
#include "Aether/Market.h"
#include "Aether/Rpg.h"
#include "Aether/Saga.h"
#include "Aether/Samen.h"
#include "Aether/Turm.h"
#include "Aether/Riss.h"
#include "Aether/Wal.h"
#include "Aether/Warden.h"
#include "Aether/Film.h"
#include "Aether/Schatz.h"
#include <map>

namespace aether {
#define AETHER_MODULE(X) \
	X(Rpg, rpg)         /* Stufen, Werte, Erfahrung */ \
	X(Bag, tasche)      /* Beute, Ausruestung, Vorrat */ \
	X(Arms, waffen)     /* Zuege, Abwehr, Fertigkeiten */ \
	X(Wardens, hueter)  /* die Hueter */ \
	X(Camps, lager)     /* Gegner der Gebiete */ \
	X(Drill, puppen)    /* Uebungsplatz */ \
	X(Market, handel)   /* Laeden, Werkstaetten, Rasthaeuser */ \
	X(SagaRun, saga)    /* zweite Haelfte der Geschichte */ \
	X(Heroes, held)     /* Aussehen, Startwaffe, Startwerte */ \
	X(Grund, grund)     /* Landkauf */ \
	X(Greif, greif)     /* der Sonnengreif */ \
	X(Wal, wal)         /* der Himmelswal */ \
	X(Samen, samen)     /* Sternsamen und Sternblumen */ \
	X(Turm, turm)       /* der Turm der Winde */ \
	X(Kopfgeld, kopfgeld) /* Zettel am Dorfbrett */ \
	X(Fernland, fernland) /* Gerippe, Tintenarchiv, Mondgarten */ \
	X(Grube, grube)     /* Uebungskaempfe der Orks */ \
	X(FilmRun, film)    /* Filmszenen der Geschichte */ \
	X(Angeln, angeln)   /* Angeln und Kochen */ \
	X(Schaetze, schatz) /* Schatzkarten, Truhen, Sammlung */ \
	X(Riss, riss)       /* Risse hinter dem Nahtrahmen */

struct AETHERIACORE_API Module {
#define AETHER_M(T, n) T n;
	AETHER_MODULE(AETHER_M)
#undef AETHER_M
	std::map<std::string, ModLines> spare; // Zeilen unbekannter Module (neuere Fassung des Spiels): bleiben im Spielstand stehen
#define AETHER_M(T, n) q(n);
	template <class F> void each(F&& q) { AETHER_MODULE(AETHER_M) } template <class F> void each(F&& q) const { AETHER_MODULE(AETHER_M) }
#undef AETHER_M
#define AETHER_M(T, n) modTake(n, neu.n, withPlayers);
	void take(Module& neu, bool withPlayers) { AETHER_MODULE(AETHER_M) spare = std::move(neu.spare); }
#undef AETHER_M
};
#define AETHER_M(T, n) + 1
constexpr int kModules = 0 AETHER_MODULE(AETHER_M);
#undef AETHER_M
static_assert(kModules <= 64, "das Netz kennt 64 Module");
} // namespace aether
