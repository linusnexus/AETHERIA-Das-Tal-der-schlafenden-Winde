// Hochlaub: Riesenbaeume, darin und darauf Stuben, Plattformen, Haengebruecken. Solange houses leer ist, wird das Dorf uebersprungen.
#include "Aether/Hamlet.h"

namespace aether {
HamletDef hamletElfendorf() {
	HamletDef d; d.id = "hochlaub"; d.name = "Hochlaub"; d.site = "dorf.elfen";
	return d;
}
} // namespace aether
