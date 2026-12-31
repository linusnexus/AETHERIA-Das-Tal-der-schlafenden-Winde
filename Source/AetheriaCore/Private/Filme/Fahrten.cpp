// Fahrten und Schwenks fuer die grossen Augenblicke der Geschichte. Masse im Rahmen des Orts, +x zeigt vom Ort weg.
#include "Regie.h"

namespace aether {
const std::vector<FilmFahrt>& filmFahrten() {
	static const std::vector<FilmFahrt> v = {
		// Der letzte Stich: ueber die Laternen zum Rahmen, dann hinauf zum Loch in der Sonne
		{"szene.5.naht", 0, "", {13.f, -6.5f, 6.2f}, {5.4f, -2.6f, 2.3f}, {0, 0, 1.5f}, 6.f, 46},
		{"szene.5.naht", 6, "", {2.9f, 1.1f, 1.5f}, {2.3f, .6f, 1.6f}, {-1.15f, 0, 1.7f}, 4.f, 40},

		// ---- Das Gerippe: der Wal atmet aus, das Herz haengt ganz hinten
		{"szene.1.gerippe", 0, "welt", {36, -780, -434.6f}, {39.5f, -777.5f, -436.4f}, {62, -752, -421}, 6.5f, 56},
		{"szene.1.gerippe", 2, "welt", {50, -779, -435.6f}, {52, -774, -436}, {62, -752, -428}, 7.f, 58, "", "gerippe.atem=1"},
		{"szene.1.gerippe:*", 100, "welt", {48.6f, -773.f, -437.2f}, {47.9f, -772.1f, -437.5f}, {46.2f, -770.2f, -438.2f}, 5.f, 38, "*"},
		// ---- Hallgrund: erst nur das Tor, dann geht der Berg auf
		{"szene.1.hallgrund", 0, "welt", {-307, 1027.5f, 102.6f}, {-305, 1028.6f, 102.8f}, {-293, 1034, 107.5f}, 5.5f, 56, "", "berg.zu=1"},
		{"szene.1.hallgrund", 1, "welt", {-306.5f, 1034, 103}, {-303.4f, 1034, 103.2f}, {-285, 1034, 104.6f}, 7.5f, 54, "", "berg.zu=0"},
		{"szene.1.hallgrund", 5, "welt", {-284, 1034, 104.6f}, {-276, 1031, 103.8f}, {-257, 1034, 104.4f}, 6.f, 60, "*"},
		{"szene.1.hallgrund", 9, "welt", {-267.5f, 1037.6f, 103.3f}, {-264.6f, 1036.2f, 103.2f}, {-260.8f, 1034, 103.4f}, 5.f, 42, "*"},
		// ---- Glutzahn: durch das Maul der Drachin, der graue Strom, dann reisst er auf und die Nadel glueht
		{"szene.2.glutzahn", 0, "glutzahn", {43, -.6f, 1.8f}, {30, -.6f, 2.2f}, {0, 0, 7.5f}, 5.f, 48, "", "orks.nadel=1"},
		{"szene.2.glutzahn", 0, "glutzahn", {4, 2.6f, 1.9f}, {-12, .4f, 1.8f}, {-38.9f, 0, 2.2f}, 7.f, 50},
		{"szene.2.glutzahn", 4, "glutzahn", {9.5f, -33, 3.4f}, {9.5f, -33, 2.6f}, {-22, -30, 1}, 5.5f, 46, "*"},
		{"szene.2.glutzahn:*", 100, "glutzahn", {15.5f, -23, 2.2f}, {15.5f, -25, 2}, {0, -34, .5f}, 8.f, 48, "", "gabe.orks=1,orks.nadel=2"},
		{"szene.2.glutzahn:*", 101, "glutzahn", {9.8f, -38.2f, 1.7f}, {10.9f, -37.7f, 1.5f}, {12.8f, -37.06f, 1.1f}, 5.f, 42, "*"},
		// ---- Tintenarchiv: der Bogen entfaltet sich zum Zelt
		{"szene.2.archiv", 4, "welt", {-6, 783.5f, -437.4f}, {-4.4f, 786, -438}, {0, 773, -436.4f}, 7.5f, 58, "", "archiv.bogen=1"},
		{"szene.2.archiv", 5, "welt", {2.4f, 780, -438.4f}, {1.2f, 778.8f, -438.5f}, {0, 775.6f, -435.6f}, 6.f, 58, "*"},
		{"szene.2.archiv", 7, "welt", {.7f, 778.6f, -437.6f}, {.3f, 777.9f, -437.2f}, {0, 777.1f, -435.6f}, 4.5f, 36, "*"},
		{"szene.2.archiv:*", 101, "welt", {5.6f, 786, -437.6f}, {4.6f, 784.4f, -438}, {0, 775, -437}, 6.f, 54, "*", "archiv.bogen=2"},
		// ---- Mondgarten: das Tal von oben, der Riss, die Linie
		{"szene.4.mond", 0, "welt", {-54.8f, -959.6f, 1003.4f}, {-51.5f, -961.2f, 1004.2f}, {-28, -951.5f, 1017.9f}, 7.5f, 66},
		{"szene.4.mond", 2, "welt", {-49.5f, -965.5f, 1003.6f}, {-47.6f, -964.6f, 1003.6f}, {-24.5f, -956.6f, 1014.6f}, 6.f, 62, "*"},
		{"szene.4.mond", 3, "welt", {-46.45f, -963.44f, 1002.55f}, {-44.3f, -962.9f, 1003.3f}, {-23.65f, -955.34f, 1018.85f}, 8.f, 40},
		{"szene.4.mond", 4, "welt", {-42.5f, -962.45f, 1003.9f}, {-42.1f, -962.3f, 1004}, {-19.3f, -954.2f, 1020.9f}, 7.f, 26, "*", "mond.linie~1"},
		{"szene.4.mond:*", 100, "welt", {-39.8f, -962.6f, 1003}, {-39.3f, -961.9f, 1002.7f}, {-37.98f, -960.82f, 1002}, 5.f, 36, "*"},
		// ---- Hochlaub: hinauf in die Kronen, ueber die Bruecke, vom Ausguck ins Land, dann gehen die Lichter an
		{"szene.4.hochlaub", 0, "welt", {-629.7f, 696.6f, 45.2f}, {-634, 701.5f, 45.5f}, {-655, 725, 66}, 7.5f, 60, "", "hochlaub.licht=1"},
		{"szene.4.hochlaub", 3, "welt", {-678.6f, 730.3f, 61}, {-677.4f, 730, 60.8f}, {-655, 724, 56}, 8.f, 56, "*"},
		{"szene.4.hochlaub", 5, "welt", {-667, 738.4f, 85.4f}, {-665.2f, 736.4f, 85.2f}, {-600, 664, 72}, 6.f, 44, "*"},
		{"szene.4.hochlaub:*", 100, "welt", {-641, 711, 45}, {-644, 714, 46.6f}, {-664, 733, 72}, 9.f, 62, "", "hochlaub.licht=2"},
	}; return v;
}
} // namespace aether
