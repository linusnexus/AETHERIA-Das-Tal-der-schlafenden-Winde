// Wer wie aussieht: neun Helden, die vier Fassungen von frueher und alle Bewohner. Nur Daten, geprueft wird in clampHero.
// Jeder Mensch hat eine Eigenheit, an der man ihn im Gegenlicht erkennt (Bau, Haarumriss) und eine, die man erst im Gespraech sieht (Narbe, Nase, Brauen).
#include "Aether/Folk.h"
#include "Aether/Fernland.h"
#include "Aether/Hero.h"
#include "Aether/Outland.h"
#include "Aether/Region.h"
#include "Aether/Saga.h"
#include "Aether/Turm.h"
#include "Hamlets/Volkshaus.h"
#include <cstring>

namespace aether {
namespace {
using S = Shape8;
Col lipFor(Col skin, int folk) { // Lippen aus der Haut: waermer und dunkler, im Tiefenvolk pflaumenblau
	if (folk == int(Volk::Orks)) return mix(skin, hex(0x5a3a34), .45f) * .86f; // dunkel wie nasse Rinde
	const Col to = folk == int(Volk::Tiefenvolk) ? hex(0x5b4a72) : hex(0xa8483f); Col c = mix(skin, to, folk == int(Volk::Tiefenvolk) ? .55f : .46f) * (folk == int(Volk::Tiefenvolk) ? .92f : .90f); c.a = 1; return c;
}
struct Make { // schreibt einen Menschen
	HeroLook l;
	Make(Volk v, float sex, float age, uint32_t seed) { l.body = volkLook(int(v), sex, seed); l.body.folk = uint8_t(v); l.body[S::Geschlecht] = sex; l.body[S::Alter] = age; l.body.seed = seed; }
	Make& shape(std::initializer_list<std::pair<S, float>> q) { for (const auto& p : q) l.body[p.first] = p.second; return *this; }
	Make& skin(uint32_t c, uint32_t eye, float blush = .4f, float freckle = 0) { l.body.skin = hex(c); l.body.lip = lipFor(l.body.skin, l.body.folk); l.body.eye = hex(eye); l.body.blush = blush; l.body.freckle = freckle; return *this; }
	Make& scar(int kind, float a) { l.body.scarKind = uint8_t(kind); l.body.scar = a; return *this; }            // 0 Wange, 1 Braue und Lid, 2 Nasenruecken
	Make& paint(int kind, float a, uint32_t c) { l.body.paintKind = uint8_t(kind); l.body.paint = a; l.body.paintC = hex(c); return *this; } // 0 Windstriche, 1 Stirnfaden, 2 Falkenmaske, 3 Kinnlinien
	Make& hair(const char* id, uint32_t root, uint32_t tip, uint32_t streak, float part = .2f, float grey = 0, uint32_t band = 0xb9482f) { l.hair = id; l.hairC.root = hex(root); l.hairC.tip = hex(tip); l.hairC.streak = hex(streak, part); l.hairC.grey = grey; l.hairC.band = hex(band); return *this; }
	Make& beard(const char* id) { l.beard = id; return *this; }
	Make& brow(const char* id) { l.brow = id; return *this; }
	Make& dye(uint32_t cloth, uint32_t second, uint32_t cord, uint32_t leather) { l[Dye::Stoff] = hex(cloth); l[Dye::Zweit] = hex(second); l[Dye::Schnur] = hex(cord); l[Dye::Leder] = hex(leather); return *this; }
	Make& wear(Peg p, const char* id, int mix = 0, int cut = 0) { l[p] = {id, uint8_t(mix), uint8_t(cut)}; return *this; }
	Make& motif(Motif m) { l.motif = m; return *this; }
	Make& voice(int v, float pitch) { l.voice = uint8_t(v); l.pitch = pitch; return *this; }
	Make& kid() { l.body.kid = 1; return *this; }
	operator HeroLook() const { return l; }
};
constexpr Volk Tal = Volk::Talleute, Himmel = Volk::Himmelsgeborene, Tief = Volk::Tiefenvolk, Saum = Volk::Saeumer, Elf = Volk::Elfen, Ork = Volk::Orks, Zwerg = Volk::Zwerge;

// ------------------------------------------------------------------ Die neun auf dem Balkon
HeroLook seline() { // Botin der Luft: drahtig, Sommersprossen, Fliegerjacke
	return Make(Tal, -1, -.62f, 11).shape({{S::Muskeln, .12f}, {S::Gewicht, -.22f}, {S::Groesse, .02f}, {S::Beine, .22f}, {S::Taille, -.12f}, {S::Schultern, .10f}, {S::Gesicht, .12f}, {S::Kiefer, -.10f}, {S::Kinn, -.18f}, {S::KinnVor, .10f}, {S::Wangen, .05f}, {S::Wangenknochen, .35f}, {S::NaseLaenge, -.22f}, {S::NaseSpitze, .42f}, {S::NaseBreite, -.10f}, {S::AugenGroesse, .22f}, {S::AugenWinkel, .16f}, {S::AugenForm, .18f}, {S::Brauen, .15f}, {S::MundBreite, .28f}, {S::Oberlippe, .05f}, {S::Unterlippe, .18f}, {S::Mundwinkel, .30f}, {S::ZuegeA, .25f}})
		.skin(0xe6b18c, 0x4f8a78, .55f, .72f).hair("pony", 0x4a2417, 0xb4683a, 0xd9935a, .30f, 0, 0xc8402c).brow("natur").voice(1, .05f)
		.dye(0x5c7d76, 0xf1e6cf, 0xc8402c, 0x6b4a33).wear(Peg::Hemd, "hemd").wear(Peg::Jacke, "fliegerjacke").wear(Peg::Beine, "hose").wear(Peg::Fuesse, "windsohlen").wear(Peg::Haende, "handschuhe").wear(Peg::Guertel, "guertel").wear(Peg::Tasche, "tasche").wear(Peg::Schal, "schal").motif(Motif::Swallows);
}
HeroLook risch() { // Saeumer: ein Schrank mit geflochtenem Bart und gebrochener Nase
	return Make(Saum, 1, .28f, 23).shape({{S::Muskeln, .72f}, {S::Gewicht, .42f}, {S::Groesse, .34f}, {S::Schultern, .62f}, {S::Brust, .45f}, {S::Bauch, .22f}, {S::Arme, .10f}, {S::Haende, .55f}, {S::Nacken, .70f}, {S::Hals, -.22f}, {S::Gesicht, .45f}, {S::Kopfbreite, .25f}, {S::Kiefer, .55f}, {S::Kinn, .35f}, {S::Wangen, .12f}, {S::NaseBreite, .45f}, {S::NaseHoecker, .62f}, {S::NaseLaenge, .18f}, {S::NasenFluegel, .28f}, {S::AugenGroesse, -.22f}, {S::AugenLage, -.05f}, {S::BrauenWulst, .55f}, {S::BrauenLage, -.18f}, {S::Mundwinkel, .12f}, {S::OhrGroesse, .25f}, {S::ZuegeB, .30f}})
		.skin(0xb9805a, 0x7d9aa6, .62f, .15f).scar(2, .85f).hair("stoppeln", 0x2f221c, 0x54402f, 0x8c7a66, .25f, .28f, 0xd8a03c).beard("geflochten").brow("buschig").voice(3, -.35f)
		.dye(0x7a6238, 0xd9c8a0, 0xd8a03c, 0x4f3524).wear(Peg::Hemd, "pullover", 1).wear(Peg::Jacke, "koller", 2).wear(Peg::Beine, "hose", 1).wear(Peg::Fuesse, "bergstiefel").wear(Peg::Haende, "armriemen").wear(Peg::Umhang, "umhang.kurz", 3).wear(Peg::Guertel, "guertel.breit").wear(Peg::Tasche, "").wear(Peg::Schal, "").motif(Motif::Peaks);
}
HeroLook zora() { // Tiefenvolk: gedrungen und schnell, Kamm aus hellem Haar, Falkenmaske
	return Make(Tief, -1, -.25f, 37).shape({{S::Muskeln, .38f}, {S::Gewicht, .02f}, {S::Groesse, -.30f}, {S::Schultern, .22f}, {S::Huefte, .18f}, {S::Beine, -.05f}, {S::Haende, .12f}, {S::Gesicht, .22f}, {S::Kopfbreite, .08f}, {S::Kiefer, .10f}, {S::Kinn, -.08f}, {S::KinnLaenge, -.15f}, {S::Wangenknochen, .45f}, {S::NaseBreite, .12f}, {S::NaseLaenge, -.18f}, {S::NaseTiefe, -.10f}, {S::AugenGroesse, .32f}, {S::AugenAbstand, .12f}, {S::AugenWinkel, .28f}, {S::Brauen, .30f}, {S::MundBreite, -.05f}, {S::Oberlippe, .20f}, {S::Unterlippe, .25f}, {S::Mundwinkel, -.05f}, {S::OhrSpitze, .20f}, {S::ZuegeA, -.20f}})
		.skin(0x586c9c, 0xe0a83c, .28f, 0).paint(2, .80f, 0x2c2f56).hair("irokese", 0xb8b2d6, 0xf0ecff, 0x7f74c4, .35f, 0, 0x3fb8b0).brow("kerbe").voice(2, .12f)
		.dye(0x463f6b, 0x9fb0c4, 0x3fb8b0, 0x3a3242).wear(Peg::Hemd, "bluse", 1).wear(Peg::Jacke, "wams").wear(Peg::Beine, "pluderhose", 0).wear(Peg::Fuesse, "wickelschuhe").wear(Peg::Haende, "handschuhe", 1).wear(Peg::Guertel, "guertel", 1).wear(Peg::Tasche, "").wear(Peg::Schal, "").motif(Motif::Scales);
}
HeroLook elio() { // Himmelsgeborener: hoch, schmal, langes helles Haar auf dunkler Haut
	return Make(Himmel, 1, -.15f, 41).shape({{S::Muskeln, -.05f}, {S::Gewicht, -.35f}, {S::Groesse, .40f}, {S::Schultern, -.05f}, {S::Beine, .30f}, {S::Arme, .15f}, {S::Haende, .15f}, {S::Hals, .35f}, {S::Nacken, -.25f}, {S::Gesicht, .28f}, {S::Kopfbreite, -.22f}, {S::Stirn, .20f}, {S::Kiefer, -.05f}, {S::KinnLaenge, .22f}, {S::Wangen, -.28f}, {S::Wangenknochen, .52f}, {S::NaseLaenge, .25f}, {S::NaseBreite, -.22f}, {S::NaseHoecker, .10f}, {S::AugenGroesse, .08f}, {S::AugenForm, -.22f}, {S::AugenWinkel, .22f}, {S::MundBreite, .08f}, {S::Oberlippe, .12f}, {S::Unterlippe, .15f}, {S::Mundwinkel, .18f}, {S::OhrSpitze, .35f}, {S::OhrGroesse, .15f}})
		.skin(0x9a6a48, 0xd9c98a, .22f, 0).paint(1, .75f, 0xe8d08a).hair("halb", 0xcfc4b0, 0xf6efe0, 0xffffff, .30f, 0, 0xd9ab4a).brow("schmal").voice(0, .02f)
		.dye(0xc9d3d6, 0x4c6a8c, 0xd9ab4a, 0x9a7a4e).wear(Peg::Hemd, "hemd", 0).wear(Peg::Jacke, "robe").wear(Peg::Beine, "hose", 2).wear(Peg::Fuesse, "wickelschuhe").wear(Peg::Haende, "").wear(Peg::Umhang, "schulterumhang", 1).wear(Peg::Guertel, "schaerpe").wear(Peg::Tasche, "").wear(Peg::Schal, "").motif(Motif::Waves);
}
HeroLook aita() { // Lawinenwaechterin: gross, breite Schultern, geflochtene Reihen, Narbe durch die Braue
	return Make(Saum, -1, -.05f, 53).shape({{S::Muskeln, .50f}, {S::Gewicht, .05f}, {S::Groesse, .42f}, {S::Schultern, .42f}, {S::Taille, .05f}, {S::Huefte, .05f}, {S::Beine, .18f}, {S::Arme, .12f}, {S::Nacken, .15f}, {S::Gesicht, .38f}, {S::Kopfbreite, .05f}, {S::Kiefer, .32f}, {S::Kinn, .12f}, {S::Wangenknochen, .40f}, {S::Wangen, .02f}, {S::NaseLaenge, .10f}, {S::NaseHoecker, .22f}, {S::NaseBreite, .05f}, {S::AugenGroesse, -.02f}, {S::AugenForm, -.18f}, {S::AugenWinkel, -.08f}, {S::Brauen, -.10f}, {S::BrauenLage, -.12f}, {S::MundBreite, .16f}, {S::Oberlippe, -.12f}, {S::Unterlippe, .10f}, {S::Mundwinkel, -.10f}, {S::ZuegeB, -.25f}})
		.skin(0xa86f4c, 0x9a7a34, .75f, .28f).scar(1, .90f).hair("reihen", 0x1c1512, 0x3a2820, 0x6d4a34, .18f, .06f, 0xa8d4e0).brow("gerade").voice(2, -.12f)
		.dye(0x4a5f48, 0xe6dcc4, 0xa8d4e0, 0x5c4230).wear(Peg::Hemd, "pullover", 0).wear(Peg::Jacke, "fischerjacke", 0).wear(Peg::Beine, "hose", 1).wear(Peg::Fuesse, "fellstiefel").wear(Peg::Haende, "fingerlinge").wear(Peg::Umhang, "umhang.kurz", 3).wear(Peg::Guertel, "guertel").wear(Peg::Tasche, "").wear(Peg::Schal, "schal", 3).motif(Motif::Snow);
}
HeroLook melk() { // Maeher: lang, duerr, Strohhut, weisser Bart, dunkler Mantel
	return Make(Tal, 1, .92f, 67).shape({{S::Muskeln, -.10f}, {S::Gewicht, -.55f}, {S::Groesse, .36f}, {S::Schultern, .08f}, {S::Arme, .30f}, {S::Beine, .15f}, {S::Haende, .45f}, {S::Hals, .25f}, {S::Nacken, -.15f}, {S::Gesicht, .30f}, {S::Kopfbreite, -.25f}, {S::Stirn, .15f}, {S::KinnLaenge, .30f}, {S::Wangen, -.55f}, {S::Wangenknochen, .45f}, {S::NaseLaenge, .52f}, {S::NaseBreite, .05f}, {S::NaseHoecker, .40f}, {S::NaseSpitze, -.35f}, {S::AugenGroesse, -.12f}, {S::AugenWinkel, -.18f}, {S::AugenForm, -.10f}, {S::BrauenWulst, .30f}, {S::MundBreite, .10f}, {S::Oberlippe, -.35f}, {S::Unterlippe, -.10f}, {S::Mundwinkel, .35f}, {S::OhrGroesse, .55f}, {S::OhrAbstand, .30f}})
		.skin(0xd9a37c, 0x5f86a8, .60f, .30f).hair("kinnlang", 0xb9b4aa, 0xe8e4da, 0xffffff, .25f, .92f, 0x7d9a58).beard("lang").brow("buschig").voice(3, -.05f)
		.dye(0x3f3a46, 0xcdbb95, 0x7d9a58, 0x574334).wear(Peg::Hemd, "hemd", 2).wear(Peg::Jacke, "mantel").wear(Peg::Beine, "hose", 1).wear(Peg::Fuesse, "stiefel").wear(Peg::Kopf, "strohhut").wear(Peg::Haende, "").wear(Peg::Guertel, "guertel").wear(Peg::Tasche, "tasche", 2).wear(Peg::Schal, "").motif(Motif::Stalks);
}
HeroLook eibe() { // Elfe: hoch und schmal, lange Ohren, Ranken ueber der Schlaefe, helles Haar
	return Make(Elf, -1, -.30f, 71).shape({{S::Muskeln, .10f}, {S::Gewicht, -.10f}, {S::Schultern, .10f}, {S::Beine, .12f}, {S::Hals, .05f}, {S::Gesicht, .04f}, {S::Kopfbreite, -.12f}, {S::Kiefer, -.10f}, {S::Wangenknochen, .35f}, {S::Wangen, .06f}, {S::NaseLaenge, .02f}, {S::NaseSpitze, .12f}, {S::AugenGroesse, .28f}, {S::AugenWinkel, .32f}, {S::MundBreite, .02f}, {S::Oberlippe, .12f}, {S::Unterlippe, .20f}, {S::Mundwinkel, .12f}, {S::OhrSpitze, .30f}})
		.skin(0xe2c3a4, 0x6fae86, .22f, .30f).paint(4, .80f, 0x4c7a56).hair("fluss", 0x8a7a58, 0xd9c69a, 0xf0e4c0, .30f, 0, 0xc9d0d6).brow("schmal").voice(0, .12f)
		.dye(0x5b7148, 0xe4ddc4, 0xc9d0d6, 0x6d5a40).wear(Peg::Hemd, "rankenhemd").wear(Peg::Jacke, "blattwams").wear(Peg::Beine, "hose", 1).wear(Peg::Fuesse, "spitzstiefel").wear(Peg::Haende, "armriemen").wear(Peg::Umhang, "laubumhang").wear(Peg::Guertel, "").wear(Peg::Tasche, "").wear(Peg::Schal, "").wear(Peg::Schmuck, "ohrranken", 1).motif(Motif::Vines);
}
HeroLook borgu() { // Ork: ein Berg mit Lachfalten, drei Krallen im Gesicht, breite Streifen
	return Make(Ork, 1, .05f, 79).shape({{S::Muskeln, .30f}, {S::Gewicht, .12f}, {S::Bauch, .10f}, {S::Schultern, .15f}, {S::Haende, .15f}, {S::Gesicht, .10f}, {S::Unterkiefer, .55f}, {S::Kiefer, .15f}, {S::NaseBreite, .15f}, {S::NaseHoecker, -.10f}, {S::BrauenWulst, .20f}, {S::MundBreite, .10f}, {S::Mundwinkel, .28f}, {S::OhrGroesse, .10f}})
		.skin(0x6f7f52, 0xd9a03a, .30f, 0).scar(4, .90f).paint(5, .75f, 0xd8cdb0).hair("strang", 0x17130f, 0x35281f, 0x5b4433, .18f, .08f, 0xb9764a).beard("dreistrang").brow("buschig").voice(3, -.55f)
		.dye(0x6b4c34, 0xcbbd9c, 0xd8a03c, 0x57402f).wear(Peg::Hemd, "brustwickel").wear(Peg::Jacke, "hornkoller", 2).wear(Peg::Beine, "riemenrock", 1).wear(Peg::Fuesse, "bergstiefel").wear(Peg::Haende, "").wear(Peg::Guertel, "").wear(Peg::Tasche, "").wear(Peg::Schal, "zahnkette").wear(Peg::Schmuck, "nasenring", 2).motif(Motif::Peaks);
}
HeroLook zinna() { // Zwergin: breit wie eine Truhe, kupferroter Bart in zwei Zoepfen, Ringe und Schalk
	return Make(Zwerg, -1, -.05f, 83).shape({{S::Muskeln, .30f}, {S::Gewicht, .18f}, {S::Schultern, .10f}, {S::Huefte, .10f}, {S::Gesicht, -.05f}, {S::Wangen, .22f}, {S::Wangenknochen, .20f}, {S::NaseBreite, .05f}, {S::NaseSpitze, .15f}, {S::AugenGroesse, .15f}, {S::MundBreite, .10f}, {S::Unterlippe, .15f}, {S::Mundwinkel, .32f}, {S::OhrGroesse, .10f}})
		.skin(0xd79c78, 0x5f86a8, .72f, .45f).paint(6, .65f, 0x3c5a78).hair("schlaufen", 0x4a1f10, 0xa2502a, 0xd08a4c, .28f, 0, 0xd0a24e).beard("doppelt").brow("buschig").voice(2, -.05f)
		.dye(0x7a4a38, 0xe0d2ae, 0xd0a24e, 0x4f3828).wear(Peg::Hemd, "hemd", 2).wear(Peg::Jacke, "schuppenwams", 2).wear(Peg::Beine, "hose", 1).wear(Peg::Fuesse, "eisenstiefel").wear(Peg::Haende, "armriemen").wear(Peg::Guertel, "runengurt", 3).wear(Peg::Tasche, "").wear(Peg::Schal, "").wear(Peg::Schmuck, "ohrringe").motif(Motif::Peaks);
}
} // namespace

const std::vector<HeroDef>& heroDefs() {
	static const std::vector<HeroDef> d{
		{"seline", "Seline", "Seline flog Briefe von Tal zu Tal, solange der Wind trug. Als er ausblieb, hing sie mit achtzehn Umschlägen in einer Lärche. Siebzehn hat sie zu Fuss zugestellt, auf dem letzten steht Lärchenfall.",
			"Ein Brief noch. Dann sehen wir weiter.", {1, Arm::Sword, {3, 3, 3, 3}}, seline()},
		{"risch", "Risch", "Risch hat Salz über elf Pässe geführt und in jeden einen Eisenring geschlagen. Seit die Winde schlafen, liegt der Schnee, wo er will, und kein Maultier geht mehr über den Grat. Der Hammer langweilt sich, sagt er, und er sich auch.",
			"Das Tal ist tief. Ich war schon tiefer, und da hatte ich Gepäck.", {2, Arm::Hammer, {5, 2, 4, 1}}, risch()},
		{"zora", "Zora", "Mit neun kletterte Zora aus einem Brunnen und fragte, wer das Licht angelassen habe. Ihre Leute nennen Kinder nach Dingen, die sie nie sehen: Zora heisst Morgenröte. Den Weg zurück sucht sie seither, mit zwei Klingen und wenig Geduld.",
			"Morgenröte. Heller, als man mir versprochen hat.", {3, Arm::Twin, {2, 2, 4, 4}}, zora()},
		{"elio", "Elio", "Elio fiel als Kind aus einer Wolke in einen Heuhaufen. Von den Gärten dort oben hat er oft erzählt, geglaubt hat ihm niemand, höchstens die Ohren gaben zu denken. Seinen Stab schnitzte er aus dem Ast, der mit ihm herunterkam.",
			"Ich kenne den Weg hinunter. Beim ersten Mal ging es schneller.", {4, Arm::Staff, {1, 6, 2, 3}}, elio()},
		{"aita", "Aita", "Aita bewacht im Winter Lawinen und im Sommer Murmeltiere. Sie trifft einen Tannzapfen auf hundert Schritt, weil dort oben sonst nichts zu tun war. Als auch die Fahnen auf den Gipfeln stehen blieben, stieg sie ab, um nachzusehen.",
			"Still ist gut. So still ist nicht gut.", {5, Arm::Bow, {3, 2, 3, 4}}, aita()},
		{"melk", "Melk", "Melk hat sechzig Sommer gemäht und um jede Orchidee einen Bogen gemacht. Kinder halten ihn wegen der Sense für den Tod, darum hat er immer Äpfel dabei. Seit kein Wind mehr durch das Gras geht, schläft er schlecht, und das nimmt er persönlich.",
			"Nur keine Eile. Wer mit einer Sense rennt, tut das einmal.", {6, Arm::Scythe, {4, 3, 3, 2}}, melk()},
		{"eibe", "Eibe", "Eibe hört Wälder atmen, seit sie Ohren hat, und das sind lange. Eines Morgens hielt ihr Wald die Luft an, seither schläft sie schlecht. Der Speer ist ein Ast des ältesten Baums, geliehen, nicht geschenkt.",
			"Still. Nein, stiller. Hörst du? Eben.", {7, Arm::Spear, {2, 4, 3, 3}}, eibe()},
		{"borgu", "Borgu", "Borgu stand siebzehn Jahre im Fluss und hielt eine Brücke hoch, weil Pfeiler teuer sind. Als der Wind einschlief, kam niemand mehr herüber, und er merkte, wie kalt das Wasser ist. Den Zweihänder nennt er Zahnstocher, und alle hoffen, dass er scherzt.",
			"Ich komme in Frieden. Der Rest kommt drauf an.", {8, Arm::Great, {5, 2, 4, 1}}, borgu()},
		{"zinna", "Zinna", "Zinna grub Stollen unter dem Grat, bis die Lampen ohne Luftzug ausgingen. Neunhundert Schritte zählte sie im Dunkeln bis zum Ausgang, und seither zählt sie alles, auch Schulden. Ihr Bart ist besser gepflegt als mancher Weiler.",
			"Drei Treppen, zwei wackeln. Wer hat das gebaut?", {9, Arm::Hammer, {4, 3, 4, 1}}, zinna()}};
	return d;
}

// ------------------------------------------------------------------ Wer nie gewaehlt hat: die vier Fassungen von frueher
HeroLook playerHero(int slot) {
	auto base = [](Make m, uint32_t coat, uint32_t cord) { m.dye(coat, 0xe9dfc6, cord, 0x6b4932).wear(Peg::Hemd, "hemd").wear(Peg::Jacke, "fliegerjacke").wear(Peg::Beine, "hose").wear(Peg::Fuesse, "windsohlen").wear(Peg::Haende, "handschuhe").wear(Peg::Guertel, "guertel").wear(Peg::Tasche, "tasche").wear(Peg::Schal, "schal"); return HeroLook(m); };
	switch (slot & 3) {
	case 0: return base(Make(Tal, 1, -.55f, 11).shape({{S::Muskeln, .05f}, {S::Gewicht, -.18f}, {S::Wangenknochen, .15f}, {S::AugenGroesse, .18f}, {S::Mundwinkel, .15f}}).skin(0xe8b896, 0x4d7f86, .45f, .12f).hair("wuschel", 0x33262b, 0x5a4038, 0x7a5646), 0x5c7d76, 0xc63f26);
	case 1: return base(Make(Tal, -1, -.50f, 12).shape({{S::Gewicht, -.10f}, {S::NaseSpitze, .25f}, {S::MundBreite, .15f}, {S::Mundwinkel, .20f}}).skin(0xf0c6a6, 0x6f8a4a, .55f, .45f).hair("pony", 0x7a3f22, 0xc67a48, 0xe0a066, .25f, 0, 0xe2b04a), 0x8d6749, 0xe2b04a);
	case 2: return base(Make(Saum, 1, -.40f, 13).shape({{S::Muskeln, .20f}, {S::Schultern, .12f}, {S::NaseBreite, .18f}, {S::Kiefer, .20f}}).skin(0xb97f5c, 0x8a6a3a, .40f).hair("locken", 0xa8946c, 0xe6d8b6, 0xf4ecd4, .25f), 0x625a80, 0xd98a3a);
	default: return base(Make(Saum, -1, -.45f, 14).shape({{S::Muskeln, .10f}, {S::Wangenknochen, .30f}, {S::Oberlippe, .20f}, {S::Unterlippe, .25f}}).skin(0x8d5c40, 0x5a4030, .30f).hair("zoepfe", 0x1f2430, 0x3a4150, 0x59627a, .15f, 0, 0xdfe3d6), 0x737c50, 0xdfe3d6);
	}
}

// ------------------------------------------------------------------ Bewohner, Reihenfolge wie folkDefs()
namespace {
HeroLook elder(int style) { // Laerchenfall
	switch (style) {
	case 1: return Make(Tal, -1, -.20f, 47).shape({{S::Gewicht, -.12f}, {S::Groesse, -.05f}, {S::Haende, -.10f}, {S::Hals, .22f}, {S::Gesicht, -.12f}, {S::KinnLaenge, .10f}, {S::Wangen, -.08f}, {S::NaseLaenge, .15f}, {S::NaseBreite, -.18f}, {S::AugenGroesse, .16f}, {S::AugenForm, .10f}, {S::Oberlippe, .10f}, {S::Unterlippe, .22f}, {S::Mundwinkel, .16f}}).skin(0xecc09e, 0x6a5238, .42f, .08f).hair("kranz", 0x3a2420, 0x6a4438, 0x8a5c44, .18f, 0, 0xe0b257).brow("schmal").voice(0, .10f); // Yuna, Weberin: Flechtkranz mit goldenem Band, ruhiger Blick
	case 2: return Make(Tal, 1, .55f, 54).shape({{S::Muskeln, .55f}, {S::Gewicht, .30f}, {S::Groesse, .25f}, {S::Schultern, .42f}, {S::Bauch, .18f}, {S::Haende, .60f}, {S::Nacken, .45f}, {S::Gesicht, .30f}, {S::Kiefer, .35f}, {S::NaseBreite, .30f}, {S::NaseHoecker, .48f}, {S::NaseLaenge, .22f}, {S::AugenGroesse, -.15f}, {S::BrauenWulst, .42f}, {S::OhrGroesse, .30f}, {S::Mundwinkel, .08f}}).skin(0xd79f7c, 0x6a7a80, .55f, .10f).hair("kurz", 0x5c5854, 0x8a8680, 0xb0aca4, .25f, .70f).beard("kurz").brow("buschig").voice(3, -.20f); // Aurel, Zimmermann: breite Haende, Saegemehl im Bart
	case 3: return Make(Tal, -1, -.60f, 61).shape({{S::Gewicht, -.32f}, {S::Beine, .35f}, {S::Muskeln, .10f}, {S::Taille, -.15f}, {S::Gesicht, .10f}, {S::Kinn, -.22f}, {S::Wangenknochen, .22f}, {S::NaseLaenge, -.25f}, {S::NaseSpitze, .50f}, {S::AugenGroesse, .25f}, {S::AugenAbstand, .10f}, {S::MundBreite, .35f}, {S::Mundwinkel, .42f}}).skin(0xf0c4a4, 0x4a86a0, .62f, .95f).hair("pony", 0x7a2f18, 0xd0683a, 0xf09a5c, .30f, 0, 0xe3c15a).brow("steil").voice(1, .18f); // Mira, Botin: feuerrot, Sommersprossen, Beine fuer drei
	case 4: return Make(Tal, 1, -1, 68).shape({{S::Gesicht, -.30f}, {S::Wangen, .35f}, {S::AugenGroesse, .35f}, {S::OhrAbstand, .45f}, {S::NaseSpitze, .30f}, {S::Mundwinkel, .35f}}).skin(0xe6b48e, 0x5a7a4a, .60f, .55f).hair("wuschel", 0x4a2f1c, 0x7a5230, 0xa07442).voice(1, .50f).kid(); // Nilo: abstehende Ohren
	case 6: return Make(Tal, -1, .70f, 82).shape({{S::Gewicht, .30f}, {S::Groesse, -.18f}, {S::Muskeln, .22f}, {S::Schultern, .12f}, {S::Haende, .35f}, {S::Bauch, .15f}, {S::Gesicht, -.18f}, {S::Wangen, .30f}, {S::NaseBreite, .22f}, {S::NaseLaenge, .10f}, {S::AugenGroesse, -.05f}, {S::AugenWinkel, -.20f}, {S::Oberlippe, -.18f}, {S::Mundwinkel, .22f}, {S::OhrGroesse, .22f}}).skin(0xddaa88, 0x7a6a4a, .70f, .20f).hair("knoten", 0x8f8a82, 0xc4beb4, 0xe6e2d8, .30f, .85f, 0x6f938c).brow("natur").voice(0, -.10f); // Ilda, Toepferin: Knoten auf dem Scheitel, starke Unterarme
	default: return Make(Tal, -1, -1, 75).shape({{S::Gesicht, -.35f}, {S::Wangen, .45f}, {S::AugenGroesse, .40f}, {S::NaseLaenge, -.20f}, {S::Mundwinkel, .30f}}).skin(0xf2caa8, 0x4f7fa8, .70f, .25f).hair("zoepfe", 0xa8743a, 0xe8bc70, 0xf6d898, .30f, 0, 0xc63f26).voice(1, .60f).kid(); // Fenja: zwei blonde Zoepfe mit roten Baendern
	}
}
struct Person { const char* name; HeroLook (*look)(); };
#define WHO(name, ...) {name, []() -> HeroLook { return __VA_ARGS__; }}
const std::vector<Person>& people() {
	static const std::vector<Person> p{
		// Valdoria am See
		WHO("Ragna", Make(Saum, -1, .25f, 300).shape({{S::Muskeln, .35f}, {S::Schultern, .30f}, {S::Gewicht, .10f}, {S::Gesicht, .32f}, {S::Kiefer, .22f}, {S::NaseLaenge, .20f}, {S::NaseHoecker, .25f}, {S::AugenForm, -.30f}, {S::AugenWinkel, -.10f}, {S::MundBreite, .20f}, {S::Oberlippe, -.25f}}).skin(0xc78e68, 0x7aa0b0, .85f, .35f).scar(0, .70f).hair("zopf", 0x9a8a6c, 0xd6c8a4, 0xf0e8d0, .30f, .22f, 0xa8c0cc).brow("gerade").voice(2, -.10f)), // Narbe vom Haken, Augen immer gegen die Sonne
		WHO("Corvin", Make(Saum, 1, .38f, 307).shape({{S::Muskeln, .65f}, {S::Gewicht, .22f}, {S::Schultern, .55f}, {S::Haende, .75f}, {S::Nacken, .55f}, {S::Gesicht, .55f}, {S::Kiefer, .60f}, {S::Kinn, .45f}, {S::NaseBreite, .35f}, {S::Stirn, -.10f}, {S::BrauenWulst, .50f}, {S::AugenGroesse, -.20f}}).skin(0xb8896a, 0x5c6a70, .40f).hair("stoppeln", 0x6a645c, 0x9a948a, 0xc8c2b6, .30f, .45f).beard("kurz").brow("gerade").voice(3, -.30f)), // kantig wie seine Steine
		WHO("Elin", Make(Tal, -1, -.05f, 314).shape({{S::Gewicht, -.35f}, {S::Haende, .10f}, {S::Hals, .30f}, {S::Kopfbreite, -.22f}, {S::KinnLaenge, .28f}, {S::Wangen, -.25f}, {S::NaseLaenge, .30f}, {S::NaseBreite, -.25f}, {S::AugenGroesse, .12f}, {S::AugenWinkel, -.22f}, {S::Unterlippe, .15f}}).skin(0xe2b796, 0x4a5a78, .30f, .10f).hair("zoepfe", 0x241c24, 0x4a3a44, 0x6a5460, .15f, 0, 0x7fa0b4).brow("schmal").voice(0, .05f)), // langes Gesicht, traurige Augen, die es nicht sind
		WHO("Mattis", Make(Tal, 1, -.55f, 321).shape({{S::Gewicht, -.42f}, {S::Groesse, .22f}, {S::Arme, .35f}, {S::Beine, .25f}, {S::Haende, .30f}, {S::Hals, .30f}, {S::KinnVor, .22f}, {S::NaseLaenge, .30f}, {S::NaseSpitze, .15f}, {S::MundBreite, .40f}, {S::Mundwinkel, .38f}, {S::OhrGroesse, .40f}, {S::OhrAbstand, .50f}}).skin(0xecc2a0, 0x5a8a6a, .60f, .40f).hair("wuschel", 0x6a4a2a, 0xb88a50, 0xe0b878, .35f).beard("stoppeln").brow("steil").voice(1, .02f)), // Schlaks mit Leim im Haar
		WHO("Oda", Make(Tal, -1, 1, 328).shape({{S::Gewicht, -.10f}, {S::Groesse, -.62f}, {S::Schultern, -.25f}, {S::Nacken, .15f}, {S::Hals, -.45f}, {S::Wangen, -.30f}, {S::NaseLaenge, .60f}, {S::NaseHoecker, .55f}, {S::NaseSpitze, -.45f}, {S::KinnVor, .40f}, {S::AugenGroesse, .05f}, {S::AugenWinkel, -.30f}, {S::Oberlippe, -.50f}, {S::Unterlippe, -.30f}, {S::Mundwinkel, .30f}, {S::OhrGroesse, .65f}}).skin(0xdcb090, 0x8ab0c8, .65f, .35f).hair("knoten", 0xc8c4bc, 0xf0ede6, 0xffffff, .30f, 1, 0x7fa0b4).brow("natur").voice(2, .15f)), // klein, Hakennase, helle Augen
		// Dreistegen am Bach
		WHO("Hanne", Make(Tal, -1, .32f, 335).shape({{S::Muskeln, .48f}, {S::Gewicht, .22f}, {S::Schultern, .40f}, {S::Brust, .25f}, {S::Haende, .25f}, {S::Gesicht, -.22f}, {S::Wangen, .42f}, {S::NaseBreite, .15f}, {S::NaseLaenge, -.15f}, {S::MundBreite, .30f}, {S::Unterlippe, .20f}, {S::Mundwinkel, .35f}}).skin(0xeebd9c, 0x5a7a9a, 1, .15f).hair("knoten", 0x5a3a26, 0x8a6240, 0xb08a58, .25f, .15f, 0xc8b45c).brow("natur").voice(0, .02f)), // rote Backen vom Dampf
		WHO("Veit", Make(Saum, 1, .50f, 342).shape({{S::Muskeln, .45f}, {S::Gewicht, .55f}, {S::Groesse, .25f}, {S::Bauch, .55f}, {S::Schultern, .40f}, {S::Nacken, .50f}, {S::Gesicht, -.15f}, {S::Wangen, .30f}, {S::NaseBreite, .50f}, {S::NasenFluegel, .40f}, {S::NaseLaenge, -.05f}, {S::Mundwinkel, .30f}, {S::OhrGroesse, .20f}}).skin(0xd8a684, 0x6a5a44, .80f).hair("kahl", 0x8a857c, 0xd6d1c6, 0xffffff, .30f, .75f).beard("lang").brow("buschig").voice(3, -.25f)), // Mehl im Bart, Bauch wie ein Sack
		WHO("Rosa", Make(Tal, -1, .55f, 349).shape({{S::Gewicht, .22f}, {S::Groesse, -.30f}, {S::Huefte, .30f}, {S::Gesicht, -.25f}, {S::Kinn, -.20f}, {S::Wangen, .25f}, {S::NaseSpitze, .38f}, {S::NaseLaenge, -.10f}, {S::AugenGroesse, .15f}, {S::AugenForm, .25f}, {S::Brauen, .30f}, {S::MundBreite, .05f}, {S::Oberlippe, .12f}}).skin(0xdfae86, 0x4f7a3a, .60f, .80f).hair("locken", 0x6a4a34, 0xa89078, 0xd8cab4, .40f, .45f).brow("steil").voice(1, -.05f)), // Lockenkopf, zieht eine Braue hoch
		WHO("Kilian", Make(Saum, 1, -.25f, 356).shape({{S::Muskeln, .48f}, {S::Gewicht, -.10f}, {S::Schultern, .35f}, {S::Taille, -.15f}, {S::Gesicht, .25f}, {S::Kiefer, .28f}, {S::KinnVor, .12f}, {S::NaseBreite, .10f}, {S::AugenGroesse, .05f}, {S::MundBreite, .38f}, {S::Mundwinkel, .45f}}).skin(0xc08a5e, 0x3f8a94, .95f, .25f).hair("dreads", 0x5a3a20, 0xa87a44, 0xd8ae70, .35f, 0, 0xc8b45c).beard("schnauz").brow("natur").voice(0, -.08f)), // Sonnenbrand auf der Nase, Haar wie Seile
		WHO("Berta", Make(Tal, -1, .40f, 363).shape({{S::Gewicht, .72f}, {S::Bauch, .35f}, {S::Brust, .45f}, {S::Huefte, .45f}, {S::Gesicht, -.55f}, {S::Wangen, .70f}, {S::Kinn, .15f}, {S::NaseLaenge, -.25f}, {S::NaseBreite, .10f}, {S::AugenGroesse, .05f}, {S::MundBreite, .10f}, {S::Unterlippe, .30f}, {S::Mundwinkel, .40f}}).skin(0xf2c8a8, 0x5a8ab0, .85f, .05f).hair("kranz", 0xb08a4c, 0xecd08c, 0xfae8b8, .30f, .10f, 0xc8b45c).brow("schmal").voice(0, -.05f)), // rund wie ihr Kaese, blonder Kranz
		// Seraphina ueber den Wolken
		WHO("Caelia", Make(Himmel, -1, .45f, 370).shape({{S::Gewicht, -.22f}, {S::Hals, .40f}, {S::Kopfbreite, -.12f}, {S::Wangenknochen, .50f}, {S::Wangen, -.20f}, {S::NaseLaenge, .15f}, {S::AugenForm, -.12f}, {S::Unterlippe, .10f}, {S::Mundwinkel, .20f}}).skin(0xc89a74, 0x7ab08a, .35f).paint(1, .55f, 0xd6b25c).hair("halb", 0xb8ac94, 0xf0e8d6, 0xffffff, .25f, .30f, 0xd6b25c).brow("schmal").voice(0, 0)), // Erde an den Fingern, Haltung einer Koenigin
		WHO("Lucan", Make(Himmel, 1, .60f, 377).shape({{S::Gewicht, -.45f}, {S::Groesse, .30f}, {S::Schultern, -.15f}, {S::Hals, .30f}, {S::Stirn, .45f}, {S::Wangen, -.40f}, {S::NaseLaenge, .45f}, {S::NaseBreite, -.20f}, {S::AugenGroesse, .25f}, {S::AugenForm, .30f}, {S::BrauenLage, .35f}, {S::Mundwinkel, .10f}}).skin(0xe8c8a4, 0x8a9ad0, .25f).paint(1, .70f, 0x8a9ad0).hair("offen", 0xc8c0b0, 0xf4efe4, 0xffffff, .30f, .80f, 0xd6b25c).beard("geflochten").brow("buschig").voice(0, -.15f)), // hohe Stirn, erstaunte Brauen
		WHO("Isaura", Make(Himmel, -1, .05f, 384).shape({{S::Muskeln, .22f}, {S::Gewicht, -.12f}, {S::Gesicht, .28f}, {S::Kiefer, .15f}, {S::NaseLaenge, .10f}, {S::NaseHoecker, .18f}, {S::AugenForm, -.25f}, {S::AugenWinkel, .30f}, {S::Oberlippe, .15f}, {S::Unterlippe, .20f}, {S::Mundwinkel, -.18f}}).skin(0x9c6c4a, 0xd89a4a, .45f).scar(0, .60f).hair("zopf", 0xd8c8a0, 0xfaf0d0, 0xffffff, .30f, 0, 0xd6b25c).brow("gerade").voice(2, .08f)), // Brandnarbe, Augen wie Glut
		WHO("Theon", Make(Himmel, 1, .85f, 391).shape({{S::Gewicht, -.20f}, {S::Groesse, .15f}, {S::Schultern, .12f}, {S::Gesicht, .20f}, {S::Stirn, .30f}, {S::Wangen, -.35f}, {S::Wangenknochen, .35f}, {S::NaseLaenge, .35f}, {S::NaseBreite, .10f}, {S::AugenForm, -.35f}, {S::AugenWinkel, -.20f}, {S::OhrGroesse, .40f}, {S::Mundwinkel, .15f}}).skin(0x7a5238, 0xe8dcb0, .15f).paint(1, .90f, 0xf0dc9a).hair("kahl", 0xd8d4cc, 0xffffff, 0xffffff, .2f, 1).beard("lang").brow("schmal").voice(3, -.10f)), // kahl, dunkel, weisser Bart, goldener Stirnfaden
		WHO("Miriel", Make(Himmel, -1, -.70f, 398).shape({{S::Gewicht, -.40f}, {S::Groesse, -.10f}, {S::Haende, .12f}, {S::Hals, .30f}, {S::Gesicht, -.20f}, {S::Kinn, -.35f}, {S::NaseLaenge, -.20f}, {S::NaseBreite, -.25f}, {S::AugenGroesse, .40f}, {S::AugenForm, .20f}, {S::Oberlippe, .10f}, {S::Mundwinkel, .25f}}).skin(0xf2d6bc, 0x9a8ad8, .50f, .10f).paint(0, .45f, 0xd6b25c).hair("offen", 0xd8c088, 0xfff2cc, 0xffffff, .35f, 0, 0xecd8d0).brow("schmal").voice(1, .25f)), // offenes Haar bis zur Huefte
		// Nocthollow in der Tiefe
		WHO("Vesna", Make(Tief, -1, -.10f, 405).shape({{S::Muskeln, .10f}, {S::Gewicht, -.15f}, {S::Gesicht, .10f}, {S::Wangenknochen, .40f}, {S::NaseLaenge, .05f}, {S::AugenGroesse, .15f}, {S::AugenWinkel, .20f}, {S::Oberlippe, .20f}, {S::Unterlippe, .30f}, {S::Mundwinkel, .08f}}).skin(0x8a86ae, 0xb890ff, .20f).paint(3, .70f, 0x9a5cff).hair("pony", 0x2a2440, 0x6a58a8, 0xb8a4ff, .30f, 0, 0x9a5cff).brow("schmal").voice(0, -.05f)), // Kinnlinien, violette Straehne
		WHO("Rurik", Make(Tief, 1, .35f, 412).shape({{S::Gewicht, .65f}, {S::Bauch, .60f}, {S::Schultern, .20f}, {S::Haende, .45f}, {S::Hals, -.35f}, {S::Gesicht, -.35f}, {S::Wangen, .55f}, {S::NaseBreite, .62f}, {S::NaseLaenge, .05f}, {S::NasenFluegel, .55f}, {S::AugenGroesse, .10f}, {S::Mundwinkel, .38f}}).skin(0x6f8a92, 0x8ae0c0, .40f).hair("krause", 0xc8c4dc, 0xf0eefa, 0xffffff, .25f, .30f).beard("zottel").brow("buschig").voice(3, -.32f)), // rund, Knollennase, Haar wie ein Pilzhut
		WHO("Ilka", Make(Tief, -1, -.68f, 419).shape({{S::Gewicht, -.35f}, {S::Groesse, -.25f}, {S::Gesicht, -.15f}, {S::Kinn, -.30f}, {S::NaseLaenge, -.30f}, {S::NaseSpitze, .45f}, {S::AugenGroesse, .50f}, {S::AugenAbstand, .22f}, {S::MundBreite, .15f}, {S::Mundwinkel, .30f}, {S::OhrGroesse, .55f}, {S::OhrAbstand, .40f}, {S::OhrSpitze, .30f}}).skin(0xa09cc4, 0xf0d060, .35f, .30f).hair("undercut", 0xc8c4dc, 0xffffff, 0x9a5cff, .30f).brow("kerbe").voice(1, .30f)), // Ohren wie ihre Fledermaeuse
		WHO("Kasimir", Make(Tief, 1, .58f, 426).shape({{S::Gewicht, -.42f}, {S::Groesse, .10f}, {S::Schultern, -.20f}, {S::Nacken, -.20f}, {S::Kopfbreite, -.30f}, {S::Wangen, -.50f}, {S::NaseLaenge, .62f}, {S::NaseHoecker, .30f}, {S::NaseSpitze, -.25f}, {S::KinnLaenge, .35f}, {S::AugenWinkel, -.32f}, {S::Oberlippe, -.30f}, {S::Mundwinkel, -.15f}}).skin(0x9aa0b8, 0x6a7ab0, .15f).hair("knoten", 0x2a2640, 0x5a5478, 0xa8a4c4, .30f, .40f, 0x9a5cff).beard("kinnbart").brow("schmal").voice(2, -.20f)), // lange Nase, Tinte am Kinn
		WHO("Morwen", Make(Tief, -1, .18f, 433).shape({{S::Muskeln, .18f}, {S::Gewicht, -.10f}, {S::Gesicht, .45f}, {S::Kiefer, .25f}, {S::Wangenknochen, .60f}, {S::NaseLaenge, .15f}, {S::NaseBreite, .15f}, {S::AugenForm, -.35f}, {S::AugenWinkel, .15f}, {S::Oberlippe, .25f}, {S::Unterlippe, .35f}, {S::Mundwinkel, -.10f}}).skin(0x5f6888, 0x70e0ff, .15f).paint(2, .50f, 0x9ac8ff).hair("reihen", 0x1c1a30, 0x3a3660, 0x70e0ff, .20f, 0, 0x70e0ff).brow("gerade").voice(2, -.05f)), // dunkelste Haut, Augen wie Kristall
		// Zugezogene in Laerchenfall
		WHO("Selma", Make(Tal, -1, .45f, 440).shape({{S::Gewicht, .50f}, {S::Brust, .35f}, {S::Huefte, .25f}, {S::Haende, .20f}, {S::Gesicht, -.35f}, {S::Wangen, .55f}, {S::NaseBreite, .20f}, {S::NaseLaenge, .05f}, {S::AugenGroesse, .08f}, {S::MundBreite, .15f}, {S::Unterlippe, .12f}, {S::Mundwinkel, .28f}}).skin(0xd8a07a, 0x5a4030, .75f).hair("knoten", 0x2f2622, 0x5a4a40, 0xa89a8c, .30f, .35f, 0xe0b257).brow("natur").voice(0, -.08f)), // Mehl bis zum Ellbogen
		WHO("Jorin", Make(Saum, 1, .08f, 447).shape({{S::Muskeln, .42f}, {S::Schultern, .32f}, {S::Haende, .40f}, {S::Gesicht, .40f}, {S::Kiefer, .40f}, {S::Kinn, .25f}, {S::NaseLaenge, .15f}, {S::NaseBreite, .15f}, {S::AugenGroesse, -.10f}, {S::BrauenWulst, .25f}, {S::Mundwinkel, .02f}}).skin(0xba825c, 0x5a7048, .50f, .10f).hair("scheitel", 0x3a2a1c, 0x6a4c30, 0x946c44, .20f, .08f).beard("backen").brow("gerade").voice(2, -.18f)), // Backenbart wie zwei Schindeln
		WHO("Tove", Make(Tal, -1, -.30f, 454).shape({{S::Gewicht, .02f}, {S::Groesse, -.15f}, {S::Gesicht, -.10f}, {S::Wangen, .18f}, {S::NaseSpitze, .30f}, {S::NaseLaenge, -.12f}, {S::AugenGroesse, .18f}, {S::MundBreite, .12f}, {S::Oberlippe, .20f}, {S::Unterlippe, .18f}, {S::Mundwinkel, .22f}}).skin(0xe8b68a, 0xa87830, .55f, .75f).hair("locken", 0x8a5a24, 0xe0a850, 0xf8d488, .40f, 0, 0xe0b257).brow("natur").voice(0, .12f)), // Haar und Augen wie Honig
		WHO("Bruno", Make(Saum, 1, .30f, 461).shape({{S::Muskeln, .30f}, {S::Gewicht, .12f}, {S::Groesse, .28f}, {S::Nacken, .30f}, {S::Gesicht, .20f}, {S::Kopfbreite, .12f}, {S::NaseLaenge, .30f}, {S::NaseBreite, .22f}, {S::AugenGroesse, -.12f}, {S::AugenLage, -.10f}, {S::AugenWinkel, -.25f}, {S::BrauenLage, -.20f}, {S::Mundwinkel, .05f}}).skin(0xaa7450, 0x6a5a3a, .60f, .15f).hair("wuschel", 0x2a201a, 0x5a4a3a, 0x8a7a64, .25f, .20f).beard("zottel").brow("buschig").voice(3, -.38f)), // Bart und Haar in einem, stille Augen
		WHO("Lina", Make(Tal, -1, -.45f, 468).shape({{S::Gewicht, -.18f}, {S::Beine, .15f}, {S::Gesicht, -.05f}, {S::Stirn, .18f}, {S::Wangenknochen, .30f}, {S::NaseBreite, .30f}, {S::NaseLaenge, -.12f}, {S::AugenGroesse, .28f}, {S::AugenForm, .15f}, {S::Oberlippe, .35f}, {S::Unterlippe, .40f}, {S::Mundwinkel, .20f}}).skin(0x7a4a32, 0x4a2f20, .20f).hair("krause", 0x1a1412, 0x3a2a22, 0x6a4a34, .20f, 0, 0xe0b257).brow("schmal").voice(1, .08f)), // Haarwolke, in der drei Stifte stecken koennten
		WHO("Matteo", Make(Tal, 1, -.10f, 475).shape({{S::Gewicht, -.08f}, {S::Muskeln, .12f}, {S::Gesicht, .15f}, {S::KinnVor, .15f}, {S::Wangenknochen, .20f}, {S::NaseLaenge, .35f}, {S::NaseHoecker, .28f}, {S::AugenGroesse, .10f}, {S::MundBreite, .32f}, {S::Unterlippe, .20f}, {S::Mundwinkel, .40f}}).skin(0xc89468, 0x4a3420, .40f).hair("kinnlang", 0x17120f, 0x3a2c24, 0x5a4436, .15f).beard("schnauz").brow("natur").voice(0, -.02f))}; // Schnauz mit Schwung
	return p;
}
#undef WHO
} // namespace

// Wer oben keine Zeile hat (die Leute der acht Weiler): aus Beruf, Alter, Bart, Farben und Gegend abgeleitet, immer gleich
static bool ladyOf(const FolkDef& d) { // Beruf auf -in oder langer Rock
	if (const Zuzug* z = zuzug(d.name); d.beard && !(z && z->volk == Volk::Zwerge)) return false; if (d.skirt == 1) return true; const char* w = d.job; for (const char* c = d.job;; ++c) if (!*c || *c == ' ' || *c == ',') { if (c - w > 4 && *w >= 'A' && *w <= 'Z' && c[-1] == 'n' && c[-2] == 'i') return true; if (!*c) return false; w = c + 1; }
}
static HeroLook byName(const FolkDef& d, int i) {
	const uint32_t seed = (wearCode(d.name) ^ uint32_t(i + 1) * 2654435761u) | 1; const bool sky = d.village >= 0 && villages()[size_t(d.village)].realm == Realm::Sky, deep = d.village >= 0 && villages()[size_t(d.village)].realm == Realm::Deep, lady = ladyOf(d), kid = d.age > 0 ? d.age < 14 : d.height < .85f; const Zuzug* zu = zuzug(d.name); const int folk = zu ? int(zu->volk) : sky ? 1 : deep ? 2 : (seed >> 5) % 5 < 2 ? 3 : 0;
	HeroLook l = heroDice(seed, folk, lady ? -1.f : 1.f); l.body[S::Groesse] = kid ? 0 : clampf((d.height - (lady ? .97f : 1.03f)) * 7.f, -.8f, .8f);
	for (const ShapeDef& q : shapeDefs()) if (q.group > 0 && q.group < 6 && q.id != S::OhrSpitze) l.body[q.id] = clampf(l.body[q.id] * 1.45f, -.8f, .8f); // im Dorf duerfen Zuege eigenwilliger sein als beim Zufall fuer Spielende
	if (d.age > 0) l.body[S::Alter] = sat(float(d.age - 24) / 58.f); if (d.wear.skin) { l.body.skin = hex(d.wear.skin); l.body.lip = lipFor(l.body.skin, folk); }
	if (d.wear.hair) { l.hairC.root = hex(d.wear.hair) * .55f; l.hairC.root.a = 1; l.hairC.tip = hex(d.wear.hair); l.hairC.streak = mix(l.hairC.tip, hex(0xf0e2c4), .3f); l.hairC.streak.a = .2f; l.hairC.grey = 0; } // die Farbe im Dorf ist schon ergraut
	static const char* const lost[2][6][3] = {{{"wuschel", "scheitel", "undercut"}, {"knoten", "halb", "undercut"}, {"kurz", "scheitel", "stoppeln"}, {"zopf", "halb", "kinnlang"}, {"wuschel", "locken", "krause"}, {"dreads", "reihen", "wuschel"}}, {{"kinnlang", "kurz", "wuschel"}, {"knoten", "kranz", "knoten"}, {"kinnlang", "wuschel", "kurz"}, {"zopf", "pony", "halb"}, {"locken", "wuschel", "krause"}, {"zoepfe", "kranz", "zoepfe"}}};
	l.hair = lost[lady][d.hair % 6][(seed >> 11) % 3]; if (!d.beard) l.beard = "ohne"; else if (l.beard == "ohne" || l.beard == "stoppeln") { static const char* const b[] = {"kurz", "lang", "schnauz", "backen", "geflochten", "kinnbart"}; l.beard = b[(seed >> 17) % 6]; } if (d.age > 62 && !lady && (seed >> 9) % 3 == 0) l.hair = "stoppeln";
	if (zu) { l.hair = zu->haar; if (*zu->bart) l.beard = zu->bart; dressIn(l, zu->tracht); } // Zugezogene haben Frisur, Bart und Kleid ihres Volks
	if (d.wear.coat) { l[Dye::Stoff] = hex(d.wear.coat); l[Dye::Zweit] = hex(d.wear.shirt); l[Dye::Leder] = hex(d.wear.boots); l[Dye::Schnur] = hex(d.wear.trim); } clampHero(l); if (kid) { l.body.kid = 1; l.beard = "ohne"; hairSkin(hairIndex(hairDefs(), l.hair), 0, hairIndex(browDefs(), l.brow), l.hairC, l.body); } return l;
}
HeroLook folkHero(int style) {
	if (style >= kMirrorStyle && style < kMirrorStyle + int(mirrorFolk().size())) return mirrorHero(style);
	if (style == kTurmWache) return turmWacheHero();
	if (style >= kFernLeute && style < kFernLeute + kFernlande) return fernHero(style - kFernLeute);
	if (style < kFolkStyle) return elder(style);
	const size_t i = size_t(style - kFolkStyle); const auto& F = folkDefs(); if (i < people().size() && i < F.size() && !std::strcmp(people()[i].name, F[i].name)) return people()[i].look();
	if (i >= F.size()) return heroDice(uint32_t(style) * 2654435761u); return byName(F[i], int(i));
}
std::vector<Wearing> folkWear(int style) {
	const auto& F = folkDefs(); const size_t i = size_t(style - kFolkStyle); if (style < kFolkStyle || i >= F.size() || F[i].village < 0) return npcWear(style);
	if (zuzug(F[i].name)) return folkHero(style).dressed();
	const VillageDef& v = villages()[size_t(F[i].village)]; const int land = v.realm == Realm::Valley && v.far ? regionAt({v.c.x, v.c.y, 40}) : 0; if (land < 1 || land >= int(kLands)) return npcWear(style);
	return regionWear(land - 1, ladyOf(F[i]) ? 0 : 1, wearCode(F[i].name) | 1);
}
} // namespace aether
