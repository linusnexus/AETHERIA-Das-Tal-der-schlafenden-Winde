// Koerperbau der Tiere: Gelenke, Muskeln, Kopf und Zeichnung je Art. Die Haltung rechnet FaunaGeo.cpp.
#pragma once
#include "Aether/Fauna.h"
#include "Aether/Pelt.h"
#include <array>

namespace aether {
enum Bone : uint8_t { Pel, Loi, Rib, Nk0, Nk1, Sku, Jaw, Ta0, Ta1, Ta2, Ta3, Ta4, Leg0 };              // Becken, Lende, Brustkorb, Hals, Schaedel, Kiefer, Schwanz
enum LegBone : uint8_t { Thi, Shi, Met, Foo, Bla, Hum, Rad, Can, Han, LegN };                           // hinten: Oberschenkel, Unterschenkel, Mittelfuss, Zehen; vorne: Schulterblatt, Oberarm, Unterarm, Mittelhand, Zehen
constexpr int kBones = int(Leg0) + 2 * int(LegN); constexpr int legBone(int side, int k) { return int(Leg0) + side * int(LegN) + k; } // side 1: rechts (+y)

struct EarForm { V3 base; float len, wide, out, fwd, cup; int form; /* 0 spitz, 1 lanzett, 2 rund */ float hair; };
struct EyeForm { V3 from, dir; float r, up, low, tilt; int pupil; Col iris; bool glow; float sink = .52f; };
struct Rig { // Gelenke der rechten Seite in Ruhelage, Meter bei Groesse 1; +x vorne
	V3 pel, loi, rib, nb, nm, sk, jaw, tail, tailDir; float tailL = .1f, headL = .15f; V3 hip, kne, hoc, bal, toe, bla, sho, elb, wri, han, fin;
	float belly = 0; /* tiefster Punkt des Rumpfs */ float stride = 1, lift = .13f; bool hoof = false, fold = false /* legt die Vorderbeine unter */; float rump = 0; /* tiefster Punkt des Beckens */ float seam = 0, headDown = -.2f; EarForm ear; EyeForm eye; V3 eyeC, eyeX, eyeZ, eyeD; /* rechtes Auge am Schaedel: Mitte, vorne, oben, aussen */ std::array<V3, 24> lidO{}, lidN{}; std::array<Col, 24> lidC{}; /* Lidrand auf der Haut */ V3 nose, noseR; Col noseC, lid, earOut, earIn, claw; V3 nail[2][4]; /* Krallenansatz rechts: hinten, vorne */ float paw = 0; float tailUp = -.4f, tailTip = .1f; Pelt pelt;
};
const Rig& rig(Kin k); const Rig& greifRig(); // der Sonnengreif ist keine Art, sondern einer
} // namespace aether
