// Eigene Gestalt der Elfen, Orks und Zwerge: gerechnete Formen, die sich wie die der Koerperdatei mischen lassen.
// Alles laeuft durch dieselben Formen (Haut, Huelle, Rock, Haarkappe, Mund, Gelenke): darum sitzen Kleider, Haar und Knochen von selbst.
// Masse und Orte gelten in der Vorlage: Meter, vorn +X, rechts +Y, Augen auf z = .752, Sohle auf -.818. Gerechnet wird nur die linke Seite, der Rest ist gespiegelt.
#include "BodyData.h"

namespace aether {
namespace {
using B = BodyBone;
struct Mass { float lang = 1, breit = 1, tief = 1; }; // Laenge eines Glieds, Mass quer dazu (Rumpf und Kopf: Breite in Y, Tiefe in X)
struct Leib { Mass becken, bauch, brust, hals, kopf, schluessel, oberarm, unterarm, hand, finger, schenkel, wade, fuss; V3 vor /* so weit rueckt der Kopf vor die Schultern */; };

const Leib kElf{{1.02f, .97f, .96f}, {1.05f, .92f, .93f}, {1.03f, .97f, .94f}, {1.24f, .90f, .92f}, {.985f, .95f, .97f}, {.92f, .95f, .96f}, {1.07f, .89f, .89f}, {1.09f, .87f, .87f}, {1.08f, .92f, .94f}, {1.15f, .86f, .86f}, {1.07f, .92f, .92f}, {1.11f, .89f, .89f}, {1.04f, .90f, .95f}, {-.004f, 0, 0}};
const Leib kOrk{{1.02f, 1.13f, 1.14f}, {1.02f, 1.16f, 1.20f}, {1.10f, 1.24f, 1.26f}, {.80f, 1.42f, 1.36f}, {1.07f, 1.10f, 1.08f}, {1.22f, 1.25f, 1.25f}, {1.10f, 1.36f, 1.36f}, {1.13f, 1.42f, 1.38f}, {1.17f, 1.24f, 1.36f}, {1.10f, 1.34f, 1.34f}, {.98f, 1.22f, 1.22f}, {.97f, 1.22f, 1.24f}, {1.10f, 1.22f, 1.14f}, {.036f, 0, -.012f}};
const Leib kZwerg{{.98f, 1.17f, 1.20f}, {.92f, 1.22f, 1.26f}, {.96f, 1.22f, 1.24f}, {.62f, 1.28f, 1.24f}, {1.02f, 1.09f, 1.06f}, {1.10f, 1.20f, 1.20f}, {.79f, 1.30f, 1.30f}, {.80f, 1.36f, 1.34f}, {1.06f, 1.26f, 1.34f}, {.98f, 1.36f, 1.36f}, {.76f, 1.22f, 1.22f}, {.76f, 1.26f, 1.26f}, {1.03f, 1.24f, 1.16f}, {.008f, 0, 0}};

int parentOf(int b) {
	const B k = B(b); if (b <= int(B::Pelvis)) return b ? 0 : -1; if (k <= B::Head) return b - 1; if (k == B::ClavicleL || k == B::ClavicleR) return int(B::Spine3); if (k == B::ThighL || k == B::ThighR) return int(B::Pelvis); if (b >= int(B::ThighL)) return b - 1;
	const int hand = int(k < B::ClavicleR ? B::HandL : B::HandR); if (b <= hand) return b - 1; return (b - hand - 1) % 3 == 0 ? hand : b - 1;
}
const Mass& massOf(const Leib& L, int b) {
	const B k = B(b); static const Mass ein; if (k == B::Root) return ein; if (k == B::Pelvis) return L.becken; if (k <= B::Spine2) return L.bauch; if (k == B::Spine3) return L.brust; if (k == B::Neck) return L.hals; if (k == B::Head) return L.kopf;
	if (b >= int(B::ThighL)) { const int q = (b - int(B::ThighL)) % 4; return q == 0 ? L.schenkel : q == 1 ? L.wade : L.fuss; } const int q = (b - int(B::ClavicleL)) % 19; return q == 0 ? L.schluessel : q == 1 ? L.oberarm : q == 2 ? L.unterarm : q == 3 ? L.hand : L.finger;
}
int bodyBoneOf(int b) { // Helfer und Gesicht haengen am Knochen, dem sie folgen
	if (b < kBodyBones) return b; const int h = b - kBodyBones; if (h >= kHelpBones) return int(B::Head); static const B l[7] = {B::UpperArmL, B::LowerArmL, B::LowerArmL, B::UpperArmL, B::ThighL, B::CalfL, B::ThighL}; return int(onSide(l[h % 7], h / 7));
}
// Verhaeltnisse des ganzen Koerpers: jeder Knochen bekommt Laenge und Dicke, die Haut geht nach ihren Gewichten mit
struct Kette {
	V3 h[kBodyBones], e[kBodyBones], neu[kBodyBones]; const Leib& L;
	Kette(const BodyData& D, const Leib& leib) : L(leib) {
		for (int b = 0; b < kBodyBones; ++b) { const std::string nm = b ? bodyRigName(b) : "Root"; const int k = D.extraId(("k." + nm).c_str()), t = D.extraId(("e." + nm).c_str()); h[b] = k < 0 ? V3{} : D.p[D.np + size_t(k)]; e[b] = t < 0 ? h[b] : D.p[D.np + size_t(t)]; }
		for (int b = 0; b < kBodyBones; ++b) { const int q = parentOf(b); neu[b] = q <= 0 ? h[b] : at(q, h[b]); if (b == int(B::Neck)) neu[b] += L.vor * .35f; if (b == int(B::Head)) neu[b] += L.vor * .65f; }
	}
	V3 at(int b, V3 p) const { // Punkt im neuen Rahmen des Knochens
		const Mass& m = massOf(L, b); const V3 d = p - h[b]; if (b <= int(B::Head)) return neu[b] + V3{d.x * m.tief, d.y * m.breit, d.z * m.lang}; if (b >= int(B::ThighL) && (b - int(B::ThighL)) % 4 >= 2) return neu[b] + V3{d.x * m.lang, d.y * m.breit, d.z * m.tief};
		const V3 a = norm(e[b] - h[b], {0, 0, -1}); const float l = dot(d, a); return neu[b] + a * (l * m.lang) + (d - a * l) * ((m.breit + m.tief) * .5f); }
};
float glocke(V3 p, V3 c, V3 r) { const V3 q{(p.x - c.x) / r.x, (p.y - c.y) / r.y, (p.z - c.z) / r.z}; return std::exp(-dot(q, q)); }
struct Zug { V3 c, r, t; V3 mal{1, 1, 1}; float dreh = 0; }; // Ort (y links negativ), Reichweite, Verschiebung, Streckung um den Ort, Drehung in der Gesichtsebene (Bogenmass, aussen hinauf)
V3 zuege(V3 p, const std::vector<Zug>& z) {
	V3 o; for (const Zug& q : z) { const float w = glocke(p, q.c, q.r); if (w < .004f) continue; const V3 d = p - q.c; V3 m{d.x * (q.mal.x - 1), d.y * (q.mal.y - 1), d.z * (q.mal.z - 1)}; if (q.dreh != 0) { const float c = std::cos(q.dreh), s = std::sin(q.dreh); m.y += d.y * (c - 1) + d.z * s; m.z += -d.y * s + d.z * (c - 1); } o += (q.t + m) * w; } return o;
}
// Mitten der linken Gesichtshaelfte. Was auf der Mitte liegt (y = 0), wirkt auf beide Seiten gleich
const std::vector<Zug>& gesicht(int v) {
	static const std::vector<Zug> elf{
		{{.121f, -.029f, .752f}, {.050f, .022f, .020f}, {0, -.0012f, .0008f}, {1.10f, 1.13f, 1.10f}, .16f},          // Augen: gross, mandelfoermig, aussen angehoben
		{{.112f, -.054f, .730f}, {.030f, .020f, .012f}, {.0028f, -.0015f, .0016f}},                                    // hohe Wangenknochen
		{{.110f, -.052f, .696f}, {.034f, .022f, .016f}, {-.001f, .0034f, 0}},                                       // schmale Wangen darunter
		{{.140f, 0, .660f}, {.030f, .034f, .016f}, {.002f, 0, -.004f}, {1, .72f, 1}},                                 // spitzes Kinn
		{{.160f, 0, .726f}, {.020f, .016f, .022f}, {.001f, 0, 0}, {1, .82f, 1.05f}},                                  // feine Nase
		{{.140f, 0, .806f}, {.045f, .070f, .030f}, {.002f, 0, .004f}},                                                // hohe Stirn
		{{.148f, -.036f, .775f}, {.020f, .020f, .009f}, {-.002f, 0, .0035f}}};                                        // glatter, geschwungener Brauenbogen
	static const std::vector<Zug> ork{
		{{.136f, 0, .664f}, {.034f, .040f, .021f}, {.0175f, 0, -.010f}, {1, 1.24f, 1.10f}},                           // Unterkiefer schiebt vor
		{{.082f, -.056f, .676f}, {.042f, .026f, .030f}, {.004f, -.0135f, -.007f}},                                    // breite Kieferwinkel
		{{.152f, -.026f, .7735f}, {.020f, .034f, .0105f}, {.0125f, -.001f, -.0045f}},                                 // schwere Brauen
		{{.150f, 0, .770f}, {.018f, .014f, .011f}, {.0085f, 0, -.002f}},
		{{.135f, 0, .822f}, {.050f, .070f, .032f}, {-.013f, 0, -.004f}},                                              // fliehende Stirn
		{{.121f, -.029f, .752f}, {.030f, .017f, .013f}, {-.0035f, 0, -.001f}, {.94f, .93f, .84f}, .05f},             // kleine, tief liegende Augen
		{{.160f, 0, .724f}, {.024f, .024f, .018f}, {-.0035f, 0, .0025f}, {.86f, 1.42f, .92f}},                        // breite, kurze Nase
		{{.108f, -.062f, .728f}, {.034f, .024f, .015f}, {.003f, -.008f, 0}},                                          // Jochbein
		{{.152f, 0, .688f}, {.024f, .034f, .012f}, {.004f, 0, -.001f}, {1, 1.20f, 1}},                                // breiter Mund
		{{.000f, -.082f, .600f}, {.060f, .070f, .052f}, {-.010f, 0, .034f}}};                                         // Nackenberg
	static const std::vector<Zug> zwerg{
		{{.160f, 0, .724f}, {.028f, .026f, .022f}, {.0055f, 0, -.0025f}, {1.26f, 1.42f, 1.16f}},                      // kraeftige Nase
		{{.152f, -.028f, .774f}, {.020f, .034f, .010f}, {.0070f, 0, -.0025f}},                                        // Brauenbogen
		{{.110f, -.056f, .716f}, {.036f, .028f, .022f}, {.003f, -.0075f, 0}},                                         // runde Backen
		{{.082f, -.056f, .678f}, {.042f, .028f, .026f}, {0, -.0085f, -.002f}},                                        // breiter Kiefer
		{{.138f, 0, .662f}, {.030f, .040f, .018f}, {.004f, 0, -.001f}, {1, 1.20f, 1}},
		{{.121f, -.029f, .752f}, {.030f, .017f, .013f}, {0, -.0010f, 0}, {1, .98f, .94f}, -.05f}};
	return v == int(Volk::Elfen) ? elf : v == int(Volk::Orks) ? ork : zwerg;
}
// Ohren: laeng entlang einer Richtung ziehen, zur Spitze hin schmaler. Die Muschel selbst bleibt
struct Ohr { V3 dir; float lang, bogen, schmal; V3 mal; };
V3 ohrZug(V3 p, float mask, const Ohr& o) {
	const V3 c{.046f, -.074f, .732f}; const V3 d = p - c; V3 r{d.x * (o.mal.x - 1), d.y * (o.mal.y - 1), d.z * (o.mal.z - 1)}; const float t = clampf((p.z - .7195f) / .0385f, 0, 1.06f), k = std::pow(t, o.bogen); const V3 n = norm(o.dir);
	const V3 q = p - V3{.046f, -.0745f, .742f}; const V3 quer = q - n * dot(q, n); r += n * (o.lang * k) - quer * (o.schmal * smooth(.35f, 1.f, t)); return r * mask;
}

void formOf(const BodyData& D, const std::string& name, const std::function<V3(size_t)>& move, std::vector<BodyForm>& out) {
	BodyForm f; f.name = name; float top = 0; std::vector<V3> v; for (size_t i = 0; i < D.p.size(); ++i) { const size_t m = D.mirror[i]; if (m < i) continue; const bool rechts = m != i && D.p[i].y > 0; V3 d = move(rechts ? m : i); if (rechts) d.y = -d.y; if (m == i) d.y = 0; const float a = std::max({std::fabs(d.x), std::fabs(d.y), std::fabs(d.z)}); if (!(a > 2e-5f)) continue; top = std::max(top, a); f.at.push_back(uint16_t(i)); v.push_back(d); }
	f.step = std::max(top, 1e-6f) / 32000; for (V3 d : v) for (float c : {d.x, d.y, d.z}) f.d.push_back(int16_t(std::lround(c / f.step))); out.push_back(std::move(f));
}
} // namespace

void volkForms(BodyData& D) {
	std::vector<BodyForm> out; const auto& ohr = D.m("ohr"); auto kopfAnteil = [&](size_t i) { if (i >= D.np) return D.p[i].z > .60f ? 1.f : 0.f; float s = 0; for (size_t q = 0; q < 4; ++q) if (bodyBoneOf(D.bone[i][q]) == int(B::Head) || bodyBoneOf(D.bone[i][q]) == int(B::Neck)) s += float(D.weight[i][q]) / 255; return s; };
	std::vector<int> knochen(D.ne, int(B::Head)); for (size_t k = 0; k < D.extra.size(); ++k) for (int b = 1; b < kBodyBones; ++b) if (D.extra[k].size() > 2 && D.extra[k][1] == '.' && D.extra[k].compare(2, std::string::npos, bodyRigName(b)) == 0) knochen[k] = b; for (size_t k = 0; k < D.extra.size(); ++k) if (D.extra[k] == "k.Root" || D.extra[k] == "e.Root") knochen[k] = 0;
	const struct { int v; const char* id; const Leib& leib; Ohr ohr; } V[3] = {
		{int(Volk::Elfen), "elf", kElf, {{-.52f, -.66f, .54f}, .086f, 1.5f, .50f, {1.06f, 1.08f, 1.08f}}},
		{int(Volk::Orks), "ork", kOrk, {{-.52f, -.80f, .16f}, .040f, 1.4f, .45f, {1.12f, 1.1f, 1.08f}}},
		{int(Volk::Zwerge), "zwerg", kZwerg, {{-.3f, -.8f, .2f}, .004f, 1.2f, 0, {1.24f, 1.22f, 1.24f}}}};
	for (const auto& e : V) {
		const Kette K(D, e.leib); const Mass& kopf = e.leib.kopf; const std::string id = std::string("volk.") + e.id;
		formOf(D, id + ".leib", [&](size_t i) { const V3 p = D.p[i]; if (i >= D.np) { const int b = knochen[i - D.np]; return b ? K.at(b, p) - p : V3{}; } V3 s; float w = 0; for (size_t q = 0; q < 4; ++q) if (D.weight[i][q]) { const float g = float(D.weight[i][q]); s += K.at(bodyBoneOf(D.bone[i][q]), p) * g; w += g; } return w > 0 ? s * (1 / w) - p : V3{}; }, out);
		const std::vector<Zug>& z = gesicht(e.v); formOf(D, id + ".kopf", [&](size_t i) { const float a = kopfAnteil(i), nacken = e.v == int(Volk::Orks) && D.p[i].z < .66f ? std::max(a, .85f) : a; if (nacken <= 0 || D.p[i].z < .45f) return V3{}; const V3 d = zuege(D.p[i], z) * nacken; return V3{d.x * kopf.tief, d.y * kopf.breit, d.z * kopf.lang}; }, out);
		formOf(D, id + ".ohr", [&](size_t i) { const float m = i < ohr.size() ? float(ohr[i]) / 255 : i == D.np + size_t(std::max(0, D.extraId("ohr_l"))) ? 1.f : 0.f; return m > 0 ? ohrZug(D.p[i], m, e.ohr) : V3{}; }, out);
	}
	for (float s : {1.f, -1.f}) { // Unterkiefer vor und zurueck, fuer alle Voelker
		const std::vector<Zug> z{{{.136f, 0, .664f}, {.032f, .040f, .019f}, {.0095f * s, 0, -.0015f * s}}, {{.090f, -.050f, .672f}, {.036f, .024f, .022f}, {.0030f * s, -.0010f * s, 0}}}; formOf(D, s > 0 ? "Unterkiefer+" : "Unterkiefer-", [&](size_t i) { const float a = kopfAnteil(i); return a > 0 ? zuege(D.p[i], z) * a : V3{}; }, out); }
	for (BodyForm& f : out) D.form.push_back(std::move(f));
}
} // namespace aether
