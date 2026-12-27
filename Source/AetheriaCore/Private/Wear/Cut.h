// Grundschnitte der Ruestungen: was viele Saetze teilen. Die Landmarken stehen in Sets.cpp
#pragma once
#include "Smith.h"

namespace aether { namespace schnitt {
struct Stil { Ware m /* Platten */, n /* Nebenplatten */, z /* Raender */; Cloth arm /* Aermel und Leib */, hose, schuh, leder; int schwer = 1 /* 0 Stoff, 1 Leder, 2 Platte */; Col licht = hex(0xffd890); };
struct Helm { V3 c; float rf = 0, rb = 0, rs = 0, H = 0, D = 0; explicit Helm(const Schmied& g); V3 at(float u, float t, float air, float hoch = 1) const; /* u rundum wie auf der Karte Head, t 1 Scheitel, 0 Brauen, -1 Kinn */ float S = 1; };

// Beine
void hose(Schmied& g, const Cloth& c, float weit = .009f); void stiefel(Schmied& g, const Cloth& c, float schaft = .5f, float stulpe = 0, const Ware* blech = nullptr);
void beinschiene(Schmied& g, const Stil& s, float v0 = .56f, float breit = .30f, float kiel = .008f); void knie(Schmied& g, const Stil& s, float gross = 1, bool fluegel = true); void schenkel(Schmied& g, const Stil& s); void beine(Schmied& g, const Stil& s); // alles zusammen nach Gewicht
// Haende
void handschuh(Schmied& g, const Cloth& c); void armschiene(Schmied& g, const Stil& s, float v0 = .58f, float weit = .012f); void ruecken(Schmied& g, const Stil& s); void haende(Schmied& g, const Stil& s);
// Rumpf
void unterkleid(Schmied& g, const Cloth& c, const Cloth& leib, float weit = .008f); void kuerass(Schmied& g, const Stil& s, float kiel = .010f, float v0 = .40f); void lamellen(Schmied& g, const Stil& s, int n); void gurt(Schmied& g, const Stil& s, float v = .40f, float breit = .045f, bool schnalle = true);
void schulter(Schmied& g, const Stil& s, V3 gross = {.088f, .092f, .070f}, int lamellen = 2, float kiel = .10f); void lappen(Schmied& g, const Stil& s, const std::vector<float>& u, float halb, float lang, const Ware& m); // haengende Platten am Schoss
int schoss(Schmied& g, const Cloth& c, float lang, float weit = .09f, float spalt = 0, int falten = 14, const Border* rand = nullptr); void halskragen(Schmied& g, const Ware& m, const Ware& z, float hoch, float weit, float offen = 0 /* Anteil vorn frei */, float zack = 0); void brosche(Schmied& g, const Stil& s, float v = .80f, float rad = .017f);
void robe(Schmied& g, const Cloth& c, float lang, const Cloth& saumband); // Obergewand mit Ueberschlag und weiten Aermeln
// Kopf
void haube(Schmied& g, const Ware& m, const Ware& z, float air, float t0, float hoch = 1, const Fn1& grat = {} /* zusaetzlicher Halbmesser je u */); void nacken(Schmied& g, const Ware& m, const Ware& z, float air, float t0, float offen = .17f); void visier(Schmied& g, const Ware& m, const Ware& z, float air, float t0, float t1, float breit, float schnabel); void kapuze(Schmied& g, const Cloth& c, const Border& rand, float air, float spitze, bool goller = true); void sturmhaube(Schmied& g, const Ware& m, float air, float gesicht = .15f); // dunkle Lage unter dem Helm
// Orte
struct Orte { V3 sl /* Schulter links */, nk, br, hu, k /* Kopfmitte */; float S; float rueck /* x des Rueckens auf Brusthoehe */, vorn; }; Orte orte(const Schmied& g);
Bind schulterBind(float arm = .55f);
} } // namespace aether
