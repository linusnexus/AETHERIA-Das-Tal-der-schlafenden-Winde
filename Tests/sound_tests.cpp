#include "Aether/Layout.h"
// Klang: jede benutzte Kennung ist vorhanden, Pegel und Schleifen sind sauber, der Raummischer ordnet Richtung, Naehe und Daempfung.
#include "Aether/Synth.h"
#include "test.h"
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <regex>
#include <set>
#include <sstream>
using namespace aether;

static float rms(const std::vector<float>& s, size_t a, size_t b) { double e = 0; for (size_t i = a; i < b; ++i) e += double(s[i]) * s[i]; return float(std::sqrt(e / double(std::max<size_t>(1, b - a)))); }
static SoundBank& theBank() { static SoundBank b; static const bool k = (b.build(4), true); (void)k; return b; }

TEST(snd_ids, "Klang: jede im Quelltext verwendete Kennung ist hinterlegt") {
	std::set<std::string> known(soundIds().begin(), soundIds().end()), used; const std::regex a(R"((?:(?:cue|snd|play|tone|note)\(|\bset\(\d+, )\"([a-z0-9.]+)\")"), b(R"(EvKind::Sound,[^;]*?\"([a-z0-9]+(?:\.[a-z0-9]+)*)\")"), c(R"(\"(schritt\.[a-z]+)\")");
	int files = 0; for (const auto& f : std::filesystem::recursive_directory_iterator(AETHER_SRC)) { if (f.path().extension() != ".cpp" || f.path().filename() == "Synth.cpp") continue; ++files; std::ifstream in(f.path()); std::stringstream ss; ss << in.rdbuf(); const std::string t = ss.str(); const std::string n = f.path().filename().string(); for (const std::regex* r : {&a, &b, &c}) { if (r == &a && n != "Show.cpp" && n != "Game.cpp" && n != "Quest.cpp" && n != "Powers.cpp" && n != "Build.cpp" && n.rfind("Vfx", 0) != 0 && f.path().parent_path().filename() != "Wardens" /* Leiber der Hueter */) continue; for (std::sregex_iterator i(t.begin(), t.end(), *r), e; i != e; ++i) used.insert((*i)[1]); } }
	for (const char* k : {"wind", "wasser", "wurzel", "frost", "faden", "stein", "glut", "echo"}) used.insert(std::string("kraft.") + k);
	CHECK(files > 10 && used.size() > 45, "nur %zu Kennungen in %d Dateien gefunden", used.size(), files); for (const std::string& u : used) CHECK(known.count(u) || u == "kraft." || soundVariants(u) > 0, "Klang '%s' fehlt", u.c_str());
	printf("  %zu benutzte Kennungen, %zu hinterlegt\n", used.size(), known.size());
}
TEST(snd_levels, "Klang: Pegel, Laenge, Stille und Schleifennaht") {
	SoundBank& b = theBank(); CHECK(b.ready(), "Vorrat nicht fertig");
	for (const std::string& id : soundIds()) for (int v = 0; v < soundVariants(id); ++v) {
		const Clip* c = b.find(id, uint32_t(v)); if (!c) { CHECK(false, "%s fehlt", id.c_str()); continue; } float pk = 0; bool nan = false; double mean = 0; for (float x : c->s) { nan |= !std::isfinite(x); pk = std::max(pk, std::fabs(x)); mean += x; } mean /= double(c->s.size());
		const float sec = float(c->s.size()) / float(kClipRate); CHECK(!nan, "%s NaN", id.c_str()); CHECK(pk > .05f && pk <= 1.f, "%s Spitze %.3f", id.c_str(), pk); CHECK(sec > .03f && sec < 13.f, "%s dauert %.2f s", id.c_str(), sec); CHECK(std::fabs(mean) < .01, "%s Gleichanteil %.4f", id.c_str(), mean);
		if (!c->loop) { CHECK(std::fabs(c->s.back()) < .002f && std::fabs(c->s.front()) < .002f, "%s knackt am Rand", id.c_str()); continue; }
		const size_t n = c->s.size(); double d = 0; for (size_t i = 1; i < n; ++i) d += double(std::fabs(c->s[i] - c->s[i - 1])); d /= double(n); CHECK(std::fabs(c->s[0] - c->s[n - 1]) < 12 * d + .004, "%s Naht %.4f bei mittlerem Schritt %.5f", id.c_str(), c->s[0] - c->s[n - 1], d);
		if (id != "webstuhl" && id != "grillen" && id != "grotte" && id != "rad" && id != "tafel") { const size_t w = size_t(kClipRate) / 4; const float all = rms(c->s, 0, n), seam = (rms(c->s, 0, w) + rms(c->s, n - w, n)) * .5f; CHECK(seam > all * .5f && seam < all * 1.8f, "%s Lautstaerkesprung an der Naht %.3f statt %.3f", id.c_str(), seam, all); }
	}
}
TEST(snd_ear, "Klang: Grotte hallt am laengsten, Innenraum wenig, draussen kaum; Waende und Wasser daempfen") {
	Show s; Options o; o.master = .5f; auto at = [&](V3 p, float shelter, float muffle, float under) { s.cam.out.p = p; s.shelter = shelter; s.muffle = muffle; s.under = under; return earOf(s, o); }; const EarState out = at(layout::kSquare, 0, 0, 0), in = at(layout::kMill, 1, .9f, 0), cave = at(layout::kGrotto, 1, 0, 0), wet = at(layout::kSquare, 0, 0, 1);
	CHECK(cave.room > 2 * in.room && in.room > 2 * out.room && cave.size > in.size && in.size > out.size, "Hall %.2f %.2f %.2f", double(cave.room), double(in.room), double(out.room)); CHECK(in.muffle > .8f && wet.muffle == 1 && out.muffle == 0 && out.master == .5f && dist(cave.p, layout::kGrotto) == 0, "Daempfung");
}
TEST(snd_mix, "Klang: Richtung, Entfernung, Tuerdaempfung, Hall und Begrenzer") {
	SoundBank& b = theBank(); const int rate = 48000, N = 480; std::vector<float> o(size_t(N) * 2);
	struct Sum { double l = 0, r = 0, hi = 0; float pk = 0; bool nan = false; }; auto play = [&](const EarState& e, const std::vector<Cue>& cu, const std::vector<LoopVoice>& lv, int blocks, int skip = 0) { Mixer m(b); Sum s; float z = 0; for (int k = 0; k < blocks; ++k) { m.frame(e, k ? std::vector<Cue>{} : cu, lv); m.render(o.data(), N, rate); if (k < skip) continue; for (int i = 0; i < N; ++i) { const float l = o[size_t(i) * 2], r = o[size_t(i) * 2 + 1]; s.nan |= !std::isfinite(l + r); s.l += double(l) * l; s.r += double(r) * r; const float x = l + r; s.hi += double(x - z) * (x - z); z = x; s.pk = std::max(s.pk, std::max(std::fabs(l), std::fabs(r))); } } return s; };
	EarState e; const Sum right = play(e, {{"hammer", {0, 4, 0}, 1, 1, false}}, {}, 60), left = play(e, {{"hammer", {0, -4, 0}, 1, 1, false}}, {}, 60), far = play(e, {{"hammer", {60, 0, 0}, 1, 1, false}}, {}, 60), near = play(e, {{"hammer", {3, 0, 0}, 1, 1, false}}, {}, 60);
	CHECK(right.r > right.l * 3, "rechts %.4f / %.4f", right.r, right.l); CHECK(left.l > left.r * 3, "links %.4f / %.4f", left.l, left.r); CHECK(near.l + near.r > 8 * (far.l + far.r), "Naehe %.4f Ferne %.4f", near.l + near.r, far.l + far.r); CHECK(std::fabs(near.l / near.r - 1) < .2, "vorn unausgewogen");
	const Sum open = play(e, {}, {{"wasserfall", {10, 0, 0}, 1, 1, 0, false}}, 100, 10), shut = play(e, {}, {{"wasserfall", {10, 0, 0}, 1, 1, 1, false}}, 100, 10); CHECK(shut.l + shut.r < .5 * (open.l + open.r) && shut.hi < .1 * open.hi, "Tuer daempft kaum: %.3f von %.3f, Hoehen %.4f von %.4f", shut.l + shut.r, open.l + open.r, shut.hi, open.hi);
	EarState hall = e; hall.room = .5f; hall.size = 1; const Sum dry = play(e, {{"klopfen", {2, 0, 0}, 1, 1, false}}, {}, 150, 90), wet = play(hall, {{"klopfen", {2, 0, 0}, 1, 1, false}}, {}, 150, 90); CHECK(wet.l + wet.r > 4 * (dry.l + dry.r) + 1e-7, "kein Nachhall: %.7f gegen %.7f", wet.l + wet.r, dry.l + dry.r);
	std::vector<Cue> many; for (int i = 0; i < 60; ++i) many.push_back({"landung.hart", {1, 0, 0}, 2, 1.f + .01f * float(i), false}); const Sum loud = play(e, many, {}, 80); CHECK(!loud.nan && loud.pk <= 1.f, "uebersteuert %.2f", loud.pk);
	{ Mixer leer(b); leer.frame(e, {}, std::vector<LoopVoice>(18, LoopVoice{})); leer.render(o.data(), N, rate); float w = 0; for (float x : o) w += std::fabs(x); CHECK(w < 1e-6f, "leere Schleifenplaetze klingen"); }
	{ std::vector<size_t> hit; Mixer uhr(b); EarState t = e; size_t n = 0; float was = 0; for (int i = 0; i < 90; ++i) { const double now = i / 60. + (i % 2 ? .004 : 0); t.time = now; std::vector<Cue> c; if (i % 15 == 0 && i) c.push_back({"ton.wirbel", {}, 1, 1, true, i / 60. + .1}); uhr.frame(t, c, {}); std::vector<float> w(1600); uhr.render(w.data(), 800, 48000); for (int k = 0; k < 800; ++k, ++n) { const float v = std::fabs(w[size_t(k) * 2]); if (v > .15f && was < .15f && (hit.empty() || n - hit.back() > 9000)) hit.push_back(n); was = v; } } CHECK(hit.size() == 5, "%zu geplante Toene", hit.size()); for (size_t i = 1; i < hit.size(); ++i) CHECK(std::fabs(double(hit[i] - hit[i - 1]) - 12000) < 90, "geplanter Abstand %zu statt 12000", hit[i] - hit[i - 1]); }
	Mixer m(b); m.frame(e, {}, {}); m.render(o.data(), N, rate); float q = 0; for (float x : o) q += std::fabs(x); CHECK(q < 1e-6f, "ohne Klang nicht still"); m.frame(e, {{"gibt.es.nicht", {}, 1, 1, false}}, {}); m.render(o.data(), N, rate); CHECK(m.voices() == 0, "unbekannter Klang belegt Stimme");
}
TEST(snd_ruhig, "Klang: Hoehle, Tiefe und Nyxars Laute haben keine hellen Toene, die in gleichem Abstand hochziehen") { // Rueckmeldung: «we we we» in der ersten Sekunde; das war die Tropfenkette der Hoehlenschleife
	SoundBank& b = theBank(); for (const char* id : {"tiefe", "grotte", "nyxar.wach", "nyxar.raunt", "nyxar.klinge", "nyxar.summen", "nyxar.atem", "nyxar.sog"}) { const Clip* c = b.find(id, 0); if (!c) { CHECK(false, "%s fehlt", id); continue; } const int hop = kClipRate / 50, win = 1024; std::vector<bool> up; float was = 0; double all = 0, high = 0;
		static const int nf = 24; for (size_t i = 0; i + size_t(win) < c->s.size(); i += size_t(hop)) { float best = 0, sum = 0, f = 0; for (int k = 0; k < nf; ++k) { const float hz = 520 * std::pow(1.06f, float(k)), w = 2 * std::cos(6.2831853f * hz / float(kClipRate)); float s1 = 0, s2 = 0; for (int n = 0; n < win; ++n) { const float s0 = c->s[i + size_t(n)] * (.5f - .5f * std::cos(6.2831853f * float(n) / float(win))) + w * s1 - s2; s2 = s1; s1 = s0; } const float e = s1 * s1 + s2 * s2 - w * s1 * s2; sum += e; if (e > best) { best = e; f = hz; } } for (int n = 0; n < hop; ++n) all += double(c->s[i + size_t(n)]) * double(c->s[i + size_t(n)]); high += double(sum); const bool tone = best > .45f * sum && sum > 25.f; up.push_back(tone && was > 0 && f > was * 1.05f && f < was * 1.4f); was = tone ? f : 0.f; }
		int chain = 0, worst = 0; size_t last = 0; for (size_t i = 0; i < up.size(); ++i) if (up[i]) { if (chain && i - last < 3) { last = i; continue; } chain = chain && i - last < 16 ? chain + 1 : 1; last = i; worst = std::max(worst, chain); } CHECK(worst < 3, "%s: %d hochgezogene Toene hintereinander", id, worst); }
}
