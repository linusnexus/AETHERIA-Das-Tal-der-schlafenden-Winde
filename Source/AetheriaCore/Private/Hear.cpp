// Ohr, Weg des Klangs, Raummischer fuer Unreal und flache Listen fuer den Browser
#include "Aether/Hear.h"
#include "Aether/Arena.h"
#include "Aether/Aurelion.h"
#include "Aether/Boss.h"
#include "Aether/Game.h"
#include "Aether/Layout.h"
#include "Aether/Synth.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>

namespace aether {

static bool starts(const std::string& s, const char* p) { return s.compare(0, std::char_traits<char>::length(p), p) == 0; }
static bool ends(const std::string& s, const char* p) { const size_t n = std::char_traits<char>::length(p); return s.size() > n && s.compare(s.size() - n, n, p) == 0; }
static bool holdsBack(const std::string& id) { return ends(id, ".an"); } // Ausholen einer Kraft: derselbe Klang, leiser und tiefer
constexpr float kWindVol = .3f, kWindPitch = .72f;

Bus busOf(const std::string& id) {
	if (starts(id, "ton.")) return Bus::Music; if (starts(id, "ui.")) return Bus::Ui;
	for (const char* e : {".stimme", ".ruf", ".schmerz", ".raunt", ".stirbt", ".wach"}) if (ends(id, e)) return Bus::Voice; return Bus::Sound;
}
std::string soundFamily(const std::string& id) { const size_t k = id.rfind('.'); return k == std::string::npos ? id : id.substr(0, k); }

// ------------------------------------------------------------------ Ohr
float EarState::gain(Bus b) const {
	switch (b) {
	case Bus::Music: return master * music * (1 - .37f * duck) * (1 - .5f * talk); // 4 dB unter einem grossen Schlag, 6 dB unter einem Gespraech
	case Bus::Voice: return master * voice;
	case Bus::Ui: return master * ui;
	default: return master * sound * (1 - .2f * talk);
	}
}
float EarState::musicCut() const { return 18000.f * std::pow(.026f, .6f * under); }
EarState earOf(const Show& s, const Options& o) {
	EarState e; e.p = s.cam.out.p; e.q = s.cam.out.q; e.master = o.master; e.music = o.music; e.sound = o.sfx; e.voice = o.voice; e.ui = o.ui; e.time = s.now; e.muffle = std::max(s.muffle, s.under); e.under = s.under; e.duck = s.duck; e.talk = s.talk;
	e.room = s.roomK < 0 ? .05f + .16f * s.shelter : s.roomK; e.size = s.roomK < 0 ? .25f + .2f * s.shelter : s.roomS; // ertastet, sobald die ersten Strahlen zurueck sind
	const float cave = smooth(17, 8, dist(e.p, layout::kGrotto)), hall = e.p.z < -200 ? smooth(75, 40, distXY(e.p, kThrone)) : 0.f; e.room = mix(mix(e.room, .55f, cave), .34f, hall); e.size = mix(mix(e.size, 1, cave), 1, hall); return e;
}
Heard hearAt(V3 p, float vol, float ref, bool flat, Bus bus, float muffle, const EarState& e) {
	Heard h; h.vol = vol; if (!flat) {
		h.dst = dist(p, e.p); h.vol /= 1 + std::pow(h.dst / std::max(.5f, ref), 1.35f); h.cut /= 1 + h.dst / 70.f; h.at = rot(e.q.inv(), p - e.p); const float n = std::max(.3f, len(h.at)), side = clampf(h.at.y / n, -1, 1), near = smooth(.2f, 1.2f, h.dst);
		h.pan = side * near; h.itd = side * near * .00062f; if (h.at.x < 0) h.cut *= 1 - .45f * (-h.at.x / n) * near; /* von hinten schattet die Ohrmuschel ab */ h.at = h.at * near + V3{h.dst + .1f, 0, 0} * (1 - near); } // im Kopf hat ein Klang keine Richtung
	if (muffle > .01f) { h.cut = std::min(h.cut, 18000.f * std::pow(.026f, muffle)); h.vol *= 1 - .35f * muffle; }
	h.send = bus == Bus::Ui ? 0.f : bus == Bus::Music ? .10f : e.room * (.35f + .65f * smooth(1, 25, h.dst)) + (flat ? 0.f : .05f); return h;
}
float cueMuffle(const Cue& c, const EarState& e) {
	if (c.flat) return 0; const Bus b = busOf(c.id); if (b == Bus::Music || b == Bus::Ui) return 0;
	return std::max(c.muf >= 0 ? c.muf : dist(c.p, e.p) > 6 ? e.muffle * .8f : 0.f, .8f * e.under); }
// Freie Bahn durch ein Tuerblatt: der Strahl kennt nur feste Waende
static float shutDoor(const Game& g, V3 a, V3 b) {
	float k = 0; const V3 d = b - a; const float l2 = std::max(.01f, dot(d, d)); for (size_t i = 0; i < g.world.doors.size() && i < g.doorOpen.size(); ++i) { const V3 c = g.world.doors[i].center; const float t = dot(c - a, d) / l2; if (t > 0 && t < 1) if (const V3 q = a + d * t - c; std::fabs(q.z) < 1.3f && q.x * q.x + q.y * q.y < .72f) k = std::max(k, .6f * (1 - g.doorOpen[i])); } return k;
}
// Erst der gerade Weg, dann ueber die Kante hinweg oder seitlich daran vorbei, sonst zaehlt, wie dick es dazwischen ist
float wallsBetween(const Game& g, V3 ear, V3 src, float skin) {
	const Collision& C = g.world.col; auto open = [&](V3 a, V3 b) { const V3 d = b - a; const float L = len(d); return L < .05f || !C.ray(a, d * (1 / L), L, true).hit; };
	const V3 d = src - ear; const float L = len(d); if (L <= skin + .3f) return 0; const V3 u = d * (1 / L), end = src - u * skin; const RayHit a = C.ray(ear, u, L - skin, true); if (!a.hit) return shutDoor(g, ear, end);
	const float lift = clampf(L * .22f, 1.2f, 7.f); const V3 top = mix(ear, end, .5f) + V3{0, 0, lift}; if (open(ear, top) && open(top, end)) return .3f;
	const V3 side = norm(V3{-u.y, u.x, 0}, {0, 1, 0}) * clampf(L * .3f, 1.5f, 6.f); for (float k : {1.f, -1.f}) if (const V3 q = mix(ear, end, .5f) + side * k; open(ear, q) && open(q, end)) return .38f;
	const RayHit b = C.ray(end, -u, L - skin, true); const float deep = b.hit ? std::max(0.f, L - skin - a.t - b.t) : 6.f; return mix(.75f, 1.f, smooth(.6f, 6.f, deep));
}

// ------------------------------------------------------------------ Show: Einsaetze sammeln, Waende, Raum, Absenken
static float gapAt(const Game& g, V3 p) { float k = 0; for (size_t i = 0; i < g.world.doors.size(); ++i) { const float d = dist(g.world.doors[i].center, p); if (d < 9) k = std::max(k, g.doorOpen[i] * (1 - smooth(1.5f, 9, d))); } return k; }
void Show::put(Cue c) {
	if (cues.size() < kCueMax) { cues.push_back(std::move(c)); return; }
	auto weight = [&](const Cue& q) { return (busOf(q.id) == Bus::Music ? 100.f : 0.f) + q.vol / (q.flat ? 1.f : 1 + std::pow(dist(q.p, cam.out.p) / std::max(.5f, soundInfo(q.id).ref), 1.35f)); };
	size_t w = 0; float least = 1e9f; for (size_t i = 0; i < cues.size(); ++i) if (const float k = weight(cues[i]); k < least) { least = k; w = i; } if (weight(c) > least) cues[w] = std::move(c);
}
void Show::hark(const Game& g, float dt) {
	const V3 ear = cam.out.p; const int turnN = feltN++; const float in = smooth(.5f, .8f, shelter);
	{ // Raum ertasten: je Schritt ein Strahl reihum, acht ringsum, einer nach oben
		const int i = turnN % 9; const float a = kTau * float(i) / 8 + .2f; const V3 d = i == 8 ? V3{0, 0, 1} : norm(V3{std::cos(a), std::sin(a), i % 2 ? .35f : .04f}); const RayHit h = g.world.col.ray(ear, d, 60, true); freeWay[i] = h.hit ? std::max(.4f, h.t) : 99.f;
		if (feltN >= 9) { float walls = 0, way = 0; for (int k = 0; k < 8; ++k) { walls += (1 - smooth(24, 60, freeWay[k])) / 8; way += std::min(freeWay[k], 50.f) / 9; } way += std::min(freeWay[8], 50.f) / 9; const float roof = std::max(1 - smooth(30, 60, freeWay[8]), shelter > .9f ? 1.f : 0.f), shut = roof * walls * walls, big = smooth(2.5f, 26, way);
			const float k = .05f + shut * mix(.17f, .33f, big) + (1 - roof) * .06f * walls, s = mix(.45f, mix(.12f, 1, big), shut); if (roomK < 0) { roomK = k; roomS = s; } else { roomK = damp(roomK, k, 3, dt); roomS = damp(roomS, s, 3, dt); } } }
	const float door = mix(1, mix(.45f, 1, sat(muffle)), in); int rays = 0; float boom = 0; bool voice = false; // drinnen bestimmt die Tuer, was durch die Wand kommt
	auto wall = [&](V3 p, float skin) { const float w = wallsBetween(g, ear, p, skin); return w > .5f ? w * door * (1 - .35f * (1 - in) * gapAt(g, p)) : w; };
	for (Cue& c : cues) {
		const SoundInfo S = soundInfo(c.id); if (c.var < 0) { const int n = std::max(1, S.variants); auto it = spoke.find(c.id); const int was = it == spoke.end() ? -1 : it->second; const int v = was < 0 || n < 2 ? int(hash2(turnN, int(c.id.size())) * float(n)) % n : (was + 1 + int(hash2(turnN, rays + 7) * float(n - 1)) % std::max(1, n - 1)) % n; c.var = v; spoke[c.id] = v; } // nie zweimal dieselbe Fassung hintereinander
		const Bus b = busOf(c.id); if (c.muf < 0) { c.muf = 0; if (!c.flat && b != Bus::Music && b != Bus::Ui) if (const float d = dist(c.p, ear); d > 1.4f) { if (rays < 8 && d < 130) { ++rays; c.muf = wall(c.p, clampf(S.ref * .12f, .8f, 4.f)); } else c.muf = d > 6 ? muffle * .8f : 0.f; } }
		if (b == Bus::Music || b == Bus::Ui) continue; const float v = c.vol * (1 - .35f * c.muf) / (c.flat ? 1.f : 1 + std::pow(dist(c.p, ear) / std::max(.5f, S.ref), 1.35f)); if (S.heavy) boom = std::max(boom, smooth(.42f, .95f, v)); voice |= c.id == "nachklang.stimme" && v > .2f; }
	for (int k = 0, seen = 0; k < int(loops.size()) && k < int(kLoopSlots) && seen < 2; ++k) { const size_t i = size_t(loopN++) % std::min(loops.size(), kLoopSlots); const LoopVoice& L = loops[i]; if (L.flat || L.vol < .01f || !L.id || !*L.id) continue; ++seen; const float r = soundInfo(L.id).ref; const float w = dist(L.p, ear) < 160 ? wall(L.p + V3{0, 0, .4f}, clampf(r * .3f, 1.4f, 9.f)) : wallT[i]; wallT[i] = w; if (!wallOn[i]) wallOf[i] = w; wallOn[i] = 1; }
	for (size_t i = 0; i < loops.size() && i < kLoopSlots; ++i) { LoopVoice& L = loops[i]; if (L.vol < .01f) { wallOn[i] = 0; wallOf[i] = wallT[i] = 0; continue; } wallOf[i] = damp(wallOf[i], wallT[i], 4, dt); if (!L.flat) L.muffle = std::max(L.muffle, wallOf[i]); }
	talkT = voice ? 1.8f : std::max(0.f, talkT - dt); const bool say = chat || talkT > 0; talk = damp(talk, say ? 1.f : 0.f, say ? 5.f : 1.4f, dt); if (talk < .002f) talk = 0;
	boomK = std::max(boom, boomK - dt / .55f); duck = damp(duck, sat(boomK * 1.4f), boomK > duck ? 40.f : 7.f, dt); if (duck < .002f) duck = 0; if (boomK < 0) boomK = 0;
}

// ------------------------------------------------------------------ Raummischer
void Mixer::frame(const EarState& e, const std::vector<Cue>& cues, const std::vector<LoopVoice>& loops) {
	const std::lock_guard<std::mutex> g(mx); inEar = e; for (const Cue& c : cues) if (inCues.size() < kCueMax) inCues.push_back(c); inLoops = loops; fresh = true;
}
void Mixer::place(Voice& v, const EarState& e) const { const Heard h = hearAt(v.p, v.base, v.c ? v.c->ref : 4.f, v.flat, v.bus, v.muf, e); v.pan = h.pan; v.itd = h.itd; v.cut = v.bus == Bus::Music ? e.musicCut() : h.cut; v.send = h.send; v.vol = h.vol * e.gain(v.bus); }
void Mixer::render(float* out, int frames, int rate) {
	std::vector<Cue> cues; bool got = false; { const std::lock_guard<std::mutex> g(mx); if (fresh) { ear = inEar; cues.swap(inCues); curLoops = inLoops; fresh = false; got = true; } }
	hall.tune(rate);
	if (got) { // Musikuhr: der Spielfaden meldet sich im Bildtakt, der Abstand der Uhren wird geglaettet, damit geplante Toene auf die Abtastung genau sitzen
		const double o = double(played) / rate - ear.time; off = std::fabs(o - off) > .12 ? o : off + (o - off) * .04;
		for (const Cue& c : cues) {
			const Clip* k = bank.find(c.id, c.var >= 0 ? uint32_t(c.var) : pick++); if (!k || k->s.empty()) continue; Voice* v = nullptr; for (Voice& x : one) if (!x.used) { v = &x; break; }
			if (!v) { for (Voice& x : one) if (x.bus != Bus::Music && (!v || x.vol < v->vol)) v = &x; if (!v) { v = &one[0]; for (Voice& x : one) if (x.vol < v->vol) v = &x; } } // voll: die leiseste Stimme weicht, Musik zuletzt
			const bool an = holdsBack(c.id); *v = Voice{}; v->used = true; v->c = k; v->p = c.p; v->flat = c.flat; v->base = c.vol * (an ? kWindVol : 1.f); v->pitch = clampf(c.pitch * (an ? kWindPitch : 1.f), .2f, 4.f); v->bus = busOf(c.id); v->muf = cueMuffle(c, ear); if (c.at > 0) v->at = -std::max(0., c.at + off - double(played) / rate) * double(kClipRate) * double(v->pitch); }
		for (size_t i = 0; i < lo.size(); ++i) { Voice& v = lo[i]; if (i >= curLoops.size()) { v.base = 0; continue; } const LoopVoice& L = curLoops[i]; if (!L.id || !*L.id) { v.base = 0; continue; } /* unbenutzter Platz */ if (!v.c || v.id != L.id) { if (v.c && v.l + v.r > .001f) { v.base = 0; continue; } const Clip* k = bank.find(L.id, 0); if (!k) continue; v = Voice{}; v.c = k; v.id = L.id; v.bus = busOf(v.id); v.used = v.loop = true; v.at = double(i) * 3001.; v.l = v.r = 0; v.fresh = false; } v.p = L.p; v.base = L.vol; v.pitch = clampf(L.pitch, .3f, 3.f); v.flat = L.flat; v.muf = L.muffle; }
	}
	for (Voice& v : one) if (v.used) place(v, ear); for (Voice& v : lo) if (v.c) place(v, ear);
	std::fill(out, out + frames * 2, 0.f); std::vector<float> send(size_t(frames), 0.f); int n = 0; const float inc = float(kClipRate) / float(rate);
	auto mix = [&](Voice& v) {
		const std::vector<float>& s = v.c->s; const int N = int(s.size()); const float a = v.pan * .5f + .5f; const float tl = v.vol * std::cos(a * kPi * .5f) * 1.2f, tr = v.vol * std::sin(a * kPi * .5f) * 1.2f; if (v.fresh) { v.l = tl; v.r = tr; v.fresh = false; }
		if (v.loop && v.l + v.r + tl + tr < 1e-5f) { v.at = std::fmod(v.at + double(frames) * double(inc * v.pitch), double(N)); return; } ++n;
		const float sl = (tl - v.l) / float(frames), sr = (tr - v.r) / float(frames), k = 1 - std::exp(-kTau * std::min(v.cut, float(rate) * .45f) / float(rate)); const double step = double(inc * v.pitch); const double ol = v.itd > 0 ? double(v.itd) * kClipRate : 0, orr = v.itd < 0 ? -double(v.itd) * kClipRate : 0;
		auto get = [&](double x) { if (v.loop) { x = std::fmod(x, double(N)); if (x < 0) x += N; } else if (x < 0) return 0.f; const int i = int(x); if (i >= N) return 0.f; const float f = float(x - i); const float p = s[size_t(i)], q = i + 1 < N ? s[size_t(i + 1)] : v.loop ? s[0] : 0.f; return p + (q - p) * f; };
		for (int i = 0; i < frames; ++i) { const float L = get(v.at - ol), Q = get(v.at - orr); v.at += step; v.zl += k * (L - v.zl); v.zr += k * (Q - v.zr); v.l += sl; v.r += sr; out[i * 2] += v.zl * v.l; out[i * 2 + 1] += v.zr * v.r; send[size_t(i)] += (v.zl * v.l + v.zr * v.r) * .5f * v.send; }
		if (v.loop) v.at = std::fmod(v.at, double(N)); else if (v.at - std::max(ol, orr) >= N) v.used = false;
	};
	for (Voice& v : one) if (v.used) mix(v); for (Voice& v : lo) if (v.c) mix(v); active = n; played += uint64_t(frames);
	for (int i = 0; i < frames; ++i) {
		float hl, hr; hall.run(send[size_t(i)], ear.size, hl, hr); const float l = out[i * 2] + hl, r = out[i * 2 + 1] + hr, pk = std::max(std::fabs(l), std::fabs(r)) * limit; if (pk > .92f) limit *= .92f / pk; else limit = std::min(1.f, limit + .35f / float(rate)); out[i * 2] = clampf(l * limit, -1, 1); out[i * 2 + 1] = clampf(r * limit, -1, 1);
	}
}

// ------------------------------------------------------------------ Listen fuer den Browser
std::vector<SoundPlace>& soundPlaces() { static std::vector<SoundPlace> v = [] { std::vector<SoundPlace> o = {{"nyxar", kThrone, 170}, {"aurelion", kCrown, 190}}; // Werkstaetten im Tal: ihre Klaenge tragen gut vierzig Meter, bereit liegen sie frueher
	for (const char* pre : {"hammer", "saege", "schaufel"}) o.push_back({pre, layout::kCarp, 95, HearRank::Common}); for (const char* pre : {"lehm", "scheibe", "geschirr", "ofentuer", "ofen", "krug"}) o.push_back({pre, layout::kThrow, 70, HearRank::Common}); for (const char* pre : {"webschlag", "kurbel", "hammer"}) o.push_back({pre, layout::kMill, 75, HearRank::Common});
	 for (const ArenaDef& a : arenas()) for (const char* pre : {a.warden, "hueter"}) o.push_back({pre, {a.p.x, a.p.y, a.z}, a.r + 130}); return o; }(); return v; }
int Hearing::find(const std::string& id) {
	if (index.empty()) { const std::vector<std::string>& all = soundIds(); for (size_t i = 0; i < all.size() && i < 65535; ++i) { index.emplace(all[i], uint16_t(i)); refs.push_back(soundInfo(all[i]).ref); } asked.assign(all.size(), -1e9); rank.assign(all.size(), uint8_t(HearRank::Common)); }
	const auto it = index.find(holdsBack(id) ? id.substr(0, id.size() - 3) : id); return it == index.end() ? -1 : int(it->second);
}
void Hearing::listen(const Show& s) { add(s.cues, s.now, earOf(s, Options{})); }
void Hearing::add(const std::vector<Cue>& cs, double now, const EarState& e) {
	bool fresh = false; for (const Cue& c : cs) {
		const int i = find(c.id); if (i < 0) { ++lost; continue; } if (now - asked[size_t(i)] > 60) { fresh = true; const std::string f = soundFamily(soundIds()[size_t(i)]); if (busOf(c.id) != Bus::Music) family[f] = now; } asked[size_t(i)] = now;
		int same = 0; for (const Live& v : live) same += v.id == i && std::fabs(now - v.born) < .05 && v.at <= 0 && c.at <= 0; if (same >= 5) { ++lost; continue; } // fuenfmal derselbe Klang in drei Bildern ist genug
		Live v; v.key = next++; v.id = uint16_t(i); v.variant = uint16_t(c.var >= 0 ? c.var : int(v.key) % std::max(1, soundInfo(soundIds()[size_t(i)]).variants)); v.p = c.p; v.flat = c.flat; const bool an = holdsBack(c.id); v.vol = c.vol * (an ? kWindVol : 1.f); v.pitch = clampf(c.pitch * (an ? kWindPitch : 1.f), .2f, 4.f); v.muf = cueMuffle(c, e); v.ref = refs[size_t(i)]; v.at = c.at; v.born = now; v.bus = busOf(c.id); live.push_back(v); }
	if (fresh) rankT = -1e9;
}
void Hearing::order(const Show& s, bool force) {
	if (!force && std::fabs(s.now - rankT) < 2 && dist(rankP, s.cam.out.p) < 25) return; rankT = s.now; rankP = s.cam.out.p; find("wind"); const std::vector<std::string>& all = soundIds();
	static const char* const boss[] = {"ton.pauke", "ton.wirbel", "ton.amboss", "ton.streicher", "ton.geigen", "ton.horn", "ton.braam", "ton.chor"};
	std::vector<uint8_t> r(all.size(), uint8_t(HearRank::Common)); auto lift = [&](size_t i, HearRank k) { r[i] = std::min(r[i], uint8_t(k)); }; bool arena = false; std::map<std::string, HearRank> bound; for (const SoundPlace& p : soundPlaces()) { const bool here = dist(p.at, s.cam.out.p) < p.reach; arena |= here && p.away == HearRank::Later; const auto b = bound.emplace(p.pre, p.away).first; if (here) b->second = HearRank::Here; }
	for (size_t i = 0; i < all.size(); ++i) { const std::string& id = all[i], f = soundFamily(id); const std::string top = f.substr(0, f.find('.')); const auto b = bound.find(top); const auto q = family.find(f); const bool lately = s.now - asked[i] < 90, kin = q != family.end() && s.now - q->second < 180;
		if (b != bound.end()) r[i] = uint8_t(b->second); if (soundEarly(id) > 0) lift(i, HearRank::First); for (const char* p : boss) if (id == p) r[i] = uint8_t(arena ? HearRank::Here : HearRank::Later); if (kin || (s.daylight < .25f && (top == "russ" || top == "falter" || top == "mahr"))) lift(i, HearRank::Here); /* in der Daemmerung, bevor das erste Nachtwesen kommt */ if (lately) lift(i, HearRank::First); }
	for (const LoopVoice& L : s.loops) if (L.id && *L.id) if (const int i = find(L.id); i >= 0) lift(size_t(i), L.vol > .01f ? HearRank::Now : HearRank::Here);
	if (r != rank || !head.rank) { rank.swap(r); ++head.rank; }
}
void Hearing::build(const Show& s, const Options& o, bool still) {
	const EarState e = earOf(s, o); stillK += ((still ? 1.f : 0.f) - stillK) * .14f; head.now = s.now; head.room = e.room; head.size = e.size; head.muffle = e.muffle; head.under = e.under; head.duck = e.duck; head.talk = e.talk; head.musicCut = e.musicCut();
	for (size_t b = 0; b < size_t(Bus::Count); ++b) head.gain[b] = e.gain(Bus(b)) * (Bus(b) == Bus::Ui ? 1.f : Bus(b) == Bus::Music ? 1 - .35f * stillK : 1 - .8f * stillK);
	bool moved = false; loops.clear(); for (size_t i = 0; i < s.loops.size() && i < slot.size(); ++i) { // Dauerklaenge: ein Platz, eine Stimme; wechselt die Kennung, beginnt eine neue
		const LoopVoice& L = s.loops[i]; Slot& q = slot[i]; if (!L.id || !*L.id) { q.key = 0; q.name.clear(); continue; } if (q.name != L.id) { q.name = L.id; q.key = 0; const int k = find(q.name); if (k < 0) { q.name.clear(); continue; } q.id = uint16_t(k); q.ref = refs[size_t(k)]; q.bus = busOf(q.name); }
		if (L.vol > .004f) q.was = 1; else q.was -= 1 / 60.f; if (q.was <= 0) { q.key = 0; continue; } if (!q.key) { q.key = next++; moved = true; } const Heard h = hearAt(L.p, L.vol, q.ref, L.flat, q.bus, L.muffle, e);
		LoopOut v; v.key = q.key; v.id = q.id; v.p = h.at; v.vol = h.vol; v.pitch = clampf(L.pitch, .3f, 3.f); v.at = float(std::fmod(double(i) * 3001. / double(kClipRate) + s.now, 3600.)); /* laeuft unhoerbar weiter wie im Mischer, sonst begaenne jeder Tauchgang mit demselben Blubbern */ v.cut = h.cut; v.send = h.send; v.pan = h.pan; v.bus = uint32_t(q.bus); v.flags = kHearLoop | (L.flat ? uint32_t(kHearFlat) : h.dst < 14 ? uint32_t(kHearNear) : 0u); loops.push_back(v); }
	order(s, moved); live.erase(std::remove_if(live.begin(), live.end(), [&](const Live& v) { return s.now - std::max(v.born, v.at) > 40 || v.at > s.now + 5; }), live.end());
	cues.clear(); for (Live& v : live) { const Heard h = hearAt(v.p, v.vol, v.ref, v.flat, v.bus, v.muf, e); v.heard = h.vol * std::max(.02f, head.gain[size_t(v.bus)]); CueOut c; c.key = v.key; c.id = v.id; c.variant = v.variant; c.p = h.at; c.vol = h.vol; c.pitch = v.pitch; c.at = v.at > 0 ? float(v.at - s.now) : 0.f; c.cut = v.bus == Bus::Music ? 18000.f : h.cut; c.send = h.send; c.pan = h.pan; c.bus = uint32_t(v.bus); c.flags = (v.flat ? uint32_t(kHearFlat) : h.dst < 14 ? uint32_t(kHearNear) : 0u) | (v.at > 0 ? uint32_t(kHearPlan) : 0u); cues.push_back(c); }
	if (const size_t room = size_t(kHearVoices) - std::min(loops.size(), size_t(kHearVoices)); live.size() > room) { // zu viele: die leisesten weichen, Musik zuletzt
		std::vector<size_t> by(live.size()); for (size_t i = 0; i < by.size(); ++i) by[i] = i; auto w = [&](size_t i) { return live[i].heard + (live[i].bus == Bus::Music ? 100.f : live[i].bus == Bus::Ui ? 50.f : 0.f); }; std::stable_sort(by.begin(), by.end(), [&](size_t a, size_t b) { return w(a) > w(b); }); by.resize(room); std::sort(by.begin(), by.end()); lost += uint32_t(live.size() - room);
		std::vector<Live> l; std::vector<CueOut> c; for (size_t i : by) { l.push_back(live[i]); c.push_back(cues[i]); } live.swap(l); cues.swap(c); }
	float sum = 0; for (const CueOut& c : cues) sum += c.vol * c.vol; for (const LoopOut& c : loops) sum += c.vol * c.vol * .1f; head.load = std::sqrt(sum); head.cues = uint32_t(cues.size()); head.loops = uint32_t(loops.size()); head.lost = lost;
}
void Hearing::ended(uint32_t key) { live.erase(std::remove_if(live.begin(), live.end(), [&](const Live& v) { return v.key == key; }), live.end()); }
void Hearing::reset() { live.clear(); for (Slot& q : slot) q = Slot{}; cues.clear(); loops.clear(); head.cues = head.loops = 0; stillK = 0; rankT = -1e9; family.clear(); std::fill(asked.begin(), asked.end(), -1e9); }

const std::string& hearLayout() {
	static const std::string J = [] {
		std::string j = "{\"head\":{\"bytes\":" + std::to_string(sizeof(HearHead)) + ",\"fields\":{"; auto f = [&](const char* n, size_t at, const char* type, size_t c) { j += "\"" + std::string(n) + "\":[" + std::to_string(at) + ",\"" + type + "\"," + std::to_string(c) + "],"; };
#define H(n, type, c) f(#n, offsetof(HearHead, n), type, c);
		H(now, "f64", 1) H(gain, "f32", size_t(Bus::Count)) H(room, "f32", 1) H(size, "f32", 1) H(muffle, "f32", 1) H(under, "f32", 1) H(duck, "f32", 1) H(talk, "f32", 1) H(musicCut, "f32", 1) H(load, "f32", 1) H(cues, "u32", 1) H(loops, "u32", 1) H(lost, "u32", 1) H(rank, "u32", 1)
#undef H
		j.back() = '}'; j += "},\"cue\":{\"stride\":" + std::to_string(sizeof(CueOut)) + ",\"fields\":{";
#define C(n, type, c) f(#n, offsetof(CueOut, n), type, c);
		C(key, "u32", 1) C(id, "u16", 1) C(variant, "u16", 1) C(p, "f32", 3) C(vol, "f32", 1) C(pitch, "f32", 1) C(at, "f32", 1) C(cut, "f32", 1) C(send, "f32", 1) C(pan, "f32", 1) C(bus, "u32", 1) C(flags, "u32", 1)
#undef C
		j.back() = '}'; j += "},\"bus\":[\"klang\",\"musik\",\"stimmen\",\"oberflaeche\"],\"sounds\":["; for (const std::string& id : soundIds()) { const SoundInfo s = soundInfo(id); char b[96]; std::snprintf(b, sizeof b, "[\"%s\",%d,%d,%.2f],", id.c_str(), s.variants, s.loop ? 1 : 0, double(s.ref)); j += b; } j.back() = ']'; return j + "}"; }();
	return J;
}

} // namespace aether
