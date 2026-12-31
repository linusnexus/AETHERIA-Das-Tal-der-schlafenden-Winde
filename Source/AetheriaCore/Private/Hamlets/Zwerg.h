// Stadt im Berg: gemeinsame Masse und Steinmetzarbeit. Rahmen des Dorfs: Ursprung in der Mitte des Vorplatzes, +X nach Westen ins Freie, der Berg liegt bei -X.
// Leitform ist der Kappenbogen: zwei senkrechte Seiten, zwei Schraegen, ein flacher Sturz. Er kehrt an Toren, Stuben, Bruecken und Lampen wieder.
#pragma once
#include "Carve.h"
#include "Aether/Berg.h"

namespace aether::zwerg {
constexpr V3 kUp{0, 0, 1}; constexpr float H90 = kPi * .5f;
constexpr float kF = .6f;                                             // Boden der Stadt ueber dem Vorplatz
constexpr float kTorX = -17.f;                                        // Schauseite des Torbaus
constexpr float kHalleX = -32.f, kHalleL = 26.f, kHalleW = 13.f;      // Saeulenhalle: Stirnwand, Laenge, halbe Breite
constexpr float kGal = 8.2f, kStirn = 11.4f, kBalkon = 14.2f;         // Seitengalerie, Galerie ueber dem Tor, Balkon: Hoehen ueber dem Boden
constexpr float kFelsUv = 6000.f; void behauen(Geo& g); // Farben mit Alpha 0 heissen behauener Fels: das Kennzeichen wandert in die Texturlage (AetherSurface.ush), Alpha gehoert der Verdeckung
extern const Col kGrau, kDunkel, kHell, kMess, kEisen, kGlut, kHolz;
inline Col lampenfarbe() { return hex(0xffb867); }

struct Bogen { float b, zs, H, kappe = .42f; // halbe Breite, Hoehe der Senkrechten, Scheitel, Anteil des flachen Sturzes
	std::vector<V2> punkte(float d = 0) const { const float c = b * kappe; return {{b + d, 0}, {b + d, zs + d * .4f}, {c + d * .4f, H + d}, {-c - d * .4f, H + d}, {-b - d, zs + d * .4f}, {-b - d, 0}}; } }; // d: weiter aussen, fuer Rahmen
// Schacht: Zwoelfeck um (kSchachtX, 0). Feld i hat die Mitte bei i * 30 Grad, Feld 0 ist die Rueckwand der Saeulenhalle
constexpr float kSchachtX = -76.f, kSchR = 17.4f, kRingI = 14.6f, kBand = 12.3f;  // Apothema der Wand, Innenkante der Galerien, Innenkante der Treppen
constexpr float kEbene[] = {-17.f, -8.f, 0.f, kGal}; constexpr float kKai = 11.8f, kFluss = -18.1f, kGrund = -21.8f; // Boeden der vier Ringe, Kante des Kais, Wasserspiegel, Flussbett: ueber dem Boden der Stadt
constexpr Bogen kSchachtTor{3.9f, 8.4f, 12.4f}, kStubenTuer{.72f, 1.6f, 2.2f, .55f}, kWerkTor{1.9f, 2.7f, 4.2f}, kGalTuer{1.2f, 2.2f, 3.1f};
constexpr float kGalY = 8.7f; // hier geht es von der Hallengalerie zum Ring
struct Fach { int feld, ebene; const Bogen* tuer; float y = 0; }; const std::vector<Fach>& faecher(); // Oeffnungen in der Schachtwand
// Wand in der Ebene x = 0, Sichtseite +X (seite -1: -X), y0 .. y1, z0 .. z1, mit Bogenoeffnung bei ym (Bogen steht auf z0). Kollision je nach Bausatz
void wand(Kit& k, Mat m, float y0, float y1, float z0, float z1, Col c, float seite = 1, const Bogen* B = nullptr, float ym = 0, float x = 0);
void leibung(Kit& k, Mat m, const Bogen& B, float ym, float z0, float x0, float x1, Col c);   // Innenseite einer Oeffnung oder eines Gangs von x0 bis x1
void gang(Kit& k, Mat m, const Bogen& B, V3 a, V3 qa, V3 b, V3 qb, Col c, bool boden = true); // Gang zwischen zwei Bogen, die schraeg zueinander stehen duerfen. q: waagrecht quer zum Gang
void rahmen(Kit& k, Mat m, const Bogen& B, float ym, float z0, float x, float breit, float vor, Col c, float innen = 0, float seite = 1); // Rahmen um den Bogen, steht um vor aus der Wand
void tafel(Kit& k, Mat m, float y0, float y1, float z0, float z1, float vor, float fase, Col c, float x = 0); // gehobene Platte mit schraegen Kanten, Sichtseite +X
void tafelfeld(Kit& k, Mat m, float y0, float y1, float z0, float z1, float mass, float vor, Col c, const Bogen* B = nullptr, float ym = 0); // Quaderwerk ueber eine Wand, Oeffnung bleibt frei
void saeule(Kit& k, V3 fuss, float r, float h, Col c, float band);    // achteckig, Sockel, Messingband auf Hoehe band, Kapitell
void bruestung(Kit& k, V3 a, V3 b, Col c, float h = 1.05f);          // Steinbruestung mit Sechseckfeldern und Messinglauf, Kollision
void platten(Kit& k, float x0, float x1, float y0, float y1, float z, float mass, Col c); // Bodenplatten, nur Netz
void bergleuchte(Kit& k, HousePlan& p, V3 at, float kette, float s, float r, float kraft = 1); // haengende Leuchte: Sechseckring aus Messing mit Glutsteinen
void wandleuchte(Kit& k, HousePlan& p, V3 at, V3 aus, float s, float r, bool innen, float kraft = 1); // Kaefig am Arm
void feuerschale(Kit& k, HousePlan& p, V3 fuss, float s, bool innen);

// Zierde (ZwergZier.cpp). Farben mit Alpha -1 heissen geschliffener Boden: glatt, spiegelt die Lampen
extern const Col kSchliff, kBlau, kGruen, kOcker, kPetrol, kMoos, kPflaume;
void stubenzier(Kit& r, HousePlan& p, float x0, float x1, float W, float zs, Col tafeln, uint32_t saat, bool gross); // Wandschmuck einer Kammer
enum Erz { Kupfer, Gold, Blaustein };
void ahne(Kit& k, V3 fuss, float yaw, float h, int art);              // Standbild eines Ahnen: art 0 Hammer, 1 Buch, 2 Schluessel und Laterne, 3 Hacke, 4 der erste Stein, 5 Schild und Krug. Schaut nach yaw, eine Kiste Kollision
void nische(Kit& k, HousePlan& p, V3 c, float b, float h, bool lampe); /* Lichtnische in einer Wand x = 0, Sichtseite +X */ void musterband(Kit& k, float y0, float y1, float z, float h, uint32_t saat, Col c, Mat m = Mat::Brass); // Fries aus Messing in der Ebene x = 0, Sichtseite +X: Rauten, Winkel, Sechsecke, Treppen
void erzader(Kit& k, V3 a, V3 b, V3 n, float w, Erz e, HousePlan* p = nullptr); // Ader im Fels von a nach b auf der Flaeche mit Normale n
void banner(Kit& k, V3 oben, float yaw, float b, float L, Col c, Col saum, int zeichen); // haengt an einer Stange, schaut nach yaw
void mosaik(Kit& k, V3 m, float R, float dreh = 0);                   // Bodenstern aus Messing, blauem und gruenem Stein, nur Netz
void laeufer(Kit& k, float x0, float x1, float y, float b, float z, Col c, Col muster); // Teppichbahn laengs x, in der Mitte abgelaufen
void kiste(Kit& k, V3 p, float yaw, V3 h, Col c); void karre(Kit& k, V3 p, float yaw, int ladung); // ladung 0 Erz, 1 Blaustein, 2 Faesser
void marktstand(Kit& k, HousePlan& p, V3 q, float yaw, Col tuch, int ware); // Kunden stehen in Richtung yaw, der Haendler dahinter. ware 0 Pilze, Brot, Kaese, 1 Lampen und Steine
void trinktisch(Kit& k, V3 p, float yaw, float L);                    // Tisch laengs x, zwei Baenke, Kruege; Sitzhoehe .44
void fingerhut(Kit& k, float s);                                      // der Fingerhut fuer die Himmelsnaht, Oeffnung unten, Ursprung in der Oeffnung
void torfluegel(Kit& k, float seite); extern const Bogen kTor; constexpr float kFluegelX = -3.45f, kFluegelWeg = 4.0f; // Fluegel des Tors, Rahmen des Torbaus
constexpr float kSockelX = kHalleX - 19.2f, kSockelZ = kF + 1.30f; constexpr float kLiftR = 13.15f; constexpr int kLiftFeld = 4; // Sockel mit dem Fingerhut, Aufzug im Schacht
void korb(Kit& k); void gegengewicht(Kit& k); void schranke(Kit& k);  // Aufzug (ZwergSchacht.cpp)

// Lorenbahn (ZwergLore.cpp). Rahmen: Mitte des Schachts auf dem Boden der Stadt. Lore 0 faehrt vorn, Lore 1 haelt in der Mitte des Bahnhofs
void lore(Kit& k, int nr); Xf loreLage(int i, double t); int loren(); bool loreHaelt(double t); float loreTempo(double t); float loreLaenge(); void lorenBoxen(const Game& g, std::vector<DynBox>& B); void lorenbahn(Kit& k, const HouseArgs& a); constexpr Bogen kStollen{1.55f, 1.7f, 2.8f, .46f};
struct Muendung { int feld; float y, z; }; constexpr Muendung kMuendung[] = {{2, -.75f, -12.6f}, {10, .1f, -12.95f}}; // hier faehrt die Bahn durch die Schachtwand

// Stuecke der Stadt, je Datei eines
void tor(Kit& k, const HouseArgs& a); void halle(Kit& k, const HouseArgs& a); void schacht(Kit& k, const HouseArgs& a);
void schenke(Kit& k, const HouseArgs& a); void laden(Kit& k, const HouseArgs& a); void schmiede(Kit& k, const HouseArgs& a); void schatz(Kit& k, const HouseArgs& a); void bahnhof(Kit& k, const HouseArgs& a); void stube0(Kit& k, const HouseArgs& a); void stube1(Kit& k, const HouseArgs& a); void stube2(Kit& k, const HouseArgs& a); void stube3(Kit& k, const HouseArgs& a); void wasserrad(Kit& k); // Achse laengs x, Mitte im Ursprung
} // namespace aether::zwerg
