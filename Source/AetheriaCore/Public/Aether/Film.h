// Filmszenen: Die Kamera fuehrt Regie, niemand muss etwas druecken. Geschichte, neue Welten und Doerfer erzaehlen damit ihre wichtigen Augenblicke.
//   filmOf(g, id)  baut den Film aus Fakten und Welt. «szene.<id>» gibt es fuer jede Szene der Geschichte (Saga.h): von selbst geschnitten, ausser es steht eine eigene Regie in Private/Filme/
//   Ablauf         schwarz, Leute auf ihre Plaetze, Einstellungen mit Worten, schwarz, danach gehoert die Figur wieder dem Spieler
//   Koop           der Gastgeber fuehrt, Gaeste in der Naehe sehen denselben Film. Gespeichert wird nie mitten darin
#pragma once
#include "Aether/Modul.h"

namespace aether {
enum class Act : uint8_t; struct CamState; struct Npc;
enum class Shot : uint8_t {
	Weit,      // Totale: Auge faehrt von «von» nach «bis», Blick auf «ziel»
	Nah,       // Gesicht von a, langsam naeher
	Schulter,  // ueber die Schulter von b auf a
	Paar,      // a und b im Profil, kleine Fahrt zur Seite
	Kreis,     // um a herum: von.x Halbmesser, von.y Winkel am Anfang, bis.y am Ende (Welt), von.z Hoehe ueber dem Boden
	Folge,     // hinter a her, wenn a geht
};
struct FilmWort { std::string who, text; };                                      // who leer: Erzaehler
struct FilmGang { std::string who; float t = 0; V3 to; float yaw = 0; Act act{}; }; // ab t Sekunden der Einstellung dorthin gehen und in diese Richtung stehen
struct FilmShot { Shot art = Shot::Weit; std::string a, b; V3 von, bis, ziel; float dauer = 0 /* 0: so lange wie die Worte */, fov = 0; std::vector<FilmWort> worte; std::vector<FilmGang> gang; std::string klang; V3 zug; /* Weit: so weit wandert der Blick */ std::string tat; /* Fakten, die am Anfang der Einstellung gelten: «gabe.orks=1» */ };
struct FilmRolle { std::string who; V3 p; float yaw = 0; };                      // who «held»: die eigene Figur
struct FilmDef { std::string id; std::vector<FilmRolle> rollen; std::vector<FilmShot> shots; V3 mitte; float stunde = -1; /* so lange steht die Sonne dort */ bool gibt() const { return !shots.empty(); } };
constexpr float kFilmBlende = .45f, kFilmNah = 60.f;                             // Schwarz am Anfang und am Ende; so nah sieht man mit

AETHERIACORE_API FilmDef filmOf(const Game& g, const std::string& id);           // leer: gibt es nicht
AETHERIACORE_API float filmWortDauer(const std::string& text); AETHERIACORE_API float filmShotDauer(const FilmShot& s); AETHERIACORE_API float filmDauer(const FilmDef& d);
AETHERIACORE_API V3 filmKopf(const Game& g, const std::string& who, int held);    // Augenhoehe, auch von Kindern und Zwergen
AETHERIACORE_API CamState filmBlick(const Game& g, const FilmDef& d, int shot, float t, int held, float seite, bool ruhig); // das Bild
AETHERIACORE_API float filmSeite(const Game& g, const FilmDef& d, int shot, int held); // -1 oder 1: die Seite mit freier Sicht

struct AETHERIACORE_API FilmRun : Modul {
	static constexpr const char* key = "film"; static constexpr float hz = 4;
	bool will = false;                                                              // Filme erwuenscht (Einstellungen). Aus: Die Szene laeuft als Gespraech, so wie frueher
	bool an = false, steht = false, sicht = false /* die eigene Figur schaut zu: Anzeige aus, Tasten ruhen */; FilmDef def; float t = 0; int shot = -1, held = 0; float seite = 1, nach = 9, zurueck = -1 /* Uhrzeit vor dem Film */;
	bool start(Game& g, const std::string& id, int pl); void ende(Game& g, bool gast = false);
	bool auftritt(Game& g, const std::string& boss, int pl, float& wach);            // ein Hueter wacht auf: startet beim ersten Mal seinen Film; wahr, solange der Kampf warten muss. wach: seine Uhr, steht still, bis der Vorhang aufgeht
	void tick(Game& g, float dt); bool order(Game& g, int pl, const std::string& what, int n, V3 p, float yaw); // «film.weiter» naechster Satz, «film.ende» ueberspringen
	void richten(const Game& g, Npc& n) const;                                      // im Takt der Bewohner: wer spricht, wohin jemand schaut und geht
	bool spieltOderHeld(const std::string& n) const; bool spielt(const std::string& npc) const;                                     // steht im Film: der Tagesplan wartet
	bool ging(const std::string& npc) const;                                        // hat seinen Platz im letzten Film verlassen und bleibt am neuen stehen
	const FilmWort* wort(float* seit = nullptr) const;                              // was gerade gesagt wird
	float shotT() const; float schwarz() const;                                     // Sekunden in dieser Einstellung; 0..1 Vorhang
	V3 blick(const Game& g, const std::string& who) const;                          // wohin jemand schaut
	bool put(const Game& g, int pl, int part, std::string& out) const; bool get(Game& g, int part, const std::string& b); void silent(Game& g);
	void take(FilmRun&) {} void loaded(Game&, bool withPlayers) { if (withPlayers) { const bool w = will; *this = FilmRun{}; will = w; } }
private:
	float anfang(int i) const; void stellen(Game& g); void am(Game& g, bool ganz); std::vector<FilmGang> ziele; // wohin gerade jemand unterwegs ist
};
} // namespace aether
