// Stimmen der Hueter: Stoffe, Kehlen und ein Merkzeichen je Wesen ergeben zwoelf Klaenge in drei Fassungen.
#include "Aether/Voice.h"
#include "Aether/Tune.h"
#include "SynthKit.h"
#include "VoiceParts.h"

namespace aether {
using namespace syn;
namespace {
const char* const kParts[kVoiceParts] = {"schritt", "holt", "hieb", "wucht", "stimme", "schmerz", "ruf", "laedt", "bricht", "stirbt", "atem", "wach"};

// Erloesung: was gefangen war, wird leicht. Dreiklang in der Tonart seiner Musik, nacheinander, dazu Staub im Licht
void release(Bench& b, float t, float f, float a) {
	static constexpr float k[5] = {1, 1.5f, 2, 2.5f, 3}; for (int i = 0; i < 5; ++i) { const float F = f * k[i]; b.series(t + .13f * float(i), 2.1f, a * (.5f - .05f * float(i)), [=](float) { return F; }, [](float x) { return fall(x, .03f, 1.7f); }, {1, .26f, .12f, .05f}); b.series(t + .13f * float(i), 2.1f, a * .2f, [=](float) { return F * 1.003f; }, [](float x) { return fall(x, .2f, 1.4f); }, {1, .2f}); }
	b.air(t, 2.4f, a * .10f, .7f, [](float x) { return fall(x, .25f, 1.5f); }, [](float x) { return 5200 + 2600 * x; });
}

struct Ctx { const VoiceKit& k; Mark mark; float key; /* Hz, Tonart */ };
void sign(Bench& b, const Ctx& c, Part p, float t, float L, float a, int v) { if (c.mark) c.mark(b, c.k, p, t, L, a, c.key, v); }

void mSchritt(Bench& b, const Ctx& c, int v) {
	const VoiceKit& k = c.k; const float S = k.size, f = deep(k), P = std::sqrt(k.pace);
	if (k.light < .5f) { b.thud(0, 78 * std::sqrt(f), .95f, .13f + .11f * S, 1.2f, 2.f); knock(b, k, .003f, .75f, .10f + .07f * S); knock(b, k, (.055f + .035f * S) * P * b.r.range(.9f, 1.15f), .4f, .05f + .03f * S); if (S > 1.8f) b.air(.02f, .28f * S, .32f, .6f, [](float x) { return fall(x, .05f, 1.9f); }, [=](float x) { return (120 - 60 * x) * std::sqrt(f); }); }
	else { const float len_ = (.30f + .13f * S) * P; b.flap(0, len_, 1, 330 * f, .2f + .5f * k.cloth + .4f * k.leaf); swish(b, k, .02f, len_ * .9f, .35f, .4f); }
	sign(b, c, Schritt, .01f, .3f * P, .34f, v); b.hall(k.room * .5f, .4f + .3f * S, .4f);
}
void mHolt(Bench& b, const Ctx& c, int v) { // steigt und reisst ab: das Ohr weiss, wann es kommt
	const VoiceKit& k = c.k; const float S = k.size, f = deep(k), L = (.44f + .17f * S) * k.pace * (1 + .07f * float(v - 1));
	strain(b, k, 0, L, .85f); b.suck(0, L, .42f, 170 * f, 1100 * f, 1.1f, 1.9f); b.series(0, L, .22f, [=](float x) { return c.key * .25f * (1 + .5f * x * x); }, [](float x) { return std::pow(x, 1.8f) * smooth(1.f, .97f, x); }, {1, .7f, .5f, .3f, .2f}, .6f, .02f);
	if (k.throat != Throat::None) cry(b, k, Luft, 0, L * .96f, .30f + .3f * k.breath, v);
	sign(b, c, Holt, L * .06f, L * .86f, .55f, v); b.tick(L - .004f, 4200, .5f, .008f); b.cut(L + .05f, .045f); b.hall(k.room * .35f, .35f + .15f * S, .5f);
}
void mHieb(Bench& b, const Ctx& c, int v) {
	const VoiceKit& k = c.k; const float S = k.size, L = (.20f + .105f * S) * std::sqrt(k.pace) * (1 + .1f * float(v - 1));
	swish(b, k, 0, L, 1, .56f); sign(b, c, Hieb, L * .42f, L * .5f, .45f, v); b.hall(k.room * .4f, .5f + .2f * S, .5f);
}
void mWucht(Bench& b, const Ctx& c, int v) { // Anschlag, Koerper, Nachklang
	const VoiceKit& k = c.k; const float S = k.size, f = deep(k), g = std::sqrt(f), w = 1 - .05f * float(v - 1);
	b.tick(0, 3600, .9f, .007f, .7f); b.crack(0, .022f, 3, .22f); b.thud(0, 74 * g * w, 1.35f, .26f + .17f * S, 1.9f, 2.4f); b.sub(.008f, 128 * g * w, 36, .42f + .3f * S, .85f, .003f, 1.8f); knock(b, k, .002f, .95f, std::min(1.f, .42f + .2f * S));
	b.air(.015f, .5f + .42f * S, .42f, .55f, [](float x) { return fall(x, .02f, 2.1f); }, [=](float x) { return (210 - 140 * x) * g; }); if (S > 1.5f) b.air(.10f, .8f + .5f * S, .26f, .5f, [](float x) { return hump(x, .2f, 1.2f) * (.6f + .4f * std::sin(x * 41)); }, [=](float) { return 84 * g; }); // das Land grollt nach
	sign(b, c, Wucht, .03f, .4f + .15f * S, .5f, v); b.hall(k.room * 1.05f, .8f + .55f * S, .38f);
}
void mStimme(Bench& b, const Ctx& c, int v) {
	const VoiceKit& k = c.k; const float S = k.size, L = (.30f + .16f * S) * k.pace * (1 + .12f * float(v - 1)); cry(b, k, Kurz, 0, L, 1, v); sign(b, c, Stimme, L * .1f, L * .8f, .42f, v); b.hall(k.room * .7f, .5f + .35f * S, .5f);
}
void mSchmerz(Bench& b, const Ctx& c, int v) {
	const VoiceKit& k = c.k; const float S = k.size, L = (.42f + .17f * S) * k.pace * (1 + .1f * float(v - 1)); knock(b, k, 0, .5f, .30f); b.thud(0, 96 * std::sqrt(deep(k)), .5f, .16f); cry(b, k, Weh, .025f, L, 1, v); sign(b, c, Schmerz, .04f, L * .8f, .40f, v); b.hall(k.room * .7f, .5f + .35f * S, .5f);
}
void mRuf(Bench& b, const Ctx& c, int v) {
	const VoiceKit& k = c.k; const float S = k.size, f = deep(k), L = (1.15f + .42f * S) * k.pace * (1 + .08f * float(v - 1));
	cry(b, k, Laut, .05f, L, 1, v); strain(b, k, 0, L * .42f, .22f); b.sub(.06f, 92 * f, 40 * std::sqrt(f), L * .9f, .42f, .12f, 1.7f); sign(b, c, Ruf, .10f, L * .9f, .80f, v); if (S > 1.5f) knock(b, k, .05f, .35f, .5f); b.hall(k.room * 1.5f + .05f, 1.2f + .55f * S, .42f);
}
void mLaedt(Bench& b, const Ctx& c, int v) { // Kraft sammeln: Ton steigt um eine Quinte, das Pochen wird schneller, am Ende ein heller Punkt
	const VoiceKit& k = c.k; const float S = k.size, f = deep(k), L = (1.45f + .22f * S) * std::sqrt(k.pace) * (1 + .06f * float(v - 1)), key = c.key; auto up = [](float x) { return std::pow(x, 1.5f) * smooth(1.f, .985f, x); };
	strain(b, k, 0, L, .62f); for (int i = 0; i < 3; ++i) { const float h = key * (i == 0 ? .5f : i == 1 ? .75f : 1.f); b.series(0, L, .20f, [=](float x) { return h * std::pow(1.4983f, x * x) * (1 + .002f * float(i)); }, up, {1, .55f, .4f, .26f, .18f, .12f, .08f}, .9f, .015f); }
	b.suck(L * .3f, L * .7f, .3f, 400 * f, 4200 * f, .9f, 2.2f); { float q = 0, d = .30f; while (q < L - .05f) { const float x = q / L; b.thud(q, (58 + 34 * x) * std::sqrt(f), .28f + .45f * x, .12f, .8f, 1.8f); q += d; d = std::max(.055f, d * .87f); } }
	sign(b, c, Laedt, .04f, L * .92f, .62f, v); b.ring(L, key * 4, .45f, .16f, .001f); b.ring(L, key * 6.02f, .25f, .10f, .001f); b.hall(k.room * .8f, .7f + .2f * S, .55f);
}
void mBricht(Bench& b, const Ctx& c, int v) { // die Haltung ist weg: Riss, Sturz, ein fallender Ton, den jeder Hueter gleich hat
	const VoiceKit& k = c.k; const float S = k.size, f = deep(k), g = std::sqrt(f);
	b.crack(0, .05f, 8, .5f); b.tick(0, 5200, .9f, .010f); b.thud(0, 88 * g, 1.2f, .3f + .12f * S, 1.6f, 2.2f); b.blade(.004f, c.key * 3, .34f, .5f, .6f); b.blade(.12f, c.key * 2.25f, .30f, .7f, .5f); knock(b, k, .003f, .8f, .8f); ruin(b, k, .10f, .55f + .3f * S, .7f);
	cry(b, k, Weh, .10f, (.5f + .2f * S) * k.pace, .6f, v); const float q = .34f + .16f * S; b.thud(q, 60 * g, .95f, .3f + .15f * S, 1.2f, 2.f); knock(b, k, q, .5f, .4f); sign(b, c, Bricht, .06f, .5f + .2f * S, .5f, v); b.hall(k.room * 1.1f, .9f + .4f * S, .42f);
}
void mStirbt(Bench& b, const Ctx& c, int v) {
	const VoiceKit& k = c.k; const float S = k.size, f = deep(k), g = std::sqrt(f), L = (1.9f + .5f * S) * std::sqrt(k.pace) * (1 + .05f * float(v - 1));
	b.thud(0, 80 * g, .9f, .4f, 1.4f, 2.f); knock(b, k, 0, .55f, .6f); cry(b, k, Aus, .06f, L * .74f, 1, v); sign(b, c, Stirbt, L * .18f, L * .72f, .75f, v); ruin(b, k, L * .40f, L * .5f, .62f); b.thud(L * .62f, 52 * g, 1.05f, .5f + .2f * S, 1.3f, 2.f); knock(b, k, L * .62f, .5f, .5f);
	b.air(L * .5f, L * .7f, .25f, .5f, [](float x) { return hump(x, .25f, 1.2f); }, [=](float x) { return (150 - 70 * x) * g; }); b.hall(k.room * 1.4f, 1.3f + .5f * S, .4f); release(b, L * .86f, c.key, .62f * b.top());
}
void mAtem(Bench& b, const Ctx& c, int v) { // Schleife: zwei Atemzuege; Fassung 1 erregt, 2 waidwund
	const VoiceKit& k = c.k; const float S = k.size, f = deep(k), L = (2.9f + .55f * S) * std::sqrt(k.pace) * (v == 1 ? .74f : v == 2 ? .86f : 1.f); b.len(L * 2); const float ro = k.rough * (v == 2 ? 1.4f : 1.f);
	for (int i = 0; i < 2; ++i) { const float t = L * float(i) + .05f * b.n(), in = L * .40f, out = L * .50f, a = i ? .9f : 1.f; b.air(t, in, .34f * a, 1.6f, [](float x) { return hump(x, .72f, 1.3f); }, [=](float x) { return (420 + 520 * x) * f; }); b.air(t + in, out, .62f * a, 1.2f, [](float x) { return hump(x, .22f, 1.2f); }, [=](float x) { return (640 - 330 * x) * f; }); b.air(t + in, out, .22f * a, 2.6f, [](float x) { return hump(x, .2f, 1.5f); }, [=](float x) { return (1750 - 700 * x) * f; });
		if (k.throat != Throat::None && k.throat != Throat::Pipes && k.throat != Throat::Bell) { Say q; q.size = 1.05f + .4f * S; q.rough = std::min(1.f, .35f + ro); q.breath = .8f; q.growl = .5f; q.growlHz = 17; q.half = .6f; q.bright = .3f; q.a = .34f * a * (.4f + ro); const float p = std::min(150.f, k.pitch) * .62f; b.say(t + in * 1.02f, out * .8f, q, [=](float x) { return p * (1.05f - .25f * x); }, [](float x) { return hump(x, .25f, 1.3f); }, {kO, kOe, kU}); }
		sign(b, c, Atem, t + L * (i ? .52f : .12f), L * .42f, .36f, v + 3 * i); }
	strain(b, k, L * .25f, L * .9f, .13f); knock(b, k, L * 1.31f, .12f, .05f); b.air(0, L * 2, .10f, .7f, one, [=](float x) { return (95 + 18 * wob(x, 3, 0)) * std::sqrt(f); });
}
void mWach(Bench& b, const Ctx& c, int v) { // rueckwaerts gehoert zerfaellt er: Teile finden sich, dann richtet er sich auf
	const VoiceKit& k = c.k; const float S = k.size, f = deep(k), g = std::sqrt(f), L = (2.1f + .5f * S) * std::sqrt(k.pace) * (1 + .06f * float(v - 1));
	{ Bench u(b.r.next()); ruin(u, k, 0, L * .52f, 1); u.cut(L * .56f, .05f); u.flip(); u.fadeIn(.25f); u.level(.7f); b.add(u, 0, 1); }
	b.air(0, L, .5f, .55f, [](float x) { return hump(x, .62f, 1.1f); }, [=](float x) { return (60 + 90 * x) * g; }); sign(b, c, Wach, L * .10f, L * .74f, .75f, v); strain(b, k, L * .30f, L * .36f, .6f); const float q = L * .56f; b.thud(q, 66 * g, 1.1f, .4f + .2f * S, 1.4f, 2.2f); knock(b, k, q, .75f, .55f);
	cry(b, k, Auf, L * .50f, L * .62f, 1, v); b.sub(q, 90 * g, 34, .9f + .3f * S, .6f, .01f, 1.6f); b.hall(k.room * 1.5f + .04f, 1.3f + .5f * S, .4f);
}

struct PartDef { void (*make)(Bench&, const Ctx&, int); float loud, peak, ref; }; // ref fuer Groesse 1, waechst mit
constexpr PartDef kMake[kVoiceParts] = {{mSchritt, .085f, .7f, 4}, {mHolt, .13f, .75f, 6}, {mHieb, .16f, .85f, 6}, {mWucht, .27f, .98f, 10}, {mStimme, .19f, .9f, 8}, {mSchmerz, .19f, .9f, 8}, {mRuf, .25f, .98f, 14}, {mLaedt, .16f, .85f, 9}, {mBricht, .27f, .98f, 10}, {mStirbt, .24f, .98f, 14}, {mAtem, 0, .42f, 4}, {mWach, .22f, .95f, 14}};
} // namespace

const char* const* voiceParts() { return kParts; }
void wardenVoice(const std::string& id, const VoiceKit& k) {
	Mark mark = markOf(id); const Tune* T = tuneOf(id); const float key = 293.66f * half(T ? T->key : 0.f);
	for (int i = 0; i < kVoiceParts; ++i) { const PartDef& d = kMake[i]; const std::string name = id + "." + kParts[i]; if (known(name)) continue; const auto make = d.make;
		enter({name, id, 2, 3, d.peak, d.ref * (.55f + .55f * k.size), i == Atem, [k, mark, key, make](Bench& b, int v) { b.r = Rng(b.r.next() ^ k.seed * 40503u); make(b, Ctx{k, mark, key}, v); }, d.loud}); }
}
void syn::enterWardens() { for (const VoiceEntry& e : voiceBook()) wardenVoice(e.id, e.kit); }

const std::vector<VoiceEntry>& voiceBook() {
	static const std::vector<VoiceEntry> v = [] {
		std::vector<VoiceEntry> o; auto add = [&](const char* id, float size, float pitch, Throat t, float rough, float breath, const auto& set) { VoiceKit k; k.size = size; k.pitch = pitch; k.throat = t; k.rough = rough; k.breath = breath; k.seed = uint32_t(o.size()) + 1; set(k); o.push_back({id, k}); }; using T = Throat;
		add("mahlgast", 1.7f, 74, T::None, .8f, .2f, [](VoiceKit& k) { k.stone = 1; k.wood = .55f; k.pace = 1.1f; });
		add("saeumer", 1.f, 104, T::Man, .55f, .75f, [](VoiceKit& k) { k.metal = .35f; k.wood = .3f; k.cloth = .5f; k.room = .12f; });
		add("eldorn", 2.1f, 128, T::Stag, .7f, .4f, [](VoiceKit& k) { k.wood = .7f; k.leaf = .7f; k.room = .22f; });
		add("velune", 1.7f, 236, T::Moth, .2f, .8f, [](VoiceKit& k) { k.cloth = .5f; k.wind = .3f; k.light = 1; k.pace = .85f; });
		add("heimweh", 2.7f, 88, T::None, .6f, .3f, [](VoiceKit& k) { k.wood = 1; k.glass = .15f; k.wind = .3f; k.pace = 1.2f; });
		add("ormund", 2.4f, 146.8f, T::Bell, .4f, .2f, [](VoiceKit& k) { k.bone = .7f; k.wet = .5f; k.metal = .3f; k.room = .24f; });
		add("glimmrachen", 2.3f, 62, T::Beast, .55f, .5f, [](VoiceKit& k) { k.wet = .85f; k.bone = .35f; k.light = 1; k.pace = 1.1f; });
		add("thalassa", 2.8f, 176, T::Whale, .12f, .4f, [](VoiceKit& k) { k.wet = 1; k.bone = .2f; k.room = .30f; k.pace = 1.15f; });
		add("halmar", 1.8f, 430, T::Horse, .35f, .6f, [](VoiceKit& k) { k.wind = .8f; k.leaf = .5f; k.pace = .8f; });
		add("hortulan", 1.5f, 560, T::Squeak, .35f, .3f, [](VoiceKit& k) { k.metal = .7f; k.sand = .3f; k.cloth = .3f; k.pace = .85f; });
		add("strohkoenig", 2.1f, 430, T::Crow, .85f, .5f, [](VoiceKit& k) { k.leaf = .8f; k.cloth = .5f; k.wood = .35f; k.metal = .2f; });
		add("unk", 2.f, 102, T::Frog, .3f, .2f, [](VoiceKit& k) { k.wet = .8f; k.glass = .12f; k.pace = 1.05f; });
		add("hecke", 1.7f, 132, T::Whisper, .3f, .9f, [](VoiceKit& k) { k.leaf = 1; k.metal = .5f; k.wood = .25f; });
		add("ysra", 2.6f, 247, T::Woman, .18f, .45f, [](VoiceKit& k) { k.leaf = .5f; k.wood = .55f; k.wet = .15f; k.room = .22f; });
		add("nyxar", 3.f, 55, T::Giant, .8f, .5f, [](VoiceKit& k) { k.metal = .5f; k.wind = .5f; k.stone = .3f; k.room = .26f; });
		add("aurelion", 3.f, 92, T::Beast, .5f, .4f, [](VoiceKit& k) { k.metal = .5f; k.fire = .4f; k.glass = .15f; k.light = .4f; k.room = .22f; });
		add("trommler", 2.7f, 66, T::Giant, .55f, .3f, [](VoiceKit& k) { k.stone = .5f; k.metal = .4f; k.spark = .3f; k.room = .24f; });
		add("siebenschnur", 2.2f, 392, T::None, .2f, .6f, [](VoiceKit& k) { k.cloth = 1; k.wood = .4f; k.wind = .7f; k.light = 1; k.pace = .85f; });
		add("skerrin", 2.1f, 1240, T::Bird, .5f, .4f, [](VoiceKit& k) { k.glass = 1; k.wind = .35f; k.light = 1; k.pace = .85f; });
		add("reif", 1.6f, 292, T::Wolf, .45f, .5f, [](VoiceKit& k) { k.ice = .7f; k.wind = .2f; k.pace = .85f; });
		add("frostine", 1.f, 330, T::Woman, .05f, .7f, [](VoiceKit& k) { k.ice = .7f; k.glass = .3f; k.light = .3f; k.pace = .7f; k.room = .26f; });
		add("firnvater", 3.1f, 49, T::Giant, .7f, .6f, [](VoiceKit& k) { k.ice = 1; k.stone = .35f; k.wind = .2f; k.pace = 1.25f; k.room = .26f; });
		add("schlacke", 2.8f, 58, T::Beast, .8f, .6f, [](VoiceKit& k) { k.fire = .8f; k.stone = .7f; k.wet = .35f; k.pace = 1.1f; });
		add("aschenbraut", 1.1f, 262, T::Woman, .12f, .85f, [](VoiceKit& k) { k.fire = .45f; k.cloth = .6f; k.light = 1; k.pace = 1.05f; k.room = .28f; });
		add("vharok", 3.f, 60, T::Giant, .65f, .4f, [](VoiceKit& k) { k.metal = 1; k.fire = .7f; k.stone = .35f; k.pace = 1.15f; k.room = .24f; });
		add("zeigerstich", 2.3f, 210, T::Snake, .4f, .7f, [](VoiceKit& k) { k.gear = 1; k.metal = .55f; k.sand = .5f; k.pace = .85f; });
		add("sandmann", 1.f, 98, T::Man, .15f, 1.f, [](VoiceKit& k) { k.sand = 1; k.cloth = .3f; k.wind = .2f; k.light = .7f; k.pace = 1.2f; k.room = .26f; });
		add("orun", 2.6f, 82, T::Choir, .3f, .3f, [](VoiceKit& k) { k.stone = .6f; k.gear = .5f; k.sand = .45f; k.metal = .25f; k.pace = 1.15f; k.room = .28f; });
		add("kaelis", 1.9f, 294, T::Woman, .4f, .4f, [](VoiceKit& k) { k.spark = 1; k.wind = .7f; k.metal = .4f; k.light = 1; k.pace = .8f; });
		add("kantor", 2.4f, 146.8f, T::Pipes, .1f, .3f, [](VoiceKit& k) { k.metal = .5f; k.wood = .3f; k.wind = .4f; k.pace = 1.1f; k.room = .38f; });
		add("astrolab", 2.8f, 110, T::None, .15f, .2f, [](VoiceKit& k) { k.metal = .9f; k.gear = .8f; k.light = 1; k.pace = 1.1f; k.room = .30f; });
		add("prismahydra", 2.7f, 118, T::Snake, .6f, .6f, [](VoiceKit& k) { k.glass = .8f; k.stone = .4f; k.room = .28f; });
		add("koenig", 1.6f, 78, T::Hollow, .4f, .55f, [](VoiceKit& k) { k.metal = .9f; k.bone = .35f; k.cloth = .2f; k.room = .28f; });
		add("silber", 1.2f, 122, T::Whisper, .1f, .8f, [](VoiceKit& k) { k.glass = .7f; k.metal = .4f; k.cloth = .3f; k.light = .3f; k.pace = .85f; k.room = .24f; });
		add("doppel", 1.f, 150, T::Man, .2f, .5f, [](VoiceKit& k) { k.metal = .5f; k.glass = .2f; k.wind = .35f; k.pace = .8f; k.room = .22f; });
		add("eclipse", 3.3f, 73.4f, T::Choir, .3f, .5f, [](VoiceKit& k) { k.wind = 1; k.fire = .3f; k.stone = .2f; k.light = 1; k.pace = 1.25f; k.room = .36f; });
		add("riss", 3.2f, 110, T::Whisper, .3f, 1.f, [](VoiceKit& k) { k.cloth = 1; k.wind = .8f; k.light = 1; k.pace = 1.15f; k.room = .34f; });
		return o; }();
	return v;
}
} // namespace aether
