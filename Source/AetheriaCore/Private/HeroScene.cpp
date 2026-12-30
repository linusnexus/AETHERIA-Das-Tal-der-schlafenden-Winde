// Die Helden auf dem Balkon, solange der Baukasten offen ist: einer vorn, die anderen warten dahinter, im Baukasten steht die Figur allein.
// Gebaut wird schrittweise wie auf der Buehne. Wer an einem Regler zieht, sieht immer die letzte fertige Fassung.
#include "Aether/FxKit.h"
#include "Aether/Game.h"
#include "Aether/HeroStage.h"
#include "Aether/HeroStudio.h"
#include "Aether/Show.h"
#include <chrono>

namespace aether {
namespace {
constexpr uint32_t kSceneKey = 0x49000000u; constexpr float kSwap = .34f;
struct HeroScene : StageActor {
	struct One { HeroBody b; float k = 0 /* 0 hinten, 1 vorn */; int slot = -1, want = -1; float fade = 0; float phase = 0; HeroCalm calm; }; std::vector<One> line; One own; bool was = false; uint32_t busy = 0; std::vector<Xf> pose; int turnN = 0;
	void reset() override { line.clear(); own = {}; was = false; }
	static Xf place(int slot) { // 0 vorn, 1 bis 8 dahinter, versetzt, damit jedes Gesicht frei bleibt
		static const V3 p[] = {{0, 0, 0}, {-.85f, .415f, .10f}, {-.75f, -.72f, -.12f}, {-1.90f, .23f, .06f}, {-1.60f, -.72f, -.12f}, {-2.75f, .36f, .08f}, {-2.45f, -.74f, -.12f}, {-3.55f, .24f, .06f}, {-3.30f, -.72f, -.12f}}; const V3 q = p[size_t(slot) % std::size(p)]; const Quat f = qYaw(HeroStudio::facing()); return {HeroStudio::spot() + rot(f, {q.x, q.y, 0}), qYaw(HeroStudio::facing() + q.z)}; }
	// Ruhiger Stand: atmen, Gewicht verlagern, blinzeln, ab und zu zur Seite schauen
	void stand(StageCtx& c, One& o, const Xf& at, float t, bool front, uint32_t key) {
		if (!o.b.ready || o.fade <= .01f) { o.b.rest(); return; } const float p = o.phase, calm = c.o.reduced ? .3f : 1.f; const BodyFit& fit = *o.b.fit; Face face; const float bl = std::fmod(t * .27f + p * 3.1f, 1.f), look = std::sin(t * .31f + p * 5) * std::sin(t * .13f + p * 2);
		face.blinkL = face.blinkR = bl > .955f ? 1 - std::fabs(bl - .977f) / .022f : 0; face.smile = front ? .22f + .10f * std::sin(t * .21f + p) : .05f; face.lookYaw = (front ? .06f : .22f) * look; face.lookPitch = .02f * std::sin(t * .4f + p); face.brow = .05f * std::sin(t * .37f + p);
		pose = bodyStance(fit, o.calm.base(), face, at); pose.resize(size_t(kBodyBones)); o.calm.apply(fit, o.b.skin.get(), o.b.cloth.get(), at, c.o.reduced ? 0.f : t, pose, face); auto turn = [&](BodyBone from, int lo, int hi, Quat q) { const V3 o0 = pose[size_t(from)].p; const Quat w = pose[size_t(from)].q * q * pose[size_t(from)].q.inv(); for (int i = lo; i <= hi; ++i) { Xf& x = pose[size_t(i)]; x.p = o0 + rot(w, x.p - o0); x.q = w * x.q; } }; const int top = int(BodyBone::PinkyR3);
		const float br = std::sin(t * 1.55f + p * 4); turn(BodyBone::Spine2, int(BodyBone::Spine2), top, Quat::axis({0, 1, 0}, -.010f * br * calm) * Quat::axis({1, 0, 0}, .012f * std::sin(t * .43f + p) * calm)); turn(BodyBone::Neck, int(BodyBone::Neck), int(BodyBone::Head), Quat::axis({0, 0, 1}, (front ? .05f : .26f) * look * calm) * Quat::axis({0, 1, 0}, .010f * br * calm));
		if (o.b.cloth) wearClear(*o.b.cloth, pose, o.calm.loose()); bodyPose(fit, face, pose); HairAir air; const float gust = .5f + .5f * std::sin(t * .52f + p * .4f) * std::sin(t * .23f + 1); air.wind = V3{-.55f, .95f, .05f} * ((.35f + 1.15f * gust * gust) * calm); air.reduced = c.o.reduced; BodyFx fx; fx.tint.a = o.fade; o.b.draw(c.st, pose, face, air, at.p.z, std::max(c.real, 1e-4f), front ? 1.f : 6.f, key, fx);
	}
	void tick(StageCtx& c) override {
		const HeroStudio* S = c.s.studio; if (!S || !heroReady() || !c.s.staged) { if (was) reset(); return; } was = true; const float dt = c.real, t = S->time; const auto& D = heroDefs(); const bool choose = S->step == HeroStudio::Step::Wahl;
		const auto t0 = std::chrono::steady_clock::now(); auto left = [&] { return std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - t0).count() < 9; }; // so viel darf der Schneider je Bild brauchen
		if (line.empty()) { line.resize(D.size()); for (size_t i = 0; i < D.size(); ++i) { line[i].b.set(D[i].look, D[i].look.dressed(), i + 1); line[i].phase = float(i) * 1.37f; } own.phase = .4f; own.b.close = true; }
		// Bauen: vorn zuerst. Der Baukasten nimmt ein neues Aussehen erst, wenn das vorige fertig ist, sonst kaeme beim Ziehen nie eines an
		const HeroLook& L = S->shown().look; const uint64_t k = L.key() | 1; const bool idle = !own.b.build(); if (!choose && idle && own.b.made != k) { own.b.set(L, L.dressed(), k); own.b.build(); } if (!choose) while (left() && own.b.build()) {}
		if (choose) { One& f = line[size_t(S->pick) % line.size()]; if (!f.b.ready) f.b.now(); else for (One& o : line) while (left() && o.b.build()) {} for (One& o : line) if (!o.b.ready) { o.b.build(); break; } /* einer kommt immer weiter */ }
		static const int kBySize[] = {8, 2, 0, 6, 4, 5, 1, 7, 3}; int next = 1; for (int i : kBySize) line[size_t(i)].want = i == S->pick ? 0 : next++; // die Kleinen stehen weiter vorn
		for (size_t i = 0; i < line.size(); ++i) { One& o = line[i]; if (o.slot < 0) { o.slot = o.want; o.fade = 0; } const bool stay = choose && o.slot == o.want; o.fade = clampf(o.fade + (stay ? dt : -dt) / kSwap, 0, 1); if (choose && !stay && o.fade <= 0) o.slot = o.want; // tritt zurueck und taucht am neuen Platz wieder auf
			Xf at = place(o.slot); if (o.slot == 0) at.q = qYaw(S->turnS) * at.q; o.calm.who = int(i); stand(c, o, at, t, o.slot == 0, kSceneKey + uint32_t(i) * 4); }
		own.fade = clampf(own.fade + (choose ? -dt : dt) / kSwap, 0, 1); if (!choose || own.fade > 0) { Xf at = place(0); at.q = qYaw(S->turnS) * at.q; own.calm.who = S->pick; own.calm.plain = true; stand(c, own, at, t, true, kSceneKey + 128); }
		// Fuelllicht: weich und ohne eigene Farbe von vorn oben, damit Gesicht und dunkler Stoff auch im Gegenlicht zu lesen sind. Es steht fest, nur die Figur dreht sich
		const Quat f = qYaw(HeroStudio::facing()); c.fx.lamp(HeroStudio::spot() + rot(f, {2.9f, -.9f, 2.35f}), hex(0xfff0dc), 6.5f, S->light == StudioLight::Nacht ? .22f : .55f, 1);
	}
};
} // namespace
std::unique_ptr<StageActor> heroScene() { return std::make_unique<HeroScene>(); }
} // namespace aether
