// Zweite Haelfte der Geschichte: Freischaltung der 37 Hueter, Akt I bis V, Szenen mit Antworten, Hueterbuch.
// Alles wird aus den Fakten gerechnet, alte Spielstaende steigen dort ein, wo sie stehen. Es schreibt immer nur der Gastgeber.
//   boss.<id>.gesehen   der Hueter ist aufgetreten       boss.<id>.besiegt   mindestens einmal besiegt; alt und weiter gueltig: nyxar.besiegt, aurelion.befreit
//   szene.<id>          Szene gespielt                   wahl.<id>           gegebene Antwort, 1 bis 3
//   geruecht.<id>       jemand hat von ihm erzaehlt      gesagt.s.<wer>.<wann>  Satz schon gehoert
#pragma once
#include "Aether/Quest.h"

namespace aether {
struct Game; struct World; struct Kit; struct Look;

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
AETHERIACORE_API const char* sagaActName(int akt);                              // "Der Riss im Tuch"

// ------------------------------------------------------------------ Bedingungen in den Daten: "wahl.rat=1,!szene.2.oehr" (Komma heisst und, ! heisst nicht, =n genau dieser Wert)
AETHERIACORE_API bool sagaHolds(const Facts& f, const char* when);

// ------------------------------------------------------------------ Was gesagt wird
struct SagaLine { const char *who, *text; const char* when = ""; };              // who leer: niemand spricht, es ist nur zu sehen
struct SagaAnswer { const char* text; std::vector<SagaLine> echo; };             // echo: was die anderen darauf sagen
struct SagaCast { const char* who; V2 at; float yaw; const char* when = ""; };   // Platz im Rahmen des Orts (+x zeigt vom Ort weg), Blick ebenso
struct SagaScene {
	const char *id, *place; std::vector<SagaCast> cast; std::vector<SagaLine> lines;
	const char *ask = "", *question = ""; std::vector<SagaAnswer> answers;          // ask: Kennung der Wahl, leer: niemand fragt
	std::vector<SagaLine> after; const char* gift = "";                             // danach, bei jeder Antwort; Gabe wie "garn:2,krug:1"
};
struct SagaWord { const char *who, *when, *text; int akt = 0; };                  // Satz einer Person im Vorbeigehen, einmal je Bedingung
AETHERIACORE_API const std::vector<SagaScene>& sagaScenes(); AETHERIACORE_API const SagaScene* sagaScene(const std::string& id);
AETHERIACORE_API const std::vector<SagaWord>& sagaWords();

// ------------------------------------------------------------------ Schritte: genau einer ist dran, Hueter lassen sich trotzdem in jeder Reihenfolge holen
struct SagaStep {
	const char* id; int akt; const char *goal, *hint;                               // Titel und Satz im Tagebuch
	const char* place;                                                              // Ort, siehe sagaPlace
	const char* needs;                                                              // Bedingung; solange sie nicht gilt, sagt der Hinweis, was fehlt
	const char* done;                                                               // Fakt, der ihn abschliesst: szene.<id> oder boss.<id>.besiegt
	const char* trace;                                                              // was danach in der Welt zu sehen ist
};
AETHERIACORE_API const std::vector<SagaStep>& sagaSteps(); AETHERIACORE_API int sagaAt(const Facts& f); // laufender Schritt, -1: keiner
AETHERIACORE_API bool sagaDone(const Facts& f, const SagaStep& s);
AETHERIACORE_API QuestStep sagaStep(const Facts& f);                             // fuer Tagebuch und Kompass, id leer: nichts zu tun

// ------------------------------------------------------------------ Orte und neue Leute
struct SagaPlace { const char *id, *name; V3 p; float yaw; float r; };           // r: so nah gilt als angekommen
AETHERIACORE_API const std::vector<SagaPlace>& sagaPlaces(); AETHERIACORE_API const SagaPlace* sagaPlace(const std::string& id);
constexpr int kSagaStyle = 200;                                                  // Npc::style ab hier: Eintrag in sagaFolk()
struct SagaFolk {
	const char *name, *home, *job; int age; float height; uint8_t hair; bool beard; uint8_t skirt; // Haar und Rock wie FolkDef
	const char* twin;                                                               // Spiegelbild dieser Person, "": ein Mensch fuer sich
	const char* garb;                                                               // Kleidung in zwei Saetzen, fuer die Schneiderei
	std::vector<const char*> talk; const char* night;
};
AETHERIACORE_API const std::vector<SagaFolk>& sagaFolk(); AETHERIACORE_API int sagaFolkIndex(const std::string& name);

// ------------------------------------------------------------------ Hueterbuch und die Worte der Hueter
struct WardenTale {
	const char* id; std::vector<SagaLine> enter, leave;                             // Auftritt (zwei bis vier Zeilen) und was nach dem Kampf gesagt wird
	const char *rumor, *seen, *won, *weak;                                          // Buch: Geruecht, gesehen, besiegt (die kleine Wahrheit), Hinweis auf die Schwaeche
};
AETHERIACORE_API const WardenTale& wardenTale(int i);
AETHERIACORE_API std::vector<DialogLine> wardenSpeech(const Facts& f, const std::string& id, bool leave = false);
AETHERIACORE_API int wardenKnown(const Facts& f, const std::string& id);         // 0 unbekannt, 1 Geruecht, 2 gesehen, 3 besiegt
struct BookPage { int no = 0, known = 0, level = 0, wins = 0, akt = 0; std::string id, name, place; std::vector<std::string> text; /* so viele Absaetze, wie man weiss */ std::string weak; /* ab gesehen */ bool open = false, night = false; std::string why; };
AETHERIACORE_API std::vector<BookPage> wardenBook(const Facts& f);               // immer 37 Seiten

// ------------------------------------------------------------------ Laufende Szene
struct SagaState { int scene = -1; float t = 0, sure = 0; int pick = 0, who = -1; bool moved = false; }; // offene Frage: scene >= 0
struct SagaTalk { bool on = false, mine = false; /* darf antworten, sonst nur raten */ std::string scene, question; std::vector<std::string> answers; std::vector<std::pair<std::string, V3>> cast; }; // antworten: {Ord::Use, "antwort.1"}
struct SagaSky { float hole = 0; /* 0..1 Loch in der Sonne */ float dusk = 0; /* 0..1 stehende Finsternis */ int seam = 0; /* 1 rote Naht, 2 Knopf */ }; // fuer Himmel und Licht
AETHERIACORE_API SagaSky sagaSky(const Facts& f);
bool sagaTalk(Facts& f, const std::string& npc, std::vector<DialogLine>& d);      // Geruechte und Nachhall
void sagaWorks(World& w, const Facts& f, Kit& k);                                // was in der Welt davon zu sehen ist
void sagaGive(Facts& f, const char* gift);
} // namespace aether
