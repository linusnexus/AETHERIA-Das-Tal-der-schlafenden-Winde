// Filmszenen: Schnitt, Kamera und Ablauf. Eigene Regie steht in Private/Filme/, alles andere schneidet «schnitt» aus den Szenen der Geschichte.
#include "Aether/Film.h"
#include "Aether/Berg.h"
#include "Aether/Game.h"
#include "Aether/Hamlet.h"
#include "Aether/Hero.h"
#include "Aether/Saga.h"
#include "Aether/Show.h"
#include "Filme/Regie.h"
#include "Wire.h"
#include <algorithm>
#include <map>

namespace aether {
namespace {
constexpr float kWortLuft = .28f, kWortVor = .22f; // Pause zwischen zwei Saetzen, Ruhe vor dem ersten
struct Leib { bool da = false; V3 p; float yaw = 0, auge = 1.5f; V3 kopf() const { return p + V3{0, 0, auge}; } };
float augeHeld(const Game& g, int held) { const Player& P = g.players[size_t(held)]; return heroTall(heroOf(g.f, P.id, held % 4).body) * .925f; }
float kindAuge(const BodyLook& b) { return b.folk == uint8_t(Volk::Elfen) ? 1.34f : b.folk == uint8_t(Volk::Orks) ? 1.33f : b.folk == uint8_t(Volk::Zwerge) ? 1.10f : 1.21f + .04f * b[Shape8::Geschlecht]; } // am sichtbaren Koerper gemessen: die Groesse im Dorfbuch gilt nur fuer die alte Figur
float augeLeute(const Npc& n) { static thread_local std::map<int, float> h; const auto i = h.find(n.style); if (i != h.end()) return i->second; const BodyLook b = folkHero(n.style).body; return h[n.style] = b.kid ? kindAuge(b) : heroTall(b) * .925f; } // nach dem Koerper, der zu sehen ist: ein Ork ist einen Kopf groesser, ein Zwerg einen kleiner
Leib leib(const Game& g, const FilmDef& d, const std::string& who, int held, bool marke = false) { // marke: wo die Person laut Plan steht, noch bevor sie dort ist
	Leib l; if (who == "held") { if (held < 0 || held >= int(g.players.size())) return l; const Player& P = g.players[size_t(held)]; l = {true, P.m.p, P.m.yaw, augeHeld(g, held)}; }
	else { const int n = g.npcIndex(who); if (n < 0) return l; const Npc& N = g.npcs[size_t(n)]; l = {true, N.m.p, N.m.yaw, augeLeute(N)}; }
	if (marke) for (const FilmRolle& r : d.rollen) if (r.who == who) { l.p = r.p; l.yaw = r.yaw; } return l;
}
bool frei(const Game& g, V3 a, V3 b) { const V3 d = b - a; const float l = len(d); return l < .05f || !g.world.col.ray(a, d * (1 / l), l + .18f, true).hit; }
V3 heran(const Game& g, V3 kopf, V3 auge) { // steht etwas dazwischen, rueckt die Kamera davor; ueber dem Boden bleibt sie immer
	V3 d = auge - kopf; const float l = len(d); if (l > .05f) { const RayHit h = g.world.col.ray(kopf, d * (1 / l), l + .2f, true); if (h.hit) auge = kopf + d * (std::max(.32f, h.t - .2f) / l); }
	const RayHit b = g.world.col.ray(auge + V3{0, 0, .05f}, {0, 0, -1}, .45f, true); if (b.hit) auge.z += .45f - b.t; return auge;
}
float abstand(V3 p, V3 a, V3 b) { const V3 d = b - a; const float q = dot(d, d), t = q > 1e-6f ? sat(dot(p - a, d) / q) : 0.f; return len(p - (a + d * t)); }
bool verdeckt(const Game& g, const FilmDef& d, int held, const FilmShot& s, V3 auge, V3 kopf) { // jemand anders steht im Weg oder dicht vor der Linse
	for (const FilmRolle& r : d.rollen) { if (r.who == s.a || (r.who == s.b && s.art == Shot::Schulter)) continue; const Leib l = leib(g, d, r.who, held); if (!l.da) continue; for (float z : {l.auge, l.auge * .72f}) if (abstand(l.p + V3{0, 0, z}, auge, kopf) < .30f) return true; }
	return false;
}
struct Bild { V3 auge, ziel; float fov = 40; };
constexpr float kAusweich = 10; // filmSeite: kein freier Platz ueber die Schulter oder fuer beide, also dicht an den, der spricht
Bild bild(const Game& g, const FilmDef& d, const FilmShot& s, float k, int held, float seite) { // k 0..1 durch die Einstellung
	if (std::fabs(seite) > kAusweich * .5f) { FilmShot n = s; n.art = Shot::Nah; n.fov = 0; return bild(g, d, n, k, held, seite - std::copysign(kAusweich, seite)); }
	const float w = k * k * (3 - 2 * k); Bild b; const Leib A = leib(g, d, s.a, held), B = leib(g, d, s.b, held); const V3 kA = A.da ? A.kopf() : d.mitte + V3{0, 0, 1.4f}, kB = B.da ? B.kopf() : d.mitte + V3{0, 0, 1.4f};
	const float linie = s.b.empty() || s.a < s.b ? 1.f : -1.f, q = seite * linie; // alle Einstellungen eines Gespraechs bleiben auf derselben Seite der Blicklinie
	switch (s.art) {
	case Shot::Weit: b.auge = mix(s.von, s.bis, w); b.ziel = s.ziel + s.zug * w; b.fov = s.fov > 0 ? s.fov : 52; return b;
	case Shot::Kreis: { const float yaw = s.von.y + (s.bis.y - s.von.y) * w; const V3 m = s.a.empty() ? s.ziel : kA; b.auge = heran(g, m, m + yawDir(yaw) * s.von.x + V3{0, 0, mix(s.von.z, s.bis.z, w)}); b.ziel = m; b.fov = s.fov > 0 ? s.fov : 44; return b; }
	case Shot::Folge: { const V3 v = yawDir(A.yaw); const V3 r{-v.y, v.x, 0}; b.auge = heran(g, kA, kA - v * mix(2.6f, 2.1f, w) + r * (.62f * q) + V3{0, 0, .22f}); b.ziel = kA + v * 1.6f; b.fov = s.fov > 0 ? s.fov : 50; return b; }
	case Shot::Nah: { const V3 zu = B.da && B.kopf().x != kA.x ? norm(flat(kB - kA), yawDir(A.yaw)) : yawDir(A.yaw); const V3 v = rot(qYaw(.62f * q), zu); b.auge = heran(g, kA, kA + v * mix(1.42f, 1.12f, w) + V3{0, 0, .03f}); b.ziel = kA + zu * .10f - V3{0, 0, .075f}; b.fov = s.fov > 0 ? s.fov : 33; return b; }
	case Shot::Schulter: { const V3 zu = norm(flat(kA - kB), {1, 0, 0}), r{-zu.y, zu.x, 0}; const V3 p = kB - zu * mix(.98f, .84f, w) + r * (.46f * -q) + V3{0, 0, .13f}; b.auge = heran(g, kB + V3{0, 0, .12f}, p); b.ziel = kA - V3{0, 0, .07f} + r * (.05f * -q); b.fov = s.fov > 0 ? s.fov : clampf(66.f / std::max(1.5f, len(kA - b.auge)), 24.f, 40.f); return b; }
	case Shot::Paar: { const V3 zu = flat(kA - kB), u = norm(zu, {1, 0, 0}), r{-u.y, u.x, 0}, m = (kA + kB) * .5f; const float l = len(zu); b.auge = heran(g, m, m + r * ((1.25f + .82f * l) * (q < 0 ? 1.f : -1.f)) + u * mix(-.22f, .22f, w) + V3{0, 0, .04f}); b.ziel = m - V3{0, 0, .12f} + u * mix(-.05f, .05f, w); b.fov = s.fov > 0 ? s.fov : clampf(std::atan((l * .5f + .5f) / std::max(.5f, len(b.auge - m))) * 360 / kPi, 36.f, 64.f); return b; } }
	return b;
}
float guete(const Game& g, const FilmDef& d, const FilmShot& s, int held, float seite) { // je hoeher, desto freier der Blick
	const Leib A = leib(g, d, s.a, held); const V3 kopf = A.da ? A.kopf() : d.mitte + V3{0, 0, 1.4f}; float n = 0; for (float k : {0.f, .5f, 1.f}) { const Bild b = bild(g, d, s, k, held, seite); const float l = len(b.auge - kopf); if (!frei(g, kopf, b.auge)) n -= 3; if (verdeckt(g, d, held, s, b.auge, kopf)) n -= 4; if (l < .75f) n -= 3 * (.75f - l) / .75f; if (s.art == Shot::Paar) { const Leib B = leib(g, d, s.b, held); if (B.da && !frei(g, B.kopf(), b.auge)) n -= 3; const float weit = .5f * len(flat(B.kopf() - kopf)); if (B.da && weit / std::max(.5f, len(b.auge - (kopf + B.kopf()) * .5f)) > .58f) n -= 4; /* zu eng, einer faellt aus dem Bild */ } }
	return n;
}

// ------------------------------------------------------------------ Schnitt von selbst
struct Blickfeld { V3 von, bis, ziel; float n = 0, w = 0; };
std::vector<Blickfeld> weite(const Game& g, const FilmDef& d) { // gute Plaetze fuer die Totale: alle zu sehen, freie Fahrt, je Richtung hoechstens einer
	std::vector<Blickfeld> alle; std::vector<V3> koepfe; for (const FilmRolle& r : d.rollen) { const Leib l = leib(g, d, r.who, -1, true); koepfe.push_back(r.p + V3{0, 0, l.da ? l.auge : 1.5f}); } const V3 m = d.mitte + V3{0, 0, 1.15f}; const auto sicht = [&](V3 p) { return frei(g, m, p) && frei(g, m + V3{0, 0, .25f}, p); }; // auf Brusthoehe und auf Kopfhoehe
	for (int i = 0; i < 20; ++i) { const float w = float(i) * kTau / 20; Blickfeld best; best.n = -1; for (const V2 r : {V2{8.2f, 3.6f}, V2{6.2f, 2.5f}, V2{4.8f, 1.5f}, V2{3.6f, .9f}, V2{2.6f, .7f}}) { const V3 b = m + yawDir(w) * r.x + V3{0, 0, r.y}; if (!sicht(b)) continue; float n = 0; for (V3 k : koepfe) n += frei(g, k, b) ? 1.f : 0.f; n = n / std::max(1.f, float(koepfe.size())) * 4 + r.x * .12f; if (n <= best.n) continue;
			V3 a = b; for (float s : {.42f, -.42f, .24f, -.24f}) { const V3 v = m + yawDir(w + s) * (r.x * 1.22f) + V3{0, 0, r.y * 1.35f + .2f}; if (sicht(v) && sicht(mix(v, b, .5f)) && frei(g, b, v)) { a = v; break; } } best = {a, b, m, n, w}; }
		if (best.n > 0) alle.push_back(best); }
	std::stable_sort(alle.begin(), alle.end(), [](const Blickfeld& a, const Blickfeld& b) { return a.n > b.n; }); std::vector<Blickfeld> gut; for (const Blickfeld& b : alle) { bool nah = false; for (const Blickfeld& c : gut) nah |= std::fabs(wrapPi(b.w - c.w)) < .95f; if (!nah) gut.push_back(b); if (gut.size() == 4) break; } return gut;
}
V3 heldPlatz(const Game& g, const SagaPlace& P, const std::vector<FilmRolle>& R, V3 m) { // die eigene Figur: im Kreis dabei, niemandem auf den Fuessen, moeglichst auf der offenen Seite
	V3 best = m; float bn = -1e9f; for (float x : {2.3f, 1.8f, 2.9f, 1.3f}) for (int i = 0; i < 16; ++i) { const float w = float((i + 1) / 2) * (i % 2 ? .39f : -.39f); SagaCast c{"held", {x * std::cos(w), x * std::sin(w)}, 0}; const V3 q = sagaStand(g, P, c); float nah = 9; for (const FilmRolle& r : R) nah = std::min(nah, distXY(q, r.p)); const float n = -std::fabs(w) * .5f - (nah < 1.25f ? (1.25f - nah) * 8 : 0) - std::fabs(x - 2.1f) * .4f - (distXY(q, m) > 3.6f ? 3.f : 0.f); if (n > bn) { bn = n; best = q; } } return best;
}
std::string partner(const FilmDef& d, const std::vector<FilmWort>& W, size_t i) { // mit wem spricht W[i]: wer davor sprach, sonst wer danach spricht, sonst die eigene Figur
	auto da = [&](const std::string& n) { for (const FilmRolle& r : d.rollen) if (r.who == n && n != W[i].who) return true; return false; }; for (size_t k = i; k-- > 0 && i - k < 4;) if (da(W[k].who)) return W[k].who; for (size_t k = i + 1; k < W.size() && k - i < 3; ++k) if (da(W[k].who)) return W[k].who; return "held";
}
} // namespace

void filmSchnitt(const Game& g, FilmDef& d, const std::vector<FilmWort>& W, bool auftakt) {
	const std::vector<Blickfeld> F = weite(g, d); size_t nf = 0, zug = 0; auto rolle = [&](const std::string& n) -> const FilmRolle* { for (const FilmRolle& r : d.rollen) if (r.who == n) return &r; return nullptr; };
	auto totale = [&](float dauer) { FilmShot s; if (F.empty()) { s.art = Shot::Kreis; s.ziel = d.mitte + V3{0, 0, 1.3f}; s.von = {2.2f, 0, .5f}; s.bis = {2.2f, .7f, .4f}; } else { const Blickfeld& b = F[nf++ % F.size()]; s.von = b.von; s.bis = b.bis; s.ziel = b.ziel; } s.dauer = dauer; return s; };
	size_t i = 0; if (auftakt) { FilmShot s = totale(3.4f); while (i < W.size() && W[i].who.empty() && s.worte.size() < 2) s.worte.push_back(W[i++]); d.shots.push_back(s); }
	while (i < W.size()) { const std::string who = W[i].who; FilmShot s; if (who.empty()) { s = totale(0); while (i < W.size() && W[i].who.empty()) s.worte.push_back(W[i++]); d.shots.push_back(s); zug = 0; continue; }
		const size_t erster = i; size_t zeichen = 0; while (i < W.size() && W[i].who == who && (zeichen == 0 || zeichen + W[i].text.size() < 170)) { zeichen += W[i].text.size(); s.worte.push_back(W[i++]); }
		const FilmRolle* A = rolle(who); if (!A) { const std::string hoert = partner(d, W, erster); s.art = Shot::Nah; s.a = rolle(hoert) ? hoert : d.rollen.empty() ? "held" : d.rollen[0].who; d.shots.push_back(s); continue; } // Stimme von anderswo: man sieht, wer zuhoert
		s.a = who; s.b = partner(d, W, erster); const FilmRolle* B = rolle(s.b); const float weit = B ? distXY(A->p, B->p) : 9.f; const bool gleich = !d.shots.empty() && d.shots.back().a == who;
		s.art = !B || weit > 4.6f || gleich ? Shot::Nah : zug % 4 == 0 ? Shot::Schulter : zug % 4 == 2 && weit > .9f ? Shot::Paar : zug % 4 == 3 && weit > .9f ? Shot::Schulter : Shot::Nah; if (s.art == Shot::Schulter && weit < .85f) s.art = Shot::Nah; ++zug; d.shots.push_back(s); }
}
FilmDef filmBuehne(const Game& g, const std::string& place, const std::vector<SagaCast>& cast) {
	FilmDef d; const SagaPlace* P = sagaPlace(place); if (!P) return d; const V3 m = sagaSpot(g, *P); V3 sum{}; for (const SagaCast& c : cast) if (sagaHolds(g.f, c.when) && (std::string(c.who) == "held" || g.npcIndex(c.who) >= 0)) { const V3 p = sagaStand(g, *P, c); d.rollen.push_back({c.who, p, wrapPi(P->yaw + c.yaw)}); sum += p; }
	d.mitte = d.rollen.empty() ? m : sum * (1.f / float(d.rollen.size())); bool held = false; for (const FilmRolle& r : d.rollen) held |= r.who == "held"; if (!held) { const V3 p = heldPlatz(g, *P, d.rollen, m); d.rollen.push_back({"held", p, yawOf(d.mitte - p)}); } return d;
}

static Xf rahmen(const Game& g, const SagaScene& s, const std::string& bezug) {
	if (bezug == "welt") return {}; if (!bezug.empty()) for (size_t h = 0; h < hamlets().size(); ++h) if (bezug == hamlets()[h].id) return hamletPlan(h).at; const SagaPlace& P = *sagaPlace(s.place); return {sagaSpot(g, P), qYaw(P.yaw)};
}
static void tun(Facts& f, const std::string& tat) { size_t i = 0; while (i < tat.size()) { size_t e = tat.find(',', i); if (e == std::string::npos) e = tat.size(); const std::string t = tat.substr(i, e - i); i = e + 1; if (const size_t q = t.find_first_of("=~"); q != std::string::npos) f.set(t.substr(0, q), float(std::atof(t.c_str() + q + 1))); else if (!t.empty()) f.set(t, 1); } }
static void wachsen(Facts& f, const std::string& tat, float u) { size_t i = 0; while ((i = tat.find('~', i)) != std::string::npos) { const size_t a = tat.rfind(',', i), b = a == std::string::npos ? 0 : a + 1; f.set(tat.substr(b, i - b), float(std::atof(tat.c_str() + i + 1)) * smooth(0, 1, u)); ++i; } } // «fakt~wert» waechst ueber die Einstellung an, «fakt=wert» gilt sofort
static std::vector<FilmWort> worteVon(const Facts& f, const std::vector<SagaLine>& L) { std::vector<FilmWort> w; for (const SagaLine& l : L) if (sagaHolds(f, l.when)) w.push_back({l.who, l.text}); return w; }
FilmDef filmOf(const Game& g, const std::string& id) {
	if (id.rfind("auftritt.", 0) == 0) { FilmDef d = filmAuftritt(g, id.substr(9)); if (d.gibt()) d.id = id; return d; }
	if (id.rfind("ankunft.", 0) == 0) { FilmDef d = filmAnkunft(g, id.substr(8)); if (d.gibt()) d.id = id; return d; }
	if (id.rfind("szene.", 0) != 0) { for (const FilmRegie& r : filmRegien()) if (id == r.id) { FilmDef d = r.bau(g); if (d.gibt()) d.id = id; return d; } return {}; }
	const size_t c = id.find(':'); const SagaScene* s = sagaScene(id.substr(6, c == std::string::npos ? c : c - 6)); if (!s) return {}; const int k = c == std::string::npos ? -1 : std::atoi(id.c_str() + c + 1);
	if (k < 0) for (const FilmRegie& r : filmRegien()) if (id == r.id) { FilmDef d = r.bau(g); if (d.gibt()) { d.id = id; return d; } }
	std::vector<FilmWort> w; int danach = 0; if (k >= 0) { if (size_t(k) < s->answers.size()) w = worteVon(g.f, s->answers[size_t(k)].echo); danach = int(w.size()); for (FilmWort& q : worteVon(g.f, s->after)) w.push_back(std::move(q)); } else { w = worteVon(g.f, s->lines); if (!*s->ask) for (FilmWort& q : worteVon(g.f, s->after)) w.push_back(std::move(q)); }
	FilmDef d = filmBuehne(g, s->place, s->cast); if (w.empty() || d.rollen.empty()) return {}; d.id = id; if (std::string(s->id) == "4.hochlaub" && !g.f.has("boss.eclipse.siege")) d.stunde = 22; /* unter der Finsternis: tiefe Nacht statt grauer Daemmerung, die Sterne stehen im Text */ const int n = int(w.size()); int ab = 0; bool auftakt = k < 0;
	std::vector<std::pair<int, const FilmFahrt*>> P; for (const FilmFahrt& q : filmFahrten()) if (id == q.id || (k >= 0 && id.substr(0, c) + ":*" == q.id)) P.push_back({q.zeile < 0 ? n : std::min(n, q.zeile >= 100 ? danach + q.zeile - 100 : q.zeile), &q}); std::stable_sort(P.begin(), P.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
	for (size_t i = 0; i < P.size(); ++i) { const int z = P[i].first; const FilmFahrt* q = P[i].second; const int bis = i + 1 < P.size() ? P[i + 1].first : n; if (z > ab) { filmSchnitt(g, d, {w.begin() + ab, w.begin() + z}, auftakt); ab = z; } auftakt = false; const Xf X = rahmen(g, *s, q->bezug); FilmShot o; o.von = X.at(q->von); o.bis = X.at(q->bis); o.ziel = X.at(q->ziel); o.zug = X.dir(q->zug); o.dauer = q->dauer; o.fov = q->fov; if (std::string(q->text) == "*") { if (ab < std::max(bis, z + 1) && ab < n) o.worte.push_back(w[size_t(ab++)]); } else if (*q->text) o.worte.push_back({"", q->text}); while (ab < bis && w[size_t(ab)].who.empty() && o.worte.size() < 2) o.worte.push_back(w[size_t(ab++)]); o.tat = q->tat; o.klang = q->klang; d.shots.push_back(std::move(o)); }
	if (ab < n) filmSchnitt(g, d, {w.begin() + ab, w.end()}, auftakt); return d;
}
float filmWortDauer(const std::string& t) { size_t n = 0; for (char c : t) n += (uint8_t(c) & 0xC0) != 0x80; return 1.5f + float(n) * .052f; }
float filmShotDauer(const FilmShot& s) { float t = s.worte.empty() ? 0.f : kWortVor; for (const FilmWort& w : s.worte) t += filmWortDauer(w.text) + kWortLuft; return std::max(s.dauer, t); }
float filmDauer(const FilmDef& d) { float t = 2 * kFilmBlende; for (const FilmShot& s : d.shots) t += filmShotDauer(s); return t; }
V3 filmKopf(const Game& g, const std::string& who, int held) { static const FilmDef leer; const Leib l = leib(g, leer, who, held); return l.kopf(); }
CamState filmBlick(const Game& g, const FilmDef& d, int i, float t, int held, float seite, bool ruhig) {
	const FilmShot& s = d.shots[size_t(i)]; const float k = ruhig ? .5f : sat(t / std::max(.1f, filmShotDauer(s) + (size_t(i) + 1 == d.shots.size() ? kFilmBlende : 0.f))); Bild b = bild(g, d, s, k, held, seite);
	if (!ruhig) { const float z = float(i) * 7.3f + t; const V3 w{std::sin(z * .83f) + .5f * std::sin(z * 1.9f), std::sin(z * .71f + 1) + .5f * std::sin(z * 2.3f), std::sin(z * 1.07f + 2)}; b.auge += w * .0035f; b.ziel += V3{w.y, w.z, w.x} * (.0022f * len(b.ziel - b.auge)); } // von Hand gehalten, kaum zu merken
	CamState c{b.auge, lookQuat(norm(b.ziel - b.auge, {1, 0, 0})), b.fov}; if (s.art == Shot::Weit || s.art == Shot::Kreis || s.art == Shot::Folge) return c; // Totalen bleiben scharf
	const Leib A = leib(g, d, s.a, held); if (!A.da) return c; c.scharf = std::max(.4f, dot(A.kopf() - b.auge, rot(c.q, {1, 0, 0}))); c.tief = s.art == Shot::Paar ? .55f : 1.f; return c; // scharf ist, wer spricht
}
float filmSeite(const Game& g, const FilmDef& d, int i, int held) {
	const FilmShot& s = d.shots[size_t(i)]; if (s.art == Shot::Weit || s.art == Shot::Kreis) return 1; float best = 1, bn = -1e9f; for (float q : {1.f, .62f, 1.45f, .28f, -1.f, -.62f, -1.45f, -.28f}) if (const float n = guete(g, d, s, held, q) - (q < 0 ? .9f : 0.f) - std::fabs(std::fabs(q) - 1) * .3f; n > bn) { bn = n; best = q; }
	if (bn < -2.5f && (s.art == Shot::Schulter || s.art == Shot::Paar)) { FilmShot n = s; n.art = Shot::Nah; float b2 = 1, n2 = -1e9f; for (float q : {1.f, .62f, 1.45f, .28f, -1.f, -.62f, -1.45f, -.28f}) if (const float w = guete(g, d, n, held, q) - (q < 0 ? .9f : 0.f) - std::fabs(std::fabs(q) - 1) * .3f; w > n2) { n2 = w; b2 = q; } if (n2 > bn + 1) return b2 + std::copysign(kAusweich, b2); }
	return best;
}

// ------------------------------------------------------------------ Ablauf
float FilmRun::anfang(int i) const { float a = kFilmBlende; for (int k = 0; k < i && k < int(def.shots.size()); ++k) a += filmShotDauer(def.shots[size_t(k)]); return a; }
float FilmRun::shotT() const { return shot < 0 ? 0.f : t - anfang(shot); }
float FilmRun::schwarz() const {
	if (!an) return sat(1 - nach / (kFilmBlende * 1.3f)); const float e = filmDauer(def); return std::max(steht ? sat(1 - (t - kFilmBlende) / kFilmBlende) : sat(t / kFilmBlende), sat((t - (e - kFilmBlende)) / kFilmBlende + .02f));
}
bool FilmRun::spielt(const std::string& n) const { if (!an || !steht) return false; for (const FilmRolle& r : def.rollen) if (r.who == n) return true; return false; }
bool FilmRun::ging(const std::string& n) const { for (const FilmShot& s : def.shots) for (const FilmGang& q : s.gang) if (q.who == n) return true; return false; }
const FilmWort* FilmRun::wort(float* seit) const {
	if (!an || shot < 0) return nullptr; float u = shotT() - kWortVor; for (const FilmWort& w : def.shots[size_t(shot)].worte) { const float l = filmWortDauer(w.text); if (u < 0) return nullptr; if (u < l) { if (seit) *seit = u; return &w; } u -= l + kWortLuft; } return nullptr;
}
V3 FilmRun::blick(const Game& g, const std::string& who) const {
	const FilmWort* w = wort(); const FilmShot* s = shot >= 0 ? &def.shots[size_t(shot)] : nullptr; auto kopf = [&](const std::string& n) { return leib(g, def, n, held); };
	if (w && !w->who.empty() && w->who != who) if (const Leib l = kopf(w->who); l.da && spieltOderHeld(w->who)) return l.kopf(); // alle schauen zu dem, der spricht
	if (s && w && w->who == who) { for (const std::string& n : {s->b, s->a}) if (!n.empty() && n != who) if (const Leib l = kopf(n); l.da) return l.kopf(); }
	if (s && s->art == Shot::Weit && !s->gang.empty() && s->gang[0].who != who) if (const Leib l = kopf(s->gang[0].who); l.da) return l.kopf();
	if (s && !s->a.empty() && s->a != who) if (const Leib l = kopf(s->a); l.da) return l.kopf();
	if (who != "held") if (const Leib l = kopf("held"); l.da) return l.kopf(); return def.mitte + V3{0, 0, 1.4f};
}
bool FilmRun::spieltOderHeld(const std::string& n) const { return n == "held" || spielt(n); }
bool FilmRun::start(Game& g, const std::string& id, int pl) {
	if (an || !g.authority || pl < 0 || pl >= int(g.players.size()) || !g.players[size_t(pl)].used || (!g.mod.hueter.fights.empty() && id.rfind("auftritt.", 0) != 0)) return false; FilmDef d = filmOf(g, id); if (!d.gibt() || dist(g.players[size_t(pl)].m.p, d.mitte) > kFilmNah) return false;
	const bool dunkel = nach < .1f; def = std::move(d); an = true; steht = false; t = dunkel ? kFilmBlende : 0.f; shot = -1; held = pl; seite = 1; zurueck = -1; ziele.clear(); return true;
}
bool FilmRun::auftritt(Game& g, const std::string& boss, int pl, float& wach) {
	const std::string id = "auftritt." + boss; if (g.authority && will && !an && wach < .3f && !g.f.has("film." + id) && !wardenBeaten(g.f, boss)) start(g, id, pl); const bool kino = an && def.id == id; if (kino && !steht) wach = std::min(wach, .1f); return kino;
}
void FilmRun::am(Game& g, bool ganz) { // ganz: jeder steht dort, wo er am Ende stehen soll, sonst am Anfang
	auto stell = [&](const std::string& who, V3 p, float yaw, Act act) {
		if (who == "held") { if (!g.authority && held != g.ich) return; Player& P = g.players[size_t(held)]; if (P.m.mode == Move::Ride) return; if (dist(P.m.p, p) > .25f || std::fabs(wrapPi(P.m.yaw - yaw)) > .2f) P.m.teleport(p + V3{0, 0, .02f}, yaw); P.cast.st = Cast::Idle; P.holdUse = false; P.lock = {}; return; }
		if (!g.authority) return; const int n = g.npcIndex(who); if (n < 0) return; Npc& N = g.npcs[size_t(n)]; if (dist(N.m.p, p) > .1f) N.m.teleport(p + V3{0, 0, .02f}, yaw); N.seat = N.enter = p; N.yaw = yaw; N.act = act; N.spot = -1; N.arrived = N.hasSeat = N.seated = true; N.leaving = false; N.w.start({}); N.in = {}; };
	if (!ganz) { for (const FilmRolle& r : def.rollen) stell(r.who, r.p, r.yaw, Act::Talk); return; }
	for (const FilmRolle& r : def.rollen) { const FilmGang* letzter = nullptr; for (const FilmShot& s : def.shots) for (const FilmGang& q : s.gang) if (q.who == r.who) letzter = &q; if (letzter) stell(r.who, letzter->to, letzter->yaw, letzter->act == Act::Stand ? Act::Talk : letzter->act); }
}
void FilmRun::stellen(Game& g) { am(g, false); steht = true; if (def.stunde >= 0) { zurueck = float(g.hour); g.hour = def.stunde; } }
void FilmRun::ende(Game& g, bool gast) {
	if (!an) return; if (!steht) stellen(g); am(g, true); if (zurueck >= 0) g.hour = zurueck; const std::string id = def.id; const int pl = held; an = false; sicht = false; nach = 0; zurueck = -1; ziele.clear(); if (gast || !g.authority) return; for (size_t k = size_t(std::max(0, shot)); k < def.shots.size(); ++k) tun(g.f, def.shots[k].tat); // uebersprungen: es ist trotzdem geschehen
	for (const FilmRolle& r : def.rollen) if (const int n = g.npcIndex(r.who); n >= 0 && !g.mod.saga.holds(r.who)) { Npc& N = g.npcs[size_t(n)]; N.talk = 0; g.npcPlace(N); } // noch im Dunkeln zurueck an die Arbeit
	if (id.rfind("szene.", 0) == 0) g.mod.saga.gesehen(g, id.substr(6), pl); else g.f.set("film." + id, 1);
}
void FilmRun::tick(Game& g, float dt) {
	bergTor() = an && g.f.has("berg.zu") ? 0.f : an ? std::min(1.f, bergTor() + dt / 6.5f) : 1.f; /* das Tor von Hallgrund, fuer jeden Rechner einzeln */ nach = an ? 0.f : std::min(nach + dt, 99.f); if (!an) { sicht = false; return; } t += dt; if (g.authority && (held >= int(g.players.size()) || !g.players[size_t(held)].used)) { ende(g); return; }
	if (!steht && t >= kFilmBlende) stellen(g); if (def.stunde >= 0 && steht) g.hour = def.stunde; const float e = filmDauer(def); if (t >= e) { if (g.authority) ende(g); else t = e; if (!an) return; }
	if (steht) { int i = 0; while (i + 1 < int(def.shots.size()) && t >= anfang(i + 1)) ++i; if (i != shot) { if (g.authority) for (int k = shot + 1; k <= i; ++k) { const std::string& tat = def.shots[size_t(k)].tat; tun(g.f, tat); if (tat.find("gerippe.atem") != std::string::npos) { g.f.set("gerippe.atem", 0); g.time += 40 - std::fmod(g.time, decltype(g.time)(40)); } /* der Wal atmet genau jetzt aus */ } shot = i; seite = filmSeite(g, def, i, held); if (const FilmShot& s = def.shots[size_t(i)]; g.authority && !s.klang.empty()) g.emit(EvKind::Sound, -1, def.mitte + V3{0, 0, 1.5f}, s.klang); } }
	if (steht && shot >= 0 && g.authority) wachsen(g.f, def.shots[size_t(shot)].tat, sat(shotT() / std::max(.1f, filmShotDauer(def.shots[size_t(shot)]) * .8f)));
	if (shot >= 0) for (const FilmGang& q : def.shots[size_t(shot)].gang) if (shotT() >= q.t) { bool da = false; for (FilmGang& z : ziele) if (z.who == q.who) { z = q; da = true; } if (!da) ziele.push_back(q); }
	sicht = false; for (size_t i = 0; i < g.players.size(); ++i) { Player& P = g.players[i]; if (!P.used || dist(P.m.p, def.mitte) > kFilmNah) continue; if (int(i) == g.ich) sicht = true; if (!g.authority && int(i) != g.ich) continue; P.in = {}; P.fight.safe = std::max(P.fight.safe, .6f);
		if (int(i) == held && steht) { const FilmGang* z = nullptr; for (const FilmGang& q : ziele) if (q.who == "held") z = &q; if (z && distXY(P.m.p, z->to) > .3f) { P.in.wish = norm(flat(z->to - P.m.p)); P.in.walk = true; } else { const V3 v = z ? yawDir(z->yaw) : norm(flat(blick(g, "held") - P.m.p), yawDir(P.m.yaw)); if (std::fabs(wrapPi(yawOf(v) - P.m.yaw)) > (z ? .08f : .75f)) P.in.face = v; } } }
	if (g.authority) for (Mob& m : g.mobs) if (m.st != MobSt::Fade && dist(m.p, def.mitte) < 45) { m.st = MobSt::Fade; m.t = 0; } // niemand stoert
}
void FilmRun::richten(const Game& g, Npc& n) const {
	if (!spielt(n.name)) return; const FilmWort* w = wort(); const bool redet = w && w->who == n.name; n.talk = redet ? 3.f : 1.5f; n.react = 0; n.looking = true; n.lookAt = blick(g, n.name); if (!g.authority) return;
	const FilmGang* z = nullptr; for (const FilmGang& q : ziele) if (q.who == n.name) z = &q; if (!z) return;
	if (const float l = distXY(n.m.p, z->to); l > (n.act == Act::Walk ? .22f : .5f)) { n.arrived = n.hasSeat = n.seated = n.leaving = false; n.act = Act::Walk; n.talk = 0; n.in = {}; n.in.wish = norm(flat(z->to - n.m.p)); n.in.walk = true; }
	else if (n.act == Act::Walk) { n.seat = n.enter = z->to; n.yaw = z->yaw; n.act = z->act == Act::Stand ? Act::Talk : z->act; n.arrived = n.hasSeat = n.seated = true; n.in = {}; }
}
bool FilmRun::order(Game& g, int pl, const std::string& what, int, V3, float) {
	if (!an || !g.authority || (pl != held && pl != 0)) return false; const float e = filmDauer(def); if (what == "ende") { t = std::max(t, e - kFilmBlende); if (!steht) stellen(g); return true; } if (what != "weiter" || shot < 0 || t > e - kFilmBlende) return false;
	float u = anfang(shot) + kWortVor; for (const FilmWort& w : def.shots[size_t(shot)].worte) { const float f = u + filmWortDauer(w.text) + kWortLuft; if (t < f - kWortLuft) { u = f; break; } u = f; } t = std::min(e - kFilmBlende, def.shots[size_t(shot)].worte.empty() || u >= anfang(shot + 1) - .05f ? anfang(shot + 1) : u); return true;
}

// ------------------------------------------------------------------ Netz: welcher Film, wie weit. Den Schnitt rechnet jeder selbst, die Welt ist ueberall dieselbe
bool FilmRun::put(const Game& g, int pl, int part, std::string& out) const {
	if (part > 0 || (!an && nach > 2.f) || dist(g.players[size_t(pl)].m.p, def.mitte) > kFilmNah * 2) return false; wire::Out o; o.s(an ? def.id : std::string()).f(t).u8(held); out = std::move(o.b); return true;
}
bool FilmRun::get(Game& g, int part, const std::string& b) {
	if (part != 0) return false; wire::In r{b}; const std::string id = r.s(); const float u = r.f(); const int h = r.u8(); if (!r.ok || !r.end() || id.size() > 60 || !(u >= 0 && u < 900) || h >= int(g.players.size())) return false;
	if (id.empty()) { if (an) ende(g, true); return true; } if (!an || def.id != id) { if (an) ende(g, true); FilmDef d = filmOf(g, id); if (!d.gibt()) return true; def = std::move(d); an = true; steht = false; shot = -1; held = h; zurueck = -1; ziele.clear(); t = u; if (u > kFilmBlende) stellen(g); } else if (std::fabs(t - u) > .35f) t = u; return true;
}
void FilmRun::silent(Game& g) { if (an) ende(g, true); }
} // namespace aether
