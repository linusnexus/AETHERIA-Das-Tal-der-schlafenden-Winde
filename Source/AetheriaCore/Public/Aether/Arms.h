// Die acht Waffenarten: Zuege als Zahlen, Abwehr, gefuehrte Waffe je Figur. Docs/Ausbau.md Abschnitt 5.
#pragma once
#include "Aether/Modul.h"

namespace aether {
struct AETHERIACORE_API Arms : Modul {
	static constexpr const char* key = "waffen";
	Arm arm(const Game& g, int pl) const;                 // gefuehrte Art
	Took guard(Game& g, int pl, const Bite& b);           // Block und Parade vor dem Treffer; None: nichts abgewehrt
};
} // namespace aether
