// Vorbilder fuer Koerper: ein bestehender Hueter in seiner Arena und ein kleiner Koerper mit Knochen, wie ihn neue Hueter bauen
#include "tools/studio.h"
#include "Aether/Aurelion.h"
namespace aether { void buildCrown(World& w); }

// Zug und Abschnitt waehlbar: zug=0 Pranke, 1 Schweif, 2 Sturzflug, 3 Strahl, 4 Boe, 5 Blitz, 6 Federn, 7 Krone, 8 Rad; phase=1..3
SCENE(aurelion, "Aurelion in seiner Arena, ein Zug als Bildfolge (zug=0..8 phase=1..3)") {
	s.place(kCrown); s.arena(buildCrown); s.g.f.set("himmel.offen", 1); s.g.f.set("garten.blueht", 1); s.light(15); s.hero({-11, 0, .1f}, 0); s.g.peaceful = false;
	AurState& B = s.g.aur; const AurMove m = AurMove(std::clamp(int(s.arg("zug", 0)), 0, int(AurMove::Count) - 1)); const int phase = std::clamp(int(s.arg("phase", 1)), 1, 3); const AurDef& d = aurDef(m);
	auto pose = [&] { B.st = AurSt::Act; B.mv = m; B.phase = uint8_t(phase); B.t = 0; B.p = kCrown + V3{0, 0, kAurHigh}; B.yaw = kPi; B.target = 0; B.rest = 99; B.hp = kAurHp * (1 - float(phase - 1) / 3) - 6; B.seq = 2; B.aim = s.g.players[0].m.p; B.open = phase > 1; B.rise = phase > 2; }; pose();
	s.orbit({-3, 0, kAurHigh + .3f}, 21, 142, 12, 58); s.times({d.windup * .5f, d.windup, d.windup + d.active * .5f, d.windup + d.active, d.windup + d.active + d.recover * .4f, d.windup + d.active + d.recover * .9f});
	s.play([&](StageCtx&, float) { if (s.hit(0)) pose(); s.g.players[0].fight.light = 5; s.g.players[0].fight.safe = 1; });
}

// Vier Knochen, ein Netz, je Bild nur Lagen. So reicht jeder neue Koerper seine Gestalt an die Buehne
static std::shared_ptr<const SkinMesh> column() {
	auto M = std::make_shared<SkinMesh>(); M->id = "studio.saeule"; constexpr int bones = 4, rings = 33, seg = 24; const float H = 3.2f; SkinLod L; for (int k = 0; k < bones; ++k) { SkinBone b; b.name = "glied" + std::to_string(k); b.parent = k - 1; b.rest = {{0, 0, H * float(k) / bones}, {}}; M->bones.push_back(b); }
	for (int j = 0; j < rings; ++j) for (int i = 0; i <= seg; ++i) { const float v = float(j) / (rings - 1), a = kTau * float(i) / seg, bulge = .34f + .10f * std::sin(v * kPi * 8) * (1 - v) - .16f * v; SkinVertex q; q.n = {std::cos(a), std::sin(a), .12f}; q.n = norm(q.n); q.p = {std::cos(a) * bulge, std::sin(a) * bulge, v * H}; q.u = float(i) / seg * 2; q.v = v * H; q.c = mix(hex(0x6a4a34), hex(0xc9b48c), v); const float f = clampf(v * bones - .5f, 0, bones - 1.001f); q.b[0] = uint8_t(int(f)); q.b[1] = uint8_t(int(f) + 1); q.w[1] = smooth(0, 1, f - std::floor(f)); q.w[0] = 1 - q.w[1]; L.v.push_back(q); }
	for (int j = 0; j + 1 < rings; ++j) for (int i = 0; i < seg; ++i) { const uint32_t a = uint32_t(j * (seg + 1) + i), b = a + 1, c = a + seg + 1, d = c + 1; for (uint32_t k : {a, b, d, a, d, c}) L.i.push_back(k); } L.parts.push_back({Mat::Bark, 0, uint32_t(L.i.size()), 0}); M->lod.push_back(std::move(L)); M->bound(); return M;
}
SCENE(gelenk, "Ein kleiner Körper mit Knochen: das kürzeste Beispiel für ein SkinMesh") {
	s.floor(Floor::Meadow); s.light(9.5f); s.orbit({0, 0, 1.5f}, 6.5f, 30, 10); s.times({0, .5f, 1, 1.5f}); const auto M = column();
	s.play([&](StageCtx& c, float t) { std::vector<Xf> pose; Xf at{s.at({}), {}}; for (size_t k = 0; k < M->bones.size(); ++k) { const float sway = std::sin(t * 2.4f - float(k) * .7f) * .28f; if (k) at = {at.p + rot(at.q, {0, 0, .8f}), at.q * qPitch(sway)}; pose.push_back(at); } BodyFx f; f.rim = .4f; c.st.body(M, pose, f, 1); });
}
