// Vorbild fuer Tiere: Haltung waehlen, Kamera um das Tier
#include "tools/studio.h"

SCENE(fuchs, "Ein Tier nah und in Bewegung (art=0..6 stimmung=0..19)") {
	const Kin k = Kin(std::clamp(int(s.arg("art", float(Kin::Fox))), 0, int(Kin::Count) - 1)); const Mood m = Mood(std::clamp(int(s.arg("stimmung", float(Mood::Alert))), 0, int(Mood::Count) - 1)); const float h = kinDef(k).h;
	s.floor(Floor::Meadow); s.light(7.5f); s.beast(k, {}, .6f, m); s.orbit({0, 0, h * .7f}, h * 5.2f, 20, 8, 40); s.times({0, .4f, .8f, 1.2f}); s.play();
}
