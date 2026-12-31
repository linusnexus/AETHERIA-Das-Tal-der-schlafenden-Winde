// Gehen, Laufen, Sprinten: ein Zyklus aus Schluesselhaltungen. Der Fuss wird am Aufsatzpunkt gefuehrt und rollt ueber Ferse und Ballen, der Knoechel folgt daraus.
#pragma once
#include "Aether/Figure.h"

namespace aether {
constexpr float kFootHigh = .07f, kFootBall = .135f, kFootHeel = .045f; // Knoechel ueber der Sohle, Ballen davor, Ferse dahinter. Einheit: Figur mit h = 1
// Versatz des Knoechels (vor, hoch) gegen den flach stehenden Fuss: unter 0 hebt sich die Ferse und der Ballen bleibt liegen, ueber 0 steht er auf der Ferse
inline V2 footRoll(float pitch) {
	if (pitch < 0) { const float c = std::cos(pitch), s = -std::sin(pitch); return {kFootBall * (1 - c) + kFootHigh * s, kFootBall * s + kFootHigh * (c - 1)}; }
	const float c = std::cos(pitch), s = std::sin(pitch); return {kFootHeel * (c - 1) - kFootHigh * s, kFootHeel * s + kFootHigh * (c - 1)};
}
float gaitDuty(float v);   // Anteil der Bodenzeit eines Fusses am Doppelschritt
float gaitCycle(float v);  // Weg eines Doppelschritts, m
// ph: Doppelschritt, 0 setzt links auf, .5 rechts. v: Tempo auf die Groesse h = 1 bezogen. dir: Richtung im Koerper (vor, rechts)
void gaitPose(Pose& P, float ph, float v, V2 dir, float scale);
} // namespace aether
