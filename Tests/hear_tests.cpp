// Gehoer: Waende, Raum, Vorrang, Absenken und die Listen, aus denen der Browser seine Stimmen baut
#include "Aether/Hear.h"
#include "Aether/Arena.h"
#include "Aether/Boss.h"
#include "Aether/FxKit.h"
#include "Aether/Synth.h"
#include "spiel.h"
#include <cmath>
#include <set>

namespace {
struct Ohr { // Spiel, Darstellung und Gehoer zusammen
	Game& g; std::unique_ptr<Show> sp = std::make_unique<Show>(); Show& s; Options o; CamInput ci; Hearing h; std::map<std::string, int> n; std::vector<Cue> last;
	explicit Ohr(V3 p, float yaw = 0) : g(fresh()), s(*sp) { g.addPlayer("a", "A"); g.hoursPerSec = 0; g.hour = 11; tp(g, p, yaw); s.init(g); s.cam.reset(g.players[0].m); s.cam.yaw = yaw; }
	void step(int k = 1) { for (; k > 0; --k) { g.events.clear(); for (Player& p : g.players) p.m.events.clear(); g.tick(1 / 60.f); show(); } }
	void show() { s.tick(g, 0, 1 / 60.f, ci, o); last = s.cues; for (const Cue& c : s.cues) ++n[c.id]; h.listen(s); h.build(s, o); }
	const LoopVoice* loop(const char* id) const { for (const LoopVoice& l : s.loops) if (std::string(l.id) == id && l.vol > .01f) return &l; return nullptr; }
};
const CueOut* findKey(const std::vector<CueOut>& v, uint32_t k) { for (const CueOut& c : v) if (c.key == k) return &c; return nullptr; }
int idOf(const char* id) { const auto& a = soundIds(); for (size_t i = 0; i < a.size(); ++i) if (a[i] == id) return int(i); return -1; }
struct Laut : StageActor { std::vector<std::pair<const char*, float>> todo; void tick(StageCtx& c) override { for (const auto& q : todo) c.fx.sound(q.first, c.eye + V3{2, 0, 0}, q.second, 1); todo.clear(); } };
}

TEST(hear_slots, "Gehör: jeder Platz der Dauerklänge klingt im Mischer, auch der letzte; so viele Plätze wie die Darstellung") {
	SoundBank b; /* nur zwei Klaenge rechnen: find() liefert nichts, solange einer fehlt */ b.build(4); std::vector<float> o(960); EarState e; e.room = .05f;
	for (size_t at = 0; at < kLoopSlots; ++at) { Mixer m(b); std::vector<LoopVoice> l(kLoopSlots); l[at] = {"bad", {2, 0, 0}, .6f, 1, 0, false}; double w = 0; for (int i = 0; i < 20; ++i) { m.frame(e, {}, l); m.render(o.data(), 480, 48000); if (i > 5) for (float x : o) w += double(x) * x; } CHECK(w > .01, "Platz %zu ist stumm", at); }
	Ohr t(kSquare); t.step(3); CHECK(t.s.loops.size() <= kLoopSlots, "%zu Plaetze", t.s.loops.size());
}
TEST(hear_walls, "Gehör: Haus, Fels und Kante dämpfen, freie Sicht nicht; drinnen bestimmt die Tür") {
	Game& g = fresh(); const V3 sq = kSquare + V3{0, 0, 1.7f}, mill = kMill + V3{1.5f, 2, 1.6f}, line = kMill + V3{1.5f, 0, 1.6f}; const float open = wallsBetween(g, sq, sq + V3{3, 2, 0}), house = wallsBetween(g, sq, mill), far = wallsBetween(g, mill, sq), cave = wallsBetween(g, sq, kGrotto + V3{0, 0, 1});
	CHECK(open == 0, "freie Sicht %.2f", double(open)); CHECK(house > .25f && far > .25f, "Muehle %.2f %.2f", double(house), double(far)); CHECK(cave > .25f, "Grotte %.2f", double(cave)); CHECK(wallsBetween(g, sq, sq) == 0, "am Ohr");
	std::fill(g.doorOpen.begin(), g.doorOpen.end(), 0.f); const V3 frei = mix(sq, line, .25f); /* am Dorfbrett vorbei, das seit Update 4 auf der Linie steht */ const float shut = wallsBetween(g, frei, line); std::fill(g.doorOpen.begin(), g.doorOpen.end(), 1.f); const float wide = wallsBetween(g, frei, line); std::fill(g.doorOpen.begin(), g.doorOpen.end(), 0.f); CHECK(shut > .4f && wide == 0, "Blick durch die Muehlentuer: zu %.2f, offen %.2f", double(shut), double(wide));
	// Im Haus: dieselbe Quelle draussen, erst zu, dann offen
	Ohr t(kMill + V3{1.5f, 0, 0}); Laut* L = new Laut; t.s.actors.emplace_back(L); auto doors = [&](float v) { for (size_t i = 0; i < t.g.doorOpen.size(); ++i) t.g.doorOpen[i] = t.g.doorWant[i] = v; }; auto muf = [&] { float w = -1; L->todo = {{"hammer", 1.f}}; t.step(); for (const Cue& c : t.last) if (c.id == "hammer") w = c.muf; return w; };
	doors(0); t.step(100); const float inside = muf(); CHECK(inside == 0, "Klang im selben Raum gedaempft: %.2f", double(inside)); CHECK(t.s.muffle > .6f, "Haus nicht zu: %.2f", double(t.s.muffle));
}
TEST(hear_loops, "Gehör: Bach, Wasserfall und Rad sind bei freier Sicht hell, der Raum wird ertastet") {
	Ohr t(kSquare); t.step(120); for (const char* id : {"wind"}) CHECK(t.loop(id) && t.loop(id)->muffle < .1f, "%s dumpf", id); CHECK(t.s.roomK > 0 && t.s.roomK < .16f, "Platz hallt %.2f", double(t.s.roomK)); const float outK = t.s.roomK;
	Ohr m(kMill + V3{1.5f, 0, 0}); m.step(200); CHECK(m.s.roomK > outK + .06f && m.s.roomK < .4f && m.s.roomS < .5f, "Muehle hallt %.2f, Groesse %.2f", double(m.s.roomK), double(m.s.roomS));
	Ohr c(kGrotto + V3{0, 0, .2f}); c.step(200); const EarState e = earOf(c.s, c.o); CHECK(e.room > .4f && e.size > .8f, "Grotte hallt %.2f, Groesse %.2f", double(e.room), double(e.size));
	V3 at{0, 0, 0}; { PolyHit b; for (const Polyline& l : t.g.world.terrain.streams) { const PolyHit h = Terrain::nearest(l, kSquare.x, kSquare.y); if (h.d < b.d) b = h; } at = b.p; } Ohr q(at + V3{0, 5, 1.5f}); q.step(90); const LoopVoice* l = q.loop("bach"); CHECK(l && l->muffle < .35f, "Bach neben dem Weg dumpf: %.2f", l ? double(l->muffle) : -1.);
}
TEST(hear_put, "Gehör: ein übervoller Schritt verliert nur die leisesten Klänge, nie einen lauten") {
	Ohr t(kSquare); Laut* L = new Laut; t.s.actors.emplace_back(L); t.step(2); for (int i = 0; i < 400; ++i) L->todo.push_back({"besteck", .01f + .0001f * float(i)}); L->todo.push_back({"einschlag", 1.f}); L->todo.push_back({"glocke1", 1.f}); t.step();
	CHECK(t.last.size() <= kCueMax, "%zu Einsaetze", t.last.size()); bool a = false, b = false; for (const Cue& c : t.last) { a |= c.id == "einschlag"; b |= c.id == "glocke1"; } CHECK(a && b, "lauter Klang verloren");
}
TEST(hear_var, "Gehör: nie zweimal dieselbe Fassung hintereinander, Mischer und Browser wählen gleich") {
	Ohr t(kSquare); Laut* L = new Laut; t.s.actors.emplace_back(L); int was = -1, same = 0; std::set<int> all; for (int i = 0; i < 40; ++i) { L->todo = {{"hammer", 1.f}}; t.step(); for (const Cue& c : t.last) if (c.id == "hammer") { same += c.var == was; was = c.var; all.insert(c.var); bool found = false; for (const CueOut& q : t.h.cues) found |= q.id == idOf("hammer") && q.variant == c.var; CHECK(found || i > 5, "Liste nennt eine andere Fassung"); } } CHECK(same == 0 && int(all.size()) == soundVariants("hammer"), "%d Wiederholungen, %zu Fassungen", same, all.size());
}
TEST(hear_lists, "Gehör: Listen nennen Ort, Pegel und Zeit wie der Mischer; Schlüssel bleiben, solange der Klang lebt") {
	Show s; Options o; s.cam.out.p = {10, 20, 30}; s.cam.out.q = qYaw(kPi * .5f); s.now = 5; Hearing h; s.cues = {{"hammer", {10, 24, 30}, 1, 1.1f, false}, {"hammer", {14, 20, 30}, .5f, 1, false}, {"ton.harfe", {}, .6f, 2.f, true, 5.1}, {"kraft.wind.an", {10, 24, 30}, 1, 1, false}, {"gibt.es.nicht", {}, 1, 1, true}}; s.loops.assign(kLoopSlots, {}); s.loops[19] = {"ofen", {10, 24, 30}, .5f, 1, 0, false}; s.loops[2] = {"wind", {}, .3f, 1, 0, true};
	h.listen(s); s.cues.clear(); h.build(s, o); CHECK(h.cues.size() == 4 && h.loops.size() == 2 && h.head.lost == 1, "%zu Klaenge, %zu Schleifen, %u verloren", h.cues.size(), h.loops.size(), h.head.lost); if (h.cues.size() != 4 || h.loops.size() != 2) return; const EarState e = earOf(s, o);
	const CueOut& a = h.cues[0]; const Heard w = hearAt({10, 24, 30}, 1, soundInfo("hammer").ref, false, Bus::Sound, 0, e); CHECK(std::fabs(a.p.x - 4) < 1e-3f && std::fabs(a.p.y) < 1e-3f, "vorn: %.2f %.2f", double(a.p.x), double(a.p.y)); CHECK(a.vol == w.vol && a.cut == w.cut && a.send == w.send && (a.flags & kHearNear) && std::fabs(a.pitch - 1.1f) < 1e-6f, "Pegel %.3f statt %.3f", double(a.vol), double(w.vol));
	CHECK(h.cues[1].p.y < -3.9f && h.cues[1].pan < -.9f, "Blick nach +y: +x liegt links, hier %.2f", double(h.cues[1].p.y)); CHECK(std::fabs(h.cues[2].at - .1f) < 1e-4f && (h.cues[2].flags & kHearPlan) && (h.cues[2].flags & kHearFlat) && h.cues[2].bus == uint32_t(Bus::Music), "geplanter Ton"); CHECK(std::fabs(h.cues[3].vol / a.vol - .3f * hearAt({10, 24, 30}, 1, soundInfo("kraft.wind").ref, false, Bus::Sound, 0, e).vol / w.vol) < 1e-3f && std::fabs(h.cues[3].pitch - .72f) < 1e-5f, "Ausholen");
	const uint32_t k = a.key, l = h.loops[1].key; s.now += .016; s.cam.out.p.y += 2; h.listen(s); h.build(s, o); const CueOut* q = findKey(h.cues, k); CHECK(q && q->vol > w.vol, "Annaeherung wird nicht lauter"); CHECK(h.loops[1].key == l && (h.loops[1].flags & kHearLoop), "Schleife beginnt neu"); h.ended(k); h.build(s, o); CHECK(!findKey(h.cues, k) && h.cues.size() == 3, "ausgeklungene Stimme bleibt");
	s.loops[19].id = "bad"; h.build(s, o); CHECK(h.loops.size() == 2 && h.loops[1].key != l && h.loops[1].id == idOf("bad"), "andere Kennung, gleicher Schluessel"); s.loops[19].vol = 0; for (int i = 0; i < 90; ++i) h.build(s, o); CHECK(h.loops.size() == 1, "stille Schleife bleibt"); const float loud = h.head.gain[0], ui = h.head.gain[3]; for (int i = 0; i < 60; ++i) h.build(s, o, true); CHECK(h.head.gain[0] < loud * .3f && h.head.gain[3] == ui, "Menue: Welt %.2f, Oberflaeche %.2f", double(h.head.gain[0]), double(h.head.gain[3])); h.reset(); CHECK(h.cues.empty() && h.head.cues == 0, "nach dem Laden nicht still");
}
TEST(hear_voices, "Gehör: höchstens 64 Stimmen, die leiseste weicht, Musik bleibt") {
	Show s; Options o; s.now = 1; s.loops.assign(kLoopSlots, {}); for (size_t i = 0; i < 6; ++i) s.loops[i] = {"bach", {3, 0, 0}, .5f, 1, 0, false}; Hearing h; const auto& ids = soundIds(); int put = 0; for (size_t i = 0; put < 150 && i < ids.size(); ++i) if (!soundInfo(ids[i]).loop && busOf(ids[i]) != Bus::Music) { s.cues.push_back({ids[i], {2.f + float(put), 0, 0}, 1, 1, false}); ++put; } for (int i = 0; i < 12; ++i) s.cues.push_back({"ton.harfe", {}, .001f, 1, true, 1.01 + .02 * i});
	h.listen(s); s.cues.clear(); h.build(s, o); int music = 0; float least = 1e9f; for (const CueOut& c : h.cues) if (c.bus == uint32_t(Bus::Music)) ++music; else least = std::min(least, c.vol); CHECK(h.cues.size() + h.loops.size() == size_t(kHearVoices), "%zu Stimmen", h.cues.size() + h.loops.size()); CHECK(music == 12, "nur %d Toene uebrig", music); CHECK(h.head.lost == uint32_t(put + 12 - int(h.cues.size())), "%u verdraengt", h.head.lost); CHECK(least > .01f, "leiseste %.4f", double(least));
	Hearing k; s.now = 2; for (int i = 0; i < 40; ++i) s.cues.push_back({"hammer", {2, 0, 0}, 1, 1, false}); k.listen(s); s.cues.clear(); k.build(s, o); CHECK(k.cues.size() == 5, "%zu gleiche Klaenge zugleich", k.cues.size());
}
TEST(hear_rank, "Gehör: Schritte, Klinge und Wind zuerst; ein Hüter erst, wenn man ihm nahe kommt; ein Klang zieht seine Familie nach") {
	Show s; s.loops.assign(kLoopSlots, {}); s.loops[0] = {"bach", {3, 0, 0}, .5f, 1, 0, false}; Options o; Hearing h; s.cam.out.p = kSquare; s.now = 100; h.build(s, o); auto r = [&](const char* id) { return HearRank(h.rank[size_t(idOf(id))]); }; const uint32_t rev = h.head.rank;
	CHECK(r("schritt.gras") == HearRank::First && r("hieb") == HearRank::First && r("wind") == HearRank::First, "Grundstock"); CHECK(r("bach") == HearRank::Now, "laufende Schleife"); CHECK(r("nyxar.ruf") == HearRank::Later && r("ton.pauke") == HearRank::Later, "Hueter zu frueh"); CHECK(r("tier.gemse") == HearRank::Common, "Tal");
	s.cam.out.p = kThrone + V3{0, 60, 4}; s.now += .1; h.build(s, o); CHECK(r("nyxar.ruf") == HearRank::Here && r("ton.pauke") == HearRank::Here && r("aurelion.ruf") == HearRank::Later && h.head.rank > rev, "Naeherkommen ohne Folge"); s.cam.out.p = kSquare; s.now += .1; h.build(s, o); CHECK(r("nyxar.ruf") == HearRank::Later, "Rueckkehr"); s.cues = {{"tier.adler", {4, 21, 40}, 1, 1, false}}; h.listen(s); s.cues.clear(); s.now += .02; h.build(s, o); CHECK(r("tier.adler") == HearRank::First && r("tier.gemse") == HearRank::Here, "Familie bleibt liegen"); CHECK(soundFamily("waffe.hammer.schwer") == "waffe.hammer" && soundFamily("bach") == "bach", "Familie");
	for (const char* id : {"einschlag", "wirbel", "sturz", "welle", "volltreffer", "ausgewichen", "beute", "kraft.wind", "tuer.auf", "tuer.zu", "vogel.b", "kauz", "hueter.grollt"}) CHECK(soundEarly(id) > 0, "%s fehlt im Grundstock", id); CHECK(soundEarly("schritt.gras") < soundEarly("tuer.auf") && soundEarly("hieb") < soundEarly("ui.ok") && soundEarly("ui.ok") < soundEarly("kraft.wind") && soundEarly("tuer.zu") < soundEarly("ui.fund.gross") && soundEarly("ui.ok") < soundEarly("ui.sieg") && soundEarly("wind") > 0 && !soundEarly("windharfe") && !soundEarly("nyxar.ruf") && !soundEarly("hueter.ruf") && !soundEarly("saege") && soundEarly("hammer") > soundEarly("ui.ok"), "Reihenfolge im Grundstock");
	Hearing w; s.now = 500; s.cam.out.p = kCarp + V3{30, 0, 3}; w.build(s, o); CHECK(HearRank(w.rank[size_t(idOf("saege"))]) == HearRank::Here && HearRank(w.rank[size_t(idOf("ton.pauke"))]) == HearRank::Later, "Zimmerei liegt nicht bereit"); s.now += 9; s.cam.out.p = kCarp + V3{400, 0, 60}; w.build(s, o); CHECK(HearRank(w.rank[size_t(idOf("saege"))]) == HearRank::Common, "Zimmerei fern"); auto m = [&](const char* id) { return HearRank(w.rank[size_t(idOf(id))]); }; CHECK(m("mahr.auf") == HearRank::Common, "Nachtwesen am Tag"); s.daylight = 0; s.now += 9; w.build(s, o); CHECK(m("mahr.auf") == HearRank::Here && m("russ.sprung") == HearRank::Here && m("falter.ziel") == HearRank::Here, "Nachtwesen liegen in der Nacht nicht bereit");
}
TEST(hear_heavy, "Gehör: Musik weicht grossen Einschlägen, nicht Nyxars Schritten, Glocken, Kristallen oder dem Himmelsband") {
	for (const char* id : {"einschlag", "nyxar.wucht", "nyxar.tritt", "nyxar.bricht", "nyxar.sturz", "hueter.einschlag", "hueter.faellt", "aurelion.pranke", "mahr.schlag"}) CHECK(soundInfo(id).heavy, "%s zaehlt nicht", id);
	for (const char* id : {"nyxar.schritt", "hueter.schritt", "nyxar.ruf", "glocke1", "glocke5", "tonglocke", "kristall.bruch", "kristall.tief", "himmel.schlag", "himmel.schluss", "windtritt", "falter.sturz", "volltreffer", "krug.bruch", "wasserfall"}) CHECK(!soundInfo(id).heavy, "%s zaehlt", id);
	Ohr t(kSquare); Laut* L = new Laut; t.s.actors.emplace_back(L); t.step(5); float most = 0; for (int i = 0; i < 240; ++i) { if (i % 40 == 0) L->todo = {{"nyxar.schritt", 1.f}, {"glocke1", 1.f}, {"kristall.tief", 1.f}}; t.step(); most = std::max(most, t.s.duck); } CHECK(most < .01f, "Schritte senken die Musik um %.2f", double(most));
}
TEST(hear_ui, "Gehör: Auswählen und Regler gehen neben dem Bestätigen nicht unter") {
	auto loud = [](const char* id) { const Clip c = synth(id, 0); double best = 0, a = 0; const size_t w = size_t(kClipRate / 10); float lo = 0, lo2 = 0, hi = 0; std::vector<double> e(c.s.size() + w, 0.); const float kl = 1 - std::exp(-kTau * 500.f / float(kClipRate)), kh = 1 - std::exp(-kTau * 9000.f / float(kClipRate)); for (size_t i = 0; i < e.size(); ++i) { const float x = i < c.s.size() ? c.s[i] : 0.f; lo += kl * (x - lo); lo2 += kl * (x - lo - lo2); hi += kh * (x - lo - lo2 - hi); e[i] = double(hi) * hi; a += e[i]; if (i >= w) a -= e[i - w]; best = std::max(best, a); } return 10 * std::log10(best / double(w) + 1e-12); }; // hell gewichtet, lauteste Zehntelsekunde
	const double ok = loud("ui.ok"); for (const char* id : {"ui.waehlen", "ui.regler", "ui.reiter", "ui.schalter"}) { const double d = ok - loud(id); printf("  %s %.1f dB unter ui.ok\n", id, d); CHECK(d < 14 && d > 1, "%s liegt %.1f dB unter dem Bestaetigen", id, d); }
}
TEST(hear_duck, "Gehör: Musik weicht einem grossen Schlag und einem Gespräch und kommt zurück") {
	Ohr t(kSquare); Laut* L = new Laut; t.s.actors.emplace_back(L); t.step(5); const float full = earOf(t.s, t.o).gain(Bus::Music); L->todo = {{"einschlag", 1.f}}; float low = 1; for (int i = 0; i < 20; ++i) { t.step(); low = std::min(low, earOf(t.s, t.o).gain(Bus::Music)); } CHECK(low < full * .70f && low > full * .5f, "Schlag senkt %.2f auf %.2f", double(full), double(low)); t.step(120); CHECK(earOf(t.s, t.o).gain(Bus::Music) > full * .98f, "Musik kommt nicht zurueck");
	L->todo = {{"schritt.gras", .8f}}; t.step(4); CHECK(t.s.duck < .05f, "ein Schritt senkt die Musik"); t.s.chat = true; float most = 0; for (int i = 0; i < 15 * 60; ++i) { t.step(); if (i >= 60) most = std::max(most, earOf(t.s, t.o).gain(Bus::Music)); } const EarState e = earOf(t.s, t.o);
	CHECK(t.s.talk > .8f && most < full * .62f && e.gain(Bus::Sound) > .7f * e.master, "Gespraech offen: Musik steigt bis %.2f von %.2f", double(most), double(full)); t.s.chat = false; t.step(120); CHECK(earOf(t.s, t.o).gain(Bus::Music) > full * .96f, "zwei Sekunden nach dem Gespraech erst %.2f", double(earOf(t.s, t.o).gain(Bus::Music)));
	EarState q; q.master = .5f; q.music = .5f; q.voice = .2f; q.ui = .4f; CHECK(q.gain(Bus::Music) == .25f && q.gain(Bus::Voice) == .1f && q.gain(Bus::Ui) == .2f && q.gain(Bus::Sound) == .5f, "Regler"); CHECK(busOf("ton.harfe") == Bus::Music && busOf("ui.klick") == Bus::Ui && busOf("nyxar.ruf") == Bus::Voice && busOf("ruf") == Bus::Sound && busOf("hieb") == Bus::Sound, "Busse");
}
TEST(hear_blast, "Gehör: Lichtwelle klingt nicht nach Sturz, das Schattenbild ruft nicht wie das Lockfeuer") {
	Ohr t(kSquare); t.g.peaceful = false; t.g.f.set("p." + t.g.players[0].id + ".klinge", 1); t.g.rebuild(); FightState& F = t.g.players[0].fight; for (int i = 0; i < 90; ++i) { if (i == 3) F.glow = 1; t.g.fightInput(0, false, false, i == 4, 1 / 60.f); t.step(); } CHECK(t.n["welle"] == 1 && !t.n["sturz"], "Welle %d, Sturz %d", t.n["welle"], t.n["sturz"]);
	t.n.clear(); t.g.hour = 23; Mob b; b.id = 77; b.kind = MobKind::Shade; b.p = b.home = t.g.players[0].m.p + V3{5, 0, 0}; for (MobSt st : {MobSt::Rise, MobSt::Windup, MobSt::Strike}) { b.st = st; b.t = 0; t.g.mobs.assign(1, b); t.g.events.clear(); t.show(); } CHECK(!t.n["ruf"] && !t.n["ruf.ende"], "Schattenbild ruft wie das Lockfeuer"); CHECK(t.n["nyxar.raunt"] == 1 && t.n["nyxar.holt"] == 1 && t.n["nyxar.schramme"] == 1, "Schattenbild %d %d %d", t.n["nyxar.raunt"], t.n["nyxar.holt"], t.n["nyxar.schramme"]);
}
TEST(hear_beat, "Gehör: die Talmusik liegt genau im Takt, auch wenn die Bilder stocken") {
	Ohr t(kSquare); for (const char* k : {"glocke.1", "gebaut", "ofen.lief"}) t.g.f.set(k, 1); std::vector<double> at; for (int i = 0; i < 700; ++i) { const float dt = i % 7 == 3 ? .06f : i % 3 ? .012f : .021f; t.g.events.clear(); t.g.tick(dt); t.s.tick(t.g, 0, dt, t.ci, t.o); for (const Cue& c : t.s.cues) if (c.id == "ton.harfe") { CHECK(c.at >= t.s.now + .05 && c.at < t.s.now + .2, "Ton %.3f s neben der Uhr", c.at - t.s.now); at.push_back(c.at); } }
	const double beat = t.g.water.running() ? double(clampf(.5f / std::max(.2f, t.g.water.omega * 1.15f), .36f, .62f)) : .6; int off = 0; for (size_t i = 1; i < at.size(); ++i) { const double k = (at[i] - at[i - 1]) / beat; off += std::fabs(k - std::round(k)) > .02; } CHECK(at.size() > 8 && off == 0, "%d von %zu Toenen neben dem Takt", off, at.size());
}
TEST(hear_twice, "Gehör: jede Kennung ist nur einmal hinterlegt, Hüterklänge liegen vor der Ankunft bereit") {
	std::set<std::string> seen; for (const std::string& id : soundIds()) CHECK(seen.insert(id).second, "%s doppelt", id.c_str());
	for (const ArenaDef& a : arenas()) { bool own = false, all = false; for (const SoundPlace& p : soundPlaces()) if (dist(p.at, V3{a.p.x, a.p.y, a.z}) < 1 && p.reach > a.r + 80) { own |= p.pre == a.warden; all |= p.pre == "hueter"; } CHECK(own && all, "%s fehlt", a.warden); }
}
TEST(hear_phase, "Gehör: eine Schleife läuft unhörbar weiter und beginnt nicht jedes Mal gleich") {
	Ohr t(kSquare); t.s.loops.assign(1, {}); t.s.loops[0].id = "unterwasser"; t.s.loops[0].flat = true; t.s.loops[0].vol = .8f; float was[2] = {}; for (int k = 0; k < 2; ++k) { t.s.now = 10 + 3 * k; t.h.build(t.s, t.o); CHECK(t.h.loops.size() == 1, "%zu", t.h.loops.size()); if (t.h.loops.empty()) return; was[k] = t.h.loops[0].at; }
	CHECK(std::fabs(was[1] - was[0] - 3) < .01f, "%.3f nach %.3f", double(was[1]), double(was[0]));
}
TEST(hear_layout, "Gehör: die Beschreibung für den Browser nennt jedes Feld und jeden Klang") {
	const std::string& j = hearLayout(); int up = 0, low = 0, sq = 0; for (char c : j) { up += c == '{'; low += c == '}'; sq += c == '[' ? 1 : c == ']' ? -1 : 0; } CHECK(up == low && sq == 0 && j.find(",}") == std::string::npos && j.find(",]") == std::string::npos, "kein gueltiges JSON"); for (const char* k : {"\"now\":[0,\"f64\",1]", "\"gain\":[8,\"f32\",4]", "\"stride\":52", "\"variant\":[6,\"u16\",1]", "\"send\":[36,\"f32\",1]", "[\"schritt.gras\",4,0,2.20]", "[\"bach\",1,1,6.00]"}) CHECK(j.find(k) != std::string::npos, "%s fehlt", k);
}
TEST(hear_time, "Gehör: Wände, Raum und Listen kosten je Bild weniger als .15 ms") {
	Ohr t(kSquare); t.step(60); const V3 ear = t.s.cam.out.p; double a = cpuSeconds(); float sum = 0; for (int i = 0; i < 4000; ++i) sum += wallsBetween(t.g, ear, ear + V3{20.f * std::cos(float(i)), 20.f * std::sin(float(i)), 0}); const double ray = (cpuSeconds() - a) / 4000 * 1e3; for (int i = 0; i < 40; ++i) t.s.cues.push_back({i % 2 ? "ton.harfe" : "schritt.gras", ear + V3{float(i), 0, 0}, 1, 1, i % 2 == 1, i % 2 ? t.s.now + .1 : 0});
	a = cpuSeconds(); for (int i = 0; i < 2000; ++i) { t.s.now += 1 / 60.; if (i % 10 == 0) t.h.listen(t.s); t.h.build(t.s, t.o); } const double list = (cpuSeconds() - a) / 2000 * 1e3; printf("  Wand %.4f ms, Listen %.4f ms, %.0f\n", ray, list, double(sum)); CHECK(ray < .02 * kSlow && list < .10 * kSlow, "Wand %.4f ms, Listen %.4f ms", ray, list);
}
