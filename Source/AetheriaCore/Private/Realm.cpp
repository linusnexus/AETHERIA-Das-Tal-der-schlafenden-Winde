#include "Aether/Realm.h"
#include "Aether/Fern.h"

namespace aether {
const char* realmName(Realm r) { static const char* const n[] = {"Lärchenfall", "Elysara", "Umbrael"}; return n[size_t(r) % 3]; }

Air airAt(V3 cam, V3 sunDir, float hour, float rain, float cloud, float dusk_) {
	Air a; a.heaven = smooth(kDeckZ - 30.f, kDeckZ + 40.f, cam.z); const float blass = smooth(-880.f, -940.f, cam.z) * smooth(-1720.f, -1660.f, cam.z); /* Spiegelreich: Tag und Nacht des Tals, nur bleich */ a.abyss = smooth(8.f, -52.f, cam.z) * (1 - blass); // im Schlund wird es allmaehlich dunkel
	a.veil = sat(1.f - std::fabs(cam.z - kDeckZ) / kDeckHalf); a.veil = a.veil * a.veil * (3 - 2 * a.veil);
	const float sturm = smooth(kSturmZ, kSturmZ + 60.f, cam.z); const bool dark = hour < 5.4f || hour > 20.2f; a.night = dark ? 1.f : 1.f - smooth(.03f, .17f, sunDir.z); a.night = std::max(a.night, .80f * dusk_); a.over = sat(rain * .9f + (cloud - .3f) * .45f) * std::max(1 - a.heaven, sturm) * (1 - a.abyss); a.over = std::max(a.over, .42f * blass); // ueber den Wolken regnet es nicht, ausser im Sturmreich
	const float low = sat(1.f - std::fabs(sunDir.z) * 2.6f); auto mixc = [](Col p, Col q, float t) { return Col{mix(p.r, q.r, t), mix(p.g, q.g, t), mix(p.b, q.b, t), 1}; }; auto mul = [](Col p, float k) { return Col{p.r * k, p.g * k, p.b * k, 1}; };
	const Col noon = mixc({2.25f, 1.86f, 1.36f, 1}, {1.92f, 1.62f, 1.24f, 1}, a.heaven), dusk = mixc({2.5f, 1.25f, .6f, 1}, {2.3f, 1.2f, .68f, 1}, a.heaven), moon = mixc({.16f, .24f, .42f, 1}, {.24f, .3f, .54f, 1}, a.heaven);
	a.sun = mul(mixc(mixc(noon, dusk, low), moon, a.night), (1 - a.over * .86f) * (1 - a.abyss));
	const float warm = low * (1 - a.night); Col f = mixc(mixc({.62f, .78f, .86f, 1}, {.045f, .075f, .15f, 1}, a.night), {1.05f, .62f, .36f, 1}, warm * .5f); f = mixc(f, mul({.5f, .66f, .86f, 1}, 1 - a.night * .93f), .45f);
	const Col up = mixc(mixc({.42f, .56f, .84f, 1}, {1.02f, .66f, .52f, 1}, warm * .6f), {.055f, .075f, .17f, 1}, a.night); f = mixc(f, up, a.heaven); f = mixc(f, mixc({1.02f, .98f, .95f, 1}, {.09f, .11f, .19f, 1}, a.night), a.veil * .8f); a.fog = mixc(f, {.032f, .042f, .104f, 1}, a.abyss);
	a.fogK = mix(.00095f + .0016f * a.over, .00055f, a.heaven); a.fogK = mix(a.fogK, .0042f, a.abyss); a.fogK = mix(a.fogK, .11f, a.veil); a.wind = mix(mix(1.f + rain, 1.3f, a.heaven * (1 - sturm)), .35f, a.abyss); return a;
}
} // namespace aether
