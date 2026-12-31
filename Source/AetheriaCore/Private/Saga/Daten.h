// Daten der zweiten Haelfte: je Akt eine Datei, dazu Hueterbuch und Leute.
#pragma once
#include "Aether/Saga.h"

namespace aether {
struct SagaPages { std::vector<SagaStep> steps; std::vector<SagaScene> scenes; std::vector<SagaWord> words; };
void sagaAkt0(SagaPages& p); void sagaAkt1(SagaPages& p); void sagaAkt2(SagaPages& p); void sagaAkt3(SagaPages& p); void sagaAkt4(SagaPages& p); void sagaAkt5(SagaPages& p); void sagaNeuland(SagaPages& p); /* neue Orte, zuletzt: fuegt sich in die Akte ein */ // Akt 0: Geruechte und Nachhall von Huetern, die in keinem Akt einen Platz haben
constexpr V3 kSagaRahmen{0, 29.9f, 22.2f}; constexpr float kSagaRahmenYaw = -1.15f; // Mitte der Leute, der Rahmen steht dahinter (sagaWorks)
const std::vector<WardenTale>& wardenTales();
const SagaPages& sagaPages();
} // namespace aether
