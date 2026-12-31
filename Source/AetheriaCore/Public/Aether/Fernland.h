// Leben hinter den Portalen Gerippe, Tintenarchiv und Mondgarten: Reviere mit Wesen, Schaetze, eine Person mit ihrer Aufgabe und die eigene Regel der Welt.
// Der Rahmen hier ist fuer alle drei gleich. Was eine Welt hat, steht in ihrer eigenen Datei: GerippeLeben.cpp, ArchivLeben.cpp, MondLeben.cpp (je eine Tabelle FernLeben).
#pragma once
#include "Aether/Fern.h"
#include "Aether/Modul.h"
#include <array>

namespace aether {
struct Geo; struct Kit; struct HeroLook; struct Look; struct Mob; struct Updraft; struct Spot; struct DialogLine; struct StageCtx; enum class MobKind : uint8_t;
struct FernRevier { V3 p; float r; MobKind kind; int n, stufe; };                                      // n Wesen dieser Art und Stufe im Umkreis r um p, solange jemand in der Naehe ist
struct FernSchatz { const char *id, *name; V3 p; float yaw; int stufe; const char* text; };             // Truhe, einmal je Spielstand: Fakt «schatz.<id>»; p auf dem Boden, yaw: Vorderseite
using FernTon = std::function<void(int slot, const char* name, V3 at, float vol, float pitch)>;           // Schleifen 8 bis 14 sind hinter den Portalen frei; at.z < -9000: ueberall gleich laut
struct FernLeben { // alles darf fehlen (nullptr, leere Liste)
	Fern f = Fern::Kein; Col holz, metall;                                                               // Farben der Truhen
	std::vector<FernRevier> reviere; std::vector<FernSchatz> schaetze;
	const char* person = nullptr; float hoehe = 1;                                                        // eine Person vor Ort; Stil kFernLeute + Welt
	std::vector<Spot> (*tag)() = nullptr; void (*aussehen)(Look&) = nullptr; void (*held)(HeroLook&) = nullptr; bool (*rede)(Facts& f, float hour, std::vector<DialogLine>& d) = nullptr; // Tagesplan an Wegpunkten der Welt; einfache und feine Gestalt; Gespraech, false: nichts zu sagen
	void (*tick)(Game& g, float dt) = nullptr;                                                          // auf jedem Rechner; veraendern nur mit g.authority
	void (*interacts)(const Game& g, int pl, const ModAdd& add) = nullptr; bool (*use)(Game& g, int pl, const std::string& id, V3 at, bool& ok) = nullptr; // Kennungen «<ort>.…», sonst nichts Fremdes nehmen
	void (*boxes)(const Game& g, std::vector<DynBox>& out) = nullptr;                                     // bewegliche Koerper; danach g.touchBoxes() rufen, wenn sich etwas aendert
	void (*drafts)(const Game& g, std::vector<Updraft>& out) = nullptr; void (*druck)(Game& g, int pl, float dt) = nullptr; // Aufwinde und Kraefte auf Figuren, die auf diesem Rechner gehen. Nur aus g.time rechnen, dann gilt es bei allen gleich
	void (*geo)(const Game& g, V3 eye, Geo& out) = nullptr; void (*buehne)(StageCtx& c) = nullptr; void (*ton)(const Game& g, V3 ear, const FernTon& set) = nullptr; // Bewegtes je Bild (klein halten), Teilchen und Licht, Klang
};
const FernLeben& gerippeLeben(); const FernLeben& archivLeben(); const FernLeben& mondLeben();
AETHERIACORE_API const FernLeben* fernLeben(Fern f); // nullptr: dort lebt nach dieser Art nichts
constexpr int kFernlande = 3;

struct AETHERIACORE_API Fernland : Modul {
	static constexpr const char* key = "fernland"; struct Stand { int tot = 0; float ruhe = 0; }; std::array<std::vector<Stand>, size_t(kFernlande)> stand; float takt = 0; // nur der Gastgeber zaehlt, nichts davon steht im Spielstand
	void tick(Game& g, float dt); void interacts(const Game& g, int pl, const ModAdd& add) const; bool use(Game& g, int pl, const std::string& id, int arg, V3 at, bool& ok); void boxes(const Game& g, std::vector<DynBox>& out) const;
	void drafts(const Game& g, std::vector<Updraft>& out) const; void druck(Game& g, int pl, float dt); void gefallen(Game& g, const Mob& b); // aus Game::strikeMob: besiegt
};
void fernLeute(Game& g); void fernlandGeo(const Game& g, V3 eye, Geo& out); void fernBuehne(StageCtx& c); void fernTon(const Game& g, V3 ear, const FernTon& set); // Anmeldung der drei Personen und die Anzeige
Look fernLook(int welt); HeroLook fernHero(int welt); bool fernTalk(Facts& f, const std::string& npc, float hour, std::vector<DialogLine>& d);
} // namespace aether
