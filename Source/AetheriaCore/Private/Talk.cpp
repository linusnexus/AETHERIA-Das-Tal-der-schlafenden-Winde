#include "Aether/Talk.h"
#include "Aether/Show.h"
#include "ViewJson.h"

namespace aether {
// ------------------------------------------------------------------ Antworten reisen als Dialog-Ereignis: a = Marke + Order, b = Text, Hinweis, Grund
constexpr char kMark = '\x01', kPart = '\x02';
void offer(Game& g, int pl, V3 at, const TalkChoice& c) { g.emit(EvKind::Dialog, pl, at, kMark + packOrder(c.ord), c.text + kPart + c.hint + kPart + c.why); }
bool offered(const GameEvent& e, TalkChoice* out) {
	if (e.kind != EvKind::Dialog || e.a.empty() || e.a[0] != kMark) return false; if (!out) return true;
	const size_t i = e.b.find(kPart), j = i == std::string::npos ? i : e.b.find(kPart, i + 1); out->text = e.b.substr(0, i); out->hint = i == std::string::npos ? "" : e.b.substr(i + 1, j == std::string::npos ? j : j - i - 1); out->why = j == std::string::npos ? "" : e.b.substr(j + 1);
	if (!readOrder(e.a.substr(1), out->ord)) out->ord = Order{}; return true;
}

// ------------------------------------------------------------------ Takt
static bool lead(char c) { return (uint8_t(c) & 0xC0) != 0x80; } // Anfang eines Zeichens in UTF-8
int Talk::glyphs(const std::string& s) { int n = 0; for (const char c : s) n += lead(c); return n; }
static float pause(const std::string& s, size_t i) { // Atempause nach diesem Zeichen, nur vor einem Zwischenraum
	size_t j = i + 1; while (j < s.size() && !lead(s[j])) ++j; if (j < s.size() && s[j] != ' ') return 0;
	switch (s[i]) { case ',': return .10f; case ';': case ':': return .16f; case '.': case '!': case '?': return .26f; default: return s.compare(i, 3, "…") == 0 ? .34f : 0.f; }
}
static float rate(const std::string& s) { return clampf(float(Talk::glyphs(s)) / 4.4f, kTalkRate, 70.f); } // sehr lange Zeilen etwas schneller
float Talk::when(const std::string& s, int glyph) { const float r = rate(s); float t = 0; int n = 0; for (size_t i = 0; i < s.size(); ++i) if (lead(s[i])) { if (n++ >= glyph) break; t += 1 / r; if (n <= glyph) t += pause(s, i); } return t; }
static int standing(const std::string& s, float t) { const float r = rate(s); float u = 0; int n = 0; for (size_t i = 0; i < s.size(); ++i) if (lead(s[i])) { u += 1 / r; if (u > t) return n; ++n; u += pause(s, i); } return n; }

// ------------------------------------------------------------------ Ablauf
bool Talk::event(const Game& g, const GameEvent& e, int pl) {
	if (!film || e.kind != EvKind::Dialog || (e.player >= 0 && e.player != pl)) return false; if (dist(g.players[size_t(pl)].m.p, e.p) > 14) return true;
	if (TalkChoice c; offered(e, &c)) { choices.push_back(std::move(c)); return true; }
	if (!choices.empty() && !lines.empty() && !lines.back().mine) choices.clear(); // eine neue Rede ueberholt alte Antworten
	if (!on()) { t = 0; nth = 0; cutT = 9; light = g.players[size_t(pl)].fight.light; } if (lines.empty()) { t = 0; shown = 0; ++id; } lines.push_back({e.a, e.b, e.p, false}); return true;
}
void Talk::remember(const Game& g, const TalkLine& l) { log.push_back({l.mine ? "" : l.who, l.text, int(g.day), g.hour, l.mine}); if (int(log.size()) > kTalkLog) log.erase(log.begin(), log.begin() + (int(log.size()) - kTalkLog)); }
void Talk::next(const Game& g) { if (lines.empty()) return; remember(g, lines.front()); lines.erase(lines.begin()); t = 0; shown = total = 0; ++id; ++nth; pick = 0; if (!on()) end(); }
void Talk::end() { lines.clear(); choices.clear(); pick = 0; shown = total = 0; nth = 0; shot.on = false; shot.cut = TalkCut::None; npc = -1; }
void Talk::turn(TalkCut c) { if (shot.cut == c) return; shot.cut = c; ++shot.no; cutT = 0; }

static V3 eyes(const Figure& f) { return f.j.head.at(V3{.055f, 0, .078f} * f.look.h); }
void Talk::tick(const Game& g, const Show& s, const Options& o, int pl, const TalkInput& given, float dt, std::vector<Order>& out) {
	TalkInput in = given; if (tapped > 0) in.choose = tapped - 1; else if (tapped == 0) in.ok = !asks(); tapped = -1;
	open = clampf(open + (on() ? 5.f : -6.f) * dt, 0, 1); shot.on = false; if (!on()) return; const Player& P = g.players[size_t(pl)]; t += dt; cutT += dt; (void)o;
	if (P.fight.down > 0 || P.fight.light < light - .01f || P.fight.hurt < .1f) { for (const TalkLine& l : lines) remember(g, l); end(); return; } light = P.fight.light; // wer getroffen wird, hat anderes zu tun
	// Wer steht im Bild: wer spricht, sonst wer zuletzt sprach
	if (!lines.empty() && !lines.front().mine) { const TalkLine& l = lines.front(); const int n = l.who.empty() ? -1 : g.npcIndex(l.who); npc = n >= 0 && size_t(n) < s.np.size() && dist(g.npcs[size_t(n)].m.p, l.at) < 6 ? n : -1; }
	if (npc >= 0 && dist(g.npcs[size_t(npc)].m.p, P.m.p) > 5.f) { farT += dt; if (farT > .8f) { for (const TalkLine& l : lines) remember(g, l); end(); farT = 0; return; } } else farT = 0;
	// Eingabe
	if (in.back) { for (const TalkLine& l : lines) remember(g, l); end(); return; }
	if (!lines.empty()) {
		const TalkLine& l = lines.front(); total = glyphs(l.text); shown = standing(l.text, t); const float done = when(l.text, total); if (l.mine && t > done + .45f) { next(g); if (!on()) return; } else if (in.ok && t > .06f) { if (shown < total) { t = done + .01f; shown = total; } else { next(g); if (!on()) return; } }
	} else {
		const int n = int(choices.size()); if (in.up) pick = (pick + n - 1) % n; if (in.down) pick = (pick + 1) % n; bool go = in.ok && t > .25f; if (in.choose >= 0 && in.choose < n) { pick = in.choose; go = true; }
		if (go && choices[size_t(pick)].why.empty()) { const TalkChoice c = choices[size_t(pick)]; choices.clear(); pick = 0; lines.push_back({P.name, c.text, P.m.p, true}); t = 0; shown = 0; ++id; ++nth; if (!c.ord.s.empty() || c.ord.k != Ord::Use) out.push_back(c.ord); }
	}
	// Einstellung
	if (npc < 0 || size_t(npc) >= s.npVisible.size() || !s.npVisible[size_t(npc)] || size_t(pl) >= s.pl.size()) { shot.cut = TalkCut::None; return; }
	const Npc& N = g.npcs[size_t(npc)]; shot.me = eyes(s.pl[size_t(pl)]); shot.you = eyes(s.np[size_t(npc)]); if (N.act == Act::Sleep || distXY(shot.me, shot.you) < .45f || distXY(shot.me, shot.you) > 4.2f || P.m.mode != Move::Ground) return; shot.on = true;
	shot.others.clear(); for (size_t i = 0; i < s.np.size(); ++i) if (int(i) != npc && s.npVisible[i] && dist(g.npcs[i].m.p, N.m.p) < 5) shot.others.push_back(eyes(s.np[i])); for (size_t i = 0; i < s.pl.size() && i < g.players.size(); ++i) if (int(i) != pl && g.players[i].used && dist(g.players[i].m.p, N.m.p) < 5) shot.others.push_back(eyes(s.pl[i]));
	const bool mine = asks() || (!lines.empty() && lines.front().mine); if (mine != wasMine) cutT = 9; wasMine = mine; const TalkCut c = mine ? TalkCut::Back : nth % 3 == 1 ? TalkCut::Near : TalkCut::Over; if (shot.cut == TalkCut::None || cutT > 1.1f) turn(c); // wer schnell blaettert, bekommt kein Schnittgewitter
}

void Talk::stage(Game& g, Show& s, int pl, const Barks& b, bool host, float dt) const {
	Show::Chat& c = s.chat; c.on = holds() && npc >= 0 && size_t(npc) < s.np.size(); c.npc = c.on ? npc : -1; const bool runs = !lines.empty() && shown < total; c.mine = c.on && runs && lines.front().mine; c.speaks = c.on && runs && !lines.front().mine; c.mutter.clear(); for (const Bark& q : b.now) if (q.k > .3f && q.t < .4f + .045f * float(glyphs(q.text))) c.mutter.push_back(q.npc);
	if (!c.on) return; c.at = eyes(s.np[size_t(npc)]); Player& P = g.players[size_t(pl)]; if (host) { Npc& n = g.npcs[size_t(npc)]; n.talk = std::max(n.talk, c.speaks ? 2.4f : 1.2f); } // bleibt stehen, solange geredet wird
	if (P.m.mode == Move::Ground && len(flat(P.m.v)) < .6f) { const float w = yawOf(g.npcs[size_t(npc)].m.p - P.m.p); P.m.yaw = wrapPi(P.m.yaw + wrapPi(w - P.m.yaw) * (1 - std::exp(-7 * dt))); }
}

// ------------------------------------------------------------------ JSON
static const char* jobOf(const std::string& who) { static const std::map<std::string, const char*> six = {{"Yuna", "Weberin"}, {"Aurel", "Zimmermann"}, {"Mira", "Trägt Briefe"}, {"Nilo", "Lässt Drachen steigen"}, {"Fenja", "Zählt alles"}, {"Ilda", "Töpferin"}}; const auto q = six.find(who); if (q != six.end()) return q->second; const int i = folkIndex(who); return i < 0 ? "" : folkDefs()[size_t(i)].job; }
std::string talkJson(const Talk& T) {
	Json j; j.open('{').put("an", T.film && T.on()).put("auf", T.open, 3); if (T.film && T.on()) {
		j.put("bild", T.shot.on).put("nr", T.id); if (!T.lines.empty()) { const TalkLine& l = T.lines.front(); j.put("art", l.mine ? "ich" : l.who.empty() ? "fund" : "rede").put("wer", l.who).put("beruf", l.mine ? "" : jobOf(l.who)).put("text", l.text).put("da", T.shown).put("von", T.total).put("rest", int(T.lines.size()) - 1 + int(!T.choices.empty())); }
		else { j.put("art", "frage").put("wahl", T.pick); j.list("antworten", T.choices, [&](const TalkChoice& c) { j.open('{').put("text", c.text); if (!c.hint.empty()) j.put("hinweis", c.hint); if (!c.why.empty()) j.put("grund", c.why); j.close('}'); }); } }
	return j.close('}').s;
}
std::string talkLogJson(const Talk& T) { Json j; j.open('{'); j.list("verlauf", T.log, [&](const Talk::Said& l) { j.open('{').put("wer", l.who).put("text", l.text).put("tag", l.day).put("stunde", l.hour, 2); if (l.mine) j.put("ich", true); j.close('}'); }); return j.close('}').s; }
} // namespace aether
