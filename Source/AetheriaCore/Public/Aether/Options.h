// Einstellungen und frei belegbare Steuerung. Tastennamen entsprechen den Unreal-Kennungen (FKey).
#pragma once
#include "Aether/Math.h"

namespace aether {

enum class Do : uint8_t { Forward, Back, Left, Right, Jump, Sprint, Walk, Glide, Drop, Dive, Use, Cast, PowerNext, PowerPrev, Strike, Dash, Wave, Toss, Build, Journal, Rotate, Undo, Remove, ZoomIn, ZoomOut, Compass, Pause, Heavy, Block, Skill1, Skill2, Swap, Lock, Map, Bag, Greif, Count };
AETHERIACORE_API size_t letters(const std::string& s); AETHERIACORE_API std::string firstLetters(const std::string& s, size_t n); // Zeichen zaehlen und kuerzen, nie mitten in einem Umlaut; Steuerzeichen und angebrochene Zeichen fallen weg
struct Binding { Do id; const char* key; const char* name; std::string a, b, pad; int when = 15; }; // when: 1 zu Fuss, 2 haengend oder am Gleiter, 4 beim Bauen, 8 im Wasser. Was nie zugleich gilt, darf dieselbe Taste haben.
struct AETHERIACORE_API Options {
	float shake = 1, motionBlur = .3f, light = 1, density = 1, sens = 1, fov = 78, master = .8f, music = .7f, sfx = 1, voice = 1, ui = .8f, text = 1; bool reduced = false, invertY = false, autoCam = true, filme = true /* Schluesselstellen als Film */, toggleSprint = false, subtitles = true, peaceful = false, guide = true; float quality = 3; bool showRate = false; /* nur im Browser: Bildqualitaet 0 leicht bis 3 voll, Bilder je Sekunde */ static inline bool browser = false; // vor der ersten Sitzung setzen
	std::string seen;               // schon gezeigte Hinweise, kommagetrennt
	std::string name = "Reisende", netId; // Name im gemeinsamen Spiel; Kennung ist zufaellig und bleibt auf diesem Rechner und beim Gastgeber
	std::string hero; int heroStart = 0; // zuletzt gebaute Figur (packHero, packStart): Vorschlag fuer alte Staende, und so tritt man als Gast auf
	std::vector<Binding> keys; Options();
	void resetKeys();
	const Binding& bind(Do d) const { return keys[size_t(d)]; }
	// Belegt eine Taste neu; eine doppelte Belegung wird getauscht. slot: 0 Taste, 1 Zweittaste, 2 Controller
	std::string rebind(Do d, int slot, const std::string& key);
	std::string save() const; bool load(const std::string& s);
	struct Slider { const char* key; const char* name; float Options::*v; float lo, hi, step; }; struct Toggle { const char* key; const char* name; bool Options::*v; };
	static const std::vector<Slider>& sliders(); static const std::vector<Toggle>& toggles();
	bool hudAlways = false, numbers = true, places = true; float palette = 0; /* 0 Tal, 1 Rot-Gruen, 2 Blau-Gelb, 3 stark */ static const std::vector<Slider>& extraSliders(); static const std::vector<Toggle>& extraToggles(); // nur in der HTML-Oberflaeche
	static std::string keyLabel(const std::string& k); // deutscher Anzeigename
};

} // namespace aether
