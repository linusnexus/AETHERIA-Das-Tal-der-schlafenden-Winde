// Gestalt der Hueter: Werkzeug fuer Koerper, Bewegung und Effekte. Regeln stehen im Satz (WKit), hier entsteht nur, was man sieht.
// Ein Hueter liefert eine Klasse, die WardenLook beerbt: Netz mit Knochen, Haltungen als Takte je Zug, Effekte je Ereignis. Vorbild: MahlgastBody.cpp
#pragma once
#include "Netzbau.h"
#include "Wardens.h"
#include "Aether/FxKit.h"
#include "Aether/PeltSkin.h"
#include "Aether/Show.h"

namespace aether {
inline const V3 kUp{0, 0, 1};
// ------------------------------------------------------------------ Takte: Haltungen als Zahlenreihen
enum Schwung : uint8_t { kSanft, kAnlauf /* wird schneller: der Schlag selbst */, kAuslauf /* schnell los, weich an */, kUeber /* schwingt einmal ueber */, kHalt /* springt am Ende */ };
constexpr int kRuhe = -1; // als Kanal: alles zurueck in die Ruhehaltung
struct Takt { float t; /* 0..1 Ausholen, 1..2 Schlag, 2..3 Ausklang */ Schwung ease = kSanft; std::vector<std::pair<int, float>> v = {}; }; // nennt nur, was sich aendert, der Rest bleibt stehen
inline float schwung(Schwung s, float u) { u = sat(u); switch (s) { case kAnlauf: return u * u * u; case kAuslauf: return 1 - (1 - u) * (1 - u) * (1 - u); case kUeber: { const float q = u - 1; return 1 + 2.7f * q * q * q + 1.7f * q * q; } case kHalt: return u < 1 ? 0.f : 1.f; default: return u * u * (3 - 2 * u); } }
template<size_t N> using Haltung = std::array<float, N>;
template<size_t N> Haltung<N> takte(const Haltung<N>& ruhe, const std::vector<Takt>& k, float t) {
	Haltung<N> a = ruhe; float t0 = 0; for (const Takt& q : k) { Haltung<N> b = a; for (const auto& [i, x] : q.v) if (i == kRuhe) b = ruhe; else b[size_t(i)] = x; if (t < q.t) { const float u = schwung(q.ease, (t - t0) / std::max(1e-4f, q.t - t0)); for (size_t i = 0; i < N; ++i) a[i] = mix(a[i], b[i], u); return a; } a = b; t0 = q.t; } return a;
}
template<size_t N> void folge(Haltung<N>& ist, const Haltung<N>& soll, float rate, float dt) { const float k = 1 - std::exp(-rate * dt); for (size_t i = 0; i < N; ++i) ist[i] += (soll[i] - ist[i]) * k; }

// ------------------------------------------------------------------ Glieder
struct Glieder { Xf a, b; V3 mitte, ende; }; // zwei Knochen, x laeuft laengs, z zeigt zum Knick
inline Glieder gelenk(V3 wurzel, V3 ziel, float la, float lb, V3 knick) { // Arm oder Bein mit Knie: erreicht das Ziel, soweit die Laenge reicht
	V3 d = ziel - wurzel; float l = len(d); const V3 r = norm(d, {1, 0, 0}); l = clampf(l, std::fabs(la - lb) + .02f, la + lb - .01f); V3 q = knick - r * dot(knick, r); q = norm(q, std::fabs(r.z) < .9f ? norm(cross(r, cross({0, 0, 1}, r))) : V3{1, 0, 0}); const float c = clampf((la * la + l * l - lb * lb) / (2 * la * l), -1, 1), s = std::sqrt(std::max(0.f, 1 - c * c));
	Glieder g; g.mitte = wurzel + r * (la * c) + q * (la * s); g.ende = wurzel + r * l; g.a = {wurzel, lookQuat(norm(g.mitte - wurzel), q)}; g.b = {g.mitte, lookQuat(norm(g.ende - g.mitte), q)}; return g;
}
struct Strang { // haengendes Seil, Kette, Band, Schweif: erster Punkt sitzt fest
	std::vector<V3> p, q; float glied = .2f, luft = 1.4f /* Daempfung */, wind = 1, schwer = 1;
	void bau(int n, float laenge) { p.assign(size_t(n) + 1, {}); q = p; glied = laenge / float(n); wach = false; }
	void step(V3 fest, V3 weht, float boden, float dt) { if (p.empty()) return; if (!wach || dist(p[0], fest) > 4) { for (size_t i = 0; i < p.size(); ++i) p[i] = q[i] = fest - V3{0, 0, glied * float(i)}; wach = true; } const int n = dt > .02f ? 2 : 1; const float h = std::min(dt, .05f) / float(n); if (h <= 0) { p[0] = fest; return; }
		for (int s = 0; s < n; ++s) { const V3 f = mix(p[0], fest, float(s + 1) / float(n)); for (size_t i = 1; i < p.size(); ++i) { const V3 v = (p[i] - q[i]) * std::exp(-luft * h); q[i] = p[i]; p[i] += v + (weht * wind - V3{0, 0, 9.8f * schwer}) * (h * h); if (p[i].z < boden + .04f) { p[i].z = boden + .04f; q[i] = mix(q[i], p[i], .5f); } } p[0] = q[0] = f; for (int k = 0; k < 4; ++k) for (size_t i = 0; i + 1 < p.size(); ++i) { const V3 d = p[i + 1] - p[i]; const float l = len(d), z = (l - glied) / std::max(l, 1e-4f); if (i == 0) p[1] -= d * z; else { p[i] += d * (z * .5f); p[i + 1] -= d * (z * .5f); } } } }
	Xf knochen(int i, V3 quer = {0, 1, 0}) const { const V3 a = p[size_t(i)], d = norm(p[size_t(i) + 1] - a, {0, 0, -1}); return {a, lookQuat(d, std::fabs(dot(d, quer)) > .95f ? V3{1, 0, 0} : quer)}; } // x laeuft das Glied hinab
private: bool wach = false;
};
struct Schritt { // ein Fuss: steht fest, bis der Leib zu weit weg ist, und setzt dann in einem Bogen nach
	V3 p, von, nach; float t = 1, dauer = .3f; bool da = false;
	bool step(V3 soll, V3 tempo, float weit, bool darf, float hoch, float dt) { if (!da || dist(p, soll) > 6) { p = von = nach = soll; da = true; t = 1; return false; } if (t >= 1) { if (darf && dist(p, soll) > weit) { von = p; t = 0; nach = soll + clampLen(tempo * (dauer * .6f), weit * .9f); } return false; } t += dt / dauer; const float u = sat(t); p = mix(von, nach, u * u * (3 - 2 * u)); p.z = mix(von.z, nach.z, u) + hoch * std::sin(kPi * u); return t >= 1; } // true: setzt gerade auf
};

// ------------------------------------------------------------------ Netz aus starren Teilen
struct Bau { // baut dieselben Teile in drei Stufen; jedes Teil wird im Raum seines Knochens gezeichnet
	SkinMaker W; int stufe = 0; Bau(const char* id) : W(id, id) {}
	int seg(int nah) const { return std::max(6, stufe == 0 ? nah : stufe == 1 ? nah / 2 : nah / 4); }
	void teil(int knochen, uint8_t fassung, uint32_t saat, const std::function<void(Kit&)>& f) { Geo g; Kit k(g, W.m->bones[size_t(knochen)].rest, saat); k.collide = false; f(k); W.add(g, fassung, [=](size_t, const Vertex&) { return onBone(knochen); }); }
};

// ------------------------------------------------------------------ ein Hueter auf der Buehne
struct WardenLook {
	const int who; const WKit& kit; float zeit = 0 /* seit dem Auftritt */, blitz = 9; Pal pal; int satz = 0; V3 vorP; V3 tempo; bool neu = true;
	explicit WardenLook(int i) : who(i), kit(*wardenKit(i)), satz(fxPack(wardenDefs()[size_t(i)].id)) {} virtual ~WardenLook() = default;
	virtual void bild(StageCtx& c, const WardenFight& w) = 0;                                                              // je Bild: Koerper, Dauereffekte, Geschosse
	virtual void ereignis(StageCtx&, const WardenFight&, const std::string& /* wach zug zeichen trifft splittert prallt bricht wandel faellt */, const std::string& /* Zug */, int /* Treffer */, const GameEvent&) {}
	virtual void diener(StageCtx&, const WardenFight&, const WAide&) {}                                                    // je Bild und Diener: nur der Leib, Schutz und Faeden zeichnet WardenShow
	virtual bool huelle(StageCtx&, const WardenFight&, float /* dicht 0..1 */) { return false; } // eigener Schutz (Eis, Glut, Wasser, Ranken): true, wenn er selbst gezeichnet hat. Sonst zeichnet WardenShow die Form der Schutzart
	virtual std::shared_ptr<const SkinMesh> netz() const = 0;
	uint32_t key(int teil = 0) const { return 0x4a000000u | uint32_t(who) << 8 | uint32_t(teil); } // je Hueter und Teil fest
	template<size_t N> static Haltung<N> haltung(const Haltung<N>& ruhe, const std::vector<Takt>* k, const WardenFight& w) { return k ? takte(ruhe, *k, w.phaseT()) : ruhe; }
};
#define HUETER_X(id) std::unique_ptr<WardenLook> id##Look(int i);
HUETER(HUETER_X)
#undef HUETER_X
std::unique_ptr<WardenLook> wardenLook(int i); // nullptr: noch ohne Gestalt
bool hatGestalt(int i);                        // dasselbe gefragt, ohne den Koerper zu bauen
const char* wardenSkin(int i);                 // Hautdatei des Zeichners, ohne den Koerper zu bauen
std::unique_ptr<WardenLook> wardenVorbau(int i); // ein Haeppchen seines Netzes bauen; die fertige Gestalt, sobald keines mehr fehlt. Wer sie haelt, haelt das Netz
void wardenVerwerfen();                        // angefangene Netze vergessen
} // namespace aether
