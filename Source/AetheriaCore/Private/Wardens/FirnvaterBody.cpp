// Firnvater: Gletscherblau und Fels, ein Bart aus Zapfen bis auf die Brust, Stierhoerner, ein Hammer aus Findling. Auf den Schultern der Gletscher, darin tote Tannen und die, die er behalten hat
#include "BauZier.h"

namespace aether { using namespace bau;
static void firnvaterZier(Zier& Z) {
	const float u = Z.u; const Col eis{.32f, .50f, .62f, 1}, firn{.72f, .82f, .88f, 1}, fels{.16f, .17f, .19f, 1}, tot{.20f, .15f, .11f, 1};
	for (int s = 0; s < 2; ++s) { const float v = s ? 1.f : -1.f; const V3 m = Z.J[Z.arm(s, 0)] + Z.P(-.15f, .15f * v, .55f); Z.scholle(m, {2.2f, 1.9f, 1.0f}, 13, 1.45f, Z.brust, eis, Stoff::Eis); Z.scholle(m + Z.P(.3f, .2f * v, -.1f), {2.4f, 2.2f, .8f}, 8, .95f, Z.brust, fels, Stoff::Stein); Z.scholle(m + Z.P(-.6f, -.3f * v, .4f), {1.6f, 1.6f, .9f}, 6, .9f, Z.brust, firn, Stoff::Eis); }
	Z.tanne(Z.P(-1.1f, -1.7f, 8.0f), {-.35f, -.30f, 1}, 3.6f, Z.brust, tot); Z.tanne(Z.P(-1.5f, .5f, 8.1f), {-.55f, .12f, 1}, 4.4f, Z.brust, tot); Z.tanne(Z.P(-.8f, 2.0f, 8.0f), {-.10f, .45f, 1}, 2.7f, Z.brust, tot);
	Z.schaedel({Z.J[Z.arm(0, 0)] + Z.P(.95f, -.25f, .35f), qYaw(-.4f) * qPitch(.15f)}, .62f * u, Z.brust, {.50f, .52f, .50f, 1}); Z.schaedel({Z.J[Z.arm(1, 0)] + Z.P(.80f, .55f, .10f), qYaw(.7f) * qPitch(-.2f)}, .55f * u, Z.brust, {.46f, .48f, .47f, 1}); // die Erfrorenen
	const V3 a = Z.J[Z.arm(1, 0)] + Z.P(.5f, .3f, .3f); Z.fremdarm({a, a + Z.P(.7f, .35f, .3f), a + Z.P(1.5f, .25f, -.25f)}, .19f, Z.brust, {.30f, .36f, .40f, 1}, fassung(Stoff::Fleisch)); const V3 b = Z.J[Z.arm(0, 0)] + Z.P(-.3f, -.6f, .7f); Z.fremdarm({b, b + Z.P(.1f, -.4f, .9f), b + Z.P(.5f, -.3f, 1.7f)}, .18f, Z.brust, {.30f, .36f, .40f, 1}, fassung(Stoff::Fleisch));
	for (int i = 0; i < 3; ++i) { const float w = (float(i) - 1) * .8f; const V3 d{std::cos(w), std::sin(w), 0}, o = Z.raus(Z.P(-.4f, 0, 4.7f), d, 2.6f); Mesh S; schale(S, o, norm(d * .35f + V3{0, 0, -1}), d, 1.9f * u, 1.25f * u, .24f * u, .4f, .05f, .3f, Z.n(7, 4, 2), fels, .06f, .3f, uint32_t(i)); Z.starr(S, fassung(Stoff::Stein), Z.becken); } // Schurz aus Schiefer
}
std::unique_ptr<WardenLook> firnvaterLook(int i) { static const Aussehen a = [] { Aussehen q; q.wesen = Wesen::Frost; q.haut = Stoff::Eis; q.ruestung = Stoff::Stein; q.farbe = ton(0x4f7892); q.zweite = ton(0x4a5058); q.glut = {.55f, .86f, 1.f}; q.kopf = Kopf::Schaedel; q.horn = Horn::Stier; q.behang = {Behang::Platten, Behang::Eiszapfen, Behang::Kristalle}; q.saat = 47; q.arme = 2; q.beine = true; q.breit = 1.32f; q.buckel = .62f; q.dick = 1.28f; q.armlang = 1.12f; q.bauch = .30f; q.rechts = Waffe::Hammer; q.links = Waffe::Klaue; q.kopfmass = 1.08f; q.bart = 2.3f;
	q.borsten = 1.0f; q.haar = {.44f, .50f, .55f}; q.hauer = 1.f; q.koepfeAmGurt = 4; q.gespickt = 5; q.eigen = firnvaterZier; return q; }(); return aufrecht(i, a); }
} // namespace aether
