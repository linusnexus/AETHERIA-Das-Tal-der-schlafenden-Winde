// Zufall, der gut aussieht: Typen statt Wuerfel. Gesichter und Koerper mischen sich aus Vorbildern, Farben kommen als Familie, Kleider als Garnitur.
// Von einem Dutzend Vorschlaegen gewinnt der, bei dem Haut, Haar und Stoff sich voneinander abheben (heroScore).
#include "Aether/Hero.h"
#include "Aether/Mesh.h"
#include <cstring>

namespace aether {
namespace {
using S = Shape8;
struct Lab { float L, a, b; float C() const { return std::sqrt(a * a + b * b); } };
Lab lab(Col c) { // OKLab: Abstaende wie fuer das Auge
	const float l = std::cbrt(std::max(0.f, .4122214708f * c.r + .5363325363f * c.g + .0514459929f * c.b)), m = std::cbrt(std::max(0.f, .2119034982f * c.r + .6806995451f * c.g + .1073969566f * c.b)), s = std::cbrt(std::max(0.f, .0883024619f * c.r + .2817188376f * c.g + .6299787005f * c.b));
	return {.2104542553f * l + .7936177850f * m - .0040720468f * s, 1.9779984951f * l - 2.4285922050f * m + .4505937099f * s, .0259040371f * l + .7827717662f * m - .8086757660f * s};
}
float gap(const Lab& p, const Lab& q) { return std::sqrt(sqr(p.L - q.L) + sqr(p.a - q.a) + sqr(p.b - q.b)); }
constexpr size_t kAlteBaerte = 9; // so viele gab es vor den neuen Voelkern: aus ihnen wuerfeln Tal, Himmel, Tiefe und Saum weiter
struct Dice : Rng { explicit Dice(uint32_t seed) : Rng(seed) { for (int i = 0; i < 6; ++i) next(); } bool chance(float p) { return f() < p; } };
template <class T> const T& pick(Dice& r, const std::vector<T>& v) { return v[size_t(r.next()) % v.size()]; }

struct Type { float sex; /* 0 beide */ std::vector<std::pair<S, float>> k; };
const std::vector<Type>& faces() { // Gesichter, die man zu kennen glaubt. Zwei davon werden gemischt
	static const std::vector<Type> t{
		{0, {{S::Gesicht, -.35f}, {S::Wangen, .40f}, {S::Kinn, -.15f}, {S::NaseLaenge, -.25f}, {S::NaseSpitze, .35f}, {S::AugenGroesse, .25f}, {S::AugenForm, .25f}, {S::MundBreite, .10f}, {S::Mundwinkel, .30f}}},                                                                     // rund und freundlich
		{0, {{S::Gesicht, .35f}, {S::Kopfbreite, -.20f}, {S::Wangen, -.35f}, {S::Wangenknochen, .50f}, {S::KinnLaenge, .20f}, {S::NaseLaenge, .30f}, {S::NaseBreite, -.20f}, {S::AugenForm, -.20f}, {S::AugenWinkel, .20f}, {S::Mundwinkel, .05f}}},                                 // schmal, hohe Wangen
		{1, {{S::Gesicht, .45f}, {S::Kiefer, .50f}, {S::Kinn, .35f}, {S::KinnVor, .20f}, {S::BrauenWulst, .35f}, {S::NaseBreite, .20f}, {S::NaseHoecker, .25f}, {S::AugenGroesse, -.12f}, {S::MundBreite, .15f}}},                                                                // kantig
		{-1, {{S::Gesicht, .25f}, {S::Kiefer, .22f}, {S::Wangenknochen, .35f}, {S::NaseLaenge, .12f}, {S::NaseHoecker, .12f}, {S::AugenWinkel, .12f}, {S::Unterlippe, .22f}, {S::Oberlippe, .12f}, {S::MundBreite, .18f}}},                                                      // klare Linien
		{0, {{S::NaseLaenge, .42f}, {S::NaseHoecker, .40f}, {S::NaseSpitze, -.15f}, {S::KinnLaenge, .12f}, {S::MundBreite, .28f}, {S::Mundwinkel, .22f}, {S::AugenGroesse, .08f}, {S::BrauenLage, .12f}}},                                                                       // Adlernase, Schalk
		{0, {{S::AugenGroesse, .32f}, {S::AugenAbstand, .15f}, {S::NaseLaenge, -.22f}, {S::NaseSpitze, .28f}, {S::KinnLaenge, -.15f}, {S::Kinn, -.22f}, {S::MundBreite, -.05f}, {S::Oberlippe, .18f}, {S::Unterlippe, .22f}}},                                                  // Fuchsgesicht
		{0, {{S::NaseBreite, .35f}, {S::NasenFluegel, .22f}, {S::Oberlippe, .32f}, {S::Unterlippe, .38f}, {S::Wangenknochen, .32f}, {S::AugenForm, .08f}, {S::MundBreite, .22f}, {S::Mundwinkel, .12f}}},                                                                       // volle Lippen, breite Nase
		{0, {{S::Stirn, .25f}, {S::AugenWinkel, -.22f}, {S::AugenForm, -.08f}, {S::Wangen, .05f}, {S::NaseLaenge, .15f}, {S::Unterlippe, .15f}, {S::Mundwinkel, .10f}, {S::BrauenLage, .18f}}},                                                                                // sanft, hohe Stirn
		{1, {{S::Gesicht, .15f}, {S::OhrAbstand, .35f}, {S::OhrGroesse, .25f}, {S::NaseLaenge, .25f}, {S::Hals, .20f}, {S::MundBreite, .35f}, {S::Mundwinkel, .38f}, {S::Wangen, -.22f}}},                                                                                    // Schlaks mit Segelohren
		{-1, {{S::Gesicht, -.10f}, {S::Wangenknochen, .42f}, {S::AugenWinkel, .32f}, {S::AugenForm, -.12f}, {S::Brauen, .28f}, {S::NaseLaenge, -.08f}, {S::Oberlippe, .20f}, {S::Unterlippe, .18f}, {S::KinnVor, .10f}}}};                                                        // Katzenaugen
	return t;
}
const std::vector<Type>& builds() {
	static const std::vector<Type> t{
		{0, {{S::Muskeln, .12f}, {S::Gewicht, -.22f}, {S::Beine, .15f}}},                                                                                    // drahtig
		{0, {{S::Muskeln, .48f}, {S::Gewicht, .10f}, {S::Schultern, .38f}, {S::Nacken, .25f}, {S::Groesse, .15f}}},                                          // kraeftig
		{0, {{S::Gewicht, .52f}, {S::Bauch, .35f}, {S::Wangen, .35f}, {S::Huefte, .22f}}},                                                                   // rund
		{0, {{S::Groesse, .42f}, {S::Gewicht, -.35f}, {S::Arme, .20f}, {S::Beine, .28f}, {S::Hals, .20f}}},                                                  // lang
		{0, {{S::Groesse, -.45f}, {S::Muskeln, .28f}, {S::Gewicht, .15f}, {S::Schultern, .15f}}},                                                            // gedrungen
		{0, {{S::Muskeln, .05f}, {S::Gewicht, .05f}}}, {0, {{S::Muskeln, .22f}, {S::Schultern, .15f}, {S::Taille, -.12f}, {S::Beine, .10f}}}};                // Mitte, sportlich
	return t;
}
bool fits(const Type& t, float sex) { return t.sex == 0 || t.sex * sex > 0; }
const Type& pickType(Dice& r, const std::vector<Type>& v, float sex) { for (int i = 0; i < 24; ++i) if (const Type& t = pick(r, v); fits(t, sex)) return t; return v[0]; }

// Garnituren: Kleider, die zusammen getragen werden. Zahl nach dem Punkt: Mischung der Farben, danach Spielart
struct Outfit { const char* wear; uint8_t folk; float w; };
const std::vector<Outfit>& outfits() {
	static const std::vector<Outfit> o{
		{"hemd=hemd jacke=fliegerjacke beine=hose schuhe=windsohlen haende=handschuhe guertel=guertel tasche=tasche schal=schal", 15, 1.6f},
		{"hemd=hemd jacke=weste.1 beine=hose schuhe=stiefel guertel=guertel tasche=tasche.2", 15, 1.2f},
		{"hemd=bluse jacke=wams beine=pluderhose.1 schuhe=stiefel guertel=schaerpe.2", 13, 1},
		{"hemd=pullover jacke= beine=hose.1 schuhe=bergstiefel guertel=guertel haende=fingerlinge schal=schal.1", 11, 1},
		{"hemd=pullover.1 jacke=fischerjacke beine=hose.1 schuhe=stiefel guertel= schal=schal.3", 9, 1},
		{"hemd=hemd.2 jacke=mantel beine=hose.1 schuhe=stiefel guertel=guertel tasche=tasche", 15, 1.1f},
		{"hemd=hemd jacke=koller.2 beine=hose.1 schuhe=bergstiefel haende=armriemen guertel=guertel.breit umhang=umhang.kurz.3", 13, 1},
		{"hemd=hemd jacke=robe beine=hose.2 schuhe=sandalen guertel=schaerpe umhang=schulterumhang.1", 6, 1.1f},
		{"hemd=bluse jacke=weste beine=rock.lang schuhe=stiefel guertel=guertel schal=schal", 11, .9f},
		{"hemd=kittel jacke= beine=rock.kurz.1 schuhe=wickelschuhe guertel=guertel tasche=tasche", 15, .8f},
		{"hemd=kittel.1 jacke= beine=pluderhose schuhe=wickelschuhe guertel=schaerpe.2 kopf=stirnband", 15, .8f},
		{"hemd=bluse.1 jacke=wams.1 beine=hose schuhe=wickelschuhe haende=handschuhe.1 guertel=guertel.1", 4, 1.4f},
		{"hemd=pullover jacke=weste.2 beine=hose.1 schuhe=fellstiefel umhang=pelzkragen.3 guertel=guertel.breit kopf=wollmuetze", 8, 1.2f},
		{"hemd=hemd jacke=mantel.1 beine=hose schuhe=stiefel guertel=guertel umhang=umhang.lang.1", 6, .7f},
		// 16 Elfen, 32 Orks, 64 Zwerge: zwei eigene Garnituren je Volk, dazu Alltag
		{"hemd=rankenhemd jacke=blattwams beine=hose.1 schuhe=spitzstiefel haende=armriemen guertel= umhang=laubumhang schmuck=ohrranken.1", 16, 2}, {"hemd=rankenhemd jacke=mondmantel beine=hose schuhe=spitzstiefel.1 guertel=schaerpe schmuck=stirnreif.1", 16, 2}, {"hemd=rankenhemd.1 jacke=blattwams.1 beine=hose schuhe=wickelschuhe tasche=tasche schmuck=ohrranken.1", 16, 1}, {"hemd=rankenhemd.2 jacke= beine=rock.lang schuhe=sandalen guertel=schaerpe umhang=schulterumhang.1 schmuck=stirnreif", 16, .8f},
		{"hemd=brustwickel jacke=hornkoller.2 beine=riemenrock.1 schuhe=fellstiefel haende=armriemen guertel=guertel.breit schal=zahnkette schmuck=nasenring.2", 32, 2}, {"hemd=brustwickel.2 jacke= beine=riemenrock.1 schuhe=bergstiefel haende=armriemen guertel=guertel.breit umhang=schulterfell.2 schal=zahnkette schmuck=nasenring.2", 32, 2}, {"hemd=kittel.1 jacke=hornkoller.2 beine=pluderhose.1 schuhe=bergstiefel guertel=guertel.breit schmuck=nasenring", 32, 1}, {"hemd=hemd.2 jacke=weste.2.2 beine=riemenrock.1 schuhe=sandalen haende=armriemen guertel=schaerpe schal=zahnkette", 32, .8f},
		{"hemd=hemd.2 jacke=schuppenwams.2 beine=hose.1 schuhe=eisenstiefel haende=armriemen guertel=runengurt.3 schmuck=ohrringe", 64, 2}, {"hemd=pullover.1 jacke=bergmantel beine=hose.1 schuhe=eisenstiefel haende=handschuhe guertel=runengurt.3", 64, 2}, {"hemd=pullover jacke=schuppenwams.2 beine=hose.1 schuhe=eisenstiefel haende=handschuhe guertel=runengurt.3 kopf=grubenkappe tasche=tasche", 64, 1}, {"hemd=bluse jacke=bergmantel.1 beine=rock.lang.1 schuhe=bergstiefel guertel=guertel.breit schmuck=ohrringe.1.0", 64, .8f}};
	return o;
}
template <class T> const T& weighted(Dice& r, const std::vector<T>& v, int folk) { float sum = 0; for (const T& q : v) if (q.folk >> folk & 1) sum += q.w; float at = r.f() * sum; for (const T& q : v) if (q.folk >> folk & 1) { at -= q.w; if (at <= 0) return q; } return v[0]; }

void diceBody(HeroLook& l, Dice& r) { // nur unterhalb des Halses
	const float sex = l.body[S::Geschlecht]; for (const ShapeDef& d : shapeDefs()) if (d.group == 0 && d.id != S::Geschlecht && d.id != S::Alter) l.body[d.id] = 0; const Type &a = pickType(r, builds(), sex), &b = pickType(r, builds(), sex); const float w = r.range(.55f, 1.f);
	for (const auto& [s, v] : a.k) l.body[s] = clampf(v * w * r.range(.8f, 1.2f), -1, 1); for (const auto& [s, v] : b.k) l.body[s] = clampf(l.body[s] + v * (1 - w) * r.range(.6f, 1.2f), -1, 1); for (S s : {S::Haende, S::Fuesse, S::Kopf, S::Hals, S::Schultern, S::Huefte}) l.body[s] = clampf(l.body[s] + r.range(-.12f, .12f), -1, 1);
}
void diceFace(HeroLook& l, Dice& r) {
	const float sex = l.body[S::Geschlecht], age = l.body[S::Alter]; for (const ShapeDef& d : shapeDefs()) if (d.group != 0) l.body[d.id] = 0; const Type &a = pickType(r, faces(), sex), &b = pickType(r, faces(), sex); const float w = r.range(.5f, 1.f);
	for (const auto& [s, v] : a.k) l.body[s] = v * w * r.range(.85f, 1.15f); for (const auto& [s, v] : b.k) l.body[s] = clampf(l.body[s] + v * (1 - w) * r.range(.7f, 1.1f), -1, 1); for (const ShapeDef& d : shapeDefs()) if (d.group != 0 && d.id != S::Unterkiefer) l.body[d.id] = clampf(l.body[d.id] + r.range(-.08f, .08f), -1, 1); // der Unterkiefer kam spaeter dazu und wuerfelt hinten: so bleibt jeder alte Wurf, wie er war
	l.body.freckle = r.chance(.35f) ? r.range(.25f, .9f) : 0; l.body.blush = r.range(.2f, .75f); l.body.scar = r.chance(.16f + .10f * sat(age)) ? r.range(.5f, .9f) : 0; l.body.scarKind = uint8_t(r.next() % 3); const bool marks = l.body.folk == uint8_t(Volk::Himmelsgeborene) || l.body.folk == uint8_t(Volk::Tiefenvolk); l.body.paint = r.chance(marks ? .6f : .10f) ? r.range(.45f, .9f) : 0; l.body.paintKind = uint8_t(r.next() % 4);
	l.brow = r.chance(.45f) ? "natur" : sex < 0 ? (r.chance(.6f) ? "schmal" : "steil") : r.chance(.5f) ? "buschig" : "gerade"; if (r.chance(.07f)) l.brow = "kerbe"; l.body.seed = r.next() & 0xffff;
	if (l.body.folk < kAlteVoelker) return; const Volk v = Volk(l.body.folk); l.body[S::Unterkiefer] = r.range(-.35f, .35f); if (v == Volk::Elfen) { l.body[S::OhrSpitze] = r.range(-.5f, .6f); l.body.scar *= r.chance(.5f) ? 1.f : 0.f; } if (v == Volk::Orks) { l.body.scar = r.chance(.6f) ? r.range(.5f, 1.f) : 0; l.body[S::Unterkiefer] = r.range(-.4f, .8f); } // bei Orks waechst mit ihm der Hauer
	static const uint8_t zeichen[3][3] = {{4, 1, 3}, {5, 2, 3}, {6, 0, 3}}; l.body.paint = r.chance(v == Volk::Orks ? .6f : .4f) ? r.range(.5f, 1.f) : 0; l.body.paintKind = zeichen[size_t(v) - kAlteVoelker][r.next() % 3]; if (l.body.scar > 0) l.body.scarKind = uint8_t(r.next() % kScarKinds);
}
void diceSkin(HeroLook& l, Dice& r) {
	const VolkDef& v = volkDef(l.body.folk); if (!v.skin.empty()) { const size_t k = size_t(r.next()) % v.skin.size(); l.body.skin = v.skin[k]; if (k < v.lip.size()) l.body.lip = v.lip[k]; } if (!v.eye.empty()) l.body.eye = pick(r, v.eye); if (!v.paint.empty()) l.body.paintC = pick(r, v.paint);
}
void diceHair(HeroLook& l, Dice& r, bool form, bool tint) {
	const int folk = l.body.folk; const bool neu = folk >= kAlteVoelker; const float sex = l.body[S::Geschlecht], age = l.body[S::Alter];
	if (form) {
		const auto& H = hairDefs(); std::vector<float> w; float sum = 0; for (const HairDef& h : H) { float k = h.folk >> folk & 1 ? 1.f : 0.f; if (!std::strcmp(h.id, "kapuze")) k = 0; if (h.len == 0) k *= sex > 0 ? .5f + .6f * sat(age) : .10f; if (h.len == 3) k *= sex > 0 ? .55f : 1.2f; if (h.len == 1) k *= sex > 0 ? 1.2f : .7f; w.push_back(k); sum += k; } float at = r.f() * sum; for (size_t i = 0; i < H.size(); ++i) { at -= w[i]; if (at <= 0 && w[i] > 0) { l.hair = H[i].id; break; } }
		l.beard = "ohne"; if (neu) { const float wie = folk == int(Volk::Zwerge) ? (sex > .15f ? .95f : .45f) : folk == int(Volk::Orks) ? (sex > .15f ? .6f : 0.f) : sex > .15f ? .15f : 0.f; std::vector<const char*> B; for (const HairDef& b : beardDefs()) if (b.folk >> folk & 1 && b.len > 0) B.push_back(b.id); if (r.chance(wie) && !B.empty()) l.beard = pick(r, B); } // Zwerginnen tragen Bart, wenn sie wollen
		else if (sex > .15f && r.chance(.45f + .25f * sat(age))) { const auto& B = beardDefs(); for (int i = 0; i < 16; ++i) { const HairDef& b = B[size_t(r.next()) % kAlteBaerte]; if ((b.folk >> folk & 1) && b.len > 0) { l.beard = b.id; break; } } } else if (sex > .15f && r.chance(.3f)) l.beard = "stoppeln";
	}
	if (tint) { std::vector<const HairTone*> t; for (const HairTone& q : hairTones()) if (q.folk >> folk & 1) t.push_back(&q); const Col band = l.hairC.band; if (!t.empty()) l.hairC = t[size_t(r.next()) % t.size()]->c; l.hairC.band = band; l.hairC.grey = age > .25f ? sat((age - .25f) * 1.2f + r.range(-.2f, .3f)) : 0; }
}
void diceColors(HeroLook& l, Dice& r) { const DyeFamily& f = pick(r, dyeFamilies()); for (size_t i = 0; i < size_t(Dye::Count); ++i) l.dye[i] = f.dye[i]; l.hairC.band = l[Dye::Schnur]; }
void diceWear(HeroLook& l, Dice& r) { dressIn(l, weighted(r, outfits(), l.body.folk).wear); static const Motif m[] = {Motif::None, Motif::Waves, Motif::Swallows, Motif::Peaks, Motif::Bells, Motif::Stripes, Motif::Check, Motif::Herring}; l.motif = r.chance(.45f) ? Motif::Count : m[r.next() % 8]; }
void diceVoice(HeroLook& l, Dice& r) { const float sex = l.body[S::Geschlecht]; l.voice = uint8_t(sex > .2f ? (r.chance(.5f) ? 3 : r.chance(.5f) ? 2 : 0) : r.chance(.5f) ? 1 : r.chance(.4f) ? 2 : 0); l.pitch = r.range(-.25f, .25f); }
} // namespace

const std::vector<DyeFamily>& dyeFamilies() {
	static const std::vector<DyeFamily> f = [] { std::vector<DyeFamily> v; auto add = [&](const char* id, const char* n, uint32_t a, uint32_t b, uint32_t c, uint32_t d) { v.push_back({id, n, {hex(a), hex(b), hex(c), hex(d)}}); };
		add("wind", "Windleinen", 0x5c7d76, 0xf1e6cf, 0xc8402c, 0x6b4a33); add("laerche", "Herbstlärche", 0xa8823c, 0xf0e4c6, 0x3f6f5a, 0x5a4030); add("bergsee", "Bergsee", 0x3f6078, 0xe8e6da, 0xd8a03c, 0x64462f); add("moos", "Moos und Rinde", 0x5f6b40, 0xe4dcc0, 0xc8402c, 0x54402e);
		add("beere", "Heidelbeere", 0x524769, 0xe6dacc, 0xd9ab4a, 0x46353a); add("ziegel", "Alte Ziegel", 0x96664c, 0xefe2c8, 0x3f8a86, 0x573c2e); add("asche", "Kalte Asche", 0x5d6064, 0xdcd6c8, 0xc8402c, 0x3c3330); add("schneehuhn", "Schneehuhn", 0xdcd7c8, 0x66787f, 0x2f7a94, 0x86684a);
		add("enzian", "Enzian", 0x375483, 0xe2e6e8, 0xe8c35a, 0x4e3c2e); add("wacholder", "Wacholder", 0x3e594f, 0xdad0b0, 0xb49ad6, 0x5a4434); add("rose", "Alpenrose", 0x8a5964, 0xf2e4d6, 0x5f8f74, 0x583a34); add("nacht", "Nachtwache", 0x2d3553, 0xa2adc8, 0xe0b257, 0x2f2830);
		add("honig", "Honigwabe", 0xc29049, 0xf4e8cc, 0x3f6078, 0x684628); add("kreide", "Kreide und Kohle", 0x37373d, 0xf0eadc, 0xd8a24a, 0x322a26); add("flechte", "Flechte", 0x93a083, 0x4d4a45, 0xc8402c, 0x665240); add("nebel", "Nebelwald", 0x6d8488, 0x34424a, 0xe6d8b0, 0x4a4038); return v; }();
	return f;
}
float heroScore(const HeroLook& l) {
	const Lab skin = lab(l.body.skin), hair = lab(mix(l.hairC.root, l.hairC.tip, .5f)), a = lab(l[Dye::Stoff]), b = lab(l[Dye::Zweit]), c = lab(l[Dye::Schnur]), e = lab(l[Dye::Leder]); auto over = [](float v, float want) { return sat(v / want); };
	float s = 1; if (l.hair != "kahl") s *= mix(.55f, 1.f, over(gap(skin, hair), .13f)); s *= mix(.50f, 1.f, over(gap(skin, a), .12f)); s *= mix(.70f, 1.f, over(gap(skin, b), .07f)); // nichts davon darf in der Haut verschwinden
	s *= mix(.60f, 1.f, over(std::fabs(a.L - b.L), .20f)); s *= mix(.70f, 1.f, over(gap(c, a), .14f)); s *= mix(.80f, 1.f, over(gap(a, e), .06f));                                  // Hell gegen Dunkel, Schnur als Akzent
	s *= 1 - .8f * sat((a.C() + b.C() + hair.C() - .30f) / .20f); if (l.body[Shape8::Alter] > .7f && l.hairC.grey < .3f) s *= .85f; return s;                                              // ein Klang statt drei
}
HeroLook heroDice(uint32_t seed, int folk, float sex) {
	HeroLook best; float top = -1; Dice r(seed * 2246822519u + 77u); const int f = folk >= 0 ? folk % int(Volk::Count) : int(r.next() % uint32_t(Volk::Count)); const float s = sex != 0 ? (sex < 0 ? -1.f : 1.f) : r.chance(.5f) ? -1.f : 1.f, g = s * r.range(.75f, 1.f), age = r.chance(.22f) ? r.range(.35f, .95f) : r.range(-.75f, .25f);
	HeroLook l; l.body = volkLook(f, s, r.next() & 0xffff); l.body.folk = uint8_t(f); l.body[S::Geschlecht] = g; l.body[S::Alter] = age; diceBody(l, r); diceFace(l, r); diceHair(l, r, true, true); diceWear(l, r); diceVoice(l, r);
	for (int i = 0; i < 14 && top < .97f; ++i) { diceSkin(l, r); diceHair(l, r, false, true); diceColors(l, r); if (const float k = heroScore(l); k > top) { top = k; best = l; } } clampHero(best); return best;
}
void dicePart(HeroLook& l, HeroPart p, uint32_t seed) {
	Dice r(seed * 3266489917u + 5u); const HeroLook was = l; float top = -1; HeroLook best = l;
	switch (p) {
	case HeroPart::Volk: { const HeroLook n = heroDice(seed, -1, l.body[S::Geschlecht]); const BodyLook b = l.body; l.body = n.body; for (const ShapeDef& d : shapeDefs()) if (d.id != S::OhrSpitze) l.body[d.id] = b[d.id]; l.hairC = n.hairC; break; }
	case HeroPart::Koerper: diceBody(l, r); for (const ShapeDef& d : shapeDefs()) if (d.group) l.body[d.id] = was.body[d.id]; break;
	case HeroPart::Gesicht: diceFace(l, r); for (const ShapeDef& d : shapeDefs()) if (!d.group) l.body[d.id] = was.body[d.id]; break;
	case HeroPart::Haar: diceHair(l, r, true, false); for (int i = 0; i < 10; ++i) { diceHair(l, r, false, true); if (const float k = heroScore(l); k > top) { top = k; best = l; } } l = best; break;
	case HeroPart::Farbe: for (int i = 0; i < 12; ++i) { diceSkin(l, r); diceHair(l, r, false, true); diceColors(l, r); if (const float k = heroScore(l); k > top) { top = k; best = l; } } l = best; break;
	case HeroPart::Kleidung: diceWear(l, r); for (int i = 0; i < 10; ++i) { diceColors(l, r); if (const float k = heroScore(l); k > top) { top = k; best = l; } } l = best; break;
	default: break;
	}
	if (p != HeroPart::Volk && p != HeroPart::Farbe) { l.body.skin = was.body.skin; l.body.lip = was.body.lip; l.body.eye = was.body.eye; } clampHero(l);
}
std::string heroName(uint32_t seed, float sex, int folk) {
	if (folk >= kAlteVoelker) { // Elfen heissen nach dem, was am Waldrand waechst, Orks kurz und laut, Zwerge nach Arbeit und Metall
		static const char* v[3][2][12] = {{{"Eibe", "Linde", "Quendel", "Mistel", "Melisse", "Sorbe", "Esparse", "Weide", "Ginster", "Alraune", "Dolde", "Silge"}, {"Ahorn", "Wacholder", "Lorch", "Schlehdorn", "Hasel", "Bilsen", "Farn", "Ulm", "Sanddorn", "Erlwin", "Halmar", "Buchs"}},
			{{"Murga", "Hroda", "Rugga", "Dorbna", "Ombra", "Karga", "Trulda", "Wumma", "Gorrla", "Brogga", "Skuda", "Horka"}, {"Borgu", "Dromm", "Hurgo", "Wuldrak", "Tork", "Gnorm", "Skabbo", "Rumbald", "Knurz", "Ogmar", "Trugg", "Bulbek"}},
			{{"Zinna", "Nietha", "Kupfra", "Spatha", "Messa", "Bleika", "Schlacka", "Zangga", "Feila", "Barra", "Goldis", "Stolla"}, {"Bolz", "Keilo", "Nagel", "Stollbert", "Erzo", "Blasbalg", "Wismut", "Schachtel", "Kobold", "Rostnig", "Amboss", "Zunder"}}}; Dice r(seed * 374761393u + 9u); (void)r.f(); return v[size_t(std::min(folk, int(Volk::Count) - 1)) - kAlteVoelker][sex < 0 ? 0 : 1][r.next() % 12]; }

	static const char* f[] = {"Alva", "Annina", "Bigna", "Braida", "Dorina", "Elva", "Flurina", "Giada", "Hedi", "Iria", "Janna", "Kea", "Leta", "Madlaina", "Mena", "Orsolina", "Ria", "Severina", "Silvana", "Tinka", "Ulla", "Rosina", "Wanda", "Zita"};
	static const char* m[] = {"Andri", "Baltasar", "Corsin", "Duri", "Emil", "Gaudenz", "Gion", "Hannes", "Jachen", "Jonas", "Linard", "Men", "Nuot", "Otto", "Peider", "Ruben", "Sepp", "Silvan", "Thies", "Ueli", "Valentin", "Walo", "Xaver", "Zeno"};
	static const char* n[] = {"Luca", "Noa", "Robin", "Mika", "Sascha", "Sol", "Juno", "Kim"}; Dice r(seed * 374761393u + 9u); if (r.chance(.14f)) return n[r.next() % 8]; return sex < 0 ? f[r.next() % 24] : m[r.next() % 24];
}
} // namespace aether
