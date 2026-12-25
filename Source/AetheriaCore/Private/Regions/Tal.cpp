// Laerchenfall: das Tal selbst. Himmel und Wetter bleiben, wie sie immer waren.
#include "Regions.h"

namespace aether {
const RegionBook& regionTal() {
	static const RegionBook b{{"tal", "Lärchenfall", "Drei Bäche, vier Winde, ein Webstuhl. Von hier geht alles aus.", Land::Tal, 1, 10, "", ""}, {}, [](const Clime& c) { Weather2 w; w.rain = c.rain; w.cloud = c.cloud; return w; },
		{{"mahlgast", "Der alte Mühlplatz", "Hier wurde einmal gemahlen. Seither dreht sich der Stein allein.", 5}, {"tal.rast1", "Rastlicht am Nordwestpass", "", 0}, {"tal.dorf", "Rastlicht am Dorfplatz", "", 0}, {"tal.see", "Rastlicht am Bergsee", "", 0}, {"tal.bach", "Rastlicht bei den drei Stegen", "", 0}, {"tal.nord", "Rastlicht unter der Nordkanzel", "", 0}, {"tal.sued", "Rastlicht unter der Südkanzel", "", 0}}};
	return b;
}
} // namespace aether
