// Orte hinter den Portalen entstehen erst, wenn jemand hinuebergeht, und vergehen, wenn der Letzte fort ist. So kostet keiner von ihnen Startzeit oder Speicher.
// Der Gastgeber braucht dort nur feste Koerper und Lichter (auch wenn bloss ein Mitspieler drueben ist), Netze und Pflanzen haengt nur an, wer selbst dort steht.
#pragma once
#include "Aether/World.h"
#include <functional>

namespace aether {
AETHERIACORE_API int fernTeile(Fern f); AETHERIACORE_API void fernTeil(World& o, Fern f, int k); // der Reihe nach in eine leere Welt; der letzte Teil baut die Kollision
AETHERIACORE_API void fernWelt(World& o, Fern f, const Terrain* verdeckung = nullptr);           // alles auf einmal. verdeckung: Umgebungslicht je Ecke mitrechnen (teuer)
AETHERIACORE_API void fernAn(World& w, World& o, Fern f, size_t licht); AETHERIACORE_API void fernAb(World& w, size_t licht); // Netze an- und abhaengen, Lichter ab Platz licht einschieben
struct FernStand {
	std::shared_ptr<World> bau; Fern wird = Fern::Kein; int teil = 0; // im Bau
	std::vector<Light> licht[kFernOrte]; float leer[kFernOrte] = {}; int stock = 0 /* Turm: dieses Stockwerk steht gerade */, stockBau = 0 /* dieses entsteht */, stockHang = 0 /* dieses haengt in der Welt */, riss = 0, rissBau = 0, rissHang = 0; /* dasselbe fuer die Risse */ Fern vorab = Fern::Kein; float vorabT = 0; // Gast: schon bauen, waehrend der Gastgeber ihn hinueberbringt
	bool ruhig = false;  // mit Bild: je Schritt nur ein Stueck, der Vorhang bleibt solange zu. Sonst alles auf einmal
	std::function<void(Fern, World&)> verdeckung; // vorgerechnetes Umgebungslicht einsetzen (Browser)
	float fortschritt() const { return wird == Fern::Kein ? 0.f : float(teil) / float(fernTeile(wird)); }
};
} // namespace aether
