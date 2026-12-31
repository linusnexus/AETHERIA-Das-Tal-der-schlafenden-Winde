// Hallgrund: Stadt der Zwerge im Berg, davor der Vorplatz. Solange houses leer ist, wird das Dorf uebersprungen.
#include "Aether/Hamlet.h"

namespace aether {
HamletDef hamletZwergenstadt() {
	HamletDef d; d.id = "hallgrund"; d.name = "Hallgrund"; d.site = "dorf.zwerge";
	return d;
}
} // namespace aether
