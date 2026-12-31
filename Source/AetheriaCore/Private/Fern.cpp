#include "Aether/Hollow.h"
#include "Aether/Layout.h"
#include "Aether/Realm.h"
#include "Aether/Fern.h"
#include "Aether/Riss.h"
#include "Aether/Fernwelt.h"
#include "Aether/Archiv.h"
#include "Aether/Gerippe.h"
#include "Aether/Mond.h"
#include "Aether/Sturm.h"

namespace aether {
static const FernDef kFern[] = {{"", {0, 0}, 0, 0}, {"sturm.", {0, 0}, 330.f, kSturmMeer - 6.f}, {"kristall.", {640, 60}, 210.f, -575.f}, {"stadt.", {-360, 60}, 230.f, -575.f}, {"spiegel.", {0, 0}, 420.f, -1480.f}, {"leere.", {0, 0}, 640.f, -2200.f},
	{"gerippe.", kGerippeMitte.xy(), 230.f, kGerippeMitte.z - 135.f}, {"archiv.", kArchivMitte.xy(), 230.f, kArchivMitte.z - 135.f}, {"mond.", kMondMitte.xy(), 230.f, kMondMitte.z - 140.f}, {"turm.", {kTurmMid.x, kTurmMid.y}, 60.f, kTurmMid.z - 40.f}, {"riss.", {kRissMid.x, kRissMid.y}, 300.f, kRissMid.z - 40.f}};
extern const Fernwelt kWeltKristall, kWeltStadt, kWeltSpiegel, kWeltLeere, kWeltGerippe, kWeltArchiv, kWeltMond, kWeltTurm, kWeltRiss;
const Fernwelt* fernwelt(Fern f) { switch (f) { case Fern::Kristall: return &kWeltKristall; case Fern::Stadt: return &kWeltStadt; case Fern::Spiegel: return &kWeltSpiegel; case Fern::Leere: return &kWeltLeere; case Fern::Gerippe: return &kWeltGerippe; case Fern::Archiv: return &kWeltArchiv; case Fern::Mond: return &kWeltMond; case Fern::Turm: return &kWeltTurm; case Fern::Riss: return &kWeltRiss; default: return nullptr; } }
const FernDef& fernDef(Fern f) { return kFern[size_t(f) % kFernOrte]; }
Fern fernVon(const std::string& n) { for (size_t i = 1; i < kFernOrte; ++i) if (n.rfind(kFern[i].id, 0) == 0) return Fern(i); return Fern::Kein; }

const std::vector<FernPlatz>& fernPlaetze() { static const std::vector<FernPlatz> v = [] { std::vector<FernPlatz> o; sturmPlaetze(o);
	o.push_back({"prismahydra", "kristall.prismahydra", kKristallPlatz, kKristallPlatzR - 5, yawOf(flat(V3{706, 97, 0} - kKristallPlatz)), {yawOf(flat(V3{706, 97, 0} - kKristallPlatz)), yawOf(flat(V3{734, 54, 0} - kKristallPlatz))}});
	o.push_back({"kantor", "stadt.kantor", kStadtKantor, kStadtKantorR - 3, -kPi * .5f, {-kPi * .5f, kPi}}); o.push_back({"koenig", "stadt.koenig", kStadtKoenig, kStadtKoenigR - 4, 0, {0, kPi * .5f}});
	o.push_back({"silber", "spiegel.silber", kSpiegelSilber, kSpiegelSilberR - 2, kPi, {kPi, -kPi * .5f}}); o.push_back({"doppel", "spiegel.doppel", kSpiegelDoppel, kSpiegelDoppelR - 1, -.38f, {-.38f, 1.07f}});
	{ const auto w = [](V3 c, size_t i) { const auto& F = leereFlicken(); return yawOf(flat(F[i].c - c)); }; o.push_back({"eclipse", "leere.eclipse", kLeereEclipse, kLeereEclipseR - 4, w(kLeereEclipse, 2), {w(kLeereEclipse, 2), w(kLeereEclipse, 4)}}); o.push_back({"riss", "leere.riss", kLeereRiss, kLeereRissR - 4, w(kLeereRiss, 6), {w(kLeereRiss, 6), w(kLeereRiss, 8)}}); }
	gerippePlaetze(o); archivPlaetze(o); mondPlaetze(o); return o; }(); return v; }
const FernPlatz* fernPlatz(const std::string& id) { for (const FernPlatz& p : fernPlaetze()) if (id == p.id) return &p; return nullptr; }
const std::vector<V3>& fernWeg(Fern f) { static const std::vector<V3> leer; const Fernwelt* w = fernwelt(f); return f == Fern::Sturm ? sturmWeg() : w ? w->weg() : leer; }
const char* fernOrt(V3 p) { const Fernwelt* w = fernwelt(fernAt(p)); return fernAt(p) == Fern::Sturm ? sturmOrt(p) : w ? w->ort(p) : nullptr; }
bool fernSicher(V3 p) { float z; if (const Fernwelt* w = fernwelt(fernAt(p))) return w->grund(p.x, p.y, z) && p.z > z - .8f; if (fernAt(p) != Fern::Sturm) return true; return sturmGrund(p.x, p.y, z) && p.z > z - .8f; }
bool fernVerloren(V3 p) { if (fernAt(p) != Fern::Sturm) return false; for (size_t i = 0; i < size_t(kSturmRing); ++i) { const V3 c = sturmInseln()[i].c; if (distXY(c, p) < sturmInseln()[i].R * 1.4f && sturmRim(i, p.x, p.y) < 1.02f && p.z < sturmTop(i, p.x, p.y) - 2.5f) return true; } return false; }
float grundlos(V3 p) { const Fern f = fernAt(p); return f != Fern::Kein ? fernDef(f).grund : realmAt(p) == Realm::Deep ? kDeepFloor : layout::kCloudSea; }
const std::vector<FernStelle>& fernStellen() {
	static const std::vector<FernStelle> v = [] { std::vector<FernStelle> o = {
		{"sturm.tor", Fern::Sturm, "Tor", "Der Rahmen auf der Ankerinsel", kSturmTor}, {"sturm.rast", Fern::Sturm, "Rastlicht", "Rastlicht neben dem Tor", kSturmAn + V3{-9.5f, 3, 0}}, {"sturm.kaelis", Fern::Sturm, "Kampfplatz", "Sattelring: Kaelis", kSturmKaelis}, {"sturm.astrolab", Fern::Sturm, "Kampfplatz", "Rand des Himmels: Astrolab", kSturmAstrolab}, {"sturm.turm", Fern::Sturm, "Wahrzeichen", "Der Blitzfänger", kSturmTurm}, {"sturm.baum", Fern::Sturm, "Wahrzeichen", "Der Blitzbaum", kSturmBaum}, {"sturm.amboss", Fern::Sturm, "Wahrzeichen", "Der Amboss", kSturmAmboss},
		{"kristall.tor", Fern::Kristall, "Tor", "Der blinde Rahmen", kKristallTor}, {"kristall.rast", Fern::Kristall, "Rastlicht", "Rastlicht neben dem Tor", {512, 70, -440}}, {"kristall.prismahydra", Fern::Kristall, "Kampfplatz", "Der Prismengrund: Prismahydra", kKristallPlatz}, {"kristall.prisma", Fern::Kristall, "Wahrzeichen", "Der Siebenfarbensteg unter dem Prisma", {632, 22, -445}}, {"kristall.druse", Fern::Kristall, "Wahrzeichen", "Die Druse", kKristallDruse}, {"kristall.baum", Fern::Kristall, "Wahrzeichen", "Der gläserne Baum", kKristallBaum},
		{"stadt.tor", Fern::Stadt, "Tor", "Der Rahmen hinter dem Stadttor", kStadtTor}, {"stadt.rast", Fern::Stadt, "Rastlicht", "Rastlicht neben dem Tor", {-241, 48, -440}}, {"stadt.kantor", Fern::Stadt, "Kampfplatz", "Im Schiff der Hohlen Kathedrale: Kantor", kStadtKantor}, {"stadt.koenig", Fern::Stadt, "Kampfplatz", "Der Thronplatz: der kopflose König", kStadtKoenig}, {"stadt.brunnen", Fern::Stadt, "Wahrzeichen", "Brunnen des kopflosen Königs", {-337, 50, -440}}, {"stadt.turm", Fern::Stadt, "Wahrzeichen", "Glockenturm ohne Glocke", kStadtTurm}, {"stadt.thron", Fern::Stadt, "Wahrzeichen", "Vor dem leeren Thron", {-508, 60, -440}},
		{"spiegel.tor", Fern::Spiegel, "Tor", "Der Rahmen auf der stillen Wiese", kSpiegelTor}, {"spiegel.rast", Fern::Spiegel, "Rastlicht", "Rastlicht neben dem Tor", {41, 4, -1253.9f}}, {"spiegel.doppel", Fern::Spiegel, "Kampfplatz", "Der gespiegelte Dorfplatz: dein Doppel", kSpiegelDoppel}, {"spiegel.silber", Fern::Spiegel, "Kampfplatz", "Silbers Werkstatt: Silber", kSpiegelSilber}, {"spiegel.ring", Fern::Spiegel, "Wahrzeichen", "Kreis der Standspiegel", kSpiegelRing}, {"spiegel.weiher", Fern::Spiegel, "Wahrzeichen", "Am stillen Weiher", {-13, -8.5f, -1250.9f}},
		{"leere.tor", Fern::Leere, "Tor", "Der Rahmen auf dem Flicken Tal", kLeereTor}, {"leere.rast", Fern::Leere, "Rastlicht", "Rastlicht neben dem Tor", {7, 7, -2100}}, {"leere.eclipse", Fern::Leere, "Kampfplatz", "Über dem Riss: Eclipse", kLeereEclipse}, {"leere.riss", Fern::Leere, "Kampfplatz", "Vor dem Schnitt: der Riss", kLeereRiss}, {"leere.schere", Fern::Leere, "Wahrzeichen", "Ylvas Schere", {106, 139, -2096}}, {"leere.knaeuel", Fern::Leere, "Wahrzeichen", "Unter dem Knäuel, vom Flicken Dornen aus", {-72, 40, -2103}}, {"leere.schnitt", Fern::Leere, "Wahrzeichen", "Der Schnitt", {15, 186, -2100}}};
		gerippeStellen(o); archivStellen(o); mondStellen(o); return o; }();
	return v;
}
} // namespace aether
