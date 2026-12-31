// Tintenarchiv, was Welt (Archiv.cpp), Bauten (ArchivBau.cpp) und Leben (ArchivLeben.cpp) teilen: Lage der Inseln, Pulte und geschriebenen Bruecken, Bauteile aus Buch und Papier
#pragma once
#include "Aether/Archiv.h"
#include "Aether/World.h"

namespace aether::tinte {
constexpr float kZ = kArchivMitte.z, kPegel = kZ - 1.1f; constexpr V3 kUp{0, 0, 1};
inline V3 ort(float x, float y, float z = 0) { return kArchivMitte + V3{x, y, z}; }
constexpr V3 kBinderei{-66.f, 705.f, kZ}, kFoliant{-4.f, 684.f, kZ}, kSeitenbaum{62.f, 698.f, kZ}, kFass{-86.f, 886.f, kZ}; // Mitte der Bauten und Wahrzeichen
struct Insel { V3 p; float r; };                        // p.z Oberkante des Lesepults
const std::vector<Insel>& inseln();
struct Satz { V3 a, b; const char* text; };             // geschriebene Bruecke von a nach b
const std::vector<Satz>& saetze(); constexpr int kSaetze = 7; constexpr float kSatzZeit = 120.f; // so lange haelt ein Satz
struct Pult { V3 p; float yaw; int satz; };             // wer davorsteht, blickt nach yaw auf den Weg, der im Satz steht
const std::vector<Pult>& pulte();
float tinte(float x, float y);                          // Abstand zum Ufer, unter null liegt Tinte
float hoehe(float x, float y);

// Bauteile
const Col kParch = hex(0xe6d9b8), kParchAlt = hex(0xc9b283), kTinte = hex(0x0c1226), kHolzD = hex(0x4a3222), kHolzH = hex(0x7a5636), kGold = hex(0xc89c48), kKerze = hex(0xffc478), kBlau = hex(0x7aa8ff);
Col deckel(uint32_t h);                                 // Farbe eines Einbands
void vier(Mesh& M, V3 a, V3 b, V3 c, V3 d, V3 n, Col lo, Col hi); // Viereck, dessen Vorderseite nach n blickt
void blatt(Mesh& M, V3 p, V3 hoch, V3 quer, float w, float h, float biegung, Col c, int zeilen, float weh = 0); // eine Seite, an p angewachsen, mit Schrift
void feder(Kit& k, V3 fuss, V3 spitze, V3 seite, float breit, float dick, Col fahne, Col kiel, int n); // Schreibfeder, Kiel unten
void buch(Kit& k, V3 p, float yaw, V3 h, Col c, bool gold = true);  // liegendes Buch, h halbe Masse, p Mitte
void stapel(Kit& k, V3 p, int n, float g, bool schief = true);
void lesepult(Kit& k, V3 p, float yaw, float g, bool kerze);
void leselampe(World& w, Kit& k, V3 p, V3 q, float h, float licht); // gebogener Arm nach q
void kerzen(Kit& k, V3 p, int n, float g);
void binderei(World& w); void foliant(World& w); void seitenbaumRiese(World& w); void tintenfass(World& w); void pultinseln(World& w); void stege(World& w);
} // namespace aether::tinte
