// Leben in Laerchenfall und Valdoria: dieselben Dinge wie in den acht Doerfern (Leben.h), hier von Hand gestellt, je Haus nach den Leuten, die darin wohnen.
// Jedes Haus bekommt ein eigenes Netz «<haus>.fein», das der Zeichner nur aus der Naehe zeigt.
#include "Leben.h"
#include "Aether/Layout.h"

namespace aether::leben {
void stelle(Kit& k, const Teil& t, const Stil& S, V3 p, float grad);
using namespace layout;
struct Alt { const char* haus; int gebiet; std::vector<Ding> dinge; }; // Rahmen des Hauses wie in Village.cpp und Folk.cpp; grad: 0 an der Westwand, 90 Sued, 180 Ost, -90 Nord
static const std::vector<Alt>& alt() {
	constexpr float a = kMillF1, b = kMillF2, c = kMillF3; static const std::vector<Alt> t = {
		{"weberei", 0, {{"seile", {-4.75f, -2.4f, 0}, 0}, {"zangen", {-4.75f, 1.2f, 0}, 0}, {"besen", {4.75f, .72f, 0}, 180}, {"saecke", {-1.6f, -3.75f, 0}, 90}, {"holzkorb", {-.5f, -3.75f, 0}, 90}, {"stroh", {-1.f, .2f, 0}, 20}, // Getriebestube
			{"pfannen", {1.9f, 3.75f, a}, -90}, {"bild", {1.62f, -3.75f, a}, 90}, {"mantel", {.48f, -3.75f, a}, 90}, {"kranz", {-4.75f, .1f, a}, 0}, {"truhe", {4.75f, -1.95f, a}, 180}, {"spinnrad", {-4.75f, .75f, a}, 0}, {"katze", {2.3f, 3.0f, a}, -90}, {"holzkorb", {2.5f, 3.75f, a}, -90}, {"brot", {-2.25f, -1.6f, a + .76f}, 0}, {"fell", {2.4f, -3.05f, a}, 180}, // Wohnstube
			{"scheren", {.8f, -3.75f, b}, 90}, {"naeh", {-3.65f, -2.0f, b + .86f}, 90}, {"garn", {4.75f, -2.55f, b}, 180}, {"puppe", {4.75f, -3.3f, b}, 180}, {"fetzen", {-2.35f, -1.6f, b}, 0}, {"spinnrad", {1.75f, 3.75f, b}, -90}, {"teppich", {1.75f, 3.75f, b}, -90}, // Webstube
			{"buecher", {-4.75f, -2.6f, c}, 0}, {"fell", {-3.1f, -.55f, c}, 0}}},
		{"lager", 0, {{"kerben", {1.12f, -3.25f, 0}, 90}, {"seile", {1.98f, -3.25f, 0}, 90}, {"besen", {-1.12f, -3.25f, 0}, 90}, {"saecke", {3.4f, 3.25f, 0}, -90}, {"stroh", {.2f, -.9f, 0}, 50}, {"garbe", {-4.25f, -1.6f, 3.f}, 0}, {"leiter", {4.25f, -.9f, 3.f}, 180}, {"stroh", {-.6f, -.6f, 3.f}, 10}}},
		{"zimmerei", 0, {{"arbeit", {-3.2f, -1.15f, .88f}, 0}, {"tee", {-3.05f, -1.85f, .88f}, 0}, {"holzkorb", {-4.75f, 2.0f, 0}, 0}, {"reisig", {-1.4f, -3.75f, 0}, 90}, {"hobel", {-4.75f, .95f, 0}, 0}, {"spaene", {2.6f, -.55f, 0}, 0}, {"spaene", {-2.1f, -1.1f, 0}, 40}, {"spaene", {-3.4f, .9f, 0}, 80}, {"seile", {4.75f, -3.2f, 0}, 180}, {"besen", {4.75f, 2.55f, 0}, 180}, {"leiter", {3.4f, -3.75f, 0}, 90},
			{"truhe", {4.75f, 1.3f, 3.f}, 180}, {"mantel", {-4.75f, 1.35f, 3.f}, 0}, {"schnitz", {-4.75f, -1.35f, 3.f}, 0}, {"fell", {2.35f, -1.8f, 3.f}, 180}, {"gedeck", {-2.95f, -.55f, 3.75f}, 0}}},
		{"wohnhaus", 0, {{"pfannen", {3.55f, .68f, 0}, 180}, {"holzkorb", {3.55f, .75f, 0}, 180}, {"kraeuter", {2.5f, -3.05f, 0}, 90}, {"stiefel", {2.f, -3.05f, 0}, 90}, {"kommode", {3.55f, -2.2f, 0}, 180}, {"bild", {-3.55f, .72f, 0}, 0}, {"bord", {-3.55f, -2.2f, 0}, 0}, {"gedeck", {-1.6f, -1.05f, .74f}, 0}, {"brot", {-2.35f, -1.05f, .74f}, 0}, {"katze", {-.4f, -.2f, 0}, 180},
			{"truhe", {3.55f, 1.05f, 2.7f}, 180}, {"buecher", {-3.55f, -2.45f, 2.7f}, 0}, {"kranz", {-3.55f, -.82f, 2.7f}, 0}, {"seile", {-3.55f, 1.05f, 2.7f}, 0}, {"karte", {3.55f, 1.05f, 2.7f}, 180}, {"fell", {-.75f, -1.5f, 2.7f}, 180}}},
		{"turm", 0, {{"seile", {1.4f, -2.64f, 0}, 90}, {"besen", {2.1f, -2.64f, 0}, 90}, {"kerben", {-2.64f, -1.2f, 0}, 0}, {"zangen", {2.64f, -.98f, 4.f}, 180}, {"mantel", {-2.64f, -1.15f, 8.f}, 0}, {"bild", {2.64f, 1.02f, 8.f}, 180}, {"fell", {.8f, -.2f, 8.f}, 180}, {"schreib", {-2.05f, .1f, 8.76f}, 0}, {"tee", {-2.05f, .62f, 8.76f}, 0}}},
		// Valdoria. h0 Ragna fischt und Elin flickt Netze, h1 Corvin behaut Steine, h2 Oda erzaehlt, h3 Mattis baut Boote
		{"dorf.valdoria.h0", 1, {{"netzhaufen", {-3.55f, 1.5f, 0}, 0}, {"reuse", {-3.55f, -2.45f, 0}, 0}, {"bord", {-3.55f, -2.2f, 0}, 0}, {"stiefel", {2.f, -3.05f, 0}, 90}, {"brot", {-1.45f, -1.1f, .74f}, 0}, {"truhe", {3.55f, 1.05f, 2.7f}, 180}, {"seile", {-3.55f, 1.2f, 2.7f}, 0}, {"fell", {1.45f, -1.4f, 2.7f}, 180}, {"garn", {-3.55f, -2.45f, 2.7f}, 0}}},
		{"dorf.valdoria.h1", 1, {{"zangen", {-3.55f, -1.95f, 0}, 0}, {"sand", {-1.2f, 1.1f, 0}, 0}, {"stiefel", {2.f, -2.75f, 0}, 90}, {"kerben", {2.f, -2.75f, 0}, 90}, {"buecher", {-3.55f, -2.45f, 0}, 0}, {"kranz", {3.55f, 1.3f, 0}, 180}, {"fell", {1.4f, 1.85f, 0}, 180}, {"kohlestaub", {2.45f, .2f, 0}, 0}}},
		{"dorf.valdoria.h2", 1, {{"buecher", {-2.95f, .9f, 0}, 0}, {"teppich", {-2.95f, .9f, 0}, 0}, {"katze", {1.85f, 1.f, 0}, 180}, {"spinnrad", {2.95f, -1.85f, 0}, 180}, {"garn", {1.75f, -2.55f, 0}, 90}, {"bild", {2.95f, 1.45f, 0}, 180}, {"kerze", {.25f, 2.25f, .44f}, 0}}},
		{"dorf.valdoria.h3", 1, {{"saege", {-3.55f, 1.55f, 0}, 0}, {"hobel", {-3.55f, 1.25f, 0}, 0}, {"spaene", {-2.3f, 1.3f, 0}, 0}, {"reisig", {-3.55f, -2.45f, 0}, 0}, {"leiter", {1.8f, -3.05f, 0}, 90}, {"stiefel", {2.55f, -3.05f, 0}, 90}, {"koffer", {3.55f, 1.05f, 2.7f}, 180}, {"schnitz", {-3.55f, 1.2f, 2.7f}, 0}, {"laeufer", {1.45f, -1.4f, 2.7f}, 180}}}};
	return t;
}
void haus(World& w, const std::string& id, const Xf& X) { // nach allen uebrigen Bauten: geo() verschiebt die Gruppen
	for (const Alt& a : alt()) if (id == a.haus) { Kit k(w.geo(id + ".fein"), X, 0); for (const char* c = a.haus; *c; ++c) k.rng = Rng(k.rng.next() * 31u + uint32_t(*c)); for (const Ding& d : a.dinge) if (const Teil* t = teil(d.name)) stelle(k, *t, stil(a.gebiet), d.p, d.grad); }
}
} // namespace aether::leben
