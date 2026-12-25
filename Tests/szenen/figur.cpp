// Vorbild fuer Figuren: der Held spielt wie im Spiel, die Szene drueckt nur die Tasten
#include "tools/studio.h"

SCENE(schwerthieb, "Der Held schlägt dreimal zu (stufe=0..2 Klinge)") {
	s.floor(Floor::Gravel); s.light(17); s.hero({}, 0); s.sword(int(s.arg("stufe", 2))); s.orbit({.2f, 0, .95f}, 4.2f, 62, 6, 42); s.times({.12f, .2f, .28f, .36f, .56f, .66f, .74f, .9f, 1.3f});
	s.play([&](StageCtx&, float) { s.press = s.hit(.05f) || s.hit(.4f) || s.hit(.75f); });
}
SCENE(laufen, "Der Held läuft los, springt und gleitet") {
	s.floor(Floor::Meadow); s.light(8.5f); s.hero({}, 0); s.gameView(); s.times({.4f, .9f, 1.3f, 1.6f, 2, 2.6f});
	s.play([&](StageCtx&, float t) { s.in.move = {1, 0}; s.in.run = true; s.in.jump = s.hit(1.1f) || s.hit(1.5f); s.in.glide = t > 1.55f; });
}
