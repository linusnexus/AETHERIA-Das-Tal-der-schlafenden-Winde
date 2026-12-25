// Vorbilder fuer Orte: nur das Gelaende (schnell) oder die gebaute Welt (dauert so lange wie ihr Bau)
#include "tools/studio.h"

SCENE(hang, "Gelände des Tals ohne Häuser und Pflanzen (x= y= r=)") {
	s.land(s.arg("x", 60), s.arg("y", 40), s.arg("r", 160)); s.light(16.5f, 0, .35f); s.orbit({0, 0, 2}, 46, 215, 16, 60); s.play();
}
SCENE(ort, "Die gebaute Welt an einer Stelle, mit Häusern, Pflanzen und Wasser (x= y= r=)") {
	s.world(s.arg("x", 46), s.arg("y", -13), s.arg("r", 70)); s.light(16.5f, 0, .35f); s.orbit({0, 0, 1.6f}, 14, 200, 10, 64); s.play();
}
