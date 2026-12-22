// Schreibt alle Klaenge und eine Hoerprobe des Mischers als WAV nach <ordner>.
#include "Aether/Synth.h"
#include <chrono>
#include <cstdio>
#include <cstring>
using namespace aether;
static void wav(const std::string& f, const std::vector<float>& s, int ch, int rate) { FILE* o = fopen(f.c_str(), "wb"); if (!o) return; const uint32_t n = uint32_t(s.size() * 2); auto u32 = [&](uint32_t v) { fwrite(&v, 4, 1, o); }; auto u16 = [&](uint16_t v) { fwrite(&v, 2, 1, o); }; fwrite("RIFF", 1, 4, o); u32(36 + n); fwrite("WAVEfmt ", 1, 8, o); u32(16); u16(1); u16(uint16_t(ch)); u32(uint32_t(rate)); u32(uint32_t(rate * ch * 2)); u16(uint16_t(ch * 2)); u16(16); fwrite("data", 1, 4, o); u32(n); for (float v : s) { const int16_t q = int16_t(clampf(v, -1, 1) * 32767); fwrite(&q, 2, 1, o); } fclose(o); }
int main(int argc, char** argv) {
	const std::string dir = argc > 1 ? argv[1] : "out/klang"; const auto t0 = std::chrono::steady_clock::now(); SoundBank b; b.build(4); size_t mem = 0; for (const std::string& id : soundIds()) { const Clip* c = b.find(id, 0); mem += c->s.size() * 4 * size_t(soundVariants(id)); wav(dir + "/" + id + ".wav", c->s, 1, kClipRate); }
	printf("%zu Klaenge in %.2f s, etwa %.0f MB\n", soundIds().size(), std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(), double(mem) / 1048576.);
	const auto t1 = std::chrono::steady_clock::now(); Mixer m(b); std::vector<float> out, o(960); EarState e; e.room = .08f; for (int k = 0; k < 2000; ++k) { const float t = float(k) * .01f; std::vector<Cue> c; if (k % 45 == 0) c.push_back({k % 90 ? "schritt.kies" : "schritt.gras", {0, k % 90 ? .2f : -.2f, -1.6f}, 1, 1, false}); if (k % 300 == 150) c.push_back({"windtritt", {1, 0, -1}, 1, 1, false}); if (k % 60 == 0) { static const int s[] = {0, 4, 7, 9, 7, 4, 2, 0}; c.push_back({"ton.harfe", {}, .5f, std::pow(2.f, float(s[(k / 60) % 8]) / 12.f), true}); } m.frame(e, c, {{"bach", {4, 6, -2}, .8f, 1, 0, false}, {"wind", {}, .3f, 1 + .2f * std::sin(t), 0, true}, {"webstuhl", {-10, -8, 3}, .8f, 1, t > 10 ? 0.f : .8f, false}}); m.render(o.data(), 480, 48000); out.insert(out.end(), o.begin(), o.end()); } wav(dir + "/_hoerprobe.wav", out, 2, 48000); printf("Mischer: 20 s in %.2f s\n", std::chrono::duration<double>(std::chrono::steady_clock::now() - t1).count()); return 0;
}
