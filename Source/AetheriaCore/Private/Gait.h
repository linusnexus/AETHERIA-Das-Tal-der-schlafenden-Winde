// Gehen, Laufen, Sprinten: ein Zyklus aus Schluesselhaltungen. Der Fuss wird am Aufsatzpunkt gefuehrt und rollt ueber Ferse und Ballen, der Knoechel folgt daraus.
#pragma once
#include "Aether/Figure.h"

namespace aether {
constexpr float kFootHigh = .07f, kFootBall = .135f, kFootHeel = .045f; // Knoechel ueber der Sohle, Ballen davor, Ferse dahinter. Einheit: Figur mit h = 1
// Versatz des Knoechels (vor, hoch) gegen den flach stehenden Fuss: unter 0 hebt sich die Ferse und der Ballen bleibt liegen, ueber 0 steht er auf der Ferse
inline V2 footRoll(float pitch, float high = kFootHigh, float ball = kFootBall, float heel = kFootHeel) {
	if (pitch < 0) { const float c = std::cos(pitch), s = -std::sin(pitch); return {ball * (1 - c) + high * s, ball * s + high * (c - 1)}; }
	const float c = std::cos(pitch), s = std::sin(pitch); return {heel * (c - 1) - high * s, heel * s + high * (c - 1)};
}
// So tief muss das Becken, damit ein Bein der Laenge full vom Hueftgelenk h zum Knoechel a nicht durchstreckt: ein gestrecktes Knie schnappt
inline float legDrop(V3 h, V3 a, float full) { const float l = full * .985f, q = sqr(h.x - a.x) + sqr(h.y - a.y); return h.z - a.z - std::sqrt(std::max(sqr(l * .5f), l * l - q)); }
inline float bears(float air) { return 1 - smooth(.004f, .050f, air); } // traegt, solange kaum Luft unter der Sohle ist
inline float softMax(float a, float b, float k) { const float h = std::max(k - std::fabs(a - b), 0.f) / k; return std::max(a, b) + h * h * k * .25f; } // ohne Knick
// Ein Bein in der Luft streckt sich weich bis fast zur vollen Laenge, statt durchzuschlagen
inline V3 legSoft(V3 h, V3 a, float full) { const V3 d = a - h; const float l = len(d), k = full * .93f, r = full * .055f; return l <= k ? a : h + d * ((k + r * (1 - std::exp(-(l - k) / r))) / l); }
float gaitDuty(float v);   // Anteil der Bodenzeit eines Fusses am Doppelschritt
float gaitCycle(float v);  // Weg eines Doppelschritts, m
// ph: Doppelschritt, 0 setzt links auf, .5 rechts. v: Tempo auf Beine der Laenge 1 bezogen (geteilt durch die Wurzel der Laenge). dir: Richtung im Koerper (vor, rechts). leg: Beinlaenge der Figur gegen h
void gaitPose(Pose& P, float ph, float v, V2 dir, float leg);
} // namespace aether
