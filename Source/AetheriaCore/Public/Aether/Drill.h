// Uebungsplatz der Nachtwache: drei Puppen, an denen man jede Waffe ausprobiert. Sie zaehlen den Schaden einer Folge zusammen.
// Zugleich das Muster dafuer, wie ein Regelmodul gebaut ist: Treffer, Kollision, Spielstand, Netz.
#pragma once
#include "Aether/Modul.h"
#include <array>

namespace aether {
struct PuppetDef { const char* name; V3 p; float yaw, r, h; int over; /* Stufen ueber der Figur */ float mul; /* Panzer */ };
constexpr int kPuppets = 3; constexpr float kPuppetRest = 3; // so lange nach dem letzten Treffer endet eine Folge
AETHERIACORE_API const PuppetDef& puppetDef(int i); AETHERIACORE_API V3 puppetSpot(const Game& g, int i); // Boden unter der Puppe
struct Geo; void puppetGeo(const Game& g, V3 eye, Geo& out); // Gestalt samt Pendeln, haengt an (DrillBody.cpp)
struct Puppet { float sum = 0 /* Schaden der laufenden Folge */, last = 99, lean = 0, leanV = 0; V3 dir{1, 0, 0}; uint8_t n = 0; /* Treffer, laeuft um */ };
struct AETHERIACORE_API Drill : Modul {
	static constexpr const char* key = "puppen"; static constexpr float hz = 10;
	std::array<Puppet, kPuppets> at; float best = 0; // hoechster Schaden einer Folge, bleibt im Spielstand
	void tick(Game& g, float dt); void foes(const Game& g, std::vector<Foe>& out) const; bool struck(Game& g, const Foe& t, const Hit& h, float dmg); void boxes(const Game& g, std::vector<DynBox>& out) const;
	void save(ModLines& l, bool withPlayers) const; bool read(const ModLines& l, int ver); void take(Drill& neu) { best = neu.best; } uint64_t sig() const { return uint64_t(best * 10); }
	bool put(const Game& g, int pl, int part, std::string& out) const; bool get(Game& g, int part, const std::string& b);
};
} // namespace aether
