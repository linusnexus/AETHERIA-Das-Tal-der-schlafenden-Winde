// Zweite Haelfte der Geschichte: Akt I bis V, Szenen mit Antworten, Hueterbuch. Wer die Hueter sind und wann sie offen stehen, sagt allein Warden.h.
// Alles wird aus den Fakten gerechnet, alte Spielstaende steigen dort ein, wo sie stehen. Es schreibt immer nur der Gastgeber.
//   szene.<id>          Szene gespielt                   wahl.<id>           gegebene Antwort, 1 bis 3
//   geruecht.<id>       jemand hat von ihm erzaehlt      boss.<id>.gesehen   der Hueter ist aufgetreten
//   gesagt.s.<wer>.<wann>  Satz schon gehoert            saga.akt            Akt, der schon angesagt ist      bau.saga  was davon in der Welt steht
#pragma once
#include "Aether/Modul.h"
#include "Aether/Quest.h"
#include "Aether/Warden.h"

namespace aether {
struct World; struct Kit;
constexpr int kActs = 5;
AETHERIACORE_API int sagaAct(const Facts& f);                                   // 0 bis faden.ende, dann 1 bis 5, 6: genaeht
AETHERIACORE_API const char* sagaActName(int akt);                              // "Der Riss im Tuch"
AETHERIACORE_API std::string wardenShort(int i);                                // "Skerrin" ohne Beiname

// ------------------------------------------------------------------ Bedingungen in den Daten: "wahl.rat=1,!szene.2.oehr" (Komma heisst und, ! heisst nicht, =n genau dieser Wert). boss.<id>.siege fragt wardenBeaten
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

// ------------------------------------------------------------------ Schritte: genau einer ist dran, Hueter lassen sich trotzdem in jeder erlaubten Reihenfolge holen
struct SagaStep {
	const char* id; int akt; const char *goal, *hint;                               // Titel und Satz im Tagebuch
	const char* place;                                                              // Ort, siehe sagaPlace; bei Huetern ihre Kennung
	const char* done;                                                               // Bedingung, die ihn abschliesst: szene.<id> oder boss.<id>.siege
	const char* trace;                                                              // was danach in der Welt zu sehen ist
	bool neu = false;                                                               // spaeter eingefuegt: wer in einem alten Spielstand schon weiter war, holt ihn am Ende nach
};
AETHERIACORE_API const std::vector<SagaStep>& sagaSteps();
AETHERIACORE_API int sagaAt(const Facts& f);                                     // laufender Schritt, -1: keiner (noch kein faden.ende, oder alles erzaehlt)
AETHERIACORE_API int sagaAtOf(const std::vector<SagaStep>& S, const Facts& f, bool* nach = nullptr); // dieselbe Regel fuer eine eigene Liste; nach: der Schritt wird nachgeholt
AETHERIACORE_API bool sagaDone(const Facts& f, const SagaStep& s);
AETHERIACORE_API bool sagaPortal(const std::string& id); /* steht der Ort hinter diesem Portal */ AETHERIACORE_API void sagaProbe(bool on); /* nur fuer Tests: als staenden alle Orte und Hueter */
AETHERIACORE_API bool sagaBarred(const SagaStep& s);                              // der Ort dahinter ist noch nicht gebaut: niemand wird dorthin geschickt
AETHERIACORE_API QuestStep sagaStep(const Facts& f, bool plan = false);                             // fuer Tagebuch und Kompass, id leer: nichts zu tun. «saga.pause»: gesperrt, sagt, was als Naechstes kommt. plan: als waeren alle Orte gebaut
AETHERIACORE_API const SagaScene* sagaNow(const Facts& f);                       // Szene, die jetzt gespielt werden kann, sonst nullptr

// ------------------------------------------------------------------ Orte
struct SagaPlace { const char *id, *name; V3 p; float yaw; float r; const char* portal; V3 there{}; }; // r: so nah gilt als angekommen; portal: liegt hinter diesem Portal (Region.h), "": zu Fuss; p ist dann der Rahmen diesseits, there der Ort dahinter
AETHERIACORE_API const std::vector<SagaPlace>& sagaPlaces(); AETHERIACORE_API const SagaPlace* sagaPlace(const std::string& id);
AETHERIACORE_API V3 sagaSpot(const Game& g, const SagaPlace& p);                  // begehbare Mitte der Szene
AETHERIACORE_API V3 sagaStand(const Game& g, const SagaPlace& p, const SagaCast& c); // hier steht die Person

// ------------------------------------------------------------------ Spiegelleute: fuenf Bewohner von drueben (Private/Saga/Spiegelleute.cpp)
struct MirrorFolk { const char *name, *twin; int style; /* der Zwilling im Tal */ float h; };
AETHERIACORE_API const std::vector<MirrorFolk>& mirrorFolk(); AETHERIACORE_API int mirrorIndex(const std::string& name);
AETHERIACORE_API int mirrorAt(const Facts& f, int i, int day, float hour);        // 0 nicht zu sehen, 1 im Tal, 2 drueben
AETHERIACORE_API bool niloAway(const Facts& f);                                  // Nilo ist zu Besuch im Spiegelreich
void mirrorPeople(Game& g); void mirrorTick(Game& g); bool mirrorTalk(Facts& f, const std::string& npc, std::vector<DialogLine>& d); struct Look; struct HeroLook; Look mirrorLook(int style); HeroLook mirrorHero(int style);

// ------------------------------------------------------------------ Augenblicke hinter den Portalen (Ankunft.cpp)
struct SagaMoment { const char *id, *portal, *at; /* leer: an der Ankunft, "*": unterwegs, sonst Kennung des Hueters */ std::vector<SagaLine> lines; };
AETHERIACORE_API const std::vector<SagaMoment>& sagaMoments(); AETHERIACORE_API int sagaMoment(const Facts& f, V3 p); // was hier zum ersten Mal zu sehen ist, -1: nichts

// ------------------------------------------------------------------ Ende: Abspann und was danach offen bleibt (Abspann.cpp)
struct SagaCredit { const char* art; /* gross, titel, namen, luecke oder leer */ std::string text; };
AETHERIACORE_API std::vector<SagaCredit> sagaCredits(const Facts& f); AETHERIACORE_API std::vector<SagaCredit> sagaRest(const Facts& f); // leer vor dem letzten Stich
AETHERIACORE_API const char* sagaLater(const std::string& ask, int answer);      // was aus einer Antwort wurde, 1 bis 3
AETHERIACORE_API bool sagaAfter(const Facts& f, float day, float hour, const char** label = nullptr); AETHERIACORE_API std::vector<SagaLine> sagaAfterLines(int wahl, int mal); // einmal am Tag am Rahmen

// ------------------------------------------------------------------ Hueterbuch und die Worte der Hueter
struct WardenTale {
	const char* id; std::vector<SagaLine> enter, leave;                             // Auftritt (zwei bis vier Zeilen) und was nach dem Kampf gesagt wird
	const char *rumor, *seen, *won, *weak;                                          // Buch: Geruecht, gesehen, besiegt (die kleine Wahrheit), Hinweis auf die Schwaeche
};
AETHERIACORE_API const WardenTale& wardenTale(int i);
AETHERIACORE_API std::vector<DialogLine> wardenSpeech(const Facts& f, int i, bool leave = false);
AETHERIACORE_API int wardenKnown(const Facts& f, int i);                         // 0 unbekannt, 1 Geruecht, 2 gesehen, 3 besiegt
struct BookPage { int no = 0, known = 0, level = 0, wins = 0; std::string id, name, title, place, land; std::vector<std::string> text; /* so viele Absaetze, wie man weiss */ std::string weak; /* ab gesehen */ bool open = false, built = false; std::string why; };
AETHERIACORE_API std::vector<BookPage> wardenBook(const Facts& f);               // immer 37 Seiten, nach Stufe

// ------------------------------------------------------------------ Laufende Szene. Offene Fragen stehen nicht im Spielstand: wer neu laedt, hoert die Szene noch einmal
struct AETHERIACORE_API SagaRun : Modul {
	static constexpr const char* key = "saga";
	int heard = -1;                                                                 // Szene, deren Zeilen schon gesprochen sind; nur die Antwort fehlt
	int who = -1, part = 0; bool fresh = false; float t = 0;                        // Worte eines Hueters: 1 Auftritt, 2 Abschied. Jedes Geraet rechnet sie selbst
	int last = -2; float slow = 0, late = 0, late2 = 1, knopf = 0; std::vector<std::string> cast;         // wer gerade fuer eine Szene dasteht
	void tick(Game& g, float dt); void interacts(const Game& g, int pl, const ModAdd& add) const; bool use(Game& g, int pl, const std::string& id, int arg, V3 at, bool& ok);
	bool order(Game& g, int pl, const std::string& what, int n, V3 p, float yaw);     // «saga.antwort» n = Szene * 4 + Antwort
	void gesehen(Game& g, const std::string& szene, int pl);                          // der Film ist vorbei: «id» stellt die Frage oder schliesst, «id:k» war die Antwort
	bool holds(const std::string& npc) const;                                       // steht fuer eine Szene: der Tagesplan wartet
	const DialogLine* line(const Game& g, int pl) const;                             // was der Hueter gerade sagt
	void take(SagaRun&) {} void loaded(Game&, bool withPlayers) { if (withPlayers) *this = SagaRun{}; }
private:
	std::vector<DialogLine> speech; void stage(Game& g, float dt);
};
struct SagaSky { float hole = 0; /* 0..1 Loch in der Sonne */ float dusk = 0; /* 0..1 stehende Finsternis */ int seam = 0; /* 1 rote Naht, 2 Knopf */ }; // fuer Himmel und Licht
AETHERIACORE_API SagaSky sagaSky(const Facts& f);
bool sagaTalk(Facts& f, const std::string& npc, std::vector<DialogLine>& d);      // Geruechte und Nachhall
int sagaBuilt(const Facts& f);                                                   // Kennzahl alles Sichtbaren, steht in bau.saga
void sagaWorks(World& w, const Facts& f, Kit& k);                                // was in der Welt davon zu sehen ist
void sagaGive(Facts& f, const char* gift);
AETHERIACORE_API void sagaClose(Facts& f, const SagaScene& s, int answer);           // Szene vorbei: Wahl, Gabe, Haken
} // namespace aether
