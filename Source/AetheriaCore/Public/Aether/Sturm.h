// Sturmreich: ein Ring aus Inseln hoch ueber Elysara, in der Mitte steht ein Gewitter. Haengende Stege verbinden die Inseln, zwei davon sind Kampfplaetze.
#pragma once
#include "Aether/Fern.h"

namespace aether {
struct World; struct Kit;
struct SturmInsel { V3 c; float R, T, hill; uint32_t seed; const char* name; }; // wie Isle: c.z Oberseite, T Dicke in der Mitte
constexpr V3 kSturmTor{0.f, -207.f, 900.f}, kSturmAn{0.f, -200.f, 900.f};      // Rueckrahmen, Ankunft davor
constexpr V3 kSturmKaelis{214.f, 20.f, 920.f}, kSturmAstrolab{-40.f, 262.f, 940.f}; constexpr float kSturmKaelisR = 36.f, kSturmAstrolabR = 40.f; // ebene Flaeche um die Mitte
constexpr V3 kSturmTurm{113.f, -126.f, 904.f}, kSturmBaum{131.f, 188.f, 930.f}, kSturmAmboss{-203.f, 131.f, 922.f}; // Wahrzeichen
constexpr int kSturmRing = 14;                                                  // so viele gehoeren zum Rundweg, danach kommen ferne Klippen
AETHERIACORE_API const std::vector<SturmInsel>& sturmInseln();
AETHERIACORE_API float sturmRim(size_t i, float x, float y); AETHERIACORE_API float sturmTop(size_t i, float x, float y); AETHERIACORE_API float sturmFeld(size_t i, V3 p);
AETHERIACORE_API bool sturmGrund(float x, float y, float& z);                   // Oberseite unter dem Punkt, false: hier ist Luft
struct SturmSteg { V3 a, b; float sag; }; AETHERIACORE_API const std::vector<SturmSteg>& sturmStege(); // haengende Stege im Rundweg, i fuehrt von Insel i zu i+1
AETHERIACORE_API const std::vector<V3>& sturmWeg();                             // Rundweg vom Tor ueber Kaelis und den Rand des Himmels zurueck zum Tor
AETHERIACORE_API const std::vector<V3>& sturmStangen();                         // Spitzen der Fangstangen: sie ziehen die Blitze auf sich
AETHERIACORE_API const char* sturmOrt(V3 p); void sturmPlaetze(std::vector<FernPlatz>& o);
int sturmTeile(); void sturmTeil(World& o, int k); /* Netze, Pflanzen und Lichter in eine leere Welt, siehe FernBau.h */ void sturmNav(World& w); // Wegenetz, steht immer im Verzeichnis
} // namespace aether
