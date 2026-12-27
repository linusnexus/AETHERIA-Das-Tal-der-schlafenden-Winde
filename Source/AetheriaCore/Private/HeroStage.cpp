// Neue Menschen auf der Buehne: wer zu sehen ist, wird Schritt fuer Schritt gebaut (naechste zuerst, ein schwerer Schritt je Bild) und loest dann die alte Figur ab.
#include "Aether/HeroStage.h"
#include "Aether/Folk.h"
#include "Aether/FxKit.h"
#include "Aether/Game.h"
#include "Aether/Show.h"
#include <algorithm>

namespace aether {
namespace {
bool bare = false;
constexpr int kNear = 12;                       // so viele Figuren schwingen Haar und Stoff
constexpr float kBuildR = 75, kShowR = 90;      // ab hier wird gebaut; weiter weg genuegt die alte Figur
constexpr uint32_t kHeroKey = 0x48000000u;      // Kennungen auf der Buehne, vier je Figur
}
bool heroReady() { return bodyReady() && (bare || !wearDefs().empty()); }
void heroBare(bool on) { bare = on; }

void HeroBody::set(const HeroLook& l, const std::vector<Wearing>& w, uint64_t stamp) { if (stamp == want && (ready || next.step >= 0)) return; want = stamp; next = {}; next.look = l; next.wear = w; next.stamp = stamp; next.step = 0; }
bool HeroBody::build() {
	Next& n = next; if (n.step < 0 || !bodyReady()) return false; const int hs = hairIndex(hairDefs(), n.look.hair), hb = hairIndex(beardDefs(), n.look.beard), hr = hairIndex(browDefs(), n.look.brow);
	switch (n.step++) {
	case 0: hairSkin(hs, hb, hr, n.look.hairC, n.look.body); n.fit = bodyFit(n.look.body); return true;
	case 1: { uint32_t hide = outfitHides(n.wear); for (const Wearing& w : n.wear) if (const WearDef* d = wearDef(w.id)) if (d->lay < 10) hide |= kNoUnder; n.skin = bodyMesh(n.look.body, hide); return true; }
	case 2: if (!n.wear.empty()) { if (!n.sew) n.sew = std::make_shared<OutfitJob>(n.wear, n.fit, close); if (n.sew->step()) { --n.step; return true; } n.cloth = n.sew->done; n.sew.reset(); return true; } ++n.step; [[fallthrough]];
	case 3: { bool hat = false; for (const Wearing& w : n.wear) if (const WearDef* d = wearDef(w.id)) hat |= d->slot == WearSlot::Kopf && !d->extra && d->lay >= 80; n.hair = hairMesh((hs < 0 ? 0 : hs) | (hat ? kUnderHelm : 0), std::max(0, hb), std::max(0, hr), *n.fit, uint32_t(n.look.body.key())); return true; }
	default: look = n.look; wear = std::move(n.wear); fit = std::move(n.fit); skin = std::move(n.skin); hair = std::move(n.hair); cloth = std::move(n.cloth); made = n.stamp; ready = fit && skin; next = {}; rest(); return true; }
}
void HeroBody::draw(Stage& st, std::vector<Xf>& body, const Face& face, const HairAir& air, float floor, float dt, float far, uint32_t key, const BodyFx& state) {
	if (!ready) return; if (body.size() < size_t(kRigBones)) bodyPose(*fit, face, body); BodyFx fx = state; bodyFx(look.body, face, fx); st.body(skin, body, fx, key); const bool lively = far < 15; // dt 0: angehalten, alles bleibt, wie es hing
	if (hair) { if (lively && dt <= 0 && hairAt.size() == hair->bones.size()) {} else if (lively && dt > 0) hairSim.tick(*hair, body, std::min(dt, .1f), air, hairAt); else { hairSim.reset(); hairRest(*hair, body, hairAt); } st.body(hair, hairAt, hairFx(look.hairC, fx), key + 1); }
	if (cloth) { if (far < 32) wearSim.tick(*cloth, body, air.reduced ? air.wind * .5f : air.wind, floor, std::min(dt, .1f), wearAt); else { wearSim.reset(); wearSim.tick(*cloth, body, {}, floor, 0, wearAt); } st.body(cloth, wearAt, state, key + 2); }
}

namespace {
// Haende haengen neben Rock und Schoss statt darin. k: 0 Haltung wie gerechnet (Waffe in der Hand), 1 ganz abgespreizt
void clearArms(const WearMesh* w, std::vector<Xf>& pose, float k) {
	if (!w || k <= 0) return; static thread_local std::vector<Xf> was; was = pose; wearClear(*w, pose); if (k < 1) for (size_t i = 0; i < pose.size(); ++i) pose[i] = {mix(was[i].p, pose[i].p, k), slerp(was[i].q, pose[i].q, k)};
}
struct HeroActor : StageActor {
	struct One { HeroBody b; uint64_t stamp = 0; float h0 = 0, arms = 1; bool on = false; }; std::vector<One> pl, np; std::vector<Xf> pose; bool was = false;
	static uint64_t gearStamp(const Facts& f, const std::string& id) { uint64_t h = 14695981039346656037ull; const std::string k = "p." + id + ".an"; for (auto i = f.v.lower_bound(k); i != f.v.end() && i->first.compare(0, k.size(), k) == 0; ++i) { h = (h ^ uint64_t(i->second)) * 1099511628211ull; h = (h ^ i->first.size() ^ uint8_t(i->first.back()) << 8) * 1099511628211ull; } return h; }
	void off(One& q, Figure& f) { if (!q.on) return; q.on = false; f.onStage = false; if (q.h0 > 0) f.look.h = q.h0; f.reset(); }
	void reset() override { pl.clear(); np.clear(); was = false; }
	void tick(StageCtx& c) override {
		Show& s = c.s; if (!heroReady() || !s.staged) { if (was) { for (size_t i = 0; i < pl.size() && i < s.pl.size(); ++i) off(pl[i], s.pl[i]); for (size_t i = 0; i < np.size() && i < s.np.size(); ++i) off(np[i], s.np[i]); was = false; } return; }
		was = true; if (pl.size() < s.pl.size()) pl.resize(s.pl.size()); if (np.size() < s.np.size()) np.resize(s.np.size());
		struct Seen { float d; int i; bool player; }; std::vector<Seen> seen;
		for (size_t i = 0; i < s.pl.size() && i < c.g.players.size(); ++i) { const Player& P = c.g.players[i]; if (!P.used) continue; const uint64_t st = (heroStamp(c.g.f, P.id) * 31 ^ gearStamp(c.g.f, P.id)) + i + 1; One& q = pl[i]; if (st != q.stamp) { q.stamp = st; const HeroLook l = heroOf(c.g.f, P.id, int(i)); q.b.set(l, gearOn(c.g.f, P.id, l.dressed()), st); } seen.push_back({int(i) == c.local ? 0.f : dist(P.m.p, c.eye), int(i), true}); }
		for (size_t i = 0; i < s.np.size() && i < c.g.npcs.size(); ++i) { const float d = dist(c.g.npcs[i].m.p, c.eye); if (i >= s.npVisible.size() || !s.npVisible[i] || d > kBuildR + 20) { off(np[i], s.np[i]); if (d > 160 && np[i].b.ready) np[i] = {}; continue; } seen.push_back({d, int(i), false}); }
		std::sort(seen.begin(), seen.end(), [](const Seen& a, const Seen& b) { return a.d < b.d; }); bool worked = false; int nearN = 0;
		for (const Seen& v : seen) {
			One& q = v.player ? pl[size_t(v.i)] : np[size_t(v.i)]; Figure& f = v.player ? s.pl[size_t(v.i)] : s.np[size_t(v.i)]; if (!v.player && v.d < kBuildR && !q.stamp) { const int style = c.g.npcs[size_t(v.i)].style; q.stamp = uint64_t(style) + 1; q.b.set(folkHero(style), folkWear(style), q.stamp); }
			if (v.player && v.i == c.local && !q.b.ready) q.b.now(); else if (!worked && v.d < kBuildR) worked = q.b.build(); // die eigene Figur entsteht hinter dem Ladebild
			if (!q.b.ready || v.d > kShowR) { off(q, f); continue; } if (q.h0 <= 0) q.h0 = f.look.h; const float h = heroScale(*q.b.fit);
			if (!q.on || std::fabs(f.look.h - h) > .002f) { q.on = true; f.onStage = true; f.look.h = h; f.reset(); q.b.rest(); continue; } // ab dem naechsten Bild in den neuen Massen
			if (v.player && v.i == c.local && (s.cam.hideLocal || s.titled)) { q.b.rest(); continue; }
			const V3 to = rot(s.cam.out.q.inv(), f.origin - s.cam.out.p); if (to.x < -6) { q.b.rest(); continue; } // hinter der Kamera: nur der Schatten der Naechsten zaehlt noch
			Face face; const Mover& m = v.player ? c.g.players[size_t(v.i)].m : c.g.npcs[size_t(v.i)].m; heroPose(f, *q.b.fit, pose, face); q.arms = clampf(q.arms + (m.mode == Move::Ground && !(v.player && c.g.players[size_t(v.i)].fight.drawn()) ? c.dt : -c.dt) * 5, 0, 1); clearArms(q.b.cloth.get(), pose, q.arms); bodyPose(*q.b.fit, face, pose); HairAir air; const float cover = s.lee(v.player, size_t(v.i));
			air.wind = c.g.wind.at(m.p + V3{0, 0, 1.4f}) * (1 - .9f * cover); air.wet = std::max(m.mode == Move::Swim ? 1.f : 0.f, c.g.wetAt(m.p) * (1 - cover) * .7f); air.water = m.mode == Move::Swim && m.waterZ > m.p.z + 1.6f ? 1.f : 0.f; air.reduced = c.o.reduced; BodyFx fx; fx.wet = air.wet;
			q.b.draw(c.st, pose, face, air, f.origin.z, c.dt, nearN < kNear ? v.d : 99.f, kHeroKey + uint32_t((v.player ? 0 : 1024) + v.i) * 4, fx); ++nearN;
		}
	}
};
} // namespace
std::unique_ptr<StageActor> heroActor() { return std::make_unique<HeroActor>(); }
} // namespace aether
