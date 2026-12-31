#include "Aether/Game.h"
#include "Aether/Grube.h"
#include "Aether/Mesh.h"
#include "Aether/Show.h"

namespace aether {
void grubeGeo(const Game& g, V3 eye, Geo& out) { // je besiegtem Rang ein Eisenring an einem roten Band, quer unter dem Knochenbogen; im Kampf das Zeichen im Sand
	const GrubeOrt& O = grubeOrt(); if (!O.da || dist(eye, O.vor) > 90) return;
	if (const int n = std::clamp(int(g.f.get("grube.sieg")), 0, kGrubeGegner); n > 0) { Kit k(out, {O.vor, qYaw(O.yaw)}, 7); k.collide = false;
		for (int i = 0; i < n; ++i) { const float y = -.66f + .44f * float(i), a = .10f * std::sin(float(std::fmod(g.time, 1000.0)) * 1.3f + float(i) * 1.9f), l = .46f + .07f * float(i % 2), r = .15f + .012f * float(i); const V3 o{-2.4f, y, 3.36f}, u = o + V3{std::sin(a) * l, 0, -std::cos(a) * l}; k.quad(Mat::Cloth, o + V3{0, -.03f, 0}, o + V3{0, .03f, 0}, u + V3{0, .025f, 0}, u + V3{0, -.025f, 0}, hex(0xb83a2a), true); std::vector<V3> p; const V3 c = u - V3{0, 0, r}; for (int j = 0; j <= 12; ++j) { const float w = kTau * float(j) / 12; p.push_back(c + V3{0, std::cos(w) * r, std::sin(w) * r}); } k.path(i == kGrubeGegner - 1 ? Mat::Brass : Mat::Iron, p, .024f, 5, i == kGrubeGegner - 1 ? hex(0xc89a4a) : hex(0x7c7872)); } }
	const Grube& U = g.mod.grube; if (U.st != Grube::Kampf || U.zug.cur == Strike::None) return; const StrikeDef& D = strikeDef(U.zug.cur); if (U.zug.t > D.windup + D.active) return; const int q = g.npcIndex(grubeGegner(U.gegner).wer); if (q < 0) return; const Npc& N = g.npcs[size_t(q)];
	// wohin er schlaegt: ein Bogen im Sand, der sich beim Ausholen fuellt
	const float R = D.reach * std::max(1.f, N.height) + .30f, h = D.kind == Reach::Slam ? kPi : std::clamp(D.arc, .45f, kPi), v = sat(U.zug.t / std::max(.05f, D.windup)), w0 = yawOf(U.zug.dir), z = O.mitte.z + .035f; const V3 c = N.m.p + U.zug.dir * D.off; Kit k(out, {}, 9); k.collide = false; const int S = std::max(6, int(h * 9)); const auto p = [&](float r, float u) { V3 e = c + yawDir(w0 + h * u) * r; e.z = z; return e; };
	const Col rand = hex(0xf2dcb0) * mix(.35f, .95f, v), flaeche = hex(0xe0a860) * mix(.10f, .34f, v); for (int i = 0; i < S; ++i) { const float a = -1 + 2 * float(i) / float(S), b = -1 + 2 * float(i + 1) / float(S); k.quad(Mat::Glow, p(R - .07f, a), p(R, a), p(R, b), p(R - .07f, b), rand, true); const float f = .4f + (R - .55f) * v; if (i % 2 == 0) k.quad(Mat::Glow, p(f - .10f, a), p(f, a), p(f, b), p(f - .10f, b), flaeche, true); }
}
void Show::grubeKlang(const GameEvent& e) {
	const std::string w = e.a.substr(6); const float v = .94f + .12f * hash2(turn, 71); const bool schwer = e.b == "schwer";
	if (w == "gong") { cue("glocke4", e.p, 1, .55f); cue("hammer", e.p, .8f, .6f); if (e.k > 1) cue("ton.pauke", e.p, 1, .9f); } else if (w == "ausholen") cue("ruf", e.p, .16f, .55f * v); else if (w == "schwung") cue(schwer ? "hieb.schwer" : "hieb", e.p, .9f, .86f * v); else if (w == "wehrt") cue("schildstoss", e.p, .4f, 1.2f * v); else if (w == "wankt") cue("hueter.prallt", e.p, .5f, 1.5f * v);
	else if (w == "sieg") { cue("ton.trommel", e.p, 1); cue("ton.wirbel", e.p, .9f); cue("ton.horn", e.p, .7f); } else if (w == "niederlage") cue("ton.pauke", e.p, .8f, .7f); else if (w == "ring") cue("kette", e.p, .8f, 1.1f);
}
} // namespace aether
