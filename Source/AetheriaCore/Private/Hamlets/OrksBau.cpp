// Hauerfels: Dorf der Orks in der Aschelande. Solange houses leer ist, wird das Dorf uebersprungen.
#include "Aether/Hamlet.h"

namespace aether {
HamletDef hamletOrkdorf() {
	HamletDef d; d.id = "hauerfels"; d.name = "Hauerfels"; d.site = "dorf.orks";
	return d;
}
} // namespace aether
