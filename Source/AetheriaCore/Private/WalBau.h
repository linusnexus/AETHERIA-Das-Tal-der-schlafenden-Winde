// Was auf dem Himmelswal steht: Unterstand, Baeume, Steine, Tafel, Mast. In Ruhelage, einmal gebaut, Bild und Kollision aus demselben Baukasten.
#pragma once
#include "Aether/Mesh.h"
#include "Aether/Wal.h"

namespace aether {
struct WalBau { Geo fest /* Holz, Eisen, Tuch */, moos /* bewachsen */, blatt /* Laub und Halme */, muschel /* Perlmutt und Kristall */; };
const WalBau& walBau();
constexpr int kWalRund = 56; const std::vector<float>& walSpanten(); // Teilung der Rumpfhaut: rundum, laengs. Kollision und Bild teilen sie
constexpr int kFlosseN = 18, kFlosseRund = 14; float flosseS(int i);  // Teilung der Flossen, trifft die Stuetzstellen der Biegung
constexpr int kFlukeN = 28, kFlukeRund = 12;
V3 walLippe(int seite, float s, float w);                            // die zwei Lippen des Blaslochs
constexpr int kLippeN = 14, kLippeRund = 8;
} // namespace aether
