// Schreibt alle Klaenge und eine Hoerprobe des Mischers als WAV nach <ordner>.
#include "Aether/Synth.h"
#include "Aether/Aurelion.h"
#include "Aether/Boss.h"
#include "Aether/Game.h"
#include "Aether/Show.h"
#include <chrono>
#include <cstdio>
#include <cstring>
using namespace aether;
static void wav(const std::string& f, const std::vector<float>& s, int ch, int rate) { FILE* o = fopen(f.c_str(), "wb"); if (!o) return; const uint32_t n = uint32_t(s.size() * 2); auto u32 = [&](uint32_t v) { fwrite(&v, 4, 1, o); }; auto u16 = [&](uint16_t v) { fwrite(&v, 2, 1, o); }; fwrite("RIFF", 1, 4, o); u32(36 + n); fwrite("WAVEfmt ", 1, 8, o); u32(16); u16(1); u16(uint16_t(ch)); u32(uint32_t(rate)); u32(uint32_t(rate * ch * 2)); u16(uint16_t(ch * 2)); u16(16); fwrite("data", 1, 4, o); u32(n); for (float v : s) { const int16_t q = int16_t(clampf(v, -1, 1) * 32767); fwrite(&q, 2, 1, o); } fclose(o); }
// Ein ganzer Kampf durch den echten Mischer: Erwachen, drei Phasen, Kniefall, Ende. Dazu die Klaenge ohne Musik, zum Messen.
static void kampf(const std::string& dir, const SoundBank& b, bool music) {
	auto gp = std::make_unique<Game>(); auto sp = std::make_unique<Show>(); Game& g = *gp; Show& s = *sp; g.init(false); g.addPlayer("a", "A"); s.init(g); Options o; if (!music) o.music = 0; CamInput ci; const float dt = 1.f / 60.f; g.hoursPerSec = 0; g.hour = 14; g.f.set("umbrael.offen", 1); g.f.set("p.a.klinge", 1); g.rebuild(); Player& P = g.players[0]; const V3 c = kThrone; P.m.teleport(c + V3{0, -7.5f, .1f}, kPi * .5f); for (int i = 0; i < 6; ++i) P.m.tick(dt, {}, g.env()); s.cam.reset(P.m); s.cam.yaw = kPi * .5f; bool ok = false; g.nyxUse(0, "nyxar.wecken", P.m.p, ok);
	Mixer m(b); std::vector<float> out, buf(1600); FILE* log = fopen((dir + "/_kampf.txt").c_str(), "w"); float hit = 0; for (int i = 0; i < int(92 * 60); ++i) {
		P.m.events.clear(); g.events.clear(); P.fight.light = std::max(P.fight.light, 5.f); P.fight.safe = 1; const float t = float(i) * dt; const V3 q = g.nyx.p - P.m.p; MoveInput in; const V3 side{-q.y, q.x, 0}; in.wish = g.nyx.st == NyxSt::Wake ? V3{} : norm(norm(flat(q)) * (len(flat(q)) - 7.f) * .4f + norm(side) * (std::sin(t * .35f) > 0 ? .8f : -.8f)); in.look = norm(q); P.aim = in.look; P.eye = s.cam.out.p; P.in = in; g.tick(dt);
		hit -= dt; if (hit < 0 && g.nyx.hittable() && len(flat(q)) < 11) { hit = .75f; g.hitNyx(0, t > 78 ? 30.f : 2.6f, 1.2f, g.nyx.core(), norm(q)); }
		s.tick(g, 0, dt, ci, o); m.frame(earOf(s, o), s.cues, s.loops); if (log) for (const Cue& k : s.cues) if (k.id.compare(0, 4, "ton.") != 0) fprintf(log, "%.2f %s %.2f\n", double(t), k.id.c_str(), double(k.vol)); m.render(buf.data(), 800, 48000); out.insert(out.end(), buf.begin(), buf.end()); }
	if (log) fclose(log); wav(dir + (music ? "/_kampf.wav" : "/_kampf_ohne_musik.wav"), out, 2, 48000);
}
// Dasselbe mit Aurelion: Ankunft, alle drei Stufen, ein Siegel nach dem andern, Befreiung.
static void sonne(const std::string& dir, const SoundBank& b, bool music) {
	auto gp = std::make_unique<Game>(); auto sp = std::make_unique<Show>(); Game& g = *gp; Show& s = *sp; g.init(false); g.addPlayer("a", "A"); s.init(g); Options o; if (!music) o.music = 0; CamInput ci; const float dt = 1.f / 60.f; g.hoursPerSec = 0; g.hour = 14; for (const char* k : {"himmel.offen", "garten.blueht", "p.a.klinge"}) g.f.set(k, 1); g.rebuild(); Player& P = g.players[0]; P.m.teleport(kCrown + V3{-1.5f, 0, .1f}, 0); for (int i = 0; i < 6; ++i) P.m.tick(dt, {}, g.env()); s.cam.reset(P.m); bool ok = false; g.aurUse(0, "aurelion.wecken", P.m.p, ok);
	Mixer m(b); std::vector<float> out, buf(1600); FILE* log = fopen((dir + "/_sonne.txt").c_str(), "w"); float hit = 0; for (int i = 0; i < int(96 * 60); ++i) {
		P.m.events.clear(); g.events.clear(); P.fight.light = std::max(P.fight.light, 5.f); P.fight.safe = 1; const float t = float(i) * dt; const V3 q = g.aur.p - P.m.p; P.in = {}; P.aim = norm(q); P.eye = s.cam.out.p; if (g.aur.st == AurSt::Bound && g.aur.t > 3) { P.m.teleport(g.aur.sealAt(g.aur.seals, g.time) + V3{-1.2f, 0, .1f}, 0); g.aurUse(0, "aurelion.siegel", P.m.p, ok); P.m.teleport(g.aur.shard(0, g.time).p + V3{0, 0, .1f}, 0); } g.tick(dt);
		hit -= dt; if (hit < 0 && g.aur.hittable()) { hit = .75f; g.hitAur(0, t > 60 ? 14.f : 3.4f, 1.6f, g.aur.heart(), norm(q)); }
		s.tick(g, 0, dt, ci, o); m.frame(earOf(s, o), s.cues, s.loops); if (log) for (const Cue& k : s.cues) if (k.id.compare(0, 4, "ton.") != 0) fprintf(log, "%.2f %s %.2f\n", double(t), k.id.c_str(), double(k.vol)); m.render(buf.data(), 800, 48000); out.insert(out.end(), buf.begin(), buf.end()); }
	if (log) fclose(log); wav(dir + (music ? "/_sonne.wav" : "/_sonne_ohne_musik.wav"), out, 2, 48000);
}
int main(int argc, char** argv) {
	const std::string dir = argc > 1 ? argv[1] : "out/klang"; const auto t0 = std::chrono::steady_clock::now(); SoundBank b; b.build(4); if (argc > 2 && !std::strcmp(argv[2], "kampf")) { if (argc > 3) { sonne(dir, b, false); sonne(dir, b, true); return 0; } kampf(dir, b, false); kampf(dir, b, true); return 0; } size_t mem = 0; for (const std::string& id : soundIds()) { const Clip* c = b.find(id, 0); mem += c->s.size() * 4 * size_t(soundVariants(id)); wav(dir + "/" + id + ".wav", c->s, 1, kClipRate); }
	printf("%zu Klaenge in %.2f s, etwa %.0f MB\n", soundIds().size(), std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(), double(mem) / 1048576.);
	const auto t1 = std::chrono::steady_clock::now(); Mixer m(b); std::vector<float> out, o(960); EarState e; e.room = .08f; for (int k = 0; k < 2000; ++k) { const float t = float(k) * .01f; std::vector<Cue> c; if (k % 45 == 0) c.push_back({k % 90 ? "schritt.kies" : "schritt.gras", {0, k % 90 ? .2f : -.2f, -1.6f}, 1, 1, false}); if (k % 300 == 150) c.push_back({"windtritt", {1, 0, -1}, 1, 1, false}); if (k % 60 == 0) { static const int s[] = {0, 4, 7, 9, 7, 4, 2, 0}; c.push_back({"ton.harfe", {}, .5f, std::pow(2.f, float(s[(k / 60) % 8]) / 12.f), true}); } m.frame(e, c, {{"bach", {4, 6, -2}, .8f, 1, 0, false}, {"wind", {}, .3f, 1 + .2f * std::sin(t), 0, true}, {"webstuhl", {-10, -8, 3}, .8f, 1, t > 10 ? 0.f : .8f, false}}); m.render(o.data(), 480, 48000); out.insert(out.end(), o.begin(), o.end()); } wav(dir + "/_hoerprobe.wav", out, 2, 48000); printf("Mischer: 20 s in %.2f s\n", std::chrono::duration<double>(std::chrono::steady_clock::now() - t1).count()); return 0;
}
