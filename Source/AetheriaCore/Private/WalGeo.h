// Gestalt des Himmelswals fuer die Buehne: ein Netz fuer den Leib, eines fuer alles, was darauf waechst und steht. Dieselben Knochen wie die Biegung in Fahrt.h.
#pragma once
#include "Aether/Skin.h"
#include "Aether/Wal.h"

namespace aether {
struct WalRegung {
	float atem = 0 /* -1 aus .. 1 voll */, gesang = 0 /* 0..1 */, nacht = 0, nass = 0; // Zustand der Haut
	float lid[2] = {0, 0} /* 0 offen .. 1 zu */; V3 blick[2] /* Richtung in Ruhelage, Laenge 0: geradeaus */; // links, rechts
	float muschel = 1 /* 0 zu .. 1 offen */; bool perle = true;
};
const std::shared_ptr<const SkinMesh>& walLeib(); const std::shared_ptr<const SkinMesh>& walBewuchs(); // Web/bild/haut/wal.glsl und walbau.glsl
V3 walAuge(int seite /* 0 links, 1 rechts */);                                                             // Mitte des Augapfels, Ruhelage
void walPose(const FahrtLage& l, const WalRegung& r, BodyCall& leib, BodyCall& bau);
} // namespace aether
