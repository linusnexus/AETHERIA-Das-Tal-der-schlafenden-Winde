// Frachtpaket am Kastendrachen: Bahn ueber dem Dorf, Heranziehen mit dem Lichtfaden, Inhalt, Briefe im Lagerhaus
#include "Aether/Parcel.h"
#include "Aether/Game.h"
#include "Arch.h"

namespace aether {
using namespace layout;

const std::vector<ParcelGift>& parcelGifts() {
	static const std::vector<ParcelGift> g = {
		{"aus dem Wolkenarchipel", "garn", 3, "Drei Rollen Leinengarn", "«Wir haben eine Glocke gehört, von ganz unten. Zwanzig Jahre lang war da nur Wind. Wer immer geläutet hat: Hier ist Garn. Bitte nicht wieder aufhören.»"},
		{"aus dem Nebelwald", "bretter", 4, "Vier Lärchenbretter", "«Zwei Winter getrocknet, ein Sommer im Nebel. Sie knarren noch ein wenig, das ist Heimweh.»"},
		{"vom Spiegelsee", "gemuese", 2, "Zwei Körbe Gemüse", "«Unsere Rüben wachsen doppelt, einmal oben und einmal im Wasser. Wir schicken euch die von oben.»"},
		{"vom Glasgrat", "ziegel", 4, "Vier Ziegel", "«Die Ziegel klingen, wenn man sie anschlägt. Baut etwas daraus, das man hört.»"},
		{"aus dem Wolkenarchipel", "seil", 1, "Ein Brückenseil", "«Bei uns ist alles mit Seil verbunden, auch die Nachbarn. Ein Ende schicken wir euch.»"},
		{"aus dem Nebelwald", "flachs", 3, "Drei Bündel Flachs", "«Im Nebel geröstet. Er riecht nach Pilzen, aber das verspinnt sich.»"},
		{"vom Spiegelsee", "krug", 2, "Zwei Tonkrüge", "«Einer ist für Wasser, einer für den Fall, dass jemand zu Besuch kommt. Wir üben schon.»"},
		{"vom Glasgrat", "segeltuch", 1, "Eine Bahn Segeltuch", "«Vom ersten Drachen, der bei uns oben blieb. Jetzt sind es sieben. Schickt mehr Wind.»"},
	};
	return g;
}
const ParcelGift& parcelGift(int i) { const auto& g = parcelGifts(); return g[size_t(std::max(0, i)) % g.size()]; }

// ------------------------------------------------------------------ Bahn
float parcelNext(float now) { const float d = std::floor(now / 24), h = now - d * 24; return h < kParcelFirst ? d * 24 + kParcelFirst : h > 16.2f ? (d + 1) * 24 + kParcelFirst : now; }
static float leaveOf(float ab) { return std::floor(ab / 24) * 24 + kParcelLeave; }
bool parcelDue(float ab, float now) { return ab > 0 && now >= ab && now <= leaveOf(ab) + kParcelOut; }
V3 parcelPath(float ab, float now, double time) {
	const float u = now - ab, a = 2.4f + kTau * u / 2.4f, s = float(std::fmod(time, 3600.)); const V3 c = kSquare + V3{-9.f, -2.f, 0};
	// im Osten hoeher: dort liegt das Seil der Frachtgondel darunter
	const V3 ring = c + V3{std::cos(a) * 27.f, std::sin(a) * 25.f, 17.2f + 1.3f * std::sin(a * 1.7f) + 2.8f * smooth(.35f, .95f, std::cos(a))}; const float in = smooth(0, kParcelIn, u), out = smooth(0, kParcelOut, now - leaveOf(ab));
	const V3 p = mix(mix(c + V3{-215.f, 46.f, 64.f}, ring, in), c + V3{-205.f, -52.f, 88.f}, out); return p + V3{.35f * std::sin(s * .61f), .35f * std::sin(s * .47f + 1), .28f * std::sin(s * .83f)};
}

// ------------------------------------------------------------------ Regeln
bool Game::parcelThere() const { return parcel.p.z > -500 && (parcel.who >= 0 || parcel.loose || parcelDue(f.get("paket.ab"), day * 24 + hour)); }
bool Game::parcelAim(int pl) const {
	if (!parcelThere() || pl < 0 || pl >= int(players.size())) return false; const Player& P = players[size_t(pl)]; const float reach = powerDef(Power::Thread).range; const V3 chest = P.m.p + V3{0, 0, 1.35f}, d = norm(P.aim), o = P.eye + d * std::max(0.f, dot(chest - P.eye, d));
	const V3 at = parcel.p - V3{0, 0, .4f}; const float L = dist(at, chest); if (L > reach + 1 || L < 1.2f) return false; bool on = false; for (V3 q : {at, parcel.p + V3{0, 0, kParcelKite}}) { const V3 v = q - o; const float t = dot(v, d); on |= t > .5f && len(v - d * t) < .8f + .03f * t; }
	return on && !world.col.ray(chest, (at - chest) * (1 / L), std::max(0.f, L - .7f), true).hit;
}
void Game::parcelDrop(const char* why) {
	if (parcel.who < 0) return; const int pl = parcel.who; parcel.who = -1; parcel.t = parcel.block = 0; parcel.loose = true; emit(EvKind::Effect, -1, parcel.p, "paket.los"); emit(EvKind::Sound, -1, parcel.p, "paket.los"); if (why && *why) emit(EvKind::Toast, pl, parcel.p, why);
}
void Game::parcelCatch(int pl) {
	const Player& P = players[size_t(pl)]; const int i = int(f.get("paket.zahl")); const ParcelGift& q = parcelGift(i); const std::string good = q.good; const int room = good == "garn" || good == "flachs" ? q.n : good == "seil" || good == "segeltuch" ? 2 * q.n : 0; const bool full = room && storeUsed(f) + room > storeCap(f); // volles Lager: Bretter brauchen dort keinen Platz
	f.add(full ? "bretter" : good, float(full ? 3 : q.n)); f.set("paket.zahl", float(i + 1)); f.add("handel", 1); f.set("paket.ab", (std::floor((day * 24 + hour) / 24) + 1) * 24 + kParcelFirst); const V3 at = parcel.p; parcel = ParcelState{}; parcel.p = at; refresh();
	emit(EvKind::Effect, -1, at, "paket.fang", P.id, float(pl)); emit(EvKind::Sound, -1, at, "paket.fang"); emit(EvKind::Step, -1, at, std::string("Ein Paket ") + q.from, std::string(full ? "Drei Lärchenbretter. Für mehr ist im Lager kein Platz." : std::string(q.what) + ".") + " Der Brief hängt im Lagerhaus."); if (P.m.grounded()) emit(EvKind::Dialog, pl, at, "", q.letter);
}
void Game::tickParcel(float dt) {
	const float now = day * 24 + hour; ParcelState& s = parcel;
	if (authority && f.has("glocke.1")) { const float ab = f.get("paket.ab"); if (ab <= 0) f.set("paket.ab", parcelNext(now + .4f)); else if (s.who < 0 && !s.loose && now > leaveOf(ab) + kParcelOut) f.set("paket.ab", parcelNext(now + .1f)); }
	const float ab = f.get("paket.ab"); const bool due = parcelDue(ab, now); if (!due && s.who < 0 && !s.loose) { s.p = {0, 0, -1e3f}; s.v = {}; return; } const V3 way = due ? parcelPath(ab, now, time) : s.p + V3{-20, 0, 8}, old = s.p;
	if (s.who >= 0) { // am Faden
		s.t += dt; const Player* P = s.who < int(players.size()) && players[size_t(s.who)].used ? &players[size_t(s.who)] : nullptr; if (!P) { parcelDrop(""); return; }
		const V3 chest = P->m.p + V3{0, 0, 1.35f}, hand = P->m.p + yawDir(P->m.yaw) * .75f + V3{0, 0, 1.45f}, d = hand - s.p; const float L = len(d);
		if (s.t < kParcelTug) { s.v = damp(s.v, norm(d) * (1.6f * smooth(.14f, kParcelTug, s.t)), 6, dt); s.p += s.v * dt; }
		else { const float beat = .82f + .30f * std::sin(kTau * ((s.t - kParcelTug) * 1.55f * 2 - .12f)); /* jeder Handgriff ein Ruck */ const V3 want = norm(d) * std::min(12.5f, 1.4f + 2.3f * L) * mix(1.f, beat, smooth(3, 8, L)); s.v = damp(s.v, want + P->m.v * smooth(9, 2, L), 4.2f, dt); s.p += clampLen(s.v * dt, std::max(L, .01f)); if (L > 2.5f) s.p.z = std::max(s.p.z, world.terrain.height(s.p.x, s.p.y) + 1.1f); }
		{ const V3 at = s.p - V3{0, 0, .3f}, w = at - chest; const float l = len(w); const RayHit h = l > 1.6f ? world.col.ray(chest, w * (1 / l), l - .9f, true) : RayHit{}; s.block = h.hit ? s.block + dt : 0.f; }
		if (!authority) { if (s.t > 14) { s.who = -1; s.loose = true; } return; }
		if (s.block > .45f) parcelDrop("Da steht etwas im Weg. Das Paket treibt zurück."); else if (L > kParcelLine) parcelDrop("Der Faden ist zu lang geworden. Das Paket treibt zurück."); else if (s.t > 12) parcelDrop("Das Paket ist dir entglitten."); else if (s.t > kParcelTug && L < .8f) parcelCatch(s.who); return;
	}
	if (s.loose) { const V3 d = way - s.p; s.v = damp(s.v, clampLen(d * .7f, 8.f), 1.6f, dt); s.p += s.v * dt; s.p.z = std::max(s.p.z, world.terrain.height(s.p.x, s.p.y) + 1.4f); if (len(d) < .6f) s.loose = false; if (!due && dist(s.p, kSquare) > 230) { s = ParcelState{}; return; } }
	else { s.p = way; s.v = old.z > -500 && dt > 0 ? clampLen((way - old) * (1 / dt), 12) : V3{}; }
	if (authority) for (size_t i = 0; i < players.size(); ++i) if (players[i].used && dist(players[i].m.p + V3{0, 0, 1.2f}, s.p - V3{0, 0, .4f}) < 1.75f) { parcelCatch(int(i)); return; } // im Flug gegriffen
}

// ------------------------------------------------------------------ Aussehen
void parcelGeo(Kit& k) {
	const Col linen = hex(0xb79c6e), rope = hex(0x8a6b45), oak = hex(0x8a6040), dark = hex(0x5a3d2a), brass = hex(0xb8863c); Col tuch = linen; tuch.a = 0;
	k.box(Mat::Cloth, {0, 0, -.52f}, {.40f, .29f, .24f}, tuch, .07f); k.box(Mat::Cloth, {-.04f, .01f, -.255f}, {.29f, .20f, .045f}, k.vary(tuch, .05f), .035f); Col b = hex(0x7f9aa0); b.a = 0; Arch::bolt(k, {.02f, -.02f, -.165f}, {0, 1, 0}, .52f, .075f, b);
	// Naht mit Kreuzstichen, zwei Flicken und das Zeichen der Absender: ein Drachen ueber drei Wellen, auf beiden Laengsseiten
	const Col ink = {.16f, .24f, .30f, 0}, garn = {.36f, .24f, .15f, 0}; for (float s : {-1.f, 1.f}) { const float y = s * .2925f; auto q4 = [&](V2 e0, V2 e1, V2 e2, V2 e3, Col q) { k.quad(Mat::Cloth, {e0.x * s, y, e0.y}, {e1.x * s, y, e1.y}, {e2.x * s, y, e2.y}, {e3.x * s, y, e3.y}, q, true); };
		for (int i = 0; i < 13; ++i) { const float x = -.30f + .05f * float(i); for (float g : {-1.f, 1.f}) q4({x - .014f, -.695f - g * .014f}, {x - .008f, -.695f - g * .017f}, {x + .014f, -.695f + g * .014f}, {x + .008f, -.695f + g * .017f}, garn); }
		q4({0, -.40f}, {.055f, -.475f}, {0, -.57f}, {-.055f, -.475f}, ink); q4({0, -.418f}, {.040f, -.475f}, {.004f, -.475f}, {.004f, -.475f}, tuch); q4({-.004f, -.482f}, {-.040f, -.482f}, {0, -.548f}, {0, -.548f}, tuch); for (int w = 0; w < 3; ++w) for (int i = 0; i < 8; ++i) { auto z = [&](float x) { return -.598f - .022f * float(w) + .007f * std::sin(x * 62); }; const float x0 = -.10f + .025f * float(i), x1 = x0 + .025f; q4({x0, z(x0)}, {x1, z(x1)}, {x1, z(x1) - .007f}, {x0, z(x0) - .007f}, ink); }
		Col p1 = hex(0x9a8a62), p2 = hex(0x8fa3a2); p1.a = p2.a = 0; q4({.235f, -.36f}, {.325f, -.375f}, {.318f, -.47f}, {.228f, -.455f}, s > 0 ? p1 : p2); }
	for (float y : {-.2f, .2f}) { k.box(Mat::Timber, {0, y, -.785f}, {.43f, .035f, .028f}, oak, .01f); for (float x : {-.36f, .36f}) k.box(Mat::Timber, {x, y, -.755f}, {.03f, .04f, .02f}, dark, .006f); }
	for (float x : {-.19f, .19f}) k.path(Mat::Rope, {{x, -.30f, -.74f}, {x, -.303f, -.33f}, {x * .8f, -.21f, -.215f}, {x * .35f, -.05f, -.082f}, {0, 0, -.02f}, {x * .35f, .05f, -.082f}, {x * .8f, .21f, -.215f}, {x, .303f, -.33f}, {x, .30f, -.74f}}, .013f, 6, rope); k.path(Mat::Rope, {{-.413f, 0, -.74f}, {-.413f, 0, -.35f}, {-.26f, 0, -.215f}, {-.09f, 0, -.088f}, {0, 0, -.02f}, {.09f, 0, -.088f}, {.26f, 0, -.215f}, {.413f, 0, -.35f}, {.413f, 0, -.74f}}, .013f, 6, rope);
	{ std::vector<V3> r; for (int i = 0; i <= 16; ++i) { const float a = kTau * float(i) / 16; r.push_back({.045f * std::cos(a), 0, .045f * std::sin(a)}); } k.path(Mat::Brass, r, .010f, 6, brass); } // Ring
	Col zettel = hex(0xf0e6cc); zettel.a = 0; k.tube(Mat::Rope, {.19f, -.303f, -.40f}, {.235f, -.325f, -.47f}, .004f, .004f, 4, rope); k.quad(Mat::Cloth, {.17f, -.318f, -.47f}, {.30f, -.318f, -.47f}, {.30f, -.330f, -.66f}, {.17f, -.330f, -.66f}, zettel, true); for (float z : {.52f, .56f, .60f}) k.quad(Mat::Cloth, {.19f, -.327f, -z}, {.28f, -.327f, -z}, {.28f, -.328f, -z - .008f}, {.19f, -.328f, -z - .008f}, {.28f, .24f, .22f, 0}, true);
	for (int i = 0; i < 2; ++i) { const float y = i ? .33f : -.33f, x = i ? -.19f : -.30f; k.tube(Mat::Rope, {x, y * .93f, -.33f}, {x, y, -.41f}, .004f, .004f, 4, rope); k.lathe(Mat::Brass, {x, y, -.49f}, {{.038f, 0}, {.034f, .02f}, {.026f, .055f}, {.012f, .078f}, {0, .082f}}, 12, brass); k.lathe(Mat::Brass, {x, y, -.506f}, {{0, 0}, {.010f, .006f}, {0, .016f}}, 8, brass * .8f); } // zwei Gloeckchen
	k.tube(Mat::Iron, {0, 0, -.76f}, {0, 0, -.90f}, .005f, .005f, 5, hex(0x4a4542)); k.box(Mat::Glow, {0, 0, -.985f}, {.042f, .042f, .062f}, hex(0xffb45a), .01f); for (float z : {-1.055f, -.912f}) k.box(Mat::Timber, {0, 0, z}, {.060f, .060f, .011f}, dark);
}
void parcelKiteGeo(Kit& k) {
	const Col larch = hex(0xc79a60), rope = hex(0xe8dcc0); const Quat nose = qPitch(.34f); const V3 c{0, 0, kParcelKite}; auto at = [&](V3 p) { return c + rot(nose, p); }; const float R = .66f, X = 1.28f; const V3 e[4] = {{0, R, 0}, {0, 0, R}, {0, -R, 0}, {0, 0, -R}};
	for (V3 q : e) k.tube(Mat::Timber, at(q + V3{-X, 0, 0}), at(q + V3{X, 0, 0}), .017f, .017f, 7, larch); for (float x : {-.86f, .86f}) for (int i = 0; i < 2; ++i) k.tube(Mat::Timber, at(e[i] + V3{x, 0, 0}), at(e[i + 2] + V3{x, 0, 0}), .013f, .013f, 6, larch); for (V3 q : e) for (float x : {-X, X}) k.box(Mat::Rope, at(q + V3{x * .97f, 0, 0}), {.024f, .026f, .026f}, rope, .006f, nose);
	for (int cell = 0; cell < 2; ++cell) for (int i = 0; i < 4; ++i) { const float x0 = cell ? .40f : -1.24f, x1 = x0 + .84f; const V3 a = e[i], b = e[(i + 1) % 4]; for (int s = 0; s < 6; ++s) { const float u0 = float(s) / 6, u1 = float(s + 1) / 6; auto pt = [&](float x, float u) { const V3 m = mix(a, b, u); return at(V3{x, 0, 0} + m * (1 + .09f * std::sin(kPi * u))); }; // Bahnen zwischen den Staeben, vom Wind gewoelbt
			auto band = [&](float xa, float xb, Col q) { q.a = .06f; k.quad(Mat::Cloth, pt(xa, u0), pt(xb, u0), pt(xb, u1), pt(xa, u1), q, true); }; const Col red = hex(i % 2 ? 0xc8402c : 0xd24a30), cream = hex(i % 2 ? 0xe8d9b8 : 0xf0e4c6); band(x0, x0 + .15f, cream); band(x0 + .15f, x1 - .15f, cell ? red : cream); band(x1 - .15f, x1, cell ? cream : red); } }
	const V3 knot{.10f, 0, 1.25f}; k.tube(Mat::Rope, {0, 0, .04f}, knot, .008f, .008f, 5, rope); for (V3 q : {V3{.95f, 0, -R}, V3{-.95f, 0, -R}, V3{.62f, R, 0}, V3{.62f, -R, 0}}) k.tube(Mat::Rope, knot, at(q), .005f, .005f, 4, rope); k.box(Mat::Rope, knot, {.02f, .02f, .028f}, rope, .008f);
	for (int s = 0; s < 2; ++s) { V3 a = at({-X, s ? R : -R, 0}); for (int i = 0; i < 7; ++i) { const V3 b = a + V3{-.21f, (s ? 1.f : -1.f) * .05f * std::sin(float(i) * 1.5f), -.035f - .012f * float(i)}; const float w0 = .055f - .006f * float(i), w1 = w0 - .006f; Col q = hex(i % 2 ? 0xe8d9b8 : 0xc8402c); q.a = .35f + .09f * float(i); k.quad(Mat::Cloth, a + V3{0, 0, w0}, b + V3{0, 0, w1}, b - V3{0, 0, w1}, a - V3{0, 0, w0}, q, true); a = b; } } // zwei Wimpel am Heck
}
void lettersGeo(Kit& k, int n) {
	const float L = 3.05f; auto line = [&](float x) { return V3{x, 0, -.17f * (1 - x * x / (L * L))}; }; std::vector<V3> s; for (int i = 0; i <= 18; ++i) s.push_back(line(mix(-L, L, float(i) / 18))); k.path(Mat::Rope, s, .008f, 5, hex(0xc8402c)); for (float x : {-L, L}) k.tube(Mat::Iron, {x, 0, -.02f}, {x, 0, .05f}, .009f, .009f, 6, hex(0x4a4542));
	static const uint32_t c[] = {0xf0e6cc, 0xb9cdd0, 0xe3d3a8, 0xc3cfb4, 0xf0e6cc, 0xd8c5b0, 0xb9cdd0, 0xe3d3a8}; static const float ord[] = {0, -1, 1, -2, 2, -3, 3, 3.9f};
	for (int i = 0; i < std::min(n, 8); ++i) { const float x = ord[i] * .66f, w = .115f + .012f * float(i % 3), h = .17f, t = .10f * std::sin(float(i) * 2.3f); const V3 a = line(x) - V3{0, 0, .012f}; const V3 r{std::cos(t), std::sin(t), 0}, d{-std::sin(t), std::cos(t), 0}; Col q = hex(c[i]); q.a = .03f; k.box(Mat::Timber, a, {.010f, .012f, .026f}, hex(0xc79a60), .003f); k.quad(Mat::Cloth, a - r * w, a + r * w, a + r * w - V3{0, 0, h}, a - r * w - V3{0, 0, h}, q, true);
		const V3 f0 = a - d * .003f, lo = f0 - V3{0, 0, h * .52f}; for (float g : {-1.f, 1.f}) k.quad(Mat::Cloth, f0 + r * (g * w), f0 + r * (g * (w - .012f)), lo + r * (g * .004f), lo - V3{0, 0, .012f}, q * .72f, true); Col wax = hex(0x8c5a2c); wax.a = .03f; k.box(Mat::Cloth, lo - d * .002f, {.014f, .003f, .014f}, wax, .003f, qYaw(t)); } // Umschlag mit Lasche und Siegel aus Honigwachs
}

} // namespace aether
