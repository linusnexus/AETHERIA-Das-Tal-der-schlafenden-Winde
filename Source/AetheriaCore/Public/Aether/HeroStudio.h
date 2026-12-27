// Baukasten am Spielanfang: sechs Helden auf dem Balkon der Weberei, dann alles selbst formen. Hier steht nur der Zustand mit seinen Regeln:
// jeder Wert wird geprueft, jeder Schritt laesst sich zuruecknehmen. Gezeichnet wird in Private/HeroScene.cpp, die Seite liest Private/ViewHero.cpp.
#pragma once
#include "Aether/Hero.h"
#include <vector>

namespace aether {
struct CamState;

struct HeroDraft { HeroLook look; HeroStart start; std::string name; };
enum class StudioLight : uint8_t { Morgen, Mittag, Nacht, Count };
struct StudioLightDef { const char *id, *name; float hour; }; AETHERIACORE_API const StudioLightDef& studioLight(StudioLight l);

struct AETHERIACORE_API HeroStudio {
	enum class Step : uint8_t { Wahl /* sechs Helden */, Bau /* Baukasten */ };
	enum class End : uint8_t { None, Take /* so geht es los */, Later /* alter Stand: weiter wie bisher */, Title };
	bool on = false; Step step = Step::Wahl; bool old = false /* alter Spielstand: Waffe und Werte sind laengst gewaehlt */; End end = End::None;
	int pick = 0 /* 0 bis 5, wer vorn steht */; HeroDraft now, base /* womit der Baukasten begann, fuer den Vergleich */; bool versus = false; // versus: zeigt base
	HeroPart part = HeroPart::Volk; StudioLight light = StudioLight::Morgen; uint32_t rev = 0 /* steigt mit jeder Aenderung */;
	float turn = 0, close = 0 /* 0 ganze Figur, 1 Gesicht */; V2 lo{0, 0}, hi{1, 1}; // lo, hi: Teil des Bildes, den die Seite frei laesst
	// Gezeigt, geglaettet
	float time = 0, turnS = 0, closeS = 0, tallS = 1.74f, came = 9 /* Sekunden seit dem letzten Wechsel der Figur */; V2 mid{.5f, .5f}, room{1, 1};

	void open(bool fromOld, const HeroDraft& d, uint32_t seed);        // neu: Wahl; alter Stand: gleich in den Baukasten
	void shut() { on = false; }
	bool act(const std::string& what, const std::string& value);       // Befehle «held.<what>», falsch: unbekannt oder ungueltig, dann bleibt alles, wie es war
	void tick(float dt, bool calm = false);
	const HeroDraft& shown() const { return versus ? base : now; }
	bool canUndo() const { return !undo.empty(); } bool canRedo() const { return !redo.empty(); }
	CamState view(float w, float h) const;                             // Kamera: Figur mitten im freien Teil des Bildes, fov wie in CamRig::out
	static V3 spot(); static float facing();                           // wo die Figur steht und wohin sie schaut, wenn turn = 0
private:
	std::vector<HeroDraft> undo, redo; std::string dragKey; float dragT = 0; uint32_t dice = 1;
	void keep(const std::string& key); bool put(const std::string& key, const std::string& v); void toPart(HeroPart p); uint32_t roll() { dice = dice * 1664525u + 1013904223u; return dice >> 4; }
};
} // namespace aether
