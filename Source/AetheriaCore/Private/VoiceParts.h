// Teile der Hueterstimmen: vier Gesten je Stoff (VoiceStuff.cpp), Kehlen (VoiceStuff.cpp), Merkzeichen je Hueter (VoiceMarks.cpp)
#pragma once
#include "Aether/Voice.h"
#include "SynthKit.h"

namespace aether::syn {
enum Part : uint8_t { Schritt, Holt, Hieb, Wucht, Stimme, Schmerz, Ruf, Laedt, Bricht, Stirbt, Atem, Wach };
enum Cry : uint8_t { Kurz /* Hieb */, Weh, Laut /* Ruf */, Aus /* Ende */, Auf /* Erwachen */, Luft /* holt Atem */ };
using Mark = void (*)(Bench& b, const VoiceKit& k, Part p, float t, float L, float a, float K, int v); // Merkzeichen: setzt sich in t .. t+L mit Staerke a; K: Grundton seiner Musik in Hz (um d1)

inline float deep(const VoiceKit& k) { return std::pow(k.size, -.72f); }     // Tonhoehe der Stoffe: 1 Mensch, .6 Haus, .45 Berg
void knock(Bench& b, const VoiceKit& k, float t, float a, float big);        // Stoss auf alles, woraus es besteht; big 0..1: was dabei abspringt
void strain(Bench& b, const VoiceKit& k, float t, float L, float a);         // Spannung, steigt bis zum Ende und reisst ab
void swish(Bench& b, const VoiceKit& k, float t, float L, float a, float peak); // Schwung durch die Luft
void ruin(Bench& b, const VoiceKit& k, float t, float L, float a);           // Zerfall
void cry(Bench& b, const VoiceKit& k, Cry c, float t, float L, float a, int v);
Mark markOf(const std::string& id);                                          // nullptr: keines
} // namespace aether::syn
