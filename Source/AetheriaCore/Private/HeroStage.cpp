// Neue Menschen auf der Buehne: wer zu sehen ist, wird Schritt fuer Schritt gebaut (naechste zuerst, ein schwerer Schritt je Bild) und loest dann die alte Figur ab.
#include "Aether/HeroStage.h"
#include "Aether/Armor.h"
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

void HeroBody::set(const HeroLook& l, const std::vector<Wearing>& w, uint64_t stamp) {
	if (stamp == want && (ready || next.step >= 0)) return; want = stamp; next = {}; next.look = l; next.wear = w; next.stamp = stamp; next.step = 0; bool deckt = false; for (const Wearing& q : w) if (const WearDef* d = wearDef(q.id)) deckt |= d->slot == WearSlot::Kopf && !d->extra && d->lay >= 80 && q.id != "stirnband"; if (!deckt) return;
	next.look.body.tuck = l.body.folk >= kAlteVoelker; std::erase_if(next.wear, [](const Wearing& q) { const WearDef* d = wearDef(q.id); return d && d->extra && d->slot == WearSlot::Kopf && d->lay >= 94; }); // unter Helm und Hut liegen lange Ohren an, Schmuck bleibt in der Tasche
}
bool HeroBody::build() {
	Next& n = next; if (n.step < 0 || !bodyReady()) return false; const int hs = hairIndex(hairDefs(), n.look.hair), hb = hairIndex(beardDefs(), n.look.beard), hr = hairIndex(browDefs(), n.look.brow);
	switch (n.step++) {
	case 0: hairSkin(hs, hb, hr, n.look.hairC, n.look.body); n.fit = bodyFit(n.look.body); return true;
	case 1: { uint32_t hide = outfitHides(n.wear); for (const Wearing& w : n.wear) if (const WearDef* d = wearDef(w.id)) if (d->lay < 10) hide |= kNoUnder; n.skin = bodyMesh(n.look.body, hide); return true; }
	case 2: if (!n.wear.empty()) { if (!n.sew) n.sew = std::make_shared<OutfitJob>(n.wear, n.fit, close); if (n.sew->step()) { --n.step; return true; } n.cloth = n.sew->done; n.sew.reset(); return true; } ++n.step; [[fallthrough]];
	case 3: { bool hat = false; for (const Wearing& w : n.wear) if (const WearDef* d = wearDef(w.id)) hat |= d->slot == WearSlot::Kopf && !d->extra && d->lay >= 80; n.hair = hairMesh((hs < 0 ? 0 : hs) | (hat ? kUnderHelm : 0), std::max(0, hb), std::max(0, hr), *n.fit, uint32_t(n.look.body.key())); n.hair = hairOver(n.hair, n.cloth.get(), *n.fit); return true; }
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
// Platz der Gleiterrolle im Raum von Spine3: schraeg ueber den Ruecken, auf dem aeussersten Stoff. Schalenden und Aermel zaehlen nicht
Xf packPlace(const BodyFit& f, const SkinMesh* skin, const WearMesh* cloth) {
	const float S = f.height / kOldTall, R = .056f * S; const Xf& brust = f.rest[size_t(BodyBone::Spine3)]; const Quat schraeg = Quat::axis({1, 0, 0}, -.42f); const V3 ax = rot(schraeg, {0, 0, 1}), quer = rot(schraeg, {0, 1, 0}), o{0, 0, brust.p.z + .035f * S}; constexpr int N = 12; float tief[N]; std::fill(tief, tief + N, 0.f);
	std::vector<uint8_t> weg(size_t(kSkinBones), 0); for (int i = int(BodyBone::ClavicleL) + 1; i <= int(BodyBone::PinkyR3); ++i) weg[size_t(i)] = 1; weg[size_t(BodyBone::ClavicleL)] = weg[size_t(BodyBone::ClavicleR)] = 0; weg[size_t(BodyBone::Head)] = 1; if (cloth) for (const WearChain& c : cloth->chain) if (c.kind == 0) for (int k = 0; k < int(c.n); ++k) weg[size_t(c.first + k)] = 1;
	for (const SkinMesh* m : {skin, static_cast<const SkinMesh*>(cloth)}) if (m && !m->lod.empty()) for (const SkinVertex& v : m->lod[0].v) { const V3 r = v.p - o; const float t = dot(r, ax) / S, y = dot(r, quer); if (std::fabs(t) > .36f || std::fabs(y) > R || r.x > 0) continue; float fort = 0; for (int k = 0; k < 4; ++k) if (weg[size_t(v.b[k])]) fort += v.w[k]; if (fort > .4f) continue; const int at = std::clamp(int((t + .36f) / .72f * N), 0, N - 1); const float rund = R - std::sqrt(std::max(0.f, R * R - y * y)); tief[at] = std::min(tief[at], r.x + rund); }
	float best = 1e9f, neig = 0, x0 = 0; for (int b = -8; b <= 8; ++b) { const float k = float(b) * .04f; float x = 1e9f; for (int i = 0; i < N; ++i) { const float t = ((float(i) + .5f) / N * .72f - .36f) * S; if (tief[i] < 0) x = std::min(x, tief[i] - k * t); } if (x > 1e8f) x = -.12f * S; float luft = 0; for (int i = 0; i < N; ++i) { const float t = ((float(i) + .5f) / N * .72f - .36f) * S; if (tief[i] < 0) luft += tief[i] - (x + k * t); } if (luft < best) { best = luft; neig = k; x0 = x; } }
	const Quat q = Quat::between(ax, norm(ax + V3{neig, 0, 0})) * schraeg; const V3 p = o + V3{x0 - R - .002f * S, 0, 0}; const Xf r = brust; return {r.toLocal(p), (r.q.inv() * q).normalized()};
}
// Traegt der Ruecken Umhang, Fluegel oder Scheibe, haengt die Rolle schlank und quer hinten am Gurt. Raum: Becken. Was an der Brust haengt, faellt darueber und zaehlt nicht
constexpr V2 kPackLow{.66f, .54f}, kPackCape{.48f, .32f}; // unter dem Umhang schmaler und dicht am Rock, damit er nicht durchsticht
bool capeOf(const WearMesh* w) { return w && std::any_of(w->chain.begin(), w->chain.end(), [](const WearChain& c) { return c.kind == 2; }); }
Xf packLow(const BodyFit& f, const SkinMesh* skin, const WearMesh* cloth) {
	const bool cape = capeOf(cloth); const V2 form = cape ? kPackCape : kPackLow; const float S = f.height / kOldTall, R = .056f * S * form.x, L = .33f * S * form.y; const Xf& becken = f.rest[size_t(BodyBone::Pelvis)]; const Quat q = Quat::axis({1, 0, 0}, -1.44f); const V3 ax = rot(q, {0, 0, 1}), quer = rot(q, {0, 1, 0}), o{0, 0, becken.p.z + .030f * S}; float x = 0;
	std::vector<uint8_t> mantel(size_t(kSkinBones), 0); if (cloth) for (const WearChain& c : cloth->chain) if (c.kind == 0 || c.kind == 2) for (int k = 0; k < int(c.n); ++k) mantel[size_t(c.first + k)] = 1; // ein Umhang faellt ueber die Rolle
	auto unten = [&](int b) { if (mantel[size_t(b)]) return false; return b == int(BodyBone::Pelvis) || b == int(BodyBone::Spine1) || (b >= int(BodyBone::ThighL) && b < kBodyBones) || b >= kWearBones; };
	for (const SkinMesh* m : {skin, static_cast<const SkinMesh*>(cloth)}) if (m && !m->lod.empty()) for (const SkinVertex& v : m->lod[0].v) { const V3 r = v.p - o; const float y = dot(r, quer); if (std::fabs(dot(r, ax)) > L || std::fabs(y) > R || r.x > 0) continue; float da = 0; for (int k = 0; k < 4; ++k) if (unten(v.b[k])) da += v.w[k]; if (da > .5f) x = std::min(x, r.x + R - std::sqrt(std::max(0.f, R * R - y * y))); }
	return {becken.toLocal(o + V3{(x < 0 ? std::max(x, -.18f * S) /* Halme geben nach */ : -.12f * S) - R + (cape ? .028f : -.002f) * S, 0, 0}), (becken.q.inv() * q).normalized()};
}
static void umlegen(std::vector<Wearing>& w, int k) { // Umhang des Turms ueber dem, was man traegt; der eigene weicht
	const TurmStoff& T = turmUmhang(k); std::erase_if(w, [](const Wearing& e) { const WearDef* d = wearDef(e.id); return d && d->slot == WearSlot::Umhang && !d->extra; }); const WearDef* d = wearDef("umhang.lang"); if (!d) return; WearArgs a = d->base; a.main = T.grund; a.second = T.zweit; a.trim = T.zier; a.motif = Motif(T.art); a.yarn = Yarn::Tone; a.rarity = 4; w.push_back({"umhang.lang", a});
}
struct HeroActor : StageActor {
	struct One { HeroBody b; uint64_t stamp = 0; float h0 = 0, arms = 1, still = 0; bool on = false; HeroCalm calm; Xf pack; const void* packOf = nullptr; bool low = false, cape = false; ArmorAura aura; float funk = 0; }; std::vector<One> pl, np; std::vector<Xf> pose; bool was = false;
	void off(One& q, Figure& f) { if (!q.on) return; q.on = false; f.onStage = f.packOn = false; f.leib.reset(); f.packForm = {1, 1}; f.onHip = f.onChest = {}; if (q.h0 > 0) f.look.h = q.h0; f.reset(); }
	void reset() override { pl.clear(); np.clear(); was = false; }
	void tick(StageCtx& c) override {
		Show& s = c.s; if (!heroReady() || !s.staged) { if (was) { for (size_t i = 0; i < pl.size() && i < s.pl.size(); ++i) off(pl[i], s.pl[i]); for (size_t i = 0; i < np.size() && i < s.np.size(); ++i) off(np[i], s.np[i]); was = false; } return; }
		was = true; if (pl.size() < s.pl.size()) pl.resize(s.pl.size()); if (np.size() < s.np.size()) np.resize(s.np.size());
		struct Seen { float d; int i; bool player; }; std::vector<Seen> seen;
		for (size_t i = 0; i < s.pl.size() && i < c.g.players.size(); ++i) { const Player& P = c.g.players[i]; if (!P.used) continue; const Pack* pack = c.g.mod.tasche.pack(c.g, int(i)); const int um = turmTraegt(c.g.f, P.id, true); s.pl[i].look.segel = uint8_t(turmTraegt(c.g.f, P.id, false)); s.pl[i].look.glider = gleiterFrei(c.g.f) || realmAt(P.m.p) != Realm::Valley || fernAt(P.m.p) != Fern::Kein; const uint64_t st = (heroStamp(c.g.f, P.id) * 31 ^ gearStamp(pack)) + i + 1 + uint64_t(um) * 7919 + (s.pl[i].look.glider ? 0 : 104729); One& q = pl[i]; if (st != q.stamp) { q.stamp = st; const HeroLook l = heroOf(c.g.f, P.id, int(i)); std::vector<Wearing> w = gearOn(pack, l.dressed()); if (um && !gearBack(w)) umlegen(w, um); if (s.pl[i].look.glider && !wearDefs().empty() && !gearBack(w) && std::none_of(w.begin(), w.end(), [](const Wearing& e) { return e.id == "kartenrolle"; })) w.push_back({"gleitergurt", wearDef("gleitergurt") ? wearDef("gleitergurt")->base : WearArgs{}}); q.b.set(l, w, st); const int held = startOf(c.g.f, P.id).held; q.calm.who = held ? held - 1 : l.body.folk >= kAlteVoelker ? int(l.body.folk) + 2 : int(st % 6); } seen.push_back({int(i) == c.local ? 0.f : dist(P.m.p, c.eye), int(i), true}); }
		for (size_t i = 0; i < s.np.size() && i < c.g.npcs.size(); ++i) { const float d = dist(c.g.npcs[i].m.p, c.eye); if (i >= s.npVisible.size() || !s.npVisible[i] || d > kBuildR + 20) { off(np[i], s.np[i]); if (d > 160 && np[i].b.ready) np[i] = {}; continue; } seen.push_back({d, int(i), false}); }
		std::sort(seen.begin(), seen.end(), [](const Seen& a, const Seen& b) { return a.d < b.d; }); bool worked = false; int nearN = 0;
		for (const Seen& v : seen) {
			One& q = v.player ? pl[size_t(v.i)] : np[size_t(v.i)]; Figure& f = v.player ? s.pl[size_t(v.i)] : s.np[size_t(v.i)]; if (!v.player && v.d < kBuildR && !q.stamp) { const int style = c.g.npcs[size_t(v.i)].style; q.stamp = uint64_t(style) + 1; q.b.set(folkHero(style), folkWear(style), q.stamp); static const int art[] = {0, 1, 5, 2, 1, 4, 0, 5, 3, 2}; q.calm.who = art[size_t(style) * 7 % 10]; if (const int volk = folkHero(style).body.folk; volk >= kAlteVoelker && style % 2 == 0) q.calm.who = volk + 2; }
			if (v.player && v.i == c.local && !q.b.ready) q.b.now(); else if (!worked && v.d < kBuildR) worked = q.b.build(); // die eigene Figur entsteht hinter dem Ladebild
			if (!q.b.ready || v.d > kShowR) { off(q, f); continue; } if (q.h0 <= 0) q.h0 = f.look.h; const float h = heroScale(*q.b.fit); f.leib = q.b.fit;
			if (!q.on || std::fabs(f.look.h - h) > .002f) { q.on = true; f.onStage = true; f.look.h = h; f.reset(); q.b.rest(); continue; } // ab dem naechsten Bild in den neuen Massen
			if (v.player && v.i == c.local && (s.cam.hideLocal || s.titled)) { q.b.rest(); continue; }
			const V3 to = rot(s.cam.out.q.inv(), f.origin - s.cam.out.p); if (to.x < -6) { q.b.rest(); continue; } // hinter der Kamera: nur der Schatten der Naechsten zaehlt noch
			Face face; const Mover& m = v.player ? c.g.players[size_t(v.i)].m : c.g.npcs[size_t(v.i)].m; heroPose(f, *q.b.fit, pose, face); q.arms = clampf(q.arms + (m.mode == Move::Ground && !(v.player && c.g.players[size_t(v.i)].fight.drawn()) ? c.dt : -c.dt) * 5, 0, 1); clearArms(q.b.cloth.get(), pose, q.arms);
			// Steht die Figur still, nimmt sie nach kurzem ihre eigene Haltung ein; beim ersten Schritt ist sie sofort wieder frei
			const Xf beck = pose[size_t(BodyBone::Pelvis)], brust = pose[size_t(BodyBone::Spine3)]; q.still = f.calm && v.d < 24 && nearN < kNear ? std::min(1.f, q.still + c.dt / .75f) : std::max(0.f, q.still - c.dt / .42f); if (const float w = sat(q.still * 1.35f - .35f); w > 0) { const World& W = c.g.world; q.calm.ease(*q.b.fit, q.b.skin.get(), q.b.cloth.get(), {f.origin, qYaw(f.yaw)}, c.o.reduced ? 0.f : float(std::fmod(c.g.time, 4000.0)), w, f.watch(), c.dt, [&](V3 p, V3& hit, V3& n) { const RayHit bo = W.col.ray({p.x, p.y, f.origin.z + .5f}, {0, 0, -1}, 1.f); if (!bo.hit || bo.n.z < .4f) return false; hit = bo.p; n = bo.n; return true; }, pose, face); } else q.calm.free();
			if (q.packOf != q.b.cloth.get() || !f.packOn) { q.low = gearBack(q.b.wear); q.cape = q.calm.cape = capeOf(q.b.cloth.get()); q.aura = armorAura(q.b.wear); if (f.look.glider) q.pack = (q.low ? packLow : packPlace)(*q.b.fit, q.b.skin.get(), q.b.cloth.get()); q.packOf = q.b.cloth.get(); }
			if (f.look.glider) { f.packForm = q.low ? q.cape ? kPackCape : kPackLow : V2{1, 1}; const Xf p = pose[size_t(q.low ? BodyBone::Pelvis : BodyBone::Spine3)] * q.pack; f.onPack = {f.j.chest.toLocal(p.p), (f.j.chest.q.inv() * p.q).normalized()}; f.packOn = true; }
			{ auto shift = [](const Xf& j, const Xf& a, const Xf& b) { const Quat d = (b.q * a.q.inv()).normalized(); const Xf neu{b.p + rot(d, j.p - a.p), d * j.q}; return Xf{j.toLocal(neu.p), (j.q.inv() * neu.q).normalized()}; }; f.onHip = shift(f.j.hip, beck, pose[size_t(BodyBone::Pelvis)]); f.onChest = shift(f.j.chest, brust, pose[size_t(BodyBone::Spine3)]); } // Scheide und Waffe auf dem Ruecken gehen mit
			bodyPose(*q.b.fit, face, pose); HairAir air; const float cover = s.lee(v.player, size_t(v.i));
			air.wind = c.g.wind.at(m.p + V3{0, 0, 1.4f}) * (1 - .9f * cover); air.wet = std::max(m.mode == Move::Swim ? 1.f : 0.f, c.g.wetAt(m.p) * (1 - cover) * .7f); air.water = m.mode == Move::Swim && m.waterZ > m.p.z + 1.6f ? 1.f : 0.f; air.reduced = c.o.reduced; BodyFx fx; fx.wet = air.wet;
			q.b.draw(c.st, pose, face, air, f.origin.z, c.dt, nearN < kNear ? v.d : 99.f, kHeroKey + uint32_t((v.player ? 0 : 1024) + v.i) * 4, fx); ++nearN;
			if (q.aura.k > 0 && v.d < 26 && !c.o.reduced && m.mode != Move::Swim) { const float viel = 3.4f * q.aura.k * std::min(1.f, c.fx.density) * (c.o.quality < .5f ? .35f : c.o.quality < 1.5f ? .7f : 1.f); // wenige Funken, auf «leicht» ein Drittel
				if (c.fx.every(q.funk, viel, std::min(c.dt, .1f))) { static const BodyBone wo[] = {BodyBone::Pelvis, BodyBone::Spine2, BodyBone::Spine3, BodyBone::ClavicleL, BodyBone::ClavicleR, BodyBone::LowerArmL, BodyBone::LowerArmR, BodyBone::CalfL, BodyBone::CalfR}; Rng& z = c.fx.rng; const float a = z.f() * kTau, r = z.range(.14f, .24f); Spark e; e.p = pose[size_t(wo[size_t(z.f() * 8.99f)])].p + V3{std::cos(a) * r, std::sin(a) * r, z.range(-.05f, .12f)}; e.v = {0, 0, z.range(.08f, .20f)}; e.life = z.range(1.6f, 2.6f); Col hell = q.aura.c; hell.a = .9f; e.c0 = rgba(hell); hell.a = 0; e.c1 = rgba(hell); e.glow = 1.f; e.size = z.range(.016f, .030f); e.grow = .4f; e.wind = .15f; e.curl = .10f; e.kind = uint32_t(Mote::Soft); c.fx.spark(e); } }
		}
	}
};
} // namespace
std::unique_ptr<StageActor> heroActor() { return std::make_unique<HeroActor>(); }
} // namespace aether
