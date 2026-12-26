#include "Aether/Arms.h"
#include "Aether/Game.h"
#include "Aether/Items.h"

namespace aether {
namespace {
constexpr int kB = int(Blow::Count); constexpr float P = kPi; using R = Reach; using M = Motion;
// Kennung, Name, Ausholen, Schlag, Ausklang, Reichweite, halber Winkel, Schaden, Stoss, Vorstoss, Art, Treffer, Mitte, Ausdauer, Standschaden, Trefferpause, Bewegung
const StrikeDef kDefs[int(Arm::Count)][kB] = {
	{ // Schwert: L1 bis L3, Wirbel, Sturz, Stich und Welle sind die alten Hiebe
		{}, {}, {}, {}, {},
		{"sw.schwer", "Lichthieb", .28f, .13f, .40f, 2.9f, 1.2f, 3.0f, 8, 2.2f, R::Sweep, 1, 0, .12f, 1.2f, .09f, M::Under}, {},
		{"sw.lauf", "Sturmhieb", .12f, .15f, .32f, 2.7f, 1.2f, 2.1f, 6, 3.4f, R::Sweep, 1, 0, .08f, 1, .06f, M::Right}, {}, {},
		{"sw.f1", "Klingentanz", .10f, .54f, .30f, 2.8f, 1.7f, 1.35f, 3, 4.2f, R::Rush, 3, 0, .06f, 1, .035f, M::Cross},
		{"sw.f2", "Sonnenkreis", .22f, .20f, .42f, 4.4f, P, 4.6f, 11, 0, R::Sweep, 1, 0, .08f, 1.4f, .10f, M::Spin}, {}},
	{ // Zweihaender
		{"zh.1", "Breithieb", .30f, .16f, .42f, 3.1f, 1.25f, 2.4f, 7, 1.4f, R::Sweep, 1, 0, .11f, 1.2f, .075f, M::Right},
		{"zh.2", "Rückschwung", .28f, .16f, .42f, 3.1f, 1.25f, 2.4f, 7, 1.4f, R::Sweep, 1, 0, .11f, 1.2f, .075f, M::Left},
		{"zh.3", "Fallbeil", .42f, .16f, .55f, 2.3f, P, 4.2f, 10, 1.6f, R::Slam, 1, 1.9f, .15f, 1.4f, .11f, M::Over}, {}, {},
		{"zh.schwer", "Spaltschlag", .52f, .16f, .60f, 2.6f, P, 5.4f, 12, 2.0f, R::Slam, 1, 2.1f, .20f, 1.6f, .13f, M::Over},
		{"zh.voll", "Mühlrad", .22f, .70f, .50f, 3.4f, P, 3.2f, 11, 1.5f, R::Sweep, 2, 0, .22f, 1.3f, .06f, M::Spin},
		{"zh.lauf", "Sturmkeil", .20f, .20f, .45f, 3.2f, 1.0f, 3.2f, 10, 3.6f, R::Sweep, 1, 0, .14f, 1.3f, .09f, M::Under},
		{"zh.sturz", "Himmelsspalter", .18f, .30f, .60f, 4.2f, P, 5.0f, 12, 0, R::Drop, 1, 0, .16f, 1.5f, .12f, M::Drop},
		{"zh.rolle", "Kehrhieb", .14f, .16f, .36f, 2.9f, 1.5f, 2.2f, 7, 1.6f, R::Sweep, 1, 0, .09f, 1.1f, .07f, M::Left},
		{"zh.f1", "Erdspalter", .46f, .16f, .60f, 2.4f, P, 4.0f, 10, 1.0f, R::Slam, 1, 1.9f, .10f, 1.5f, .12f, M::Over},
		{"zh.f2", "Druckwand", .30f, .20f, .45f, 5.0f, P, 4.4f, 18, 0, R::Slam, 1, 0, .10f, 2.0f, .10f, M::Plant},
		{"zh.f3", "Bergsturz", .58f, .20f, .80f, 6.0f, P, 12.5f, 16, 3.0f, R::Slam, 1, 2.2f, .10f, 2.0f, .16f, M::Over}},
	{ // Doppelklingen
		{"dk.1", "Links", .06f, .08f, .16f, 2.0f, 1.3f, .72f, 1.8f, 1.2f, R::Sweep, 1, 0, .03f, .8f, .025f, M::Right},
		{"dk.2", "Rechts", .06f, .08f, .16f, 2.0f, 1.3f, .72f, 1.8f, 1.2f, R::Sweep, 1, 0, .03f, .8f, .025f, M::Left},
		{"dk.3", "Schere", .06f, .16f, .18f, 2.1f, 1.3f, .55f, 1.8f, 1.2f, R::Sweep, 2, 0, .04f, .8f, .02f, M::Cross},
		{"dk.4", "Doppelstich", .07f, .08f, .18f, 2.6f, .6f, .85f, 2.4f, 2.0f, R::Sweep, 1, 0, .04f, .8f, .03f, M::Stab},
		{"dk.5", "Kreisel", .08f, .24f, .28f, 2.4f, P, .78f, 4, .8f, R::Sweep, 2, 0, .06f, 1, .03f, M::Spin},
		{"dk.schwer", "Sprungkreuz", .16f, .16f, .32f, 2.5f, 1.3f, 1.35f, 5, 3.0f, R::Rush, 2, 0, .10f, 1, .04f, M::Cross},
		{"dk.voll", "Klingenregen", .10f, .60f, .34f, 2.5f, 1.3f, .72f, 1.5f, 1.6f, R::Sweep, 6, 0, .16f, .9f, .015f, M::Cross},
		{"dk.lauf", "Durchzug", .06f, .18f, .28f, 2.2f, 2.0f, 1.5f, 3, 5.0f, R::Rush, 1, 0, .08f, 1, .04f, M::Reap},
		{"dk.sturz", "Falkenfall", .10f, .30f, .36f, 2.8f, P, 2.4f, 6, 0, R::Drop, 1, 0, .08f, 1, .06f, M::Drop},
		{"dk.rolle", "Fersenschnitt", .03f, .12f, .20f, 2.3f, 1.6f, 1.3f, 3, 2.4f, R::Rush, 1, 0, .04f, .9f, .03f, M::Right},
		{"dk.f1", "Schnittsturm", .08f, .80f, .30f, 2.7f, 1.6f, .62f, 1, 2.0f, R::Sweep, 8, 0, .06f, .9f, .012f, M::Cross},
		{"dk.f2", "Schattenschritt", .06f, .22f, .30f, 2.6f, P, 3.4f, 4, 7.5f, R::Rush, 1, 0, .06f, 1.2f, .05f, M::Reap},
		{"dk.f3", "Tausend Fäden", .30f, .10f, .55f, 0, 0, 0, 0, 0, R::Shot, 1, 0, .06f, 1, 0, M::Raise}},
	{ // Speer
		{"sp.1", "Stich", .11f, .10f, .22f, 3.5f, .36f, 1.1f, 3, 1.3f, R::Line, 1, 0, .05f, 1, .04f, M::Stab},
		{"sp.2", "Hoher Stich", .11f, .10f, .22f, 3.5f, .36f, 1.1f, 3, 1.3f, R::Line, 1, 0, .05f, 1, .04f, M::StabHigh},
		{"sp.3", "Fegen", .14f, .16f, .28f, 3.1f, 1.7f, 1.4f, 5, .8f, R::Sweep, 1, 0, .06f, 1, .05f, M::Right},
		{"sp.4", "Langer Stoss", .20f, .14f, .36f, 4.3f, .34f, 2.5f, 8, 2.4f, R::Line, 1, 0, .09f, 1.2f, .08f, M::Stab}, {},
		{"sp.schwer", "Durchstoss", .32f, .14f, .42f, 4.7f, .32f, 3.8f, 10, 3.0f, R::Rush, 1, 0, .14f, 1.3f, .10f, M::Stab},
		{"sp.voll", "Bohrer", .12f, .46f, .42f, 4.4f, .36f, 1.7f, 3, 3.4f, R::Rush, 3, 0, .16f, 1.1f, .03f, M::Stab},
		{"sp.lauf", "Ansturm", .10f, .24f, .34f, 3.9f, .5f, 2.4f, 9, 5.0f, R::Rush, 1, 0, .10f, 1.2f, .07f, M::Stab},
		{"sp.sturz", "Nadelsturz", .14f, .30f, .46f, 3.0f, P, 3.6f, 7, 0, R::Drop, 1, 0, .10f, 1.2f, .09f, M::Drop},
		{"sp.rolle", "Haken", .05f, .13f, .26f, 3.4f, 1.0f, 1.7f, 4, 2.6f, R::Rush, 1, 0, .05f, 1, .05f, M::Under},
		{"sp.f1", "Windlanze", .24f, .08f, .40f, 0, 0, 0, 0, 0, R::Shot, 1, 0, .06f, 1, 0, M::StabHigh},
		{"sp.f2", "Wirbelkreis", .10f, .84f, .34f, 3.6f, P, 1.35f, 5, 0, R::Sweep, 4, 0, .08f, 1.1f, .025f, M::Spin},
		{"sp.f3", "Himmelslanzen", .34f, .10f, .60f, 0, 0, 0, 0, 0, R::Shot, 1, 0, .06f, 1, 0, M::Raise}},
	{ // Hammer
		{"ha.1", "Schwinger", .34f, .14f, .46f, 2.6f, 1.2f, 2.6f, 9, 1.2f, R::Sweep, 1, 0, .12f, 1.8f, .09f, M::Right},
		{"ha.2", "Gegenschwung", .32f, .14f, .46f, 2.6f, 1.2f, 2.6f, 9, 1.2f, R::Sweep, 1, 0, .12f, 1.8f, .09f, M::Left},
		{"ha.3", "Amboss", .50f, .16f, .60f, 2.7f, P, 4.6f, 12, 1.4f, R::Slam, 1, 1.6f, .17f, 2.0f, .13f, M::Over}, {}, {},
		{"ha.schwer", "Grundschlag", .62f, .18f, .66f, 3.0f, P, 6.2f, 14, 1.4f, R::Slam, 1, 1.7f, .22f, 2.2f, .15f, M::Over},
		{"ha.voll", "Weltenschlag", .34f, .20f, .72f, 4.4f, P, 8.4f, 17, .8f, R::Slam, 1, 1.2f, .26f, 2.4f, .17f, M::Slam},
		{"ha.lauf", "Rammbock", .22f, .22f, .48f, 2.7f, .9f, 3.4f, 15, 4.0f, R::Rush, 1, 0, .16f, 2.0f, .10f, M::Under},
		{"ha.sturz", "Meteor", .20f, .30f, .70f, 4.6f, P, 5.8f, 15, 0, R::Drop, 1, 0, .18f, 2.2f, .14f, M::Drop},
		{"ha.rolle", "Kniebrecher", .16f, .15f, .40f, 2.5f, 1.4f, 2.4f, 8, 1.6f, R::Sweep, 1, 0, .10f, 1.8f, .08f, M::Left},
		{"ha.f1", "Donnerhall", .46f, .18f, .62f, 3.0f, P, 3.6f, 12, .6f, R::Slam, 1, .8f, .10f, 2.2f, .13f, M::Slam},
		{"ha.f2", "Schollenwurf", .30f, .14f, .46f, 2.4f, 1.1f, 1.5f, 8, .6f, R::Sweep, 1, 0, .08f, 1.6f, .07f, M::Under},
		{"ha.f3", "Säule des Berges", .60f, .20f, .84f, 3.4f, P, 4.5f, 12, .6f, R::Slam, 1, 1.4f, .10f, 2.4f, .16f, M::Slam}},
	{ // Bogen
		{"bo.1", "Schuss", .24f, .05f, .24f, 0, 0, 0, 0, 0, R::Shot, 1, 0, .04f, 1, 0, M::Draw},
		{"bo.2", "Nachschuss", .20f, .05f, .24f, 0, 0, 0, 0, 0, R::Shot, 1, 0, .04f, 1, 0, M::Draw},
		{"bo.3", "Zwillingspfeil", .28f, .05f, .32f, 0, 0, 0, 0, 0, R::Shot, 1, 0, .06f, 1, 0, M::Draw}, {}, {},
		{"bo.schwer", "Durchschuss", .46f, .05f, .38f, 0, 0, 0, 0, 0, R::Shot, 1, 0, .11f, 1, 0, M::Draw},
		{"bo.voll", "Vollmond", .06f, .05f, .44f, 0, 0, 0, 0, 0, R::Shot, 1, 0, .16f, 1, 0, M::Draw},
		{"bo.lauf", "Fächer", .14f, .05f, .32f, 0, 0, 0, 0, 0, R::Shot, 1, 0, .09f, 1, 0, M::Draw},
		{"bo.sturz", "Schwebeschuss", .16f, .05f, .30f, 0, 0, 0, 0, 0, R::Shot, 1, 0, .06f, 1, 0, M::Draw},
		{"bo.rolle", "Schnellschuss", .08f, .05f, .22f, 0, 0, 0, 0, 0, R::Shot, 1, 0, .04f, 1, 0, M::Draw},
		{"bo.f1", "Pfeilregen", .34f, .06f, .44f, 0, 0, 0, 0, 0, R::Shot, 1, 0, .06f, 1, 0, M::DrawHigh},
		{"bo.f2", "Windkanal", .40f, .06f, .46f, 0, 0, 0, 0, 0, R::Shot, 1, 0, .08f, 1, 0, M::Draw},
		{"bo.f3", "Sternpfeil", .70f, .06f, .60f, 0, 0, 0, 0, 0, R::Shot, 1, 0, .08f, 1, 0, M::Draw}},
	{ // Stab
		{"st.1", "Lichtkugel", .20f, .06f, .22f, 0, 0, 0, 0, 0, R::Shot, 1, 0, .04f, 1, 0, M::Cast},
		{"st.2", "Zweite Kugel", .18f, .06f, .22f, 0, 0, 0, 0, 0, R::Shot, 1, 0, .04f, 1, 0, M::Reap},
		{"st.3", "Dreigestirn", .26f, .18f, .32f, 0, 0, 0, 0, 0, R::Shot, 3, 0, .07f, 1, 0, M::Cast}, {}, {},
		{"st.schwer", "Funkenkette", .36f, .06f, .40f, 0, 0, 0, 0, 0, R::Shot, 1, 0, .11f, 1, 0, M::Cast},
		{"st.voll", "Sonnenball", .14f, .06f, .46f, 0, 0, 0, 0, 0, R::Shot, 1, 0, .16f, 1, 0, M::Raise},
		{"st.lauf", "Lichtstoss", .14f, .10f, .32f, 3.2f, 1.2f, 1.9f, 12, .6f, R::Sweep, 1, 0, .08f, 1.2f, .05f, M::Stab},
		{"st.sturz", "Sternschnuppe", .16f, .30f, .44f, 3.4f, P, 3.0f, 9, 0, R::Drop, 1, 0, .09f, 1.2f, .08f, M::Drop},
		{"st.rolle", "Abstossung", .06f, .10f, .28f, 3.0f, P, 1.4f, 11, 0, R::Slam, 1, 0, .05f, 1.2f, .04f, M::Plant},
		{"st.f1", "Kettenblitz", .30f, .06f, .42f, 0, 0, 0, 0, 0, R::Shot, 1, 0, .06f, 1, 0, M::Raise},
		{"st.f2", "Runenkreis", .36f, .08f, .44f, 0, 0, 0, 0, 0, R::Shot, 1, 0, .08f, 1, 0, M::Plant},
		{"st.f3", "Sternenfall", .60f, .10f, .70f, 0, 0, 0, 0, 0, R::Shot, 1, 0, .08f, 1, 0, M::Raise}},
	{ // Sense
		{"se.1", "Mahd", .20f, .18f, .28f, 3.0f, 2.1f, 1.6f, 4, 1.2f, R::Sweep, 1, 0, .07f, 1, .055f, M::Right},
		{"se.2", "Gegenmahd", .19f, .18f, .28f, 3.0f, 2.1f, 1.6f, 4, 1.2f, R::Sweep, 1, 0, .07f, 1, .055f, M::Left},
		{"se.3", "Vollkreis", .18f, .32f, .36f, 3.2f, P, 1.45f, 6, .8f, R::Sweep, 2, 0, .11f, 1, .04f, M::Spin}, {}, {},
		{"se.schwer", "Heimholen", .32f, .16f, .42f, 4.0f, .9f, 3.4f, -9, .6f, R::Sweep, 1, 0, .13f, 1.1f, .09f, M::Reap},
		{"se.voll", "Doppelkreis", .16f, .56f, .42f, 3.5f, P, 2.5f, 7, 2.0f, R::Sweep, 2, 0, .18f, 1.1f, .05f, M::SpinBack},
		{"se.lauf", "Schnitterlauf", .10f, .24f, .32f, 3.1f, 2.2f, 2.3f, 5, 4.6f, R::Rush, 1, 0, .10f, 1, .06f, M::Reap},
		{"se.sturz", "Neumondfall", .14f, .30f, .48f, 3.8f, P, 3.6f, 9, 0, R::Drop, 1, 0, .11f, 1.2f, .09f, M::Drop},
		{"se.rolle", "Unterschnitt", .06f, .15f, .26f, 3.0f, 1.8f, 1.8f, 4, 1.8f, R::Rush, 1, 0, .06f, 1, .05f, M::Under},
		{"se.f1", "Mondsichel", .22f, .08f, .40f, 0, 0, 0, 0, 0, R::Shot, 1, 0, .06f, 1, 0, M::Right},
		{"se.f2", "Ernte", .28f, .24f, .44f, 5.0f, P, 4.4f, -7, 0, R::Sweep, 1, 0, .08f, 1.2f, .09f, M::Spin},
		{"se.f3", "Schwarzer Mond", .50f, .10f, .70f, 0, 0, 0, 0, 0, R::Shot, 1, 0, .08f, 1, 0, M::Plant}}};
constexpr Strike kSword[kB] = {Strike::Cut1, Strike::Cut2, Strike::Cut3, Strike::None, Strike::None, Strike::None, Strike::Spin, Strike::None, Strike::Plunge, Strike::Thrust, Strike::None, Strike::None, Strike::Wave};
const V3 kUp{0, 0, 1}; V3 rightOf(V3 d) { return norm(V3{-d.y, d.x, 0}); }
}
const StrikeDef& blowDef(Strike s) { const int k = int(s) - kBlowBase; static const StrikeDef none{"", "", 0, 0, 0, 0, 0, 0, 0, 0}; return k < 0 || k >= int(Arm::Count) * kB ? none : kDefs[k / kB][k % kB]; }
bool strikeValid(int k) { if (k > 0 && k < int(Strike::Count)) return true; if (k < kBlowBase || k > 255) return false; const char* q = blowDef(Strike(k)).key; return q && *q; }
Strike blowOf(Arm a, Blow b) { if (a >= Arm::Count || b >= Blow::Count) return Strike::None; if (a == Arm::Sword && kSword[int(b)] != Strike::None) return kSword[int(b)]; const int k = kBlowBase + int(a) * kB + int(b); return strikeValid(k) ? Strike(k) : Strike::None; }
Arm armOf(Strike s) { return int(s) < kBlowBase ? Arm::Sword : Arm(std::min((int(s) - kBlowBase) / kB, int(Arm::Count) - 1)); }
Blow blowKind(Strike s) { if (int(s) >= kBlowBase) return Blow((int(s) - kBlowBase) % kB); for (int i = 0; i < kB; ++i) if (s != Strike::None && kSword[i] == s) return Blow(i); return Blow::L1; }
float glowCost(Strike s) { if (s == Strike::None) return 0; const Blow b = blowKind(s); return b == Blow::F1 ? .35f : b == Blow::F2 ? .6f : b == Blow::F3 ? 1.f : 0.f; }
float chargeTime(Arm a) { static const float t[] = {kSpinCharge, .60f, .36f, .46f, .72f, .70f, .62f, .52f}; return t[size_t(std::min(int(a), int(Arm::Count) - 1))]; }
float armTip(Arm a) { static const float t[] = {kBladeTip, 1.42f, .62f, 1.30f, .86f, .70f, .98f, 1.06f}; return t[size_t(std::min(int(a), int(Arm::Count) - 1))]; }

// ------------------------------------------------------------------ Figur
Arm Arms::arm(const Game& g, int pl) const { if (pl < 0 || pl >= int(g.players.size())) return Arm::Sword; const Gear* w = g.mod.tasche.held(g, pl); return w ? w->arm() : Arm::Sword; }
Relik Arms::relic(const Game& g, int pl) const { if (pl < 0 || pl >= int(g.players.size())) return Relik::None; const Gear* w = g.mod.tasche.held(g, pl); const Relik r = w ? relicId(w->def) : Relik::None; return r != Relik::None && relicDefs()[size_t(r)].sig ? r : Relik::None; }
const char* Arms::skillName(const Game& g, int pl, Strike s) const { if (blowKind(s) == Blow::F3 && (int(s) >= kBlowBase || s == Strike::Wave)) if (const Relik r = relic(g, pl); r != Relik::None) return relicDefs()[size_t(r)].sig; return strikeDef(s).name; }
Elem Arms::elem(const Game& g, int pl) const { if (pl < 0 || pl >= int(g.players.size())) return Elem::None; const Gear* w = g.mod.tasche.held(g, pl); return w ? w->elem : Elem::None; }
const char* Arms::why(const Game& g, int pl, Strike s) const {
	const FightState& F = g.players[size_t(pl)].fight; if (s == Strike::None) return ""; if (s == Strike::Wave) return F.glow < .999f ? "Die Klinge braucht vollen Glanz. Treffer und knappes Ausweichen laden sie auf." : nullptr;
	const int i = std::clamp(int(blowKind(s)) - int(Blow::F1), 0, 2); if (g.mod.rpg.level(g, pl) < kSkillLevel[i]) return i == 1 ? "Diese Fertigkeit lernst du mit Stufe 6." : i == 2 ? "Diese Fertigkeit lernst du mit Stufe 12." : "Dafür fehlt dir noch die Übung.";
	return F.glow < glowCost(s) - .001f ? "Dafür reicht der Glanz noch nicht. Treffer, Paraden und knappes Ausweichen laden ihn auf." : nullptr;
}
void Arms::note(ArmNote k, int pl, Arm a, Blow b, V3 p, V3 d, float strength, uint8_t sig, uint8_t part) { ArmCue c; c.sig = sig; c.part = part; c.n = ++noted; c.note = k; c.pl = pl; c.arm = a; c.blow = b; c.p = p; c.d = d; c.k = strength; if (cues.size() >= 48) cues.erase(cues.begin()); cues.push_back(c); }

Took Arms::guard(Game& g, int pl, const Bite& b) {
	Player& Q = g.players[size_t(pl)]; FightState& F = Q.fight; if (F.guard < 0 || !b.block || !g.armed(pl)) return Took::None;
	V3 to = flat(b.at - Q.m.p); if (len(to) < .2f) to = flat(b.dir) * -1.f; if (len(to) > .05f && dot(norm(to), yawDir(Q.m.yaw)) < .1f) return Took::None; // nur von vorn
	const V3 at = Q.m.p + V3{0, 0, 1.15f} + yawDir(Q.m.yaw) * .55f, dir = norm(flat(b.dir), -yawDir(Q.m.yaw)); const Arm A = arm(g, pl);
	if (b.parry && F.guard < kParry) {
		F.safe = std::max(F.safe, .55f); F.glow = std::min(1.f, F.glow + .25f); F.guard = -1; g.emit(EvKind::Effect, -1, at, "pariert", std::to_string(pl), b.n, dir * -1.f); note(ArmNote::Parry, pl, A, Blow::L1, at, dir);
		for (Mob& m : g.mobs) if (m.st != MobSt::Fade && dist(m.p, b.at) < .8f) { m.st = MobSt::Stagger; m.t = -.7f; m.v = dir * -4.f; } if (g.nyx.hittable() && dist(b.at, g.nyx.p) < .5f) g.hitNyx(pl, .4f, 9, at, dir * -1.f); if (g.aur.hittable() && dist(b.at, g.aur.p) < .5f) g.hitAur(pl, .4f, 9, at, dir * -1.f);
		return Took::Parried;
	}
	static const float hold[] = {.80f, .92f, .62f, .74f, .94f, .55f, .66f, .74f}; const float need = .15f * b.n * std::max(.6f, b.push / 6); const bool breaks = Q.m.stamina < need; const float through = breaks ? .55f : 1 - hold[size_t(A)];
	F.calm = 0; F.safe = std::max(F.safe, breaks ? .8f : .30f); F.light = std::max(breaks ? .04f : .2f, F.light - b.n * g.mod.rpg.take(g, pl, b) * through); if (Q.ready) { Q.m.stamina = std::max(0.f, Q.m.stamina - need); Q.m.drive = dir * (b.push * (breaks ? .9f : .45f)); Q.m.driveT = .12f; } if (breaks) F.guard = -1;
	g.emit(EvKind::Effect, -1, at, breaks ? "block.bricht" : "geblockt", std::to_string(pl), need, dir * b.push); note(breaks ? ArmNote::Break : ArmNote::Block, pl, A, Blow::L1, at, dir); return Took::Blocked;
}
void Arms::feel(Game& g, const GameEvent& e, int local) { // die eigene Figur gehoert dem Gast: Ausdauer und Rueckstoss rechnet er selbst
	if (e.kind != EvKind::Effect || (e.a != "geblockt" && e.a != "block.bricht" && e.a != "pariert")) return; const int pl = std::atoi(e.b.c_str()); if (pl < 0 || pl >= int(g.players.size())) return; note(e.a == "pariert" ? ArmNote::Parry : e.a == "geblockt" ? ArmNote::Block : ArmNote::Break, pl, arm(g, pl), Blow::L1, e.p, norm(e.d, {1, 0, 0}));
	if (pl != local) return; Player& Q = g.players[size_t(pl)]; if (e.a == "pariert") { Q.fight.guard = -1; return; } Q.m.stamina = std::max(0.f, Q.m.stamina - e.k); Q.m.drive = clampLen(e.d * (e.a == "geblockt" ? .45f : .9f), 10); Q.m.driveT = .12f; if (e.a != "geblockt") Q.fight.guard = -1;
}

// ------------------------------------------------------------------ Zielen und Treffen
V3 Arms::aimAt(const Game& g, int pl, float range, uint32_t* who) const {
	const Player& Q = g.players[size_t(pl)]; const V3 d = norm(Q.aim, yawDir(Q.m.yaw)), chest = Q.m.p + V3{0, 0, 1.25f}, eye = dist(Q.eye, chest) < 12 ? Q.eye : chest; std::vector<Foe> list; g.foes(list); const Foe* best = nullptr; float bk = .17f;
	for (const Foe& t : list) if (t.lock) { const V3 q = t.mid() - eye; const float l = len(q); if (dist(t.mid(), chest) > range || dot(flat(t.mid() - chest), flat(d)) < 0) continue; const float a = std::acos(clampf(dot(q * (1 / std::max(l, .1f)), d), -1, 1)) - std::atan2(t.r, std::max(l, .5f)); if (a < bk) { bk = a; best = &t; } }
	if (who) *who = best ? best->key() : 0; if (best) return best->mid(); const RayHit h = g.world.col.ray(eye, d, range + 6); const V3 p = h.hit ? h.p : eye + d * range; return dot(p - chest, d) < 1.5f ? chest + d * range : p;
}
void Arms::assist(const Game& g, int pl, bool shot, const StrikeDef& d, V3& dir, float& lunge, bool rush) const {
	const Mover& m = g.players[size_t(pl)].m; const Lock& held = g.players[size_t(pl)].lock; std::vector<Foe> list; g.foes(list); const Foe* best = nullptr; float bk = 1e9f, bl = 0; const float far = shot ? 30.f : d.reach + d.off + d.lunge + .4f;
	for (const Foe& t : list) { const V3 q = flat(t.near(m.p + V3{0, 0, 1}) - m.p); const float l = len(q) - t.r, a = std::acos(clampf(dot(norm(q, dir), dir), -1, 1)); const bool own = held.held && held.kind == t.kind && held.id == t.id; /* das festgehaltene Ziel geht vor */ if (l > far || (!own && a > (shot ? .3f : rush ? .7f : 1.5f)) || t.a.z - t.r > m.p.z + 3.4f || t.b.z + t.r < m.p.z - 1.5f) continue; const float k = shot ? a * 30 + l * .1f : l + a * 1.8f; if (own && k - 1e3f < bk) { bk = k - 1e3f; bl = l; best = &t; } else if (k < bk) { bk = k; bl = l; best = &t; } }
	if (!best || (!shot && best->kind < FoeKind::Warden)) return; dir = norm(flat(best->mid() - m.p), dir); if (!shot && !rush) lunge = clampf(bl - .75f, 0, d.lunge);
}
float Arms::hurt(Game& g, int pl, const Foe& t, float raw, float stagger, float push, Arm a, Blow b, V3 at, V3 dir, bool far) {
	if (!g.authority || pl < 0 || pl >= int(g.players.size())) return 0; Hit h; h.pl = pl; h.raw = raw * (1 + .5f * float(g.bladeLevel())); h.stagger = h.raw * stagger; h.push = std::fabs(push); h.elem = elem(g, pl); h.arm = a; h.blow = b; h.far = far; h.at = at; h.dir = push < 0 ? dir * -1.f : dir; return g.strike(t, h);
}
bool Arms::reach(Game& g, int pl, float radius, V3 at, const StrikeDef& d, float) { // grosse Gegner melden mehrere Stuecke: das empfindlichste in Reichweite zaehlt, je Zug einmal
	if (!g.authority || radius <= 0) return false; FightState& F = g.players[size_t(pl)].fight; std::vector<Foe> list; g.foes(list); std::vector<const Foe*> pick;
	for (const Foe& t : list) { if (t.kind < FoeKind::Warden) continue; const V3 n = t.near(at + V3{0, 0, 1.05f}), q = n - at; const float l = len(flat(q)) - t.r; if (l > radius || q.z < -1.4f - t.r || q.z > 2.9f + t.r || (d.arc < 3 && l > .5f && dot(norm(flat(q), F.dir), F.dir) < std::cos(d.arc))) continue; bool had = false; for (const Foe*& p : pick) if (p->key() == t.key()) { had = true; if (t.mul > p->mul) p = &t; } if (!had) pick.push_back(&t); }
	bool any = false; for (const Foe* t : pick) if (!F.seen(t->key())) { const V3 q = flat(t->mid() - at), dir = d.arc < 3 ? norm(F.dir + norm(q, F.dir) * .6f) : norm(q, F.dir), n = t->near(at + V3{0, 0, 1.05f}); any |= hurt(g, pl, *t, d.dmg, d.stagger, d.push, armOf(F.cur), blowKind(F.cur), n - norm(q, F.dir) * (t->r * .8f), dir, false) > 0; } return any;
}
void Arms::landed(Game& g, int pl, float dmg) { FightState& F = g.players[size_t(pl)].fight; if (!g.authority || armOf(F.cur) != Arm::Scythe || F.down > 0) return; F.light = std::min(g.maxLight(), F.light + (blowKind(F.cur) == Blow::F2 ? .9f : .035f * dmg)); } // Ernte: geloeste Lichter kehren zurueck

// ------------------------------------------------------------------ Geschosse und Felder
ArmShot& Arms::shot(ShotKind k, int pl, Arm a, Blow b, V3 p, V3 v, float dmg) { if (shots.size() >= 96) shots.erase(shots.begin()); ArmShot s; s.id = ++serial; s.kind = k; s.pl = pl; s.arm = a; s.blow = b; s.p = s.from = p; s.v = v; s.dmg = dmg; shots.push_back(std::move(s)); return shots.back(); }
ArmField& Arms::field(int pl, Arm a, Blow b, V3 p, float r, float life, float every, float dmg) { if (fields.size() >= 24) fields.erase(fields.begin()); ArmField f; f.id = ++serial; f.pl = pl; f.arm = a; f.blow = b; f.p = p; f.r = r; f.life = life; f.every = every; f.dmg = dmg; fields.push_back(f); return fields.back(); }
void Arms::release(Game& g, int pl, int step) {
	const Player& Q = g.players[size_t(pl)]; const FightState& F = Q.fight; if (blowKind(F.cur) == Blow::F3 && (int(F.cur) >= kBlowBase || F.cur == Strike::Wave)) if (const Relik R = relic(g, pl); R != Relik::None) { signature(g, pl, R, step); return; } /* Boss-Waffe: ihre Signatur statt der dritten Fertigkeit */ if (int(F.cur) < kBlowBase) return; const Arm A = armOf(F.cur); const Blow B = blowKind(F.cur); const V3 d = F.dir, r = rightOf(d), foot = Q.m.p, hand = foot + V3{0, 0, 1.30f} + d * .55f; note(ArmNote::Fire, pl, A, B, hand, d, float(step));
	uint32_t who = 0; V3 to; bool have = false; auto aim = [&](float range) { if (!have) { have = true; to = aimAt(g, pl, range, &who); } return norm(to - hand, d); };
	auto floor = [&](V3 p) { const RayHit h = g.world.col.ray(p + V3{0, 0, 2.5f}, {0, 0, -1}, 14); return h.hit ? h.p : V3{p.x, p.y, foot.z}; };
	auto spot = [&](float range) { aim(range); V3 p = to; const V3 q = flat(p - foot); if (len(q) > range) p = foot + norm(q) * range; return floor(p); }; // Ort am Boden unter dem Zielkreuz
	auto arrow = [&](float dmg, float v, V3 dir, int through) -> ArmShot& { ArmShot& s = shot(ShotKind::Arrow, pl, A, B, hand, dir * v, dmg); s.grav = 3; s.left = through; s.life = 1.5f; s.turn = .9f; s.want = who; return s; };
	auto orb = [&](float dmg, V3 dir, float turn) -> ArmShot& { ArmShot& s = shot(ShotKind::Orb, pl, A, B, hand + kUp * .35f, dir * 19.f, dmg); s.turn = turn; s.want = who; s.life = 1.9f; s.r = .30f; return s; };
	switch (A) {
	case Arm::Sword: if (B == Blow::Heavy) { ArmShot& s = shot(ShotKind::Light, pl, A, B, hand, d * 17.f, 1.1f); s.r = 1.0f; s.life = .55f; s.left = 9; } break;
	case Arm::Great: if (B == Blow::F1) { ArmShot& s = shot(ShotKind::Fissure, pl, A, B, foot + d * 2.f, d * 15.f, 4.2f); s.r = 1.1f; s.life = .95f; s.left = 12; s.push = 9; s.stagger = 1.5f; } else if (B == Blow::F3) for (int i = 0; i < 6; ++i) { ArmShot& s = shot(ShotKind::Fissure, pl, A, B, foot + d * 2.2f, yawDir(yawOf(d) + kTau * float(i) / 6) * 13.f, 1.8f); s.r = .8f; s.life = .7f; s.left = 9; s.push = 7; } break;
	case Arm::Twin: if (B == Blow::F3) { ArmField& f = field(pl, A, B, floor(foot), 5.2f, 1.7f, .14f, .62f); f.last = 4.6f; f.push = 1; } break;
	case Arm::Spear:
		if (B == Blow::F1) { ArmShot& s = shot(ShotKind::Lance, pl, A, B, hand, aim(28) * 34.f, 4.6f); s.left = 9; s.life = .85f; s.r = .35f; s.push = 9; s.stagger = 1.3f; }
		else if (B == Blow::F3) { const V3 c = spot(14); for (int i = 0; i < 7; ++i) { const float a = float(i) * 2.4f, l = i ? 1.1f + .42f * float(i) : 0.f; ArmShot& s = shot(ShotKind::Lance, pl, A, B, c + V3{std::cos(a) * l, std::sin(a) * l, 15.f + 2.6f * float(i)}, {0, 0, -30}, i ? 1.7f : 3.f); s.blast = i ? 1.5f : 2.6f; s.life = 1.4f; s.stagger = 1.2f; } } break;
	case Arm::Hammer:
		if (B == Blow::F1) { ArmField& f = field(pl, A, B, floor(foot + d * .8f), 7.5f, .62f, .62f, 0); f.last = 4.2f; f.push = 11; }
		else if (B == Blow::F2) for (int i = 0; i < 5; ++i) { ArmShot& s = shot(ShotKind::Rock, pl, A, B, foot + d * 1.4f + r * (.5f * float(i - 2)) + kUp * .5f, rot(qYaw(.16f * float(2 - i)), norm(aim(16) + kUp * .24f)) * (13.f + float((i * 7) % 4)), 1.3f); s.grav = 13; s.blast = 1.1f; s.stagger = 1.8f; s.push = 7; s.life = 1.6f; }
		else if (B == Blow::F3) for (int i = 0; i < 3; ++i) { ArmField& f = field(pl, A, B, floor(foot + d * (3.f + 3.1f * float(i))), 2.9f, .3f + .24f * float(i), 9, 0); f.last = 4.4f; f.push = 12; } break;
	case Arm::Bow:
		if (B == Blow::L1 || B == Blow::L2) arrow(1.3f, 44, aim(34), 0); else if (B == Blow::L3) for (float k : {-1.f, 1.f}) { const V3 q = aim(34); arrow(.95f, 44, q, 0).p += r * (.16f * k); } else if (B == Blow::Heavy) { ArmShot& s = arrow(3.3f, 56, aim(40), 3); s.push = 7; s.stagger = 1.3f; s.grav = 1; }
		else if (B == Blow::Charged) { ArmShot& s = arrow(5.6f, 66, aim(46), 9); s.push = 10; s.stagger = 1.5f; s.grav = 0; s.r = .34f; } else if (B == Blow::Sprint) for (int i = -2; i <= 2; ++i) { const V3 q = aim(24); ArmShot& s = arrow(.6f, 40, rot(qYaw(.13f * float(i)), q), 0); s.turn = 0; } else if (B == Blow::Leap) arrow(2.2f, 48, aim(34), 1); else if (B == Blow::Roll) arrow(1.5f, 44, aim(30), 0);
		else if (B == Blow::F1) { ArmField& f = field(pl, A, B, spot(22), 4.2f, 2.4f, .16f, .46f); f.wait = .45f; f.push = 1; } else if (B == Blow::F2) { ArmShot& s = shot(ShotKind::Arrow, pl, A, B, hand, aim(40) * 60.f, 5.2f); s.left = 20; s.r = 1.0f; s.life = .75f; s.push = 15; s.stagger = 1.6f; } else if (B == Blow::F3) { ArmShot& s = shot(ShotKind::Star, pl, A, B, hand, aim(40) * 40.f, 3.f); s.blast = 5.2f; s.r = .5f; s.life = 1.6f; s.push = 14; s.stagger = 1.8f; s.want = who; s.turn = 1.2f; } break;
	case Arm::Staff:
		if (B == Blow::L1 || B == Blow::L2) { const V3 q = aim(26); orb(1.2f, rot(qYaw(B == Blow::L1 ? .20f : -.20f), q), 5.5f); } else if (B == Blow::L3) { const V3 q = aim(26); orb(.75f, rot(qYaw(.42f * float(step - 1)), norm(q + kUp * .12f)), 7.f); }
		else if (B == Blow::Charged) { ArmShot& s = orb(1.8f, aim(28), 2.2f); s.blast = 3.2f; s.r = .55f; s.v = s.v * .85f; s.life = 2.2f; s.push = 9; s.stagger = 1.4f; }
		else if (B == Blow::Heavy || B == Blow::F1) { // springt von Ziel zu Ziel
			aim(24); std::vector<Foe> list; g.foes(list); std::vector<uint32_t> had; V3 at = hand; uint32_t next = who; float dmg = B == Blow::F1 ? 4.2f : 2.4f; const int hops = B == Blow::F1 ? 7 : 3; if (!next) { note(ArmNote::Chain, pl, A, B, hand, to - hand, 0); break; }
			for (int i = 0; i < hops && next; ++i) { const Foe* t = nullptr; for (const Foe& q : list) if (q.key() == next) { t = &q; break; } if (!t) break; const V3 p = t->mid(); note(ArmNote::Chain, pl, A, B, at, p - at, 1 - .1f * float(i)); hurt(g, pl, *t, dmg, 1.2f, 3, A, B, p, norm(flat(p - at), d), true); had.push_back(next); at = p; dmg *= .8f; next = 0; float bd = 8.5f; for (const Foe& q : list) { bool was = false; for (uint32_t h : had) was |= h == q.key(); if (const float l = dist(q.mid(), at); !was && l < bd) { bd = l; next = q.key(); } } }
		} else if (B == Blow::F2) { ArmField& f = field(pl, A, B, spot(14), 3.9f, 5.f, .5f, .72f); f.push = -1.5f; f.last = 2.6f; }
		else if (B == Blow::F3) { const V3 c = spot(18); for (int i = 0; i < 9; ++i) { const float a = float(i) * 2.4f, l = i ? 1.2f + .48f * float(i) : 0.f; const V3 q = c + V3{std::cos(a) * l, std::sin(a) * l, 0}; const V3 v{4, -3, -24}; const float T = .7f + .15f * float(i); ArmShot& s = shot(ShotKind::Star, pl, A, B, q - v * T, v, i ? 1.7f : 3.4f); s.blast = i ? 2.0f : 3.4f; s.life = T + .4f; s.stagger = 1.2f; s.push = 6; } } break;
	case Arm::Scythe: if (B == Blow::F1) { ArmShot& s = shot(ShotKind::Moon, pl, A, B, hand - kUp * .2f, norm(flat(aim(16)), d) * 19.f, 2.3f); s.r = .9f; s.left = 40; s.life = 2.4f; } else if (B == Blow::F3) { ArmField& f = field(pl, A, B, spot(9), 5.6f, 2.2f, .26f, .75f); f.push = -4.5f; f.last = 6.f; } break;
	default: break;
	}
}
void Arms::burst(Game& g, const ArmShot& s, V3 at, float r, float dmg) {
	note(ArmNote::Burst, s.pl, s.arm, s.blow, at, norm(s.v, {0, 0, -1}), r, s.sig, s.part); std::vector<Foe> list; g.foes(list); std::vector<uint32_t> had; for (const Foe& t : list) { bool was = false; for (uint32_t h : had) was |= h == t.key(); if (was || t.gap(at) > r) continue; had.push_back(t.key()); hurt(g, s.pl, t, dmg, s.stagger, s.push, s.arm, s.blow, t.near(at), norm(flat(t.mid() - at), norm(flat(s.v), {1, 0, 0})), true); }
}
void Arms::tick(Game& g, float dt) {
	if (shots.empty() && fields.empty()) return; std::vector<Foe> list; g.foes(list);
	auto charge = [&](int pl, float glow0, float add) { if (g.authority && pl >= 0) g.players[size_t(pl)].fight.glow = std::min(1.f, glow0 + add); };
	struct Split { ArmShot src; V3 at; uint32_t from; }; std::vector<Split> split; // Bruchkanten: wo ein Splitter trifft, springen zwei kleinere ab
	for (ArmShot& s : shots) { if (s.pl < 0 || s.pl >= int(g.players.size()) || !g.players[size_t(s.pl)].used) { s.done = true; continue; } Player& Q = g.players[size_t(s.pl)]; s.t += dt; const float v0 = len(s.v);
		if (s.kind == ShotKind::Moon && !s.back && s.t > (s.sig ? .95f : .58f)) { s.back = true; s.hit.clear(); } if (s.back) { const V3 q = Q.m.p + V3{0, 0, 1.1f} - s.p; if (len(q) < 1.2f) { s.done = true; if (s.sig) note(ArmNote::Final, s.pl, s.arm, s.blow, s.p, norm(s.v), 1, s.sig, s.part); /* Signaturen melden, wenn sie wieder in der Hand sind */ continue; } s.v = norm(q) * std::max(20.f, v0); }
		else if (s.turn > 0 && s.want && !(s.sig == uint8_t(Relik::Prismahydra) + 1 && s.t < .22f) /* Splitter springen erst weg, dann suchen sie */) for (const Foe& t : list) if (t.key() == s.want) { const V3 q = norm(t.mid() - s.p), n = norm(s.v); if (dot(q, n) > 0 || s.sig) { /* Signaturen kehren auch um */ const float a = std::acos(clampf(dot(q, n), -1, 1)); s.v = norm(mix(n, q, a > 1e-4f ? std::min(1.f, s.turn * dt / a) : 1.f)) * v0; } break; }
		s.v.z -= s.grav * dt; const V3 step = s.v * dt; const float l = len(step), half = l * .5f; bool wall = false; V3 end = s.p + step;
		if (s.kind == ShotKind::Fissure) { const RayHit h = g.world.col.ray(s.p + V3{0, 0, .8f}, norm(s.v), l + .4f), f = g.world.col.ray(end + V3{0, 0, 1.2f}, {0, 0, -1}, 3.2f); wall = (h.hit && h.n.z < .5f) || !f.hit; if (f.hit) end.z = f.p.z; }
		else if (s.kind != ShotKind::Moon && s.kind != ShotKind::Light) { const RayHit h = g.world.col.ray(s.p, norm(s.v), l + .05f); if (h.hit) { wall = true; end = h.p; } } else { const RayHit h = g.world.col.ray(s.p, norm(s.v), l + .3f); if (h.hit && h.n.z < .5f && !s.back) { if (s.kind == ShotKind::Moon) s.t = std::max(s.t, s.sig ? .96f : .59f); else wall = true; } }
		const V3 mid = (s.p + end) * .5f + (s.kind == ShotKind::Fissure ? V3{0, 0, .7f} : V3{}); s.p = end; bool stop = false;
		for (const Foe& t : list) { if (s.sig == uint8_t(Relik::Prismahydra) + 1 && s.part > 0 && s.t < .22f) break; /* frisch abgesprungen: erst weg vom Ziel */ bool was = false; for (uint32_t h : s.hit) was |= h == t.key(); if (was || t.gap(mid) > s.r + half) continue; s.hit.push_back(t.key()); if (s.sig == uint8_t(Relik::Prismahydra) + 1 && s.part < 2) split.push_back({s, t.near(mid) - norm(s.v) * (t.r + .45f), t.key()}); const V3 at = t.near(mid) - norm(s.v) * (t.r * .8f); if (s.blast <= 0 || (s.sig && s.left > 0)) { /* Signaturen, die durchschlagen und am Ende platzen, treffen auch unterwegs */ const float glow0 = Q.fight.glow; hurt(g, s.pl, t, s.dmg, s.stagger, s.push, s.arm, s.blow, at, norm(flat(s.v), {1, 0, 0}), true); charge(s.pl, glow0, s.sig == uint8_t(Relik::Velune) + 1 ? .12f /* Lichtraub: jedes gestohlene Licht kehrt als Glanz zurueck */ : s.blow >= Blow::F1 ? 0.f : .06f * s.dmg); } note(ArmNote::Impact, s.pl, s.arm, s.blow, at, norm(s.v), s.dmg, s.sig, s.part); if (s.left-- <= 0) { stop = true; s.p = at; break; } }
		if (wall && !stop && s.sig == uint8_t(Relik::Prismahydra) + 1 && s.part > 0) for (const Foe& t : list) if (t.key() == s.want && t.gap(s.p) < 1.5f) { /* Splitter, die am Gestell ihres Ziels haengen bleiben, haben es getroffen */ hurt(g, s.pl, t, s.dmg, s.stagger, s.push, s.arm, s.blow, s.p, norm(flat(s.v), {1, 0, 0}), true); note(ArmNote::Impact, s.pl, s.arm, s.blow, s.p, norm(s.v), s.dmg, s.sig, s.part); if (s.part < 2) split.push_back({s, s.p - norm(s.v) * .45f, t.key()}); wall = false; stop = true; break; }
		if (stop || wall || s.t > s.life) { s.done = true; const float glow0 = Q.fight.glow; if (s.blast > 0) { burst(g, s, s.p, s.blast, s.kind == ShotKind::Star && s.arm == Arm::Bow ? 11.f : s.arm == Arm::Staff && s.kind == ShotKind::Orb ? 4.8f : s.dmg); if (s.blow >= Blow::F1) charge(s.pl, glow0, 0); } else if (wall) note(ArmNote::Impact, s.pl, s.arm, s.blow, s.p, norm(s.v), .3f, s.sig, s.part); } }
	for (const Split& q : split) { const V3 n = norm(flat(q.src.v), {1, 0, 0}); for (int i = 0; i < 2; ++i) { uint32_t want = q.from; float bd = 12; for (const Foe& t : list) if (t.key() != q.from && t.part == 0) { const float l = dist(t.mid(), q.at) + (i ? .01f : 0) * float(t.id % 7); if (l < bd) { bd = l; want = t.key(); } }
		const V3 o = rot(qYaw(i ? 1.9f : -1.9f), n); ArmShot& c = shot(ShotKind::Orb, q.src.pl, q.src.arm, q.src.blow, q.at + o * .3f, norm(o + V3{0, 0, .35f}) * 12.f, q.src.dmg * .5f); c.sig = q.src.sig; c.part = uint8_t(q.src.part + 1); c.turn = 30.f; /* eng genug, um nicht um das Ziel zu kreisen */ c.want = want; c.life = 1.3f; c.r = .5f; c.left = 0; c.push = 2; } }
	shots.erase(std::remove_if(shots.begin(), shots.end(), [](const ArmShot& s) { return s.done; }), shots.end());
	for (size_t fi = 0; fi < fields.size(); ++fi) { ArmField& f = fields[fi]; if (f.pl < 0 || f.pl >= int(g.players.size())) { f.t = f.life + 1; continue; } if (f.wait > 0) { f.wait -= dt; if (f.want) for (const Foe& t : list) if (t.key() == f.want && t.part == 0) { const V3 m = t.mid(); f.p = {m.x, m.y, std::min(t.a.z, t.b.z) - t.r}; break; } continue; } const float r0 = f.r, a0 = f.ang; if (f.follow) f.p = g.players[size_t(f.pl)].m.p; f.t += dt; f.next -= dt; const bool moves = len2(f.v) > 1e-4f;
		if (moves) { if (f.turn > 0 && f.t >= f.turn) { f.turn = 0; f.v = f.v * -1.f; f.had.clear(); } V3 q = f.p + f.v * dt; const RayHit h = g.world.col.ray(q + V3{0, 0, 1.4f}, {0, 0, -1}, 4.f); if (h.hit) q.z = h.p.z; f.p = q; } f.r = std::max(.3f, f.r + f.grow * dt); f.ang += f.spin * dt; const bool end = f.t >= f.life; const float glow0 = g.players[size_t(f.pl)].fight.glow;
		auto near = [&](const Foe& t, V3& n, V3& q) { n = t.near(f.p + V3{0, 0, 1}); q = flat(n - f.p); return !(n.z - t.r > f.p.z + 3.6f || n.z + t.r < f.p.z - 1.6f); }; auto way = [&](V3 q) { return moves ? norm(flat(f.v), {1, 0, 0}) : norm(q, {1, 0, 0}); }; auto once = [](std::vector<uint32_t>& had, uint32_t k) { for (uint32_t h : had) if (h == k) return false; had.push_back(k); return true; };
		auto all = [&](float dmg) { std::vector<uint32_t> had; for (const Foe& t : list) { V3 n, q; if (!near(t, n, q) || len(q) - t.r > f.r || !once(had, t.key())) continue; hurt(g, f.pl, t, dmg, f.mode == 0 && f.band > 0 ? f.band : 1, f.push, f.arm, f.blow, n, way(q), true); } }; // band an der Scheibe: so lange taumelt, wer getroffen ist
		if (f.mode == 1 && !end) { for (const Foe& t : list) { V3 n, q; if (!near(t, n, q)) continue; const float l = len(q); if (l < std::min(r0, f.r) - f.band - t.r || l > std::max(r0, f.r) + t.r || !once(f.had, t.key())) continue; hurt(g, f.pl, t, f.dmg, 1.2f, f.push, f.arm, f.blow, n, way(q), true); note(ArmNote::Impact, f.pl, f.arm, f.blow, n, way(q), f.dmg, f.sig, f.part); } } // Ring: trifft einmal, wen der Rand ueberstreicht
		else if (f.mode == 2 && !end && f.spokes > 0) { std::vector<uint32_t> had; const float sw = f.ang - a0; for (const Foe& t : list) { V3 n, q; if (!near(t, n, q) || len(q) - t.r > f.r || len(q) < .3f) continue; const float th = std::atan2(q.y, q.x); bool on = false; for (int k = 0; k < f.spokes && !on; ++k) { const float e = wrapPi(th - a0 - kTau * float(k) / float(f.spokes)); on = sw >= 0 ? e >= 0 && e < sw : e <= 0 && e > sw; } if (!on || !once(had, t.key())) continue; hurt(g, f.pl, t, f.dmg, 1, f.push, f.arm, f.blow, n, norm(V3{-q.y, q.x, 0} * (sw >= 0 ? 1.f : -1.f), {1, 0, 0}), true); note(ArmNote::Impact, f.pl, f.arm, f.blow, n, norm(q, {1, 0, 0}), f.dmg, f.sig, f.part); } } // Speichen
		else if (f.mode == 3) { // Schleier: streift jeden einmal und merkt ihn sich; wenn er vergeht, trifft es die Gemerkten, wo immer sie stehen
			if (!end) { for (const Foe& t : list) { V3 n, q; if (!near(t, n, q) || len(q) - t.r > f.r || !once(f.had, t.key())) continue; hurt(g, f.pl, t, f.dmg, 1, f.push, f.arm, f.blow, n, way(q), true); note(ArmNote::Impact, f.pl, f.arm, f.blow, n, way(q), f.dmg, f.sig, f.part); } }
			else { std::vector<uint32_t> did; for (const Foe& t : list) { bool m = false; for (uint32_t h : f.had) m |= h == t.key(); if (!m || !once(did, t.key())) continue; const V3 n = t.mid(); hurt(g, f.pl, t, f.shardDmg, 1.5f, 6, f.arm, f.blow, n, way(flat(n - f.p)), true); note(ArmNote::Burst, f.pl, f.arm, f.blow, n, kUp, f.shardDmg, f.sig, uint8_t(f.part + 1)); } } }
		else if (f.mode == 4) { // Zeiger: springt im Takt zum naechsten Ziel im Umkreis, nie zweimal in Folge zum selben; steht nur eines da, setzt er jeden zweiten Schlag aus
			if (!end && f.next <= 0 && f.spokes > 0) { f.next += f.every; --f.spokes; ++f.n; const uint32_t last = f.had.empty() ? 0u : f.had.back(); const Foe* best = nullptr; float bd = 1e9f; bool other = false; for (const Foe& t : list) { V3 n, q; if (!near(t, n, q)) continue; const float l = len(q) - t.r; if (l > f.r) continue; const bool o = t.key() != last; if ((o && !other) || (o == other && l < bd)) { best = &t; bd = l; other = o; } }
				if (best && (other || f.n % 2 == 1)) { const V3 from = f.p + V3{0, 0, 1}, n = best->mid(); hurt(g, f.pl, *best, f.dmg, 1.2f, f.push, f.arm, f.blow, n, norm(flat(n - from), {1, 0, 0}), true); note(ArmNote::Tick, f.pl, f.arm, f.blow, n, n - from, float(f.n), f.sig, f.part); f.had.push_back(best->key()); f.p = n - V3{0, 0, 1}; } } }
		else if (f.mode == 5) { // Kegel: trifft im Takt, wer im Faecher steht (ang die Mitte, band der halbe Winkel)
			if (!end && f.next <= 0) { f.next += f.every; ++f.n; const V3 dir = yawDir(f.ang); note(ArmNote::Tick, f.pl, f.arm, f.blow, f.p, dir, f.r, f.sig, f.part); std::vector<uint32_t> had; for (const Foe& t : list) { V3 n, q; if (!near(t, n, q)) continue; const float l = len(q); if (l - t.r > f.r || (l > t.r + .4f && std::acos(std::clamp(dot(norm(q, dir), dir), -1.f, 1.f)) > f.band + std::atan2(t.r, l)) || !once(had, t.key())) continue; hurt(g, f.pl, t, f.dmg, 2.5f, f.push, f.arm, f.blow, n, dir, true); } } }
		else if (f.mode == 6) { // Falle: haengt still, bis jemand hineintritt; dann trifft sie alle darin, haelt sie fest (band) und erlischt. Laeuft die Zeit ab, erlischt sie ohne Schlag
			bool in = false; if (!end) for (const Foe& t : list) { V3 n, q; if (near(t, n, q) && len(q) - t.r <= f.r) { in = true; break; } } if (in) { note(ArmNote::Burst, f.pl, f.arm, f.blow, f.p, kUp, f.r, f.sig, f.part); std::vector<uint32_t> had; for (const Foe& t : list) { V3 n, q; if (!near(t, n, q) || len(q) - t.r > f.r || !once(had, t.key())) continue; hurt(g, f.pl, t, f.shardDmg, f.band, 0, f.arm, f.blow, n, way(q), true); } f.t = f.life + 1; } }
		else if (f.mode == 7 || f.mode == 9) { // Chor: haelt im Takt fest; am Ende trifft es um so staerker, je mehr darin stehen (bis 1.3). Kern: zieht im Takt; am Ende trifft es um so staerker, je naeher der Mitte
			if (!end && f.next <= 0) { f.next += f.every; ++f.n; note(ArmNote::Tick, f.pl, f.arm, f.blow, f.p, kUp, f.r, f.sig, f.part); if (f.dmg > 0) all(f.dmg); }
			if (end) { std::vector<uint32_t> in; std::vector<std::pair<const Foe*, float>> who; for (const Foe& t : list) { V3 n, q; if (!near(t, n, q) || len(q) - t.r > f.r || !once(in, t.key())) continue; who.push_back({&t, sat(1 - std::max(0.f, len(q) - t.r) / f.r)}); } const float voices = std::min(1.3f, 1 + .1f * (float(who.size()) - 1));
				note(ArmNote::Final, f.pl, f.arm, f.blow, f.p, kUp, f.mode == 7 ? float(who.size()) : f.r, f.sig, f.part); for (const auto& w : who) { const V3 n = w.first->near(f.p + V3{0, 0, 1}); hurt(g, f.pl, *w.first, f.shardDmg * (f.mode == 7 ? voices : .4f + .6f * w.second), 1.5f, std::max(8.f, std::fabs(f.push)), f.arm, f.blow, n, norm(flat(n - f.p), {1, 0, 0}), true); } } }
		else if (f.mode == 8) { // Linie: trifft im Takt, wer naeher als r an der Strecke von p in Richtung ang steht; push < 0 zieht auf die Linie
			if (!end && f.next <= 0) { f.next += f.every; ++f.n; const V3 dir = yawDir(f.ang); note(ArmNote::Tick, f.pl, f.arm, f.blow, f.p, dir * f.reach, f.r, f.sig, f.part); std::vector<uint32_t> had; for (const Foe& t : list) { V3 n, q; if (!near(t, n, q)) continue; const float u = clampf(dot(q, dir), 0, f.reach); const V3 off = q - dir * u; if (len(off) - t.r > f.r || !once(had, t.key())) continue; hurt(g, f.pl, t, f.dmg, f.band > 0 ? f.band : 1.2f, std::fabs(f.push), f.arm, f.blow, n, norm(off * (f.push < 0 ? -1.f : 1.f), dir), true); note(ArmNote::Impact, f.pl, f.arm, f.blow, n, dir, f.dmg, f.sig, f.part); } } }
		else if (!end && f.next <= 0 && f.dmg > 0) { f.next += f.every; ++f.n; note(ArmNote::Tick, f.pl, f.arm, f.blow, f.p, kUp, f.r, f.sig, f.part); all(f.dmg); }
		if (end && f.last > 0) { note(ArmNote::Final, f.pl, f.arm, f.blow, f.p, kUp, f.r, f.sig, f.part); const float p = f.push; if (!(f.mode == 0 && f.band > 0)) f.push = std::max(8.f, std::fabs(p)); /* wer anhaelt (band), stoesst oder zieht, wie er will */ all(f.last); f.push = p; } else if (end && f.sig && f.mode != 7 && f.mode != 9) note(ArmNote::Final, f.pl, f.arm, f.blow, f.p, f.mode == 8 ? yawDir(f.ang) * f.reach : kUp, f.r, f.sig, f.part);
		if (end && f.shards > 0) { const ArmField q = f; /* shot() haengt an, f bleibt gueltig, aber sicher ist sicher */ for (int i = 0; i < q.shards; ++i) { const V3 o = yawDir(q.ang + kTau * (float(i) + .5f) / float(q.shards)); ArmShot& s = shot(ShotKind::Lance, q.pl, q.arm, q.blow, q.p + o * q.r + V3{0, 0, .9f}, o * 17.f, q.shardDmg); s.sig = q.sig; s.part = uint8_t(q.part + 1); s.r = .4f; s.life = .42f; s.left = 3; s.push = 5; if (q.sig == uint8_t(Relik::Silber) + 1) { s.r = 1.3f; s.left = 9; s.life = .5f; } /* Spiegelbild: der Schnitt aus dem Spiegel ist breit und geht durch alle */ } }
		if (g.authority) g.players[size_t(fields[fi].pl)].fight.glow = std::min(g.players[size_t(fields[fi].pl)].fight.glow, std::max(glow0, 0.f)); }
	fields.erase(std::remove_if(fields.begin(), fields.end(), [](const ArmField& f) { return f.t >= f.life; }), fields.end());
}
} // namespace aether
