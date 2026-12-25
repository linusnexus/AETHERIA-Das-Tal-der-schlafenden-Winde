// Einstellungen und frei belegbare Steuerung. Tastennamen entsprechen den Unreal-Kennungen (FKey).
#pragma once
#include "Aether/Math.h"

namespace aether {

enum class Do : uint8_t { Forward, Back, Left, Right, Jump, Sprint, Walk, Glide, Drop, Dive, Use, Cast, PowerNext, PowerPrev, Strike, Dash, Wave, Toss, Build, Journal, Rotate, Undo, Remove, ZoomIn, ZoomOut, Compass, Pause, Heavy, Block, Lock, Skill1, Skill2, Skill3, Skill4, Potion, Swap, Mount, Map, Bag, Count };
struct Binding { Do id; const char* key; const char* name; std::string a, b, pad; int when = 15; }; // when: 1 zu Fuss, 2 haengend oder am Gleiter, 4 beim Bauen, 8 im Wasser. Was nie zugleich gilt, darf dieselbe Taste haben.
constexpr const char* kPadLayer = "Gamepad_LT_"; // Kennung einer Controllertaste, solange LT gehalten wird: Gamepad_LT_FaceButton_Left. Rechnet die Sitzung aus den rohen Tasten
struct AETHERIACORE_API Options {
	float shake = 1, motionBlur = .3f, light = 1, density = 1, sens = 1, fov = 78, master = .8f, music = .7f, sfx = 1, text = 1; bool reduced = false, invertY = false, autoCam = true, toggleSprint = false, subtitles = true, peaceful = false;
	std::string seen;               // schon gezeigte Hinweise, kommagetrennt
	std::string name = "Reisende", netId; // Name im gemeinsamen Spiel; Kennung ist zufaellig und bleibt auf diesem Rechner und beim Gastgeber
	std::vector<Binding> keys; Options();
	void resetKeys();
	const Binding& bind(Do d) const { return keys[size_t(d)]; }
	// Belegt eine Taste neu; eine doppelte Belegung wird getauscht. slot: 0 Taste, 1 Zweittaste, 2 Controller
	std::string rebind(Do d, int slot, const std::string& key);
	std::string save() const; bool load(const std::string& s); // Fassung 1 wird gelesen: selbst gewaehlte Tasten bleiben, alte Vorgaben weichen den neuen
	bool layered(const std::string& pad) const; // liegt auf dieser Controllertaste etwas, solange die Umschalttaste (LT) gehalten wird?
	struct Slider { const char* key; const char* name; float Options::*v; float lo, hi, step; }; struct Toggle { const char* key; const char* name; bool Options::*v; };
	static const std::vector<Slider>& sliders(); static const std::vector<Toggle>& toggles();
	static std::string keyLabel(const std::string& k); // deutscher Anzeigename
};

} // namespace aether
