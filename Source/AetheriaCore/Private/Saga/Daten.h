// Daten der zweiten Haelfte: je Akt eine Datei, dazu Hueterbuch und Leute.
#pragma once
#include "Aether/Saga.h"

namespace aether {
struct SagaPages { std::vector<SagaStep> steps; std::vector<SagaScene> scenes; std::vector<SagaWord> words; };
void sagaAkt0(SagaPages& p); void sagaAkt1(SagaPages& p); void sagaAkt2(SagaPages& p); void sagaAkt3(SagaPages& p); void sagaAkt4(SagaPages& p); void sagaAkt5(SagaPages& p); // Akt 0: Geruechte und Nachhall der Hueter vor faden.ende
const std::vector<WardenTale>& wardenTales();
const SagaPages& sagaPages();
} // namespace aether
