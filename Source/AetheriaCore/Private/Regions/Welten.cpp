// Elysara und Umbrael: Himmel und Luft gehoeren den Welten selbst (airAt), hier bleiben alle Faktoren auf 1.
#include "Regions.h"

namespace aether {
const RegionBook& regionElysara() {
	static const RegionBook b{{"elysara", "Elysara", "Gärten über den Wolken. Gegossen wird von unten.", Land::Count, 32, 34, "himmel.offen", "Noch steht die Wassersäule nicht, die nach oben trägt."}, {}, calm,
		{{"elysara.dorf", "Rastlicht von Seraphina", "", 0}, {"elysara.krone", "Rastlicht vor dem Sonnenrad", "", 0}}};
	return b;
}
const RegionBook& regionUmbrael() {
	static const RegionBook b{{"umbrael", "Umbrael", "Unter dem Fels beginnt ein zweiter Himmel. Er hat nur kein Wetter.", Land::Count, 28, 31, "umbrael.offen", "Der Grund der Grotte ist noch geschlossen."}, {}, calm,
		{{"umbrael.dorf", "Rastlicht von Nocthollow", "", 0}, {"umbrael.halle", "Rastlicht vor der Thronhalle", "", 0}}};
	return b;
}
} // namespace aether
