// Stadt der Zwerge: Daten des Dorfs (Lage der Stuecke, Wege). Gebaut wird in Zwerg*.cpp
#include "Zwerg.h"
#include "Aether/Market.h"
#include "Aether/Game.h"

namespace aether {
using namespace zwerg;
static const HamletHandel kHandel{34, 46, {"nachteisen", "lichtsplitter"}, {"gemuese", "segeltuch", "vorrat"},
	{{"Pilzbraten aus dem dritten Stollen", "Orma schwört, er habe nie einen Hut gehabt. Der Braten, nicht der Pilz.", Boon::Life, .13f}, {"Dunkles vom Kai", "Der Fluss hat ihm etwas vorgebrummt. Man versteht es nach dem zweiten Krug.", Boon::Might, .10f}, {"Steinbrot mit Salzbutter", "Heisst so, weil es am heissen Stein klebt. Meistens lässt es los.", Boon::Guard, .09f}},
	{"Zuerst schauen, dann hören, dann fragen, was es kostet.", "Der blaue da hat heute Nacht gesummt. Den gebe ich nur in gute Hände.", "Was glänzt, liegt links. Was hält, liegt rechts."},
	{"Zwischen zwei Schlägen. Jetzt. Was darf es sein?", "Leg es auf den Stein, nicht auf den Amboss. Der Amboss ist empfindlich.", "Stahl aus dem Berg verspricht nichts. Er hält es einfach."},
	{"Setz dich, der Kessel ist gleich so weit.", "Oben gibt es Betten, hier gibt es Suppe. Beides ist warm.", "Du bist der erste Gast seit vierzig Jahren, der fragt, ob noch frei ist."}};
HamletDef hamletZwergenstadt() {
	HamletDef d; d.id = "hallgrund"; d.name = "Hallgrund"; d.hello = "Tritt ein, der Berg ist warm."; d.site = "dorf.zwerge"; constexpr V2 u{.1f, .1f}; // unter dem Berg: oben darf alles wachsen
	const auto ort = [](int feld, float r, float quer = 0) { const V3 e = yawDir(float(feld) * kPi / 6), n{-e.y, e.x, 0}; return V2{kSchachtX + e.x * r + n.x * quer, e.y * r + n.y * quer}; };
	const auto fels = [](void (*f)(Kit&, const HouseArgs&)) { return [f](Kit& k, const HouseArgs& a) { k.kante = .045f; f(k, a); for (Geo* g : {&k.g, &a.room.g, &a.away.g, &a.fein.g}) behauen(*g); }; };
	d.kinds = {{"zg.tor", "hallgrund", u, fels(tor)}, {"zg.halle", "hallgrund", u, fels(halle)}, {"zg.schacht", "hallgrund", u, fels(schacht)}, {"zg.rast", "hallgrund", u, fels(schenke)}, {"zg.laden", "hallgrund", u, fels(laden)}, {"zg.schmiede", "hallgrund", u, fels(schmiede)}, {"zg.schatz", "hallgrund", u, fels(schatz)}, {"zg.bahn", "hallgrund", u, fels(bahnhof)}, {"zg.lore", "hallgrund", u, fels(lorenbahn)}, {"zg.stube0", "hallgrund", u, fels(stube0)}, {"zg.stube1", "hallgrund", u, fels(stube1)}, {"zg.stube2", "hallgrund", u, fels(stube2)}, {"zg.stube3", "hallgrund", u, fels(stube3)}};
	d.ground = "zg.tor"; d.items = {{"zg.halle", {0, 0, 0}, 0, "halle", "halle"}, {"zg.schacht", {0, 0, 0}, 0, "schacht", "halle.ende"}, {"zg.lore", {0, 0, 0}, 0, "strecke", ""}};
	d.houses = {{"rast", "zg.rast", "Zum Kupferkessel", ort(3, kSchR), 90, "schacht.r2.3"}, {"laden", "zg.laden", "Edelsteinladen", ort(9, kSchR), 270, "schacht.r2.9"}, {"schmiede", "zg.schmiede", "Hauptschmiede", ort(8, kSchR), 240, "schacht.r0.8"}, {"schatz", "zg.schatz", "Schatzkammer", ort(6, kSchR), 180, "schacht.r2.6"}, {"bahn", "zg.bahn", "Lorenbahnhof", ort(3, kSchR), 90, "schacht.r1.3"},
		{"stube1", "zg.stube0", "Stube des Steinmetzen", ort(3, kSchR), 90, "schacht.r3.3"}, {"stube2", "zg.stube1", "Stube der Kartenzeichnerin", ort(5, kSchR), 150, "schacht.r3.5"}, {"stube3", "zg.stube2", "Stube der Spielleute", ort(7, kSchR), 210, "schacht.r3.7"}, {"stube4", "zg.stube3", "Stube der Schleiferin", ort(9, kSchR), 270, "schacht.r3.9"}};
	d.raum = 118; d.tief = 30; d.hoch = 26; d.fugen = {{"r0", "halle.vorn"}, {"stirn", "halle.nstirn2"}, {"stirn", "halle.sstirn2"}, {"halle.nhinten", "schacht.r3.1"}, {"halle.shinten", "schacht.r3.11"}};
	{ const V2 q = ort(kLiftFeld, kLiftR); HamletLift l; l.at = {q.x, q.y, kF + kEbene[0] + .02f}; l.hub = kEbene[2] - kEbene[0]; l.deg = 30.f * float(kLiftFeld); l.halb = {1.1f, 1.0f}; l.unten = l.oben = 1; l.fahrt = 13; l.halt = 8; l.korb = korb; l.gegen = gegengewicht; l.gegenAt = {-.5f, 1.72f, .2f}; l.tor = schranke; d.lifte = {l}; }
	d.handel = &kHandel; d.brett = {4.6f, 5.2f}; { const V2 e = ort(8, kSchR - 1.f); d.klang = {{"bach", {kSchachtX, 0, kF + kFluss + .5f}, .7f, .62f, 60}, {"wasserband", {e.x, e.y, kF + kEbene[0] + 1.f}, .5f, .8f, 26}}; }
	d.lanes = {{{0, 0}, {0, 0}, 16.5f}, {{-18, 0}, {-29, 0}, 15.f}, {{0, 0}, {40, 0}, 2.4f}}; return d;
}

// Bewegliches ausser dem Aufzug: Fluegel des Tors (bergTor), Wasserrad, der Fingerhut auf seinem Sockel
void bergMoves(World& w, const Xf& at) {
	const auto add = [&](const char* id, const Xf& l, const std::function<void(Kit&)>& f) { Dyn d; d.id = id; d.rest = at * l; Kit k(d.geo, {}, uint32_t(w.dyn.size()) * 97u + 5u); k.collide = false; k.kante = .045f; f(k); behauen(d.geo); w.dyn.push_back(std::move(d)); };
	for (const float s : {-1.f, 1.f}) add(s > 0 ? "berg.torn" : "berg.tors", {{kTorX + kFluegelX, 0, kF}, {}}, [s](Kit& k) { torfluegel(k, s); });
	const V3 e = yawDir(8 * kPi / 6), n{-e.y, e.x, 0}; add("berg.rad", {V3{kSchachtX, 0, kF + kEbene[0] + 2.6f} + e * 10.9f - n * 2.6f, qYaw(rad(240))}, [](Kit& k) { wasserrad(k); }); add("berg.fingerhut", {{kSockelX, 0, kSockelZ}, {}}, [](Kit& k) { fingerhut(k, 1.05f); });
	for (int i = 0; i < loren(); ++i) add(("berg.lore" + std::to_string(i)).c_str(), {{kSchachtX, 0, kF}, {}}, [i](Kit& k) { lore(k, i); });
}
bool bergLage(const Game& g, V3 auge, const std::string& id, Xf& l) {
	if (std::fabs(auge.x + 252.f) > 170.f || std::fabs(auge.y - kBergVor.y) > 170.f) return false; if (id == "berg.rad") { l.q = Quat::axis({1, 0, 0}, float(std::fmod(g.time * .42, double(kTau)))); return auge.x > kLochX0; } if (id.rfind("berg.lore", 0) == 0) { l = loreLage(id.back() - '0', g.time); return auge.x > kLochX0; } if (id == "berg.fingerhut") return !g.f.has("gabe.zwerge") && auge.x > kLochX0 - 40.f;
	l.p.y = (id == "berg.torn" ? 1.f : -1.f) * kFluegelWeg * sat(bergTor()); return true;
}
void bergBoxen(const Game& g, std::vector<DynBox>& B) { // halb zu: niemand geht durch den Stein
	lorenBoxen(g, B); if (bergTor() > .97f) return; static const size_t nr = [] { const auto& H = hamlets(); size_t i = 0; while (i + 1 < H.size() && H[i].id != std::string("hallgrund")) ++i; return i; }(); const Xf at = hamletPlan(nr).at * Xf{{kTorX + kFluegelX, 0, kF}, {}}; (void)g; for (const float s : {-1.f, 1.f}) { DynBox x; x.c = at.at({0, s * (kFluegelWeg * sat(bergTor()) + kTor.b * .5f), 4.f}); x.h = {.24f, kTor.b * .5f, 4.f}; x.q = at.q; x.mat = uint8_t(Mat::Stone); x.flags = kTriNoClimb | kTriMoving; B.push_back(x); }
}
} // namespace aether
