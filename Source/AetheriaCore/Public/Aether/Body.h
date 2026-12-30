// Menschenkoerper: ein Grundnetz mit Formreglern, Knochen und Mimik fuer Held, Bewohner und menschliche Gegner.
// Die Daten (Source/AetheriaCore/Data/koerper.bin, CC0) reicht das Programm herein, der Kern liest keine Dateien.
// Ruhelage: A-Haltung in Metern, Blick nach +X, Fussmitte im Ursprung, Sohle auf z = 0. Gemischt wird nur, wenn sich das Aussehen aendert.
#pragma once
#include "Aether/Skin.h"
#include <array>

namespace aether {

// ------------------------------------------------------------------ Knochen
// Lage und Achsen wie in Joints (Figure.h), damit eine Haltung unveraendert passt:
//   Becken bis Kopf: Ursprung unten, +Z zum naechsten Knochen, +X vorn. Oberarm, Unterarm, Oberschenkel, Unterschenkel: laufen nach -Z, +X vorn (weg vom Ellbogen, zum Knie hin).
//   Hand: Ursprung Handgelenk, Finger nach -Z, +X Daumenseite, Handflaeche nach innen (links +Y, rechts -Y). Fingerglieder ebenso, gebeugt wird um X.
//   Fuss: Ursprung Knoechel, +X zu den Zehen, +Z hoch. Ball: Zehengrundgelenk, Achsen wie der Fuss. Schluesselbein: laeuft nach -Z zur Schulter, +X vorn. Root: Boden unter der Figur.
constexpr int kBodyBones = 53;
enum class BodyBone : uint8_t {
	Root, Pelvis, Spine1, Spine2, Spine3, Neck, Head,
	ClavicleL, UpperArmL, LowerArmL, HandL, ThumbL1, ThumbL2, ThumbL3, IndexL1, IndexL2, IndexL3, MiddleL1, MiddleL2, MiddleL3, RingL1, RingL2, RingL3, PinkyL1, PinkyL2, PinkyL3,
	ClavicleR, UpperArmR, LowerArmR, HandR, ThumbR1, ThumbR2, ThumbR3, IndexR1, IndexR2, IndexR3, MiddleR1, MiddleR2, MiddleR3, RingR1, RingR2, RingR3, PinkyR1, PinkyR2, PinkyR3,
	ThighL, CalfL, FootL, BallL, ThighR, CalfR, FootR, BallR, Count
};
static_assert(int(BodyBone::Count) == kBodyBones);
constexpr BodyBone onSide(BodyBone left, int i) { return BodyBone(int(left) + (i ? (left >= BodyBone::ThighL ? 4 : 19) : 0)); } // linker Knochen -> Seite i (0 links, 1 rechts)
// Dahinter liegen Helfer (Drall in Ober- und Unterarm, Ellbogen, Knie, Schulter, Huefte: gegen Einknicken) und das Gesicht. bodyPose rechnet sie aus den 53 und der Mimik.
constexpr int kHelpBones = 14, kFaceBones = 22, kRigBones = kBodyBones + kHelpBones + kFaceBones;

// ------------------------------------------------------------------ Aussehen
enum class Shape8 : uint8_t { // Regler -1..1, 0 ist die Mitte des Volkes. Reihenfolge nur hinten ergaenzen; Schluessel, Namen und Gruppen in shapeDefs()
	Geschlecht /* -1 Frau, 1 Mann */, Alter /* 0 jung, 1 alt */, Muskeln, Gewicht, Groesse, Schultern, Brust, Taille, Huefte, Bauch, Gesaess, Arme /* Laenge */, Beine /* Laenge */, Haende, Fuesse, Hals /* Laenge */, Nacken /* Dicke */, Kopf /* Groesse */,
	Gesicht /* rund .. kantig */, Kopfbreite, Stirn, Kiefer, Kinn /* Breite */, KinnLaenge, KinnVor, Wangen /* schmal .. voll */, Wangenknochen,
	NaseBreite, NaseLaenge, NaseTiefe, NaseHoecker, NaseSpitze, NasenFluegel, AugenGroesse, AugenAbstand, AugenWinkel, AugenLage, AugenForm /* schmal .. rund */,
	Brauen /* Winkel */, BrauenLage, BrauenWulst, MundBreite, MundLage, Oberlippe, Unterlippe, Mundwinkel, OhrGroesse, OhrAbstand, OhrSpitze, ZuegeA, ZuegeB /* zwei Gesichtsschnitte, frei mischbar */, Unterkiefer /* zurueck .. vor, bei Orks auch die Laenge der Hauer */, Count
};
enum class Volk : uint8_t { Talleute, Himmelsgeborene, Tiefenvolk, Saeumer, Elfen, Orks, Zwerge, Count }; // nur hinten ergaenzen, die Zahl steht in Spielstand und Netz
constexpr int kAlteVoelker = 4; // bis hier rechnet die Koerperdatei allein; Elfen, Orks und Zwerge bekommen ihre Gestalt aus BodyVolk.cpp
constexpr int kScarKinds = 5, kPaintKinds = 7;
struct AETHERIACORE_API BodyLook {
	float k[size_t(Shape8::Count)] = {}; Col skin = hex(0xe2ad88), lip = hex(0xb5665a), eye = hex(0x4d7f86); uint8_t folk = 0 /* Volk */; float blush = .4f, freckle = 0, scar = 0, paint = 0 /* alle 0..1 */; uint8_t scarKind = 0 /* 0 Wange, 1 Braue und Lid, 2 Nasenruecken, 3 Lippe und Kinn, 4 drei Krallen */, paintKind = 0 /* 0 Windstriche, 1 Stirnfaden, 2 Falkenmaske, 3 Kinnlinien, 4 Blattranken, 5 Kriegsstreifen, 6 Runenkanten */; Col paintC = hex(0x2f5d6b);
	bool tuck = false;          // lange Ohren liegen an, weil ein Helm darueber sitzt. Setzt HeroBody, kommt nie in Spielstand oder Netz
	float kid = 0;              // 0 erwachsen, 1 Kind von rund acht Jahren
	uint32_t seed = 1;          // streut Sommersprossen, Sprenkel und kleine Unregelmaessigkeiten
	Col hair = hex(0x2b1d14);   // Farbe von allem, was die Haut selbst an Haar malt: Brauen, Bartschatten, geschorener Kopf
	float browInk = 1 /* gemalte Braue unter dem Brauenhaar, 0 aus */, crop = 0 /* kurz geschorenes Haar auf der Kopfhaut 0..1, solange keine Frisur darueber liegt */, stubble = 0 /* Bartschatten 0..1 */;
	float& operator[](Shape8 s) { return k[size_t(s)]; } float operator[](Shape8 s) const { return k[size_t(s)]; }
	uint64_t key() const;       // gleiche Zahl = gleicher Koerper
};
struct ShapeDef { Shape8 id; const char *key /* fuer Fakten: p.<id>.aus.<key> */, *name /* im Baukasten */, *lo, *hi /* Enden des Reglers */; uint8_t group; float min, max; }; // group: 0 Koerper, 1 Kopf, 2 Nase, 3 Augen, 4 Mund, 5 Ohren
AETHERIACORE_API const std::vector<ShapeDef>& shapeDefs();
struct VolkDef { const char *id, *name, *text; std::vector<Col> skin, lip /* passend zu skin */, eye, paint; }; // Farbfamilien fuer den Baukasten
AETHERIACORE_API const VolkDef& volkDef(int folk);
AETHERIACORE_API BodyLook volkLook(int folk, float sex, uint32_t seed = 1);            // Vorgabe eines Volkes, sex -1 Frau, 1 Mann
AETHERIACORE_API BodyLook bodyDice(int folk, uint32_t seed);                           // stimmige Zufallsfigur
AETHERIACORE_API void clampBody(BodyLook& l);                                          // fuer Werte aus Spielstand und Netz

// ------------------------------------------------------------------ Grundnetz
AETHERIACORE_API bool loadBody(const uint8_t* d, size_t n); AETHERIACORE_API bool bodyReady(); // false: alte Figur weiterverwenden

enum class Zone : uint8_t { Kopf, Hals, Brust, Bauch, Huefte, OberarmL, OberarmR, UnterarmL, UnterarmR, HandL, HandR, OberschenkelL, OberschenkelR, UnterschenkelL, UnterschenkelR, FussL, FussR, Count };
constexpr uint32_t zoneBit(Zone z) { return 1u << uint32_t(z); }
constexpr uint32_t kNoUnder = 1u << 31; // ohne das eingebaute schlichte Unterkleid: ein eigenes liegt schon darueber
struct BodySkin { // fuer alle Koerper gleich, Punkte in der Reihenfolge von BodyFit::p. Mit diesen Gewichten sitzen Kleider, Haar und Brauen fest auf der Haut, auch bei Mimik
	std::vector<uint32_t> tri, mirror /* Gegenpunkt der anderen Seite */; std::vector<std::array<uint8_t, 4>> bone /* zaehlt ueber alle kRigBones */; std::vector<std::array<float, 4>> weight; std::vector<Zone> zone; std::vector<V2> uv;
	std::vector<float> scalp /* 1 Kopfhaut, faellt am Haaransatz auf 0 */, beard /* Bartwuchs */, brow /* Augenbraue */, lip, lid;
	std::vector<uint32_t> tightsTri, skirtTri, capTri; // Hilfsflaechen zu BodyFit::tights, skirt, cap
	std::vector<std::array<uint8_t, 4>> tightsBone, skirtBone; std::vector<std::array<float, 4>> tightsWeight, skirtWeight;
};
AETHERIACORE_API const BodySkin& bodySkin();

struct BodyFit { // ein gemischter Koerper in Ruhelage
	int folk = 0; // Volk. Harte Teile weichen nur den neuen Koerperformen aus, die alten bleiben, wie sie sind
	Xf rest[kBodyBones], more[kHelpBones + kFaceBones]; float height = 1.7f; V3 crown /* Scheitel */, brow /* zwischen den Brauen */, nape /* Nacken am Haaransatz */, chin /* Kinnspitze */; float headR = .09f /* mittlerer Halbmesser des Schaedels */;
	V3 eye[2] /* Mitte der Augaepfel */, ear[2] /* Mitte der Ohrmuschel */, mouth, nose; float eyeR = .012f;
	std::vector<V3> p, n;                                                               // gemischte Haut, Traeger fuer Kleider und Haar
	std::vector<V3> tights /* glatte Huelle vom Hals bis zu Hand- und Fussgelenk */, skirt /* Rock ueber beiden Beinen */, cap /* Haarkappe */;
	std::vector<uint32_t> cell, cellTri; V3 gridLo; float gridH = .04f; int gx = 0, gy = 0, gz = 0; // Suchgitter fuer skinRay und skinNear
	V3 end[kBodyBones];                                                                 // Ende jedes Knochens (Anfang des naechsten, Fingerspitze, Scheitel)
	std::vector<V3> inner /* Zunge, Zaehne, Wimpern wie in der Datei */, extra /* Gelenke und Merkpunkte der Datei */; float faceScale = 1 /* Kopfmass zur Vorlage: so weit fahren die Gesichtsknochen */, lidGain = 1 /* Lidoeffnung zur Vorlage */; V3 jaw /* Drehpunkt des Kiefers */, lidEdge[2][2] /* Lidrand oben, unten je Seite */;
	const Xf& bone(BodyBone b) const { return rest[size_t(b)]; }
};
AETHERIACORE_API std::shared_ptr<const BodyFit> bodyFit(const BodyLook& l); // die letzten Koerper bleiben im Speicher
AETHERIACORE_API std::vector<SkinBone> bodyRig(const BodyFit& f);          // alle kRigBones mit Namen, Eltern, Ruhelage: Anfang der Knochenliste jedes Netzes, das auf dem Koerper sitzt. Eigene Ketten dahinter
AETHERIACORE_API const char* bodyBoneName(int bone);                        // Namen wie im Unreal-Skelett: pelvis, upperarm_l ...

// ------------------------------------------------------------------ Orte auf der Haut
struct SkinSpot { V3 p, n; uint32_t a = 0, b = 0, c = 0 /* Ecken des Dreiecks */; float u = 1, v = 0, w = 0 /* ihre Anteile */, d = -1 /* Abstand, unter 0: nichts gefunden */; bool ok() const { return d >= 0; } };
constexpr uint32_t kAllZones = (1u << uint32_t(Zone::Count)) - 1;
AETHERIACORE_API SkinSpot skinRay(const BodyFit& f, V3 o, V3 dir, float reach = 1, uint32_t zones = kAllZones, bool last = false); // last: letzter statt erster Treffer, etwa von der Knochenmitte nach aussen
AETHERIACORE_API SkinSpot skinNear(const BodyFit& f, V3 p, uint32_t zones = kAllZones);
AETHERIACORE_API SkinSpot skinRound(const BodyFit& f, BodyBone b, float t, float angle);  // rund um einen Knochen: t 0..1 laengs, Winkel 0 vorn (+X), pi/2 nach +Y
AETHERIACORE_API void spotWeights(const SkinSpot& s, SkinVertex& v);                      // Knochen und Gewichte der Stelle

// ------------------------------------------------------------------ Zeichnen
struct Face { // Mimik in diesem Bild, 0 ist Ruhe
	float blinkL = 0, blinkR = 0, open = 0 /* Kiefer */, smile = 0 /* -1 Mundwinkel hinunter */, brow = 0 /* 1 hoch, -1 tief */, anger = 0, lookYaw = 0 /* rad, + rechts */, lookPitch = 0 /* rad, + hinauf */;
	float squint = 0 /* Augen zusammengekniffen: Lachen, Schmerz, Sonne */, round = 0 /* Mund gespitzt, beim Reden */, worry = 0 /* innere Brauen hoch */, teeth = 0 /* Lippen von den Zaehnen */;
};
AETHERIACORE_API void bodyPose(const BodyFit& f, const Face& face, std::vector<Xf>& pose);  // pose: 53 Lagen in der Welt, danach kRigBones. Passt zu allen Netzen auf bodyRig
AETHERIACORE_API std::shared_ptr<const SkinMesh> bodyMesh(const BodyLook& l, uint32_t hide = 0 /* zoneBit je Koerperzone unter Kleidung, dazu kNoUnder */); // drei Stufen, Haut, Augen, Zaehne, Wimpern, Zeichnung. skin = "figur"
enum class SkinLook : uint8_t { Haut, Auge, Mund /* Zaehne, Zunge, Rachen */, Wimper, Nagel, Zeichnung /* Bemalung, Narbe */, Leuchten /* Sprenkel und Linien der Voelker */, Unterkleid, Hauer, Count }; // SkinPart::look in Web/bild/haut/figur.glsl
AETHERIACORE_API void bodyFx(const BodyLook& l, const Face& face, BodyFx& fx);           // fuellt fx.arg fuer figur.glsl

// Feste Haltungen zum Pruefen und fuer den Baukasten: in jeder muessen Haut, Kleider und Haar gut sitzen
enum class Stance : uint8_t { Ruhe /* Bindelage */, Stand, ArmeHoch, Seitwaerts, Schritt, Lauf, Hieb, Hocke, Sitz, Klettern, Verbeugen, Verschraenkt, Count };
AETHERIACORE_API const char* stanceName(Stance s);
AETHERIACORE_API std::vector<Xf> bodyStance(const BodyFit& f, Stance s, const Face& face = {}, const Xf& at = {}); // alle kRigBones
// Vorwaertskette: turn[b] dreht Knochen b in seinen eigenen Ruheachsen, move verschiebt das Becken. Ergibt 53 Lagen
AETHERIACORE_API std::vector<Xf> bodyChain(const BodyFit& f, const std::array<Quat, kBodyBones>& turn, V3 move = {}, const Xf& at = {});
} // namespace aether
