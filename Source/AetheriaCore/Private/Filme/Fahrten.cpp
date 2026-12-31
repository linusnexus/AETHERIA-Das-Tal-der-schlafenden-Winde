// Fahrten und Schwenks fuer die grossen Augenblicke der Geschichte. Masse im Rahmen des Orts, +x zeigt vom Ort weg.
#include "Regie.h"

namespace aether {
const std::vector<FilmFahrt>& filmFahrten() {
	static const std::vector<FilmFahrt> v = {
		// Der letzte Stich: ueber die Laternen zum Rahmen, dann hinauf zum Loch in der Sonne
		{"szene.5.naht", 0, "", {13.f, -6.5f, 6.2f}, {5.4f, -2.6f, 2.3f}, {0, 0, 1.5f}, 6.f, 46},
		{"szene.5.naht", 6, "", {2.9f, 1.1f, 1.5f}, {2.3f, .6f, 1.6f}, {-1.15f, 0, 1.7f}, 4.f, 40},
	}; return v;
}
} // namespace aether
