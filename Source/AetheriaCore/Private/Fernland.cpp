// Rahmen fuer das Leben im Gerippe, im Tintenarchiv und im Mondgarten. Die Tabellen stehen in <Welt>Leben.cpp
#include "Aether/Fernland.h"
#include "Aether/Fernwelt.h"
#include "Aether/Figure.h"
#include "Aether/Folk.h"
#include "Aether/Game.h"
#include "Aether/Hero.h"
#include "Aether/Stage.h"

namespace aether {
namespace {
const FernLeben& leben(int i) { return i == 0 ? gerippeLeben() : i == 1 ? archivLeben() : mondLeben(); }
int platzNr(Fern f) { return f >= Fern::Gerippe && f <= Fern::Mond ? int(f) - int(Fern::Gerippe) : -1; }
constexpr float kNah = 48, kRuhe = 240; // ab hier regt sich ein Revier; so lange bleibt ein geraeumtes leer
std::string fakt(const FernSchatz& s) { return std::string("schatz.") + s.id; }
void truhe(Kit k, Col holz, Col metall, bool offen) { // schwer, beschlagen, gewoelbter Deckel in einem Scharnier
	const V3 h{.40f, .62f, .27f}; k.box(Mat::Planks, {0, 0, h.z + .05f}, h, holz, .03f); for (float y : {-.84f, -.28f, .28f, .84f}) k.box(Mat::Iron, {0, y * h.y, h.z + .05f}, {h.x + .02f, .04f, h.z + .015f}, metall * .55f, .008f); k.box(Mat::Brass, {h.x + .03f, 0, h.z * 1.75f}, {.025f, .11f, .12f}, metall, .012f); for (float x : {-1.f, 1.f}) for (float y : {-1.f, 1.f}) k.box(Mat::Iron, {x * h.x * .95f, y * h.y * .95f, .06f}, {.07f, .07f, .07f}, metall * .5f, .015f);
	Kit d = k.sub({-h.x, 0, h.z * 2 + .06f}); if (offen) d.xf.q = d.xf.q * qPitch(1.85f); for (int i = 0; i < 6; ++i) { const float t = kPi * (float(i) + .5f) / 6; const V3 c{h.x - std::cos(t) * h.x * .94f, 0, std::sin(t) * .24f}; const Quat q = qPitch((kPi * .5f - t) * .62f); d.box(Mat::Planks, c, {h.x * .31f, h.y, .026f}, holz * 1.12f, .01f, q); for (float y : {-.84f, -.28f, .28f, .84f}) d.box(Mat::Iron, c + V3{0, y * h.y, .014f}, {h.x * .30f, .04f, .021f}, metall * .55f, .005f, q); }
	if (offen) { k.box(Mat::Cloth, {0, 0, h.z * 1.7f}, {h.x * .87f, h.y * .91f, .05f}, metall * .45f, .03f); for (int i = 0; i < 7; ++i) k.sphere(Mat::Brass, {.22f * std::cos(float(i) * 2.4f), .07f * float(i) - .21f, h.z * 1.7f + .06f}, {.05f, .05f, .035f}, 6, metall); } else k.box(Mat::Glow, {h.x + .058f, 0, h.z * 1.75f}, {.006f, .022f, .045f}, mix(metall, Col{1, 1, 1, 1}, .5f), .004f);
}
} // namespace
const FernLeben* fernLeben(Fern f) { const int i = platzNr(f); return i < 0 ? nullptr : &leben(i); }

// ------------------------------------------------------------------ Reviere: am Weg wartet, was hier wohnt. Tag und Laternen kuemmern es nicht, Kampfplaetze und Rastlichter meidet es
void Fernland::tick(Game& g, float dt) {
	for (int w = 0; w < kFernlande; ++w) { const FernLeben& L = leben(w); bool wer = false; for (const Player& P : g.players) wer |= P.used && fernAt(P.m.p) == L.f; if (!wer) continue; if (L.tick) L.tick(g, dt); }
	if ((takt += dt) < .5f) return; const float d = takt; takt = 0;
	for (Npc& n : g.npcs) if (n.style >= kFernLeute && n.style < kFernLeute + kFernlande) { const FernLeben& L = leben(n.style - kFernLeute); std::vector<Spot> tag; if (L.tag) tag = L.tag(); const bool steht = !tag.empty() && g.world.nav.find(tag[0].node) >= 0; if (steht == !n.day.empty()) continue; n.spot = -1; if (steht) { n.day = std::move(tag); g.npcPlace(n); } else { n.day.clear(); n.act = Act::Stand; n.m.p = {0, 0, -900}; } }
	if (!g.authority) return;
	for (int w = 0; w < kFernlande; ++w) { const FernLeben& L = leben(w); auto& S = stand[size_t(w)]; S.resize(L.reviere.size());
		for (size_t i = 0; i < S.size(); ++i) { Stand& s = S[i]; const FernRevier& R = L.reviere[i]; if (s.ruhe > 0 && (s.ruhe -= d) <= 0) s.tot = 0; if (g.peaceful || s.ruhe > 0 || !g.fernDa(R.p)) continue;
			float nah = 1e9f; for (const Player& P : g.players) if (P.used && P.fight.down <= 0) nah = std::min(nah, dist(P.m.p, R.p)); if (nah > kNah || nah < R.r + 9) continue; int da = 0; for (const Mob& b : g.mobs) da += (b.mal & kMalFern) && b.kind == R.kind && distXY(b.home, R.p) < R.r + 1; if (da) continue; // erst wenn keines mehr steht, kommen die uebrigen auf einmal
			for (int k = s.tot; k < R.n; ++k) { V3 q; if (!g.mobSpot(R.p, 0, R.r, q)) continue; Mob* b = g.spawnMob(R.kind, q); if (!b) break; b->mal = uint8_t(b->mal | kMalFern); b->lvl = uint8_t(R.stufe); b->hp = b->full(); } } }
}
void Fernland::gefallen(Game&, const Mob& b) {
	const int w = platzNr(fernAt(b.home)); if (w < 0) return; const FernLeben& L = leben(w); auto& S = stand[size_t(w)]; if (S.size() != L.reviere.size()) return; int best = -1; float bd = 1e9f; for (size_t i = 0; i < S.size(); ++i) if (L.reviere[i].kind == b.kind) if (const float d = distXY(L.reviere[i].p, b.home); d < L.reviere[i].r + 1 && d < bd) { bd = d; best = int(i); }
	if (best >= 0 && ++S[size_t(best)].tot >= L.reviere[size_t(best)].n) S[size_t(best)].ruhe = kRuhe;
}

// ------------------------------------------------------------------ Schaetze und eigene Regeln
void Fernland::interacts(const Game& g, int pl, const ModAdd& add) const {
	const Player& P = g.players[size_t(pl)]; const FernLeben* L = fernLeben(fernAt(P.m.p)); if (!L) return; for (const FernSchatz& s : L->schaetze) if (dist(P.m.p, s.p) < 5 && !g.f.has(fakt(s))) add(std::string("fernland.") + s.id, std::string("Öffnen: ") + s.name, s.p + V3{0, 0, .7f}, 2.2f, false, .6f, nullptr); if (L->interacts) L->interacts(g, pl, add);
}
bool Fernland::use(Game& g, int pl, const std::string& id, int, V3 at, bool& ok) {
	if (pl < 0 || pl >= int(g.players.size())) return false; const Player& P = g.players[size_t(pl)];
	if (id.rfind("fernland.", 0) == 0) { ok = false; for (int w = 0; w < kFernlande; ++w) for (const FernSchatz& s : leben(w).schaetze) if (id.substr(9) == s.id && dist(P.m.p, s.p) < 5 && !g.f.has(fakt(s))) { ok = true; g.f.set(fakt(s), 1); g.mod.tasche.spoils(g, {Source::Chest, s.id, s.stufe, 2, s.p + yawDir(s.yaw) * 1.1f + V3{0, 0, .8f}, -1}); g.emit(EvKind::Sound, -1, s.p, "moebel"); g.emit(EvKind::Effect, -1, s.p + V3{0, 0, .8f}, "teil", "", 1); g.emit(EvKind::Step, -1, s.p, s.name, s.text); } return true; }
	const FernLeben* L = fernLeben(fernAt(P.m.p)); return L && L->use && id.rfind(fernDef(L->f).id, 0) == 0 && L->use(g, pl, id, at, ok);
}
void Fernland::boxes(const Game& g, std::vector<DynBox>& out) const {
	for (int w = 0; w < kFernlande; ++w) { const FernLeben& L = leben(w); if (!g.fernDa(fernwelt(L.f)->an)) continue; for (const FernSchatz& s : L.schaetze) { DynBox b; b.c = s.p + V3{0, 0, .4f}; b.h = {.42f, .64f, .42f}; b.q = qYaw(s.yaw); out.push_back(b); } if (L.boxes) L.boxes(g, out); }
}
void Fernland::drafts(const Game& g, std::vector<Updraft>& out) const { for (int w = 0; w < kFernlande; ++w) if (const FernLeben& L = leben(w); L.drafts && g.fernDa(fernwelt(L.f)->an)) L.drafts(g, out); }
void Fernland::druck(Game& g, int pl, float dt) { if (const FernLeben* L = fernLeben(fernAt(g.players[size_t(pl)].m.p)); L && L->druck) L->druck(g, pl, dt); }

// ------------------------------------------------------------------ Personen
void fernLeute(Game& g) { for (int w = 0; w < kFernlande; ++w) if (const FernLeben& L = leben(w); L.person) { Npc n; n.name = L.person; n.height = L.hoehe; n.style = uint8_t(kFernLeute + w); n.w.agile = true; n.m.p = {0, 0, -900}; g.npcs.push_back(std::move(n)); } }
Look fernLook(int w) { Look l; l.seed = uint32_t(9031 + w); l.h = leben(w).hoehe; if (leben(w).aussehen) leben(w).aussehen(l); return l; }
HeroLook fernHero(int w) { HeroLook l = heroDice(90311u + uint32_t(w), 3, w == 1 ? 1.f : -1.f); if (leben(w).held) leben(w).held(l); clampHero(l); return l; }
bool fernTalk(Facts& f, const std::string& npc, float hour, std::vector<DialogLine>& d) { for (int w = 0; w < kFernlande; ++w) if (const FernLeben& L = leben(w); L.person && L.rede && npc == L.person) return L.rede(f, hour, d); return false; }

// ------------------------------------------------------------------ Anzeige
void fernlandGeo(const Game& g, V3 eye, Geo& out) {
	const FernLeben* L = fernLeben(fernAt(eye)); if (!L) return; for (const FernSchatz& s : L->schaetze) if (dist(s.p, eye) < 80) truhe(Kit(out, {s.p, qYaw(s.yaw)}, 7), L->holz, L->metall, g.f.has(fakt(s))); if (L->geo) L->geo(g, eye, out);
}
void fernBuehne(StageCtx& c) { if (const FernLeben* L = fernLeben(fernAt(c.eye)); L && L->buehne) L->buehne(c); }
void fernTon(const Game& g, V3 ear, const FernTon& set) { if (const FernLeben* L = fernLeben(fernAt(ear)); L && L->ton) L->ton(g, ear, set); }
} // namespace aether
