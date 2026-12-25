// Nachhall aus sechs verschraenkten Verzoegerungen. Der Mischer benutzt ihn unmittelbar, Web/klang.cpp eicht daran die Faltungshalle des Browsers.
#pragma once
#include "Aether/Math.h"
#include <algorithm>
#include <array>
#include <vector>

namespace aether {

struct Hall {
	std::array<std::vector<float>, 6> line; std::array<int, 6> li{}; std::array<float, 6> lz{}; int rate = 0;
	void tune(int r) { if (rate == r) return; rate = r; static const float d[6] = {.0297f, .0371f, .0411f, .0437f, .0533f, .0617f}; for (size_t i = 0; i < 6; ++i) { line[i].assign(size_t(std::max(8.f, d[i] * float(r))), 0.f); li[i] = 0; lz[i] = 0; } }
	void run(float in, float size, float& l, float& r) { // size: 0 Kammer .. 1 Halle
		const float fb = mix(.70f, .90f, size), damp = mix(.55f, .30f, size); float t[6], sum = 0; for (size_t j = 0; j < 6; ++j) { t[j] = line[j][size_t(li[j])]; lz[j] += damp * (t[j] - lz[j]); sum += lz[j]; } sum *= 2.f / 6.f;
		for (size_t j = 0; j < 6; ++j) { line[j][size_t(li[j])] = in + (lz[j] - sum) * fb; if (++li[j] >= int(line[j].size())) li[j] = 0; }
		l = (t[0] - t[2] + t[4]) * .5f; r = (t[1] - t[3] + t[5]) * .5f;
	}
};

} // namespace aether
