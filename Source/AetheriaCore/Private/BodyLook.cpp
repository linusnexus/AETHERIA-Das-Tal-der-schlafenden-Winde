// Menschenkoerper: Regler, Voelker, Zufall, und welche Form der Koerperdatei wie stark eingeht.
#include "BodyData.h"

namespace aether {
namespace {
using S8 = Shape8;
constexpr int kShapes = int(S8::Count);
// Name der Form in der Datei je Regler (dort mit + und - fuer die beiden Richtungen)
const char* const kFormName[kShapes] = {
	"geschlecht", "alter", "muskel", "gewicht", "Groesse", "Schultern", "Brust", "Taille", "Huefte", "Bauch", "Gesaess", "Arme", "Beine", "Haende", "Fuesse", "Hals", "Nacken", "Kopf",
	"Gesicht", "Kopfbreite", "Stirn", "Kiefer", "Kinn", "KinnLaenge", "KinnVor", "Wangen", "Wangenknochen",
	"NaseBreite", "NaseLaenge", "NaseTiefe", "NaseHoecker", "NaseSpitze", "NasenFluegel", "AugenGroesse", "AugenAbstand", "AugenWinkel", "AugenLage", "AugenForm",
	"Brauen", "BrauenLage", "BrauenWulst", "MundBreite", "MundLage", "Oberlippe", "Unterlippe", "Mundwinkel", "OhrGroesse", "OhrAbstand", "OhrSpitze", "ZuegeA", "ZuegeB", "Unterkiefer"};
struct Base { S8 s; float v; };
// Mitte jedes Volkes: darauf sitzen die Regler
const std::vector<Base> kFolkBase[size_t(Volk::Count)] = {
	{{S8::ZuegeA, .12f}, {S8::ZuegeB, .12f}},
	{{S8::Groesse, .55f}, {S8::Gewicht, -.45f}, {S8::Schultern, -.15f}, {S8::Arme, .35f}, {S8::Beine, .45f}, {S8::Hals, .55f}, {S8::Nacken, -.3f}, {S8::Kopfbreite, -.35f}, {S8::Wangenknochen, .5f}, {S8::Kinn, -.35f}, {S8::KinnLaenge, .1f}, {S8::Kiefer, -.45f},
	 {S8::AugenGroesse, .35f}, {S8::AugenWinkel, .6f}, {S8::NaseBreite, -.45f}, {S8::NaseLaenge, .15f}, {S8::Brauen, .35f}, {S8::OhrSpitze, 1.f}, {S8::Taille, -.3f}, {S8::ZuegeA, .25f}, {S8::Muskeln, -.1f}},
	{{S8::Groesse, -.75f}, {S8::Gewicht, .25f}, {S8::Muskeln, .35f}, {S8::Schultern, .3f}, {S8::Beine, -.5f}, {S8::Hals, -.6f}, {S8::Nacken, .4f}, {S8::Kopf, .6f}, {S8::Gesicht, -.2f}, {S8::Kopfbreite, .45f}, {S8::Stirn, .3f}, {S8::Kiefer, .35f}, {S8::Kinn, .3f}, {S8::Wangen, .2f},
	 {S8::NaseBreite, .35f}, {S8::NaseLaenge, -.3f}, {S8::NaseTiefe, -.3f}, {S8::AugenGroesse, 1.f}, {S8::AugenAbstand, .35f}, {S8::AugenForm, .3f}, {S8::BrauenWulst, .3f}, {S8::MundBreite, .25f}, {S8::OhrGroesse, -.2f}, {S8::OhrAbstand, .3f}, {S8::Haende, .4f}, {S8::Fuesse, .3f}},
	{{S8::Groesse, .15f}, {S8::Muskeln, .5f}, {S8::Gewicht, .3f}, {S8::Schultern, .55f}, {S8::Brust, .2f}, {S8::Nacken, .5f}, {S8::Hals, -.2f}, {S8::Kiefer, .45f}, {S8::Kinn, .35f}, {S8::NaseHoecker, .35f}, {S8::NaseBreite, .2f}, {S8::NaseTiefe, .2f}, {S8::BrauenWulst, .4f}, {S8::BrauenLage, -.3f}, {S8::Wangenknochen, .3f}, {S8::Haende, .35f}},
	{{S8::Groesse, .30f}, {S8::Gewicht, -.35f}, {S8::Muskeln, .05f}, {S8::Taille, -.25f}, {S8::Nacken, -.4f}, {S8::Kopfbreite, -.55f}, {S8::Kiefer, -.55f}, {S8::Kinn, -.35f}, {S8::Wangen, -.35f}, {S8::Wangenknochen, .75f}, {S8::NaseBreite, -.5f}, {S8::NasenFluegel, -.3f}, {S8::NaseLaenge, .1f},
	 {S8::Brauen, .5f}, {S8::BrauenWulst, -.4f}, {S8::AugenWinkel, .75f}, {S8::OhrSpitze, .9f}, {S8::ZuegeA, .3f}},
	{{S8::Groesse, .62f}, {S8::Muskeln, .75f}, {S8::Gewicht, .35f}, {S8::Schultern, .45f}, {S8::Nacken, .9f}, {S8::Kiefer, .9f}, {S8::Kinn, .7f}, {S8::Stirn, -.6f}, {S8::BrauenWulst, 1.1f}, {S8::BrauenLage, -.4f}, {S8::NaseBreite, 1.f}, {S8::NasenFluegel, .9f}, {S8::NaseTiefe, -.4f}, {S8::NaseSpitze, .5f},
	 {S8::AugenGroesse, -.5f}, {S8::MundBreite, .6f}, {S8::Unterlippe, .3f}, {S8::Wangenknochen, .5f}, {S8::OhrSpitze, .7f}},
	{{S8::Muskeln, .45f}, {S8::Gewicht, .45f}, {S8::Schultern, .3f}, {S8::Bauch, .25f}, {S8::Nacken, .6f}, {S8::Kiefer, .4f}, {S8::Wangen, .5f}, {S8::NaseBreite, .6f}, {S8::NaseLaenge, .2f}, {S8::NaseTiefe, .4f}, {S8::NaseHoecker, .2f}, {S8::BrauenWulst, .6f}, {S8::OhrGroesse, .5f}, {S8::Haende, .3f}}};
const float kFolkEar[size_t(Volk::Count)] = {0, 1, 0, 0, 0, 0, 0}; // langes Ohr aus der Koerperdatei
const char* const kFolkForm[size_t(Volk::Count)] = {nullptr, nullptr, nullptr, nullptr, "volk.elf", "volk.ork", "volk.zwerg"}; // gerechnete Gestalt, siehe BodyVolk.cpp

uint64_t mixKey(uint64_t h, uint64_t v) { h ^= v + 0x9e3779b97f4a7c15ull + (h << 6) + (h >> 2); return h * 0xff51afd7ed558ccdull; }
uint64_t q(float v, float step = 1 / 512.f) { return uint64_t(int64_t(std::lround(double(v) / double(step)))); }
uint64_t colKey(Col c) { return q(c.r, 1 / 1024.f) * 1315423911ull + q(c.g, 1 / 1024.f) * 2654435761ull + q(c.b, 1 / 1024.f) * 97ull + q(c.a, 1 / 64.f); }
float fin(float v, float lo, float hi, float other = 0) { return std::isfinite(v) ? clampf(v, lo, hi) : other; }
Col finCol(Col c, Col other) { return std::isfinite(c.r) && std::isfinite(c.g) && std::isfinite(c.b) ? Col{clampf(c.r, 0, 1), clampf(c.g, 0, 1), clampf(c.b, 0, 1), 1} : other; }
float gauss(Rng& r) { return (r.f() + r.f() + r.f() + r.f() - 2) * .866f; } // Streuung rund 1/2, nie ueber 1.75
Col pick(Rng& r, const std::vector<Col>& v, size_t* at = nullptr) { if (v.empty()) return {}; const size_t k = std::min(v.size() - 1, size_t(r.f() * float(v.size()))); if (at) *at = k; return v[k]; }
} // namespace

const std::vector<ShapeDef>& shapeDefs() {
	static const std::vector<ShapeDef> D = {
		{S8::Geschlecht, "geschlecht", "Gestalt", "weiblich", "männlich", 0, -1, 1}, {S8::Alter, "alter", "Alter", "jung", "alt", 0, 0, 1}, {S8::Muskeln, "muskeln", "Muskeln", "schmal", "kräftig", 0, -1, 1}, {S8::Gewicht, "gewicht", "Gewicht", "leicht", "schwer", 0, -1, 1},
		{S8::Groesse, "groesse", "Grösse", "klein", "gross", 0, -1, 1}, {S8::Schultern, "schultern", "Schultern", "schmal", "breit", 0, -1, 1}, {S8::Brust, "brust", "Brust", "flach", "voll", 0, -1, 1}, {S8::Taille, "taille", "Taille", "schmal", "breit", 0, -1, 1},
		{S8::Huefte, "huefte", "Hüfte", "schmal", "breit", 0, -1, 1}, {S8::Bauch, "bauch", "Bauch", "flach", "rund", 0, -1, 1}, {S8::Gesaess, "gesaess", "Gesäss", "flach", "rund", 0, -1, 1}, {S8::Arme, "arme", "Arme", "kurz", "lang", 0, -1, 1},
		{S8::Beine, "beine", "Beine", "kurz", "lang", 0, -1, 1}, {S8::Haende, "haende", "Hände", "klein", "gross", 0, -1, 1}, {S8::Fuesse, "fuesse", "Füsse", "klein", "gross", 0, -1, 1}, {S8::Hals, "hals", "Hals", "kurz", "lang", 0, -1, 1},
		{S8::Nacken, "nacken", "Nacken", "schlank", "kräftig", 0, -1, 1}, {S8::Kopf, "kopf", "Kopf", "klein", "gross", 1, -1, 1},
		{S8::Gesicht, "gesicht", "Gesichtsform", "rund", "kantig", 1, -1, 1}, {S8::Kopfbreite, "kopfbreite", "Kopfbreite", "schmal", "breit", 1, -1, 1}, {S8::Stirn, "stirn", "Stirn", "niedrig", "hoch", 1, -1, 1}, {S8::Kiefer, "kiefer", "Kiefer", "weich", "markant", 1, -1, 1},
		{S8::Kinn, "kinn", "Kinn", "schmal", "breit", 1, -1, 1}, {S8::KinnLaenge, "kinnlaenge", "Kinnlänge", "kurz", "lang", 1, -1, 1}, {S8::KinnVor, "kinnvor", "Kinnlage", "zurück", "vor", 1, -1, 1}, {S8::Wangen, "wangen", "Wangen", "schmal", "voll", 1, -1, 1},
		{S8::Wangenknochen, "wangenknochen", "Wangenknochen", "flach", "hoch", 1, -1, 1},
		{S8::NaseBreite, "nasebreite", "Nasenbreite", "schmal", "breit", 2, -1, 1}, {S8::NaseLaenge, "naselaenge", "Nasenlänge", "kurz", "lang", 2, -1, 1}, {S8::NaseTiefe, "nasetiefe", "Nasenhöhe", "flach", "vorspringend", 2, -1, 1},
		{S8::NaseHoecker, "nasehoecker", "Nasenrücken", "geschwungen", "Höcker", 2, -1, 1}, {S8::NaseSpitze, "nasespitze", "Nasenspitze", "gesenkt", "gehoben", 2, -1, 1}, {S8::NasenFluegel, "nasenfluegel", "Nasenflügel", "schmal", "breit", 2, -1, 1},
		{S8::AugenGroesse, "augengroesse", "Augengrösse", "klein", "gross", 3, -1, 1}, {S8::AugenAbstand, "augenabstand", "Augenabstand", "eng", "weit", 3, -1, 1}, {S8::AugenWinkel, "augenwinkel", "Augenwinkel", "fallend", "steigend", 3, -1, 1},
		{S8::AugenLage, "augenlage", "Augenhöhe", "tief", "hoch", 3, -1, 1}, {S8::AugenForm, "augenform", "Augenform", "schmal", "rund", 3, -1, 1}, {S8::Brauen, "brauen", "Brauenschwung", "fallend", "steigend", 3, -1, 1},
		{S8::BrauenLage, "brauenlage", "Brauenhöhe", "tief", "hoch", 3, -1, 1}, {S8::BrauenWulst, "brauenwulst", "Brauenbogen", "flach", "kräftig", 3, -1, 1},
		{S8::MundBreite, "mundbreite", "Mundbreite", "schmal", "breit", 4, -1, 1}, {S8::MundLage, "mundlage", "Mundhöhe", "tief", "hoch", 4, -1, 1}, {S8::Oberlippe, "oberlippe", "Oberlippe", "schmal", "voll", 4, -1, 1},
		{S8::Unterlippe, "unterlippe", "Unterlippe", "schmal", "voll", 4, -1, 1}, {S8::Mundwinkel, "mundwinkel", "Mundwinkel", "gesenkt", "gehoben", 4, -1, 1},
		{S8::OhrGroesse, "ohrgroesse", "Ohrgrösse", "klein", "gross", 5, -1, 1}, {S8::OhrAbstand, "ohrabstand", "Ohrstellung", "anliegend", "abstehend", 5, -1, 1}, {S8::OhrSpitze, "ohrspitze", "Ohrform", "rund", "spitz", 5, -1, 1},
		{S8::ZuegeA, "zuegea", "Züge der Hochtäler", "wenig", "viel", 1, -1, 1}, {S8::ZuegeB, "zuegeb", "Züge der Küsten", "wenig", "viel", 1, -1, 1},
		{S8::Unterkiefer, "unterkiefer", "Unterkiefer", "zurück", "vor", 1, -1, 1}};
	return D;
}
const VolkDef& volkDef(int folk) {
	static const VolkDef D[size_t(Volk::Count)] = {
		{"talleute", "Talleute", "Bauern, Handwerker und Hirten der Täler. Von jeder Gestalt und jeder Farbe der Erde.",
		 {hex(0xf0cbb0), hex(0xe0b295), hex(0xcfa083), hex(0xb78668), hex(0x986b4f), hex(0x78503a), hex(0x5a3a2a)}, {hex(0xc77a70), hex(0xb5665a), hex(0xa85a4e), hex(0x96503f), hex(0x834234), hex(0x6e3529), hex(0x55281f)},
		 {hex(0x4d7f86), hex(0x5a4028), hex(0x7a5a2c), hex(0x5f7a48), hex(0x6f8496), hex(0x3a2a1c)}, {hex(0x2f5d6b), hex(0xc79a3a), hex(0xe8e0d0), hex(0x2c3566), hex(0x2a2522), hex(0x4f6b3a)}},
		{"himmelsgeborene", "Himmelsgeborene", "Hochgewachsen und schmal, mit langen Ohren. Auf ihrer Haut schimmert eine feine Zeichnung, wenn der Wind dreht.",
		 {hex(0xf3dcd0), hex(0xecd2c6), hex(0xe2c8c2), hex(0xd6c0c4), hex(0xc9b0a6), hex(0xb89a8c)}, {hex(0xc98a8a), hex(0xbf7f80), hex(0xb47880), hex(0xa8707e), hex(0xa06a66), hex(0x8f5a54)},
		 {hex(0x7fa6d6), hex(0xa9b6c4), hex(0x8a7ac0), hex(0xc9a24a), hex(0x6fb0a8), hex(0x54688c)}, {hex(0xdfe8f0), hex(0x6f9ac8), hex(0xc9a24a), hex(0x3d4a7a), hex(0x8a7ac0), hex(0x2f5d6b)}},
		{"tiefenvolk", "Tiefenvolk", "Gedrungen und stark, mit grossen dunklen Augen für das Licht der Stollen. Ihre blaugraue Haut trägt Sprenkel, die im Dunkeln glimmen.",
		 {hex(0x7286a8), hex(0x62769c), hex(0x55688e), hex(0x495a7c), hex(0x3d4b68), hex(0x516e80)}, {hex(0x6f6a80), hex(0x625e75), hex(0x56546c), hex(0x4b4a60), hex(0x413f54), hex(0x55606c)},
		 {hex(0x2a221c), hex(0x4a3418), hex(0x1f3a40), hex(0x3a2f4a), hex(0x15171c), hex(0x5a4a20)}, {hex(0x7fd0c8), hex(0xe8e0d0), hex(0xc79a3a), hex(0x2c3566), hex(0x9ab0d8), hex(0x2a2522)}},
		{"saeumer", "Säumer", "Breit gebaute Lastenträger der Pässe. Sonne, Wind und Schnee haben ihre Haut gegerbt.",
		 {hex(0xd8ab8f), hex(0xc8997a), hex(0xb48363), hex(0x9b6b4e), hex(0x83563c), hex(0x6a4331)}, {hex(0xa9625a), hex(0x9d584c), hex(0x8f4e40), hex(0x7e4334), hex(0x6c382a), hex(0x592d22)},
		 {hex(0x4a3220), hex(0x6a4a22), hex(0x5c6a70), hex(0x33261a), hex(0x6f7a4a), hex(0x7a8a98)}, {hex(0xc79a3a), hex(0x2a2522), hex(0xe8e0d0), hex(0x2f5d6b), hex(0x6b4a2a), hex(0x4f6b3a)}},
		{"elfen", "Elfen", "Hoch, schlank und nie in Eile. Ihre Ohren hören einen Ast, bevor er bricht, und unter der Haut liegt ein Muster wie die Adern eines Blatts.",
		 {hex(0xecd6bd), hex(0xdcbf9c), hex(0xc6a27c), hex(0xa17c5a), hex(0x755743), hex(0x4f3c35), hex(0xcfcdbd)}, {hex(0xc08274), hex(0xb0705f), hex(0x9f6250), hex(0x87503f), hex(0x6a3d33), hex(0x512f2b), hex(0xa27d76)},
		 {hex(0x5aa356), hex(0xd89c34), hex(0xb9c8d2), hex(0x8668ba), hex(0x3a9c90), hex(0x9caa38)}, {hex(0x3f6b3a), hex(0xe6dcc0), hex(0xc9a24a), hex(0x2f5d6b), hex(0x5a3f6e), hex(0x2a2522)}},
		{"orks", "Orks", "Gross, laut und gastfreundlich. Wer mit ihnen lacht, isst mit. Wer mit ihnen ringt, isst später und langsamer.",
		 {hex(0x728a4e), hex(0x5d7644), hex(0x4a6040), hex(0x7f8a72), hex(0x71787a), hex(0x8f644a), hex(0x57524a)}, {hex(0x5e5f42), hex(0x51553a), hex(0x424a36), hex(0x67665a), hex(0x5c5c60), hex(0x733f33), hex(0x47403c)},
		 {hex(0xe0a22c), hex(0xb9c23a), hex(0xc8642a), hex(0xd8d2a4), hex(0x6a86a4), hex(0x7a4a22)}, {hex(0xe8e0d0), hex(0x2a2522), hex(0xc79a3a), hex(0x2f5d6b), hex(0x6b4a2a), hex(0x8f9a5a)}},
		{"zwerge", "Zwerge", "Klein, breit und auf nichts davon stolzer als auf den Bart. Was sie bauen, steht noch, wenn niemand mehr weiss, wofür.",
		 {hex(0xe0b59b), hex(0xcc9c80), hex(0xb58065), hex(0x96684f), hex(0x784e39), hex(0x583a2d), hex(0xa99a8e)}, {hex(0xb4655a), hex(0xa8584a), hex(0x984b3c), hex(0x823f32), hex(0x683329), hex(0x4e2820), hex(0x86645e)},
		 {hex(0x4674ac), hex(0x8494a2), hex(0x6f4420), hex(0x4a8256), hex(0xb8842c), hex(0x2c2826)}, {hex(0x2c3566), hex(0xc79a3a), hex(0x2a2522), hex(0xe8e0d0), hex(0x4f6b3a), hex(0x8a5a2c)}}};
	return D[size_t(std::clamp(folk, 0, int(Volk::Count) - 1))];
}
BodyLook volkLook(int folk, float sex, uint32_t seed) {
	folk = std::clamp(folk, 0, int(Volk::Count) - 1); const VolkDef& V = volkDef(folk); BodyLook l; l.folk = uint8_t(folk); l[S8::Geschlecht] = fin(sex, -1, 1); l.seed = seed ? seed : 1;
	const size_t tone = folk == int(Volk::Saeumer) ? 2 : 1; l.skin = V.skin[tone]; l.lip = V.lip[tone]; l.eye = V.eye[0]; l.paintC = V.paint[0];
	static const uint32_t hair[size_t(Volk::Count)] = {0x2b1d14, 0xcfc4b0, 0x15171c, 0x1a120d, 0x6b4224, 0x171310, 0x8a4320}; l.hair = hex(hair[folk]); l.blush = folk == int(Volk::Tiefenvolk) ? .15f : folk == int(Volk::Saeumer) ? .55f : folk == int(Volk::Elfen) ? .25f : folk == int(Volk::Orks) ? .12f : folk == int(Volk::Zwerge) ? .55f : .4f; return l;
}
BodyLook bodyDice(int folk, uint32_t seed) {
	folk = std::clamp(folk, 0, int(Volk::Count) - 1); const VolkDef& V = volkDef(folk); Rng r(seed * 7919u + uint32_t(folk) * 104729u + 17u); for (int k = 0; k < 4; ++k) r.next();
	BodyLook l = volkLook(folk, 0, seed); const bool man = r.f() < .5f; l[S8::Geschlecht] = (man ? 1.f : -1.f) * r.range(.72f, 1.f);
	const float age = r.f(); l[S8::Alter] = age * age * .9f; l[S8::Muskeln] = clampf(gauss(r) * .55f + (man ? .1f : -.05f), -1, 1); l[S8::Gewicht] = clampf(gauss(r) * .5f, -1, 1); l[S8::Groesse] = clampf(gauss(r) * .55f, -1, 1);
	for (int s = int(S8::Schultern); s <= int(S8::ZuegeB); ++s) l.k[s] = clampf(gauss(r) * (s < int(S8::Gesicht) ? .32f : .42f), -.9f, .9f);
	l[S8::Kopf] *= .5f; l[S8::Haende] *= .6f; l[S8::Fuesse] *= .6f; l[S8::ZuegeA] = clampf(gauss(r) * .5f, -.6f, 1); l[S8::ZuegeB] = clampf(gauss(r) * .5f, -.6f, 1); l[S8::AugenAbstand] *= .6f; l[S8::AugenLage] *= .5f; l[S8::MundLage] *= .5f; l[S8::OhrAbstand] *= .7f;
	size_t tone = 0; l.skin = pick(r, V.skin, &tone); l.lip = V.lip[std::min(tone, V.lip.size() - 1)]; const float warm = r.range(-.06f, .06f); l.skin.r = sat(l.skin.r * (1 + warm)); l.skin.b = sat(l.skin.b * (1 - warm)); l.eye = pick(r, V.eye); l.paintC = pick(r, V.paint);
	static const uint32_t hairs[size_t(Volk::Count)][5] = {{0x2b1d14, 0x4a2e1a, 0x8a5a2c, 0x16110d, 0xb08a4a}, {0xcfc4b0, 0xe8e2d6, 0x9aa2b0, 0xd8c08a, 0x6a6e80}, {0x15171c, 0x2a2f3a, 0x3a2a2a, 0x54606a, 0x1c2a2e}, {0x1a120d, 0x2e1c10, 0x4a2c16, 0x0f0c0a, 0x5c5046},
		{0x6b4224, 0xc9a25c, 0xb9bcc0, 0x1c1a22, 0x8e3f1e}, {0x171310, 0x2a211a, 0x4c4a46, 0x3a2416, 0x0e0d0f}, {0x8a4320, 0xb87a34, 0x4a2a16, 0x241812, 0x8c8478}};
	l.hair = hex(hairs[folk][std::min(4, int(r.f() * 5))]); if (l[S8::Alter] > .62f) l.hair = mix(l.hair, hex(0xb9b6ae), sat((l[S8::Alter] - .62f) * 3.2f));
	l.blush = clampf((folk == int(Volk::Tiefenvolk) ? .15f : .4f) + gauss(r) * .2f, 0, 1); l.freckle = r.f() < (folk == int(Volk::Talleute) ? .3f : .15f) ? r.range(.35f, 1.f) : 0; l.scar = r.f() < (folk == int(Volk::Saeumer) ? .3f : .1f) ? r.range(.5f, 1.f) : 0; l.scarKind = uint8_t(std::min(2, int(r.f() * 3)));
	l.paint = r.f() < (folk == int(Volk::Himmelsgeborene) || folk == int(Volk::Tiefenvolk) ? .35f : .15f) ? r.range(.6f, 1.f) : 0; l.paintKind = uint8_t(std::min(3, int(r.f() * 4)));
	l.crop = 1; l.stubble = man && r.f() < (folk == int(Volk::Saeumer) ? .7f : .35f) ? r.range(.3f, .9f) : 0; l.browInk = 1;
	if (folk >= kAlteVoelker) { // die eigenen Zeichen der neuen Voelker; ihre Wuerfe liegen hinter allen alten
		l[S8::Unterkiefer] = clampf(gauss(r) * .45f, -.9f, .9f); const int eigen = 4 + folk - kAlteVoelker; if (r.f() < .45f) { l.paint = r.range(.6f, 1.f); l.paintKind = uint8_t(r.f() < .7f ? eigen : int(r.f() * 3.99f)); }
		if (folk == int(Volk::Orks)) { if (r.f() < .55f) { l.scar = r.range(.6f, 1.f); l.scarKind = uint8_t(std::min(kScarKinds - 1, int(r.f() * float(kScarKinds)))); } l.freckle = 0; l.stubble *= .4f; } else if (folk == int(Volk::Elfen)) l.stubble = 0;
	}
	clampBody(l); return l;
}
void clampBody(BodyLook& l) {
	for (const ShapeDef& d : shapeDefs()) l[d.id] = fin(l[d.id], d.min, d.max); const BodyLook def; l.skin = finCol(l.skin, def.skin); l.lip = finCol(l.lip, def.lip); l.eye = finCol(l.eye, def.eye); l.paintC = finCol(l.paintC, def.paintC); l.hair = finCol(l.hair, def.hair);
	if (l.folk >= uint8_t(Volk::Count)) l.folk = 0; l.blush = fin(l.blush, 0, 1, def.blush); l.freckle = fin(l.freckle, 0, 1); l.scar = fin(l.scar, 0, 1); l.paint = fin(l.paint, 0, 1); if (l.scarKind >= kScarKinds) l.scarKind = 0; if (l.paintKind >= kPaintKinds) l.paintKind = 0;
	l.kid = fin(l.kid, 0, 1); l.browInk = fin(l.browInk, 0, 1, 1); l.crop = fin(l.crop, 0, 1); l.stubble = fin(l.stubble, 0, 1); if (!l.seed) l.seed = 1;
}
uint64_t bodyShapeKey(const BodyLook& l) { uint64_t h = 0x51ed270b0a1c9f3bull; for (float v : l.k) h = mixKey(h, q(v)); h = mixKey(h, q(l.kid)); return mixKey(h, uint64_t(l.folk) | (l.tuck ? 256u : 0u)); }
uint64_t BodyLook::key() const {
	uint64_t h = bodyShapeKey(*this); for (Col c : {skin, lip, eye, paintC, hair}) h = mixKey(h, colKey(c)); for (float v : {blush, freckle, scar, paint, browInk, crop, stubble}) h = mixKey(h, q(v, 1 / 128.f));
	return mixKey(mixKey(mixKey(h, scarKind), paintKind), seed);
}

void bodyBlend(const BodyLook& look, std::vector<float>& w) {
	const BodyData& D = bodyData(); w.assign(D.form.size(), 0); BodyLook l = look; clampBody(l); const int folk = l.folk; float e[kShapes];
	for (int s = 0; s < kShapes; ++s) e[s] = l.k[s]; for (const Base& b : kFolkBase[folk]) e[int(b.s)] += b.v;
	const float kd = l.kid; for (int s = int(S8::Muskeln); s < kShapes; ++s) e[s] = clampf(e[s], -1.5f, 1.5f);
	e[int(S8::Muskeln)] *= 1 - .7f * kd; e[int(S8::Brust)] = std::min(e[int(S8::Brust)], 1 - kd) ; e[int(S8::Groesse)] *= (1 - .5f * kd) * .38f; // die Form der Vorlage reicht vom Zwerg zum Riesen: der Regler nimmt gut ein Drittel davon
	auto add = [&](const std::string& nm, float v) { if (v == 0) return; const int k = D.formId(nm); if (k >= 0) w[size_t(k)] += v; };
	const float sx = clampf(e[0], -1, 1), age = clampf(e[1], 0, 1) * (1 - kd), m = e[int(S8::Muskeln)], g = e[int(S8::Gewicht)];
	add("geschlecht", sx); add("alter", age); add("alter*g", age * sx); add("kind", kd); add("kind*g", kd * sx);
	const std::string mk = m > 0 ? "muskel+" : "muskel-", gk = g > 0 ? "gewicht+" : "gewicht-"; add(mk, std::fabs(m)); add(mk + "*g", std::fabs(m) * sx); add(gk, std::fabs(g)); add(gk + "*g", std::fabs(g) * sx); add(mk + "x" + gk, std::fabs(m * g));
	for (int s = int(S8::Groesse); s < kShapes; ++s) if (e[s] != 0) add(std::string(kFormName[s]) + (e[s] > 0 ? "+" : "-"), std::fabs(e[s]));
	const float tip = l[S8::OhrSpitze]; add("ohrlang", kFolkEar[folk] > 0 ? kFolkEar[folk] * clampf(1 + .6f * tip, .3f, 1.5f) : std::max(0.f, tip) * .3f);
	if (const char* eigen = kFolkForm[folk]) { // das Kind hat noch nicht die ganze Wucht oder Laenge
		const std::string id = eigen; add(id + ".leib", 1 - .35f * kd); add(id + ".kopf", 1 - .45f * kd); add(id + ".ohr", clampf(1 + .32f * tip, .6f, 1.4f) * (1 - .3f * kd) * (l.tuck ? (folk == int(Volk::Zwerge) ? .6f : .12f) : 1.f)); }
	else if (l.tuck && kFolkEar[folk] > 0) w[size_t(std::max(0, D.formId("ohrlang")))] *= .35f;
}
} // namespace aether
