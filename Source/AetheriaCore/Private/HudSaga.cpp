// Zweite Haelfte der Geschichte im Bild: die Frage am Ende einer Szene und das Hueterbuch im Tagebuch. Die Regeln stehen in Saga.h.
#include "Aether/Game.h"
#include "Aether/Hud.h"

namespace aether {
static Col lin(float a = 1) { return srgb(ink::Linen, a); }
static Col dim(float a = 1) { return srgb(ink::Dim, a); }
static Col red(float a = 1) { return srgb(ink::Red, a); }
static Col honey(float a = 1) { return srgb(ink::Honey, a); }
static float fitTo(const std::string& t, float size, float w, bool bold = false) { const float k = Ui::width(t, size, bold); return k > w ? size * w / k : size; }

bool Hud::asking(const Game& g, int pl) const { // dieselbe Szene ist noch offen, und man steht dabei
	const SagaScene* s = sagaNow(g.f); if (!s || ask != s->id || !*s->ask || pl < 0 || pl >= int(g.players.size())) return false; const SagaPlace* p = sagaPlace(s->place); return p && dist(g.players[size_t(pl)].m.p, sagaSpot(g, *p)) < 14;
}
void Hud::pageTalk(const Game& g, int pl) {
	if (!asking(g, pl)) { ask.clear(); close(); return; } // jemand anders hat geantwortet, oder man ist gegangen
	const SagaScene& s = *sagaNow(g.f); const float u = ui.s, W = ui.w, H = ui.h; const float w = std::min(980 * u, W - 120 * u), pad = 46 * u, tw = w - pad * 2, ts = 29 * u; std::string who = s.lines.empty() ? "" : s.cast.empty() ? "" : s.cast[0].who;
	float hh = 30 * u + ui.wrap(s.question, 0, 0, tw, 31 * u, lin(), 1.3f, false) + 26 * u; std::vector<float> rh; for (const SagaAnswer& a : s.answers) { rh.push_back(ui.wrap(a.text, 0, 0, tw - 56 * u, ts, lin(), 1.25f, false) + 26 * u); hh += rh.back() + 8 * u; } hh += 26 * u; if (!who.empty()) hh += 44 * u;
	const float x = (W - w) * .5f, y = H - 100 * u - hh + (1 - smooth(0, 1, openT)) * 40 * u; ui.cloth(x, y, w, hh, .95f, false); float yy = y + 26 * u; if (!who.empty()) { ui.text(who, x + pad, yy, 28 * u, honey(), 0, true); yy += 44 * u; }
	yy += ui.wrap(s.question, x + pad, yy, tw, 31 * u, lin(), 1.3f) + 24 * u; int no = -1; for (size_t i = 0; i < sagaScenes().size(); ++i) if (&sagaScenes()[i] == &s) no = int(i);
	for (size_t i = 0; i < s.answers.size(); ++i) { const int k = item(std::string("antwort") + char('0' + i), x + pad - 14 * u, yy, tw + 28 * u, rh[i]); if (k) ui.round(x + pad - 14 * u, yy, tw + 28 * u, rh[i], 8 * u, srgb(0x35586a, .75f)); const V2 c{x + pad + 8 * u, yy + 13 * u + ts * .55f}; if (k) ui.knot(c, 9 * u, red()); else ui.ring(c, 7 * u, 3 * u, 0, kTau, dim(.8f)); ui.wrap(s.answers[i].text, x + pad + 40 * u, yy + 11 * u, tw - 56 * u, ts, k ? lin() : dim(), 1.25f); yy += rh[i] + 8 * u;
		if (k & 2) { orders.push_back({Ord::Mod, "saga.antwort", no * 4 + int(i), {}, 0}); ask.clear(); close(); return; } }
	hintRow({{Do::Jump, "Antworten"}, {in->pad ? Do::Drop : Do::Pause, "Noch überlegen"}}, W * .5f, H - 58 * u, 24 * u, 1);
}

// Abspann: ein Tuch, das langsam nach oben laeuft. Rad und Richtung blaettern, jede Bestaetigung schliesst es
void Hud::pageEnd(const Game& g) {
	const float u = ui.s, W = ui.w, H = ui.h, w = std::min(1080 * u, W - 80 * u), pad = 60 * u, tw = w - pad * 2, x = (W - w) * .5f; std::vector<SagaCredit> L = sagaCredits(g.f); if (L.empty()) { close(); return; }
	L.push_back({"titel", "Und jetzt?"}); for (const SagaCredit& c : sagaRest(g.f)) L.push_back({"", std::string(c.art) + ": " + c.text}); L.push_back({"luecke", ""});
	auto size = [&](const SagaCredit& c) { const std::string a = c.art; return a == "gross" ? 64 * u : a == "titel" ? 34 * u : a == "namen" ? 25 * u : 28 * u; }; float all = 0; for (const SagaCredit& c : L) all += std::string(c.art) == "luecke" ? 70 * u : ui.wrap(c.text, 0, 0, tw, size(c), lin(), 1.3f, false) + (std::string(c.art) == "titel" ? 40 : 16) * u;
	scrollMax = all; scroll = clampf(scroll + (calm ? 0.f : .5f * u) - in->wheel * 90 * u, 0, all); ui.cloth(x, 0, w, H, .95f, false); float y = (calm ? 90 * u : H * .72f) - scroll;
	for (const SagaCredit& c : L) { const std::string a = c.art; if (a == "luecke") { y += 70 * u; continue; } const float ts = size(c); if (a == "titel") y += 24 * u; const float hh = ui.wrap(c.text, 0, 0, tw, ts, lin(), 1.3f, false); if (y > -hh && y < H - 90 * u) ui.wrap(c.text, x + pad, y, tw, ts, a == "titel" ? honey() : a == "namen" ? dim() : lin(), 1.3f); y += hh + 16 * u; }
	if (item("weiter", W * .5f - 160 * u, H - 86 * u, 320 * u, 56 * u) & 2) { close(); return; } hintRow({{Do::Jump, "Ins Tal zurück"}}, W * .5f, H - 58 * u, 24 * u, 1);
}

// Hueterbuch: links alle 37 nach Stufe, rechts die aufgeschlagene Seite. Man liest nur, was man weiss.
void Hud::pageBook(const Game& g, float x, float y0, float w, float y1) {
	const float u = ui.s; const std::vector<BookPage> B = wardenBook(g.f); int won = 0, seen = 0; for (const BookPage& p : B) { won += p.known == 3; seen += p.known >= 1; }
	const std::string head = won == int(B.size()) ? "Alle siebenunddreissig ruhen. Das Buch darf jetzt zu sein." : std::to_string(won) + " von " + std::to_string(B.size()) + " Hütern ruhen, von " + std::to_string(seen) + " hast du gehört."; ui.text(head, x, y0, fitTo(head, 25 * u, w), honey());
	const float top = y0 + 46 * u, lw = std::min(330 * u, w * .38f), rh = 46 * u, vh = rh * std::max(1.f, std::floor((y1 - top) / rh)); scrollMax = std::max(0.f, rh * float(B.size()) - vh); int cur_ = -1; for (size_t i = 0; i < B.size(); ++i) if (focus == "hueter." + B[i].id) cur_ = int(i);
	if (cur_ >= 0) scroll = clampf(scroll, rh * float(cur_ + 1) - vh, rh * float(cur_)); scroll = clampf(rh * std::round((scroll - in->wheel * rh) / rh), 0, scrollMax);
	if (cur_ < 0) { for (size_t i = 0; i < B.size() && cur_ < 0; ++i) if (B[i].open && B[i].known < 3) cur_ = int(i); if (cur_ < 0) cur_ = 0; }
	for (size_t i = 0; i < B.size(); ++i) { const BookPage& p = B[i]; const float yy = top - scroll + rh * float(i); const bool vis = yy > top - 1 && yy + rh < y1 + 2 * u; const int k = item("hueter." + p.id, x - 10 * u, yy, lw, rh - 4 * u); if (!vis) { cur.back().vis = false; continue; } if (k || int(i) == cur_) ui.round(x - 12 * u, yy, lw + 4 * u, rh - 4 * u, 8 * u, srgb(0x35586a, k ? .75f : .35f));
		const V2 c{x + 12 * u, yy + 20 * u}; if (p.known == 3) ui.knot(c, 8 * u, red()); else if (p.known == 2) ui.ring(c, 7 * u, 3 * u, 0, kTau, honey()); else ui.ring(c, 6 * u, 2.4f * u, 0, kTau, dim(p.known ? .8f : .3f)); const std::string n = p.known ? p.name : "…"; ui.text(n, x + 34 * u, yy + 6 * u, fitTo(n, 26 * u, lw - 100 * u, true), p.known >= 2 ? lin() : dim(p.known ? 1.f : .5f), 0, true); ui.text(std::to_string(p.level), x + lw - 22 * u, yy + 8 * u, 22 * u, dim(.8f), 2); }
	const BookPage& p = B[size_t(cur_)]; const float rx = x + lw + 40 * u, rw = w - lw - 40 * u; float yy = top; ui.thread({{rx - 22 * u, top}, {rx - 22 * u, y1}}, 2.4f * u, dim(.35f));
	const std::string name = p.known ? p.name : "Noch ein leeres Blatt"; ui.text(name, rx, yy, fitTo(name, 40 * u, rw, true), lin(), 0, true); yy += 50 * u; if (!p.title.empty()) { ui.text(p.title, rx, yy, fitTo(p.title, 26 * u, rw), honey()); yy += 38 * u; }
	const std::string where = p.known ? "Stufe " + std::to_string(p.level) + ", " + p.place + (p.land.empty() ? "" : " (" + p.land + ")") : "Stufe " + std::to_string(p.level); ui.text(where, rx, yy, fitTo(where, 23 * u, rw), dim()); yy += 48 * u;
	if (p.known == 0) yy += ui.wrap("Von diesem hat dir noch niemand erzählt. Hör dich in den Dörfern um.", rx, yy, rw, 26 * u, dim(), 1.32f) + 20 * u; for (size_t i = 0; i < p.text.size(); ++i) yy += ui.wrap(p.text[i], rx, yy, rw, 26 * u, i + 1 == p.text.size() ? lin() : dim(1.f), 1.32f) + 18 * u;
	if (!p.weak.empty()) { ui.text(p.known == 3 ? "So ging es" : "Hinweis", rx, yy + 4 * u, 24 * u, honey(), 0, true); yy += 38 * u; yy += ui.wrap(p.weak, rx, yy, rw, 25 * u, lin(.92f), 1.32f) + 18 * u; }
	const std::string foot = p.known == 3 ? p.wins > 1 ? std::to_string(p.wins) + "-mal zur Ruhe gebracht. Manche Gewohnheit braucht länger." : "Zur Ruhe gebracht." : p.open ? "Wacht noch. Der Weg ist frei." : p.why; if (!foot.empty()) ui.wrap(foot, rx, std::max(yy + 6 * u, y1 - 62 * u), rw, 23 * u, p.open || p.known == 3 ? honey() : dim(), 1.28f);
}
} // namespace aether
